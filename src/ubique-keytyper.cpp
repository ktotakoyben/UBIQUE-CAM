#include "ubique-keytyper.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <obs.h>
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace UbiqueKeyTyper {

static constexpr uint32_t kOutputChannel = 10; // Unused global OBS output channel (0..6 reserved by OBS)
static constexpr uint32_t kSampleRate    = 48000;
static constexpr uint32_t kFrameSamples  = 960;   // 20 ms per frame (> Windows 15.6 ms timer tick!)
static constexpr size_t   kMaxVoices     = 16;

struct KeySlice {
    size_t startSample = 0;
    size_t endSample   = 0;
};

struct SoundPack {
    QString id;
    std::vector<float> pcm; // 48 kHz mono float
    std::unordered_map<std::string, KeySlice> byName;
    std::vector<KeySlice> fallbacks;
};

struct Voice {
    bool active = false;
    double pos = 0.0;
    size_t endSample = 0;
    double step = 1.0;
    float gain = 1.0f;
};

// MPSC-safe ring buffer for VK codes from WH_KEYBOARD_LL + UI test thread -> audio pump thread
static constexpr size_t kQueueCap = 64;
struct KeyQueue {
    std::atomic<uint32_t> head{0};
    std::atomic<uint32_t> tail{0};
    std::atomic_flag pushLock = ATOMIC_FLAG_INIT;
    uint32_t items[kQueueCap]{};

    void push(uint32_t vk)
    {
        while (pushLock.test_and_set(std::memory_order_acquire)) {}
        uint32_t t = tail.load(std::memory_order_relaxed);
        uint32_t next = (t + 1) % kQueueCap;
        if (next != head.load(std::memory_order_acquire)) {
            items[t] = vk;
            tail.store(next, std::memory_order_release);
        }
        pushLock.clear(std::memory_order_release);
    }

    bool pop(uint32_t &outVk)
    {
        uint32_t h = head.load(std::memory_order_relaxed);
        if (h == tail.load(std::memory_order_acquire)) return false;
        outVk = items[h];
        head.store((h + 1) % kQueueCap, std::memory_order_release);
        return true;
    }
};

static std::mutex g_packMutex;
static std::shared_ptr<SoundPack> g_pack;
static std::atomic<int>  g_volumePct{75};
static std::atomic<bool> g_randomPitch{true};
static std::atomic<bool> g_enabled{false};
static KeyQueue g_queue;

#ifdef _WIN32
static std::thread g_hookThread;
static std::atomic<DWORD> g_hookThreadId{0};
static std::atomic<bool> g_hookRunning{false};
static bool g_keyDown[256] = {};
#endif

static std::mutex g_srcMutex;
static obs_source_t *g_obsSource = nullptr;

// Map Windows Virtual Key Code -> Mechvibes config.json key name
static const char *vkToMechName(uint32_t vk)
{
    if (vk >= 'A' && vk <= 'Z') {
        static const char *kLetters[26] = {
            "KeyA","KeyB","KeyC","KeyD","KeyE","KeyF","KeyG","KeyH","KeyI","KeyJ",
            "KeyK","KeyL","KeyM","KeyN","KeyO","KeyP","KeyQ","KeyR","KeyS","KeyT",
            "KeyU","KeyV","KeyW","KeyX","KeyY","KeyZ"
        };
        return kLetters[vk - 'A'];
    }
    if (vk >= '0' && vk <= '9') {
        static const char *kDigits[10] = {
            "Digit0","Digit1","Digit2","Digit3","Digit4",
            "Digit5","Digit6","Digit7","Digit8","Digit9"
        };
        return kDigits[vk - '0'];
    }
    switch (vk) {
    case 0x20: return "Space";
    case 0x0D: return "Enter";
    case 0x08: return "Backspace";
    case 0x09: return "Tab";
    case 0x14: return "CapsLock";
    case 0x1B: return "Escape";
    case 0xA0: case 0x10: return "ShiftLeft";
    case 0xA1: return "ShiftRight";
    case 0xA2: case 0x11: return "ControlLeft";
    case 0xA3: return "ControlRight";
    case 0xA4: case 0x12: return "AltLeft";
    case 0xA5: return "AltRight";
    case 0x25: return "ArrowLeft";
    case 0x26: return "ArrowUp";
    case 0x27: return "ArrowRight";
    case 0x28: return "ArrowDown";
    case 0xBC: return "Comma";
    case 0xBE: return "Period";
    case 0xBF: return "Slash";
    case 0xBA: return "Semicolon";
    case 0xDE: return "Quote";
    case 0xDB: return "BracketLeft";
    case 0xDD: return "BracketRight";
    case 0xDC: return "Backslash";
    case 0xBD: return "Minus";
    case 0xBB: return "Equal";
    case 0xC0: return "Backquote";
    case 0x2E: return "Delete";
    default:   return "";
    }
}

static bool loadWavPcm16Mono(const QString &path, std::vector<float> &outPcm, uint32_t &outRate)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray data = f.readAll();
    f.close();
    if (data.size() < 44) return false;

    const uint8_t *p = reinterpret_cast<const uint8_t *>(data.constData());
    const size_t sz = static_cast<size_t>(data.size());
    if (std::memcmp(p, "RIFF", 4) != 0 || std::memcmp(p + 8, "WAVE", 4) != 0) return false;

    uint16_t audioFmt = 0, channels = 0, bits = 0;
    uint32_t sampleRate = 48000;
    const uint8_t *pcmPtr = nullptr;
    uint32_t pcmBytes = 0;

    size_t off = 12;
    while (off + 8 <= sz) {
        uint32_t chunkSize = 0;
        std::memcpy(&chunkSize, p + off + 4, 4);
        if (off + 8 + chunkSize > sz) break;
        if (std::memcmp(p + off, "fmt ", 4) == 0 && chunkSize >= 16) {
            std::memcpy(&audioFmt,   p + off + 8,  2);
            std::memcpy(&channels,   p + off + 10, 2);
            std::memcpy(&sampleRate, p + off + 12, 4);
            std::memcpy(&bits,       p + off + 22, 2);
        } else if (std::memcmp(p + off, "data", 4) == 0) {
            pcmPtr = p + off + 8;
            pcmBytes = chunkSize;
        }
        off += 8 + chunkSize + (chunkSize & 1);
    }

    if (!pcmPtr || pcmBytes < 2 || audioFmt != 1 || bits != 16 || channels < 1) return false;

    size_t frameCount = pcmBytes / (2 * channels);
    outPcm.resize(frameCount);
    const int16_t *s16 = reinterpret_cast<const int16_t *>(pcmPtr);
    for (size_t i = 0; i < frameCount; ++i) {
        float sum = 0.0f;
        for (uint16_t ch = 0; ch < channels; ++ch) {
            sum += static_cast<float>(s16[i * channels + ch]) / 32768.0f;
        }
        outPcm[i] = sum / static_cast<float>(channels);
    }
    outRate = sampleRate;
    return !outPcm.empty();
}

static std::shared_ptr<SoundPack> loadPackFromDisk(const QString &presetId)
{
    QString safeId = presetId;
    if (safeId != "leobog_hi8se" && safeId != "creamy" && safeId != "rk_blue")
        safeId = "leobog_hi8se";

    QString wavRel = QString("sounds/keypacks/%1/pack.wav").arg(safeId);
    QString cfgRel = QString("sounds/keypacks/%1/config.json").arg(safeId);

    char *wavPathC = obs_module_file(wavRel.toUtf8().constData());
    char *cfgPathC = obs_module_file(cfgRel.toUtf8().constData());
    QString wavPath = wavPathC ? QString::fromUtf8(wavPathC) : QString();
    QString cfgPath = cfgPathC ? QString::fromUtf8(cfgPathC) : QString();
    if (wavPathC) bfree(wavPathC);
    if (cfgPathC) bfree(cfgPathC);

    if (wavPath.isEmpty()) return nullptr;

    auto pack = std::make_shared<SoundPack>();
    pack->id = safeId;
    uint32_t rate = kSampleRate;
    if (!loadWavPcm16Mono(wavPath, pack->pcm, rate)) {
        blog(LOG_WARNING, "[ubique-keytyper] Failed to load WAV: %s", wavPath.toUtf8().constData());
        return nullptr;
    }

    if (!cfgPath.isEmpty()) {
        QFile cf(cfgPath);
        if (cf.open(QIODevice::ReadOnly)) {
            QJsonDocument doc = QJsonDocument::fromJson(cf.readAll());
            cf.close();
            if (doc.isObject()) {
                QJsonObject defs = doc.object().value("definitions").toObject();
                for (auto it = defs.begin(); it != defs.end(); ++it) {
                    QJsonObject ko = it.value().toObject();
                    QJsonArray timings = ko.value("timing").toArray();
                    if (timings.isEmpty()) continue;
                    QJsonArray span = timings.at(0).toArray();
                    if (span.size() < 2) continue;
                    double startMs = span.at(0).toDouble(0.0);
                    double endMs   = span.at(1).toDouble(0.0);
                    if (endMs <= startMs + 5.0) continue;
                    size_t s0 = static_cast<size_t>(std::max(0.0, startMs * (rate / 1000.0)));
                    size_t s1 = static_cast<size_t>(std::min(static_cast<double>(pack->pcm.size()),
                                                             endMs * (rate / 1000.0)));
                    if (s1 > s0 + 64) {
                        KeySlice sl{s0, s1};
                        pack->byName[it.key().toStdString()] = sl;
                        if (it.key().startsWith("Key") || it.key().startsWith("Digit")) {
                            pack->fallbacks.push_back(sl);
                        }
                    }
                }
            }
        }
    }

    if (pack->fallbacks.empty() && !pack->byName.empty()) {
        for (const auto &kv : pack->byName) pack->fallbacks.push_back(kv.second);
    }
    if (pack->fallbacks.empty() && pack->pcm.size() > 2400) {
        pack->fallbacks.push_back(KeySlice{0, std::min<size_t>(pack->pcm.size(), 9600)});
    }

    blog(LOG_INFO, "[ubique-keytyper] Loaded pack '%s' (%zu samples, %zu keys)",
         safeId.toUtf8().constData(), pack->pcm.size(), pack->byName.size());
    return pack;
}

#ifdef _WIN32
static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && g_enabled.load(std::memory_order_relaxed)) {
        const auto *kb = reinterpret_cast<const KBDLLHOOKSTRUCT *>(lParam);
        if (kb && kb->vkCode < 256) {
            if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                if (!g_keyDown[kb->vkCode]) {
                    g_keyDown[kb->vkCode] = true;
                    g_queue.push(kb->vkCode);
                }
            } else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                g_keyDown[kb->vkCode] = false;
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

static void startKeyboardHook()
{
    if (g_hookRunning.exchange(true)) return;
    std::memset(g_keyDown, 0, sizeof(g_keyDown));
    g_hookThread = std::thread([]() {
        g_hookThreadId.store(GetCurrentThreadId(), std::memory_order_release);
        HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, nullptr, 0);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (hook) UnhookWindowsHookEx(hook);
        g_hookThreadId.store(0, std::memory_order_release);
    });
}

static void stopKeyboardHook()
{
    if (!g_hookRunning.exchange(false)) return;
    // Wait briefly for threadId if stopping immediately after start
    for (int i = 0; i < 40 && g_hookThreadId.load(std::memory_order_acquire) == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    DWORD tid = g_hookThreadId.load(std::memory_order_acquire);
    if (tid != 0) PostThreadMessageW(tid, WM_QUIT, 0, 0);
    if (g_hookThread.joinable()) g_hookThread.join();
    std::memset(g_keyDown, 0, sizeof(g_keyDown));
}
#endif

// ============================================================================
//  OBS AUDIO SOURCE ("ubique_keytyper")
// ============================================================================
struct KeyTyperSourceData {
    obs_source_t *source = nullptr;
    std::atomic<bool> running{false};
    std::thread audioThread;
};

static void audioPumpLoop(KeyTyperSourceData *ctx)
{
    std::vector<float> mixBuf(kFrameSamples, 0.0f);
    static const float kSilence[kFrameSamples] = {};
    Voice voices[kMaxVoices]{};
    std::mt19937 rng(static_cast<uint32_t>(os_gettime_ns() & 0xFFFFFFFFu));
    std::uniform_real_distribution<double> pitchDist(0.965, 1.035);
    std::uniform_real_distribution<float>  gainDist(0.92f, 1.04f);

    auto nextTick = std::chrono::steady_clock::now();
    uint64_t tsNs = os_gettime_ns();
    const uint64_t frameNs = (static_cast<uint64_t>(kFrameSamples) * 1000000000ULL) / kSampleRate;

    while (ctx->running.load(std::memory_order_relaxed)) {
        std::shared_ptr<SoundPack> pack;
        {
            std::lock_guard<std::mutex> lk(g_packMutex);
            pack = g_pack;
        }

        // Drain pending keystrokes
        uint32_t vk = 0;
        while (g_queue.pop(vk)) {
            if (!pack || pack->pcm.empty()) continue;
            const char *name = vkToMechName(vk);
            KeySlice sl{};
            bool found = false;
            if (name && name[0]) {
                auto it = pack->byName.find(name);
                if (it != pack->byName.end()) {
                    sl = it->second;
                    found = true;
                }
            }
            if (!found && !pack->fallbacks.empty()) {
                sl = pack->fallbacks[rng() % pack->fallbacks.size()];
                found = true;
            }
            if (!found) continue;

            // Find free voice (or steal the oldest/furthest-along voice)
            size_t slot = 0;
            double bestProgress = -1.0;
            for (size_t i = 0; i < kMaxVoices; ++i) {
                if (!voices[i].active) { slot = i; break; }
                double prog = voices[i].pos;
                if (prog > bestProgress) { bestProgress = prog; slot = i; }
            }
            voices[slot].active    = true;
            voices[slot].pos       = static_cast<double>(sl.startSample);
            voices[slot].endSample = std::min(sl.endSample, pack->pcm.size());
            voices[slot].step      = g_randomPitch.load(std::memory_order_relaxed) ? pitchDist(rng) : 1.0;
            voices[slot].gain      = gainDist(rng);
        }

        const float masterVol = std::clamp(g_volumePct.load(std::memory_order_relaxed), 0, 100) / 100.0f;
        bool anyActive = false;
        for (size_t v = 0; v < kMaxVoices; ++v) {
            if (voices[v].active) { anyActive = true; break; }
        }

        const uint8_t *outPtr = reinterpret_cast<const uint8_t *>(kSilence);
        if (anyActive && pack && !pack->pcm.empty() && masterVol > 0.001f) {
            std::fill(mixBuf.begin(), mixBuf.end(), 0.0f);
            const float *pcm = pack->pcm.data();
            const size_t pcmLen = pack->pcm.size();

            for (size_t v = 0; v < kMaxVoices; ++v) {
                if (!voices[v].active) continue;
                Voice &vc = voices[v];
                const size_t endS = std::min(vc.endSample, pcmLen);
                const float g = vc.gain * masterVol;

                for (uint32_t i = 0; i < kFrameSamples; ++i) {
                    size_t idx = static_cast<size_t>(vc.pos);
                    if (idx + 1 >= endS) {
                        vc.active = false;
                        break;
                    }
                    float frac = static_cast<float>(vc.pos - static_cast<double>(idx));
                    float s = pcm[idx] * (1.0f - frac) + pcm[idx + 1] * frac;
                    // Smooth 3ms fade-out at slice tail to prevent any click
                    size_t rem = endS - idx;
                    if (rem < 144) s *= static_cast<float>(rem) / 144.0f;
                    mixBuf[i] += s * g;
                    vc.pos += vc.step;
                }
            }

            // Gentle soft-clipping for rapid chord typing
            for (uint32_t i = 0; i < kFrameSamples; ++i) {
                float x = mixBuf[i];
                if (x > 0.9f || x < -0.9f) mixBuf[i] = std::tanh(x);
            }
            outPtr = reinterpret_cast<const uint8_t *>(mixBuf.data());
        }

        if (anyActive) {
            uint64_t nowNs = os_gettime_ns();
            // Prevent timestamp drift on slow CPUs (which triggers OBS +400ms audio buffering!)
            if (tsNs == 0 || nowNs > tsNs + 25000000ULL || tsNs > nowNs + 25000000ULL) {
                tsNs = nowNs;
            }
            struct obs_source_audio audio = {};
            audio.data[0] = outPtr;
            audio.frames = kFrameSamples;
            audio.speakers = SPEAKERS_MONO;
            audio.format = AUDIO_FORMAT_FLOAT;
            audio.samples_per_sec = kSampleRate;
            audio.timestamp = tsNs;
            obs_source_output_audio(ctx->source, &audio);
            tsNs += frameNs;
        } else {
            tsNs = 0;
        }

        nextTick += std::chrono::milliseconds(20);
        auto now = std::chrono::steady_clock::now();
        if (nextTick > now) {
            std::this_thread::sleep_until(nextTick);
        } else if (now - nextTick > std::chrono::milliseconds(40)) {
            nextTick = now;
        }
    }
}

static const char *kt_get_name(void *)
{
    return "UBIQUE Клавиатура";
}

static void *kt_create(obs_data_t *, obs_source_t *source)
{
    auto *ctx = new KeyTyperSourceData();
    ctx->source = source;
    ctx->running.store(true);
    ctx->audioThread = std::thread(audioPumpLoop, ctx);
    return ctx;
}

static void kt_destroy(void *data)
{
    auto *ctx = static_cast<KeyTyperSourceData *>(data);
    if (!ctx) return;
    ctx->running.store(false);
    if (ctx->audioThread.joinable()) ctx->audioThread.join();
    delete ctx;
}

static struct obs_source_info g_ktSourceInfo = {};

// ============================================================================
//  PUBLIC API
// ============================================================================
QList<PresetInfo> listPresets()
{
    return {
        {"leobog_hi8se", "Leobog HI8SE",         "Глубокий кремовый thock"},
        {"creamy",       "Creamy ASMR (Davxno)", "Реалистичный кремовый ASMR"},
        {"rk_blue",      "RK Blue",              "Чёткий кликовый (Blue Switch)"}
    };
}

Config getConfig()
{
    Config c;
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("KeyTyper");
    c.enabled     = s.value("enabled", false).toBool();
    c.presetId    = s.value("presetId", "leobog_hi8se").toString();
    c.volumePct    = std::clamp(s.value("volumePct", 75).toInt(), 0, 100);
    c.randomPitch  = s.value("randomPitch", true).toBool();
    c.monitorLocal = s.value("monitorLocal", false).toBool();
    s.endGroup();
    if (c.presetId != "leobog_hi8se" && c.presetId != "creamy" && c.presetId != "rk_blue")
        c.presetId = "leobog_hi8se";
    return c;
}

static void saveConfig(const Config &c)
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("KeyTyper");
    s.setValue("enabled", c.enabled);
    s.setValue("presetId", c.presetId);
    s.setValue("volumePct", c.volumePct);
    s.setValue("randomPitch", c.randomPitch);
    s.setValue("monitorLocal", c.monitorLocal);
    s.endGroup();
}

static void attachObsGlobalSource(bool monitorLocal)
{
    std::lock_guard<std::mutex> lk(g_srcMutex);
    if (!g_obsSource) {
        obs_source_t *src = obs_source_create("ubique_keytyper", "UBIQUE Клавиатура", nullptr, nullptr);
        if (src) {
            obs_set_output_source(kOutputChannel, src);
            g_obsSource = src;
            blog(LOG_INFO, "[ubique-keytyper] Attached global OBS audio source on channel %u", kOutputChannel);
        }
    }
    if (g_obsSource) {
        obs_source_set_monitoring_type(
            g_obsSource,
            monitorLocal ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT : OBS_MONITORING_TYPE_NONE);
    }
}

static void detachObsGlobalSource()
{
    std::lock_guard<std::mutex> lk(g_srcMutex);
    if (!g_obsSource) return;
    obs_set_output_source(kOutputChannel, nullptr);
    obs_source_release(g_obsSource);
    g_obsSource = nullptr;
    blog(LOG_INFO, "[ubique-keytyper] Detached global OBS audio source");
}

void applyConfig(const Config &cfg)
{
    saveConfig(cfg);
    g_volumePct.store(std::clamp(cfg.volumePct, 0, 100), std::memory_order_relaxed);
    g_randomPitch.store(cfg.randomPitch, std::memory_order_relaxed);
    g_enabled.store(cfg.enabled, std::memory_order_relaxed);

    // Reload pack if needed
    bool needLoad = false;
    {
        std::lock_guard<std::mutex> lk(g_packMutex);
        if (!g_pack || g_pack->id != cfg.presetId) needLoad = true;
    }
    if (cfg.enabled && needLoad) {
        auto np = loadPackFromDisk(cfg.presetId);
        if (np) {
            std::lock_guard<std::mutex> lk(g_packMutex);
            g_pack = std::move(np);
        }
    }

    if (cfg.enabled) {
        attachObsGlobalSource(cfg.monitorLocal);
#ifdef _WIN32
        startKeyboardHook();
#endif
    } else {
#ifdef _WIN32
        stopKeyboardHook();
#endif
        detachObsGlobalSource();
    }
}

void triggerTestKey()
{
    Config cfg = getConfig();
    bool needLoad = false;
    {
        std::lock_guard<std::mutex> lk(g_packMutex);
        if (!g_pack || g_pack->id != cfg.presetId) needLoad = true;
    }
    if (needLoad) {
        auto np = loadPackFromDisk(cfg.presetId);
        if (np) {
            std::lock_guard<std::mutex> lk(g_packMutex);
            g_pack = std::move(np);
        }
    }
    static const uint32_t kTestKeys[4] = { 'A', 'S', 'D', 0x20 };
    static std::atomic<uint32_t> sIdx{0};
    g_queue.push(kTestKeys[sIdx.fetch_add(1) & 3]);
}

bool isRunning()
{
    return g_enabled.load(std::memory_order_relaxed);
}

static void onFrontendEvent(enum obs_frontend_event event, void *)
{
    if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
        Config c = getConfig();
        if (c.enabled) applyConfig(c);
    } else if (event == OBS_FRONTEND_EVENT_EXIT ||
               event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP ||
               event == OBS_FRONTEND_EVENT_SCRIPTING_SHUTDOWN) {
        ubique_keytyper_shutdown();
    }
}

} // namespace UbiqueKeyTyper

extern "C" void ubique_keytyper_register_source(void)
{
    UbiqueKeyTyper::g_ktSourceInfo.id           = "ubique_keytyper";
    UbiqueKeyTyper::g_ktSourceInfo.type         = OBS_SOURCE_TYPE_INPUT;
    UbiqueKeyTyper::g_ktSourceInfo.output_flags = OBS_SOURCE_AUDIO;
    UbiqueKeyTyper::g_ktSourceInfo.get_name     = UbiqueKeyTyper::kt_get_name;
    UbiqueKeyTyper::g_ktSourceInfo.create       = UbiqueKeyTyper::kt_create;
    UbiqueKeyTyper::g_ktSourceInfo.destroy      = UbiqueKeyTyper::kt_destroy;
    obs_register_source(&UbiqueKeyTyper::g_ktSourceInfo);
}

extern "C" void ubique_keytyper_init_frontend(void)
{
    obs_frontend_add_event_callback(UbiqueKeyTyper::onFrontendEvent, nullptr);
}

extern "C" void ubique_keytyper_shutdown(void)
{
    UbiqueKeyTyper::g_enabled.store(false, std::memory_order_relaxed);
#ifdef _WIN32
    UbiqueKeyTyper::stopKeyboardHook();
#endif
    UbiqueKeyTyper::detachObsGlobalSource();
}
