#include "ubique-input.h"
#include "ubique-remote.h"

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
#include <obs-frontend-api.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>

namespace UbiqueInput {

static const char *kOverlaySourceName = "[UBIQUE] Оверлей клавиш";

#ifdef _WIN32
// ============================================================================
//  WINDOWS RAW INPUT MOUSE TRACKER (works even in fullscreen FPS games!)
// ============================================================================
struct RawMouseState {
    std::atomic<int> dx{0};
    std::atomic<int> dy{0};
    std::atomic<int> wheel{0};
    std::atomic<uint64_t> wheelExpireMs{0};
    std::atomic<bool> started{false};
    std::atomic<HWND> hwnd{nullptr};

    static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
    {
        if (msg == WM_INPUT) {
            auto *self = reinterpret_cast<RawMouseState *>(GetWindowLongPtrW(h, GWLP_USERDATA));
            if (self) {
                UINT sz = sizeof(RAWINPUT);
                RAWINPUT raw{};
                if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &raw, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1) {
                    if (raw.header.dwType == RIM_TYPEMOUSE) {
                        if ((raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0) {
                            if (raw.data.mouse.lLastX != 0)
                                self->dx.fetch_add(raw.data.mouse.lLastX, std::memory_order_relaxed);
                            if (raw.data.mouse.lLastY != 0)
                                self->dy.fetch_add(raw.data.mouse.lLastY, std::memory_order_relaxed);
                        }
                        if (raw.data.mouse.usButtonFlags & RI_MOUSE_WHEEL) {
                            SHORT delta = static_cast<SHORT>(raw.data.mouse.usButtonData);
                            self->wheel.store(delta > 0 ? 1 : (delta < 0 ? -1 : 0), std::memory_order_relaxed);
                            self->wheelExpireMs.store(GetTickCount64() + 150, std::memory_order_relaxed);
                        }
                    }
                }
            }
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

    void ensureStarted()
    {
        bool expected = false;
        if (!started.compare_exchange_strong(expected, true)) return;
        std::thread([this]() {
            WNDCLASSW wc{};
            wc.lpfnWndProc = wndProc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"UbiqueRawMouseSink";
            RegisterClassW(&wc);
            HWND h = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
            if (!h) return;
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
            hwnd.store(h, std::memory_order_release);

            RAWINPUTDEVICE rid{};
            rid.usUsagePage = 0x01; // Generic Desktop
            rid.usUsage     = 0x02; // Mouse
            rid.dwFlags     = RIDEV_INPUTSINK;
            rid.hwndTarget  = h;
            RegisterRawInputDevices(&rid, 1, sizeof(rid));

            MSG m;
            while (GetMessageW(&m, nullptr, 0, 0) > 0) {
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
            DestroyWindow(h);
        }).detach();
    }
};

static RawMouseState g_rawMouse;

// Dynamic XInput structures so we have ZERO hard dependency on xinput DLLs
struct UbiXInputGamepad {
    WORD  wButtons;
    BYTE  bLeftTrigger;
    BYTE  bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
};
struct UbiXInputState {
    DWORD dwPacketNumber;
    UbiXInputGamepad Gamepad;
};
using XInputGetStateFn = DWORD (WINAPI *)(DWORD, UbiXInputState *);

static XInputGetStateFn resolveXInput()
{
    static bool tried = false;
    static XInputGetStateFn fn = nullptr;
    if (!tried) {
        tried = true;
        HMODULE mod = LoadLibraryW(L"xinput1_4.dll");
        if (!mod) mod = LoadLibraryW(L"xinput9_1_0.dll");
        if (mod) {
            fn = reinterpret_cast<XInputGetStateFn>(GetProcAddress(mod, "XInputGetState"));
        }
    }
    return fn;
}

static inline bool isDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}
#endif

InputConfig loadConfig()
{
    InputConfig c;
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("InputOverlay");
    c.sceneName         = s.value("sceneName", "").toString();
    c.deviceMode        = std::clamp(s.value("deviceMode", 0).toInt(), 0, 2);
    c.visibilityMode    = std::clamp(s.value("visibilityMode", 0).toInt(), 0, 2);
    c.showMouseOrRStick = s.value("showMouseOrRStick", true).toBool();
    c.sizePct           = std::clamp(s.value("sizePct", 30).toInt(), 15, 65);
    c.posXPct           = std::clamp(s.value("posXPct", 82).toInt(), 0, 100);
    c.posYPct           = std::clamp(s.value("posYPct", 86).toInt(), 0, 100);
    c.showBackdrop      = s.value("showBackdrop", true).toBool();
    c.showKeyBadges     = s.value("showKeyBadges", true).toBool();
    c.accentHex         = s.value("accentHex", "#F43F5E").toString();
    s.endGroup();
    return c;
}

void saveConfig(const InputConfig &c)
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("InputOverlay");
    s.setValue("sceneName", c.sceneName);
    s.setValue("deviceMode", std::clamp(c.deviceMode, 0, 2));
    s.setValue("visibilityMode", std::clamp(c.visibilityMode, 0, 2));
    s.setValue("showMouseOrRStick", c.showMouseOrRStick);
    s.setValue("sizePct", std::clamp(c.sizePct, 15, 65));
    s.setValue("posXPct", std::clamp(c.posXPct, 0, 100));
    s.setValue("posYPct", std::clamp(c.posYPct, 0, 100));
    s.setValue("showBackdrop", c.showBackdrop);
    s.setValue("showKeyBadges", c.showKeyBadges);
    s.setValue("accentHex", c.accentHex);
    s.endGroup();
}

QByteArray getLiveStateJson()
{
    InputConfig cfg = loadConfig();

    bool kW = false, kA = false, kS = false, kD = false;
    bool kSpace = false, kShift = false, kCtrl = false, kAlt = false;
    bool kEnter = false, kEsc = false, kTab = false, kNums = false;
    bool kE = false, kQ = false, kR = false, kF = false, kC = false, kZ = false, kG = false;
    bool kUp = false, kDown = false, kLeft = false, kRight = false;
    bool mL = false, mR = false, mM = false, mBack = false, mFwd = false;
    QJsonArray activeKeys;

    // Virtual + Real Gamepad state
    bool gpUp = false, gpDown = false, gpLeft = false, gpRight = false, gpL3 = false;
    bool dUp = false, dDown = false, dLeft = false, dRight = false;
    bool btnA = false, btnB = false, btnX = false, btnY = false;
    bool btnL1 = false, btnR1 = false, btnL2 = false, btnR2 = false;
    double msX = 0.0, msY = 0.0;
    int msWheel = 0;
    double gpRx = 0.0, gpRy = 0.0;

#ifdef _WIN32
    g_rawMouse.ensureStarted();
    int rawDx = g_rawMouse.dx.exchange(0, std::memory_order_relaxed);
    int rawDy = g_rawMouse.dy.exchange(0, std::memory_order_relaxed);
    msX = std::clamp(static_cast<double>(rawDx) / 26.0, -1.0, 1.0);
    msY = std::clamp(static_cast<double>(rawDy) / 26.0, -1.0, 1.0);
    if (GetTickCount64() <= g_rawMouse.wheelExpireMs.load(std::memory_order_relaxed)) {
        msWheel = g_rawMouse.wheel.load(std::memory_order_relaxed);
    }
    gpRx = msX;
    gpRy = msY;

    kW     = isDown('W');
    kA     = isDown('A');
    kS     = isDown('S');
    kD     = isDown('D');
    kSpace = isDown(VK_SPACE);
    kShift = isDown(VK_SHIFT) || isDown(VK_LSHIFT) || isDown(VK_RSHIFT);
    kCtrl  = isDown(VK_CONTROL) || isDown(VK_LCONTROL) || isDown(VK_RCONTROL);
    kAlt   = isDown(VK_MENU);
    kEnter = isDown(VK_RETURN);
    kEsc   = isDown(VK_ESCAPE);
    kTab   = isDown(VK_TAB);
    kE     = isDown('E');
    kQ     = isDown('Q');
    kR     = isDown('R');
    kF     = isDown('F');
    kC     = isDown('C');
    kZ     = isDown('Z');
    kG     = isDown('G');
    kUp    = isDown(VK_UP);
    kDown  = isDown(VK_DOWN);
    kLeft  = isDown(VK_LEFT);
    kRight = isDown(VK_RIGHT);

    for (int d = '1'; d <= '9'; ++d) {
        if (isDown(d)) {
            kNums = true;
            activeKeys.append(QString(QChar(d)));
        }
    }
    if (isDown('0')) { kNums = true; activeKeys.append("0"); }

    mL    = isDown(VK_LBUTTON);
    mR    = isDown(VK_RBUTTON);
    mM    = isDown(VK_MBUTTON);
    mBack = isDown(VK_XBUTTON1);
    mFwd  = isDown(VK_XBUTTON2);

    if (kW) activeKeys.append("W");
    if (kA) activeKeys.append("A");
    if (kS) activeKeys.append("S");
    if (kD) activeKeys.append("D");
    if (kSpace) activeKeys.append("SPACE");
    if (kShift) activeKeys.append("SHIFT");
    if (kCtrl) activeKeys.append("CTRL");
    if (kAlt) activeKeys.append("ALT");
    if (kE) activeKeys.append("E");
    if (kQ) activeKeys.append("Q");
    if (kR) activeKeys.append("R");
    if (kF) activeKeys.append("F");
    if (kTab) activeKeys.append("TAB");
    if (kEnter) activeKeys.append("ENTER");
    if (kEsc) activeKeys.append("ESC");
    if (mL) activeKeys.append("LMB");
    if (mR) activeKeys.append("RMB");

    // 1. Convert Keyboard + Mouse -> Virtual Gamepad (works with NO physical controller!)
    gpUp    = kW;
    gpDown  = kS;
    gpLeft  = kA;
    gpRight = kD;
    gpL3    = kShift;
    dUp     = kUp;
    dDown   = kDown;
    dLeft   = kLeft;
    dRight  = kRight;
    btnA    = kSpace;               // Cross / A (Jump)
    btnB    = kC || kCtrl || kAlt;  // Circle / B (Crouch / Dodge)
    btnX    = kE || kR || kF;       // Square / X (Interact / Reload)
    btnY    = kQ || kTab;           // Triangle / Y (Weapon / Menu)
    btnL2   = mR;                   // L2 / LT (Aim)
    btnR2   = mL;                   // R2 / RT (Fire)
    btnL1   = mBack || kZ;          // L1 / LB
    btnR1   = mFwd || kG;           // R1 / RB

    // 2. Also merge real physical XInput controller if plugged in
    if (auto xiFn = resolveXInput()) {
        UbiXInputState st{};
        if (xiFn(0, &st) == 0) {
            const WORD b = st.Gamepad.wButtons;
            const int dz = 9000;
            if (st.Gamepad.sThumbLY >  dz) gpUp = true;
            if (st.Gamepad.sThumbLY < -dz) gpDown = true;
            if (st.Gamepad.sThumbLX < -dz) gpLeft = true;
            if (st.Gamepad.sThumbLX >  dz) gpRight = true;
            if (b & 0x0040) gpL3 = true;
            if (b & 0x0001) dUp = true;
            if (b & 0x0002) dDown = true;
            if (b & 0x0004) dLeft = true;
            if (b & 0x0008) dRight = true;
            if (b & 0x1000) btnA = true;
            if (b & 0x2000) btnB = true;
            if (b & 0x4000) btnX = true;
            if (b & 0x8000) btnY = true;
            if (b & 0x0100) btnL1 = true;
            if (b & 0x0200) btnR1 = true;
            if (st.Gamepad.bLeftTrigger > 40) btnL2 = true;
            if (st.Gamepad.bRightTrigger > 40) btnR2 = true;
            if (std::abs(st.Gamepad.sThumbRX) > dz)
                gpRx = std::clamp(static_cast<double>(st.Gamepad.sThumbRX) / 32767.0, -1.0, 1.0);
            if (std::abs(st.Gamepad.sThumbRY) > dz)
                gpRy = std::clamp(-static_cast<double>(st.Gamepad.sThumbRY) / 32767.0, -1.0, 1.0);
        }
    }
#endif

    QJsonObject kb;
    kb["tab"]   = kTab;
    kb["q"]     = kQ;
    kb["w"]     = kW;
    kb["e"]     = kE;
    kb["r"]     = kR;
    kb["shift"] = kShift;
    kb["a"]     = kA;
    kb["s"]     = kS;
    kb["d"]     = kD;
    kb["f"]     = kF;
    kb["ctrl"]  = kCtrl;
    kb["alt"]   = kAlt;
    kb["space"] = kSpace;

    QJsonObject ms;
    ms["l"]    = mL;
    ms["r"]    = mR;
    ms["m"]    = mM;
    ms["back"] = mBack;
    ms["fwd"]  = mFwd;
    ms["wh"]   = msWheel;
    ms["mx"]   = std::round(msX * 100.0) / 100.0;
    ms["my"]   = std::round(msY * 100.0) / 100.0;

    QJsonObject gp;
    gp["ju"] = gpUp;   gp["jd"] = gpDown; gp["jl"] = gpLeft; gp["jr"] = gpRight; gp["l3"] = gpL3;
    gp["rx"] = std::round(gpRx * 100.0) / 100.0;
    gp["ry"] = std::round(gpRy * 100.0) / 100.0;
    gp["du"] = dUp;    gp["dd"] = dDown;  gp["dl"] = dLeft;  gp["dr"] = dRight;
    gp["a"]  = btnA;   gp["b"]  = btnB;   gp["x"]  = btnX;   gp["y"]  = btnY;
    gp["l1"] = btnL1;  gp["r1"] = btnR1;  gp["l2"] = btnL2;  gp["r2"] = btnR2;

    QJsonObject root;
    root["mode"]         = cfg.deviceMode;
    root["visMode"]      = cfg.visibilityMode;
    root["showMouse"]    = cfg.showMouseOrRStick;
    root["showBackdrop"] = cfg.showBackdrop;
    root["showBadges"]   = cfg.showKeyBadges;
    root["accent"]       = cfg.accentHex;
    root["kb"]           = kb;
    root["ms"]           = ms;
    root["gp"]           = gp;
    root["keys"]         = activeKeys;
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QByteArray getOverlayHtml()
{
    static const char kHtmlPart1[] = R"INP(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<style>
:root { --accent: #F43F5E; }
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  width: 640px; height: 240px; overflow: hidden;
  background: transparent;
  font-family: 'Segoe UI', Inter, sans-serif;
  user-select: none;
}
#wrap {
  width: 100%; height: 100%;
  display: flex; flex-direction: column; align-items: center; justify-content: center;
  padding: 8px 14px; border-radius: 24px;
  transition: background 0.2s, border-color 0.2s;
}
#wrap.backdrop {
  background: rgba(12, 16, 26, 0.78);
  border: 1.5px solid color-mix(in srgb, var(--accent) 45%, rgba(255,255,255,0.14));
  box-shadow: 0 12px 32px rgba(0,0,0,0.48);
}

/* Mode 0: Cel-Shaded Keycap Cluster (Gamepad-style layout) + Live Mouse Motion Pad */
#kbView {
  display: none; align-items: center; justify-content: center; gap: 22px; width: 100%;
}
.keyCluster {
  position: relative;
  width: 392px; height: 186px;
  display: block; flex-shrink: 0;
}
.kRow { display: contents; }
.kCap {
  position: absolute; height: 56px; width: 56px;
  display: flex; align-items: center; justify-content: center;
  transform: rotate(var(--rot, 0deg));
  transition: transform 0.06s cubic-bezier(.22,1,.36,1), filter 0.06s, opacity 0.08s;
}
.kCap.w { width: 78px; }
.kCap.sp { width: 144px; }
.kCap[data-k="tab"]   { left: 6px;   top: 8px;   --rot: -10deg; }
.kCap[data-k="w"]     { left: 102px; top: 16px;  --rot: -4deg; }
.kCap[data-k="a"]     { left: 38px;  top: 68px;  --rot: -8deg; }
.kCap[data-k="s"]     { left: 104px; top: 76px;  --rot: 3deg; }
.kCap[data-k="d"]     { left: 166px; top: 66px;  --rot: 7deg; }
.kCap[data-k="shift"] { left: 4px;   top: 126px; --rot: -6deg; }
.kCap[data-k="q"]     { left: 228px; top: 14px;  --rot: -6deg; }
.kCap[data-k="e"]     { left: 294px; top: 6px;   --rot: 8deg; }
.kCap[data-k="r"]     { left: 242px; top: 74px;  --rot: 5deg; }
.kCap[data-k="f"]     { left: 312px; top: 68px;  --rot: -7deg; }
.kCap[data-k="ctrl"]  { left: 94px;  top: 132px; --rot: 4deg; }
.kCap[data-k="space"] { left: 182px; top: 128px; --rot: -3deg; }
.kCap[data-k="alt"]   { left: 332px; top: 124px; --rot: 9deg; }
.kCap img {
  position: absolute; inset: 0; width: 100%; height: 100%; object-fit: fill;
  pointer-events: none;
}
.kCap span {
  position: relative; z-index: 2;
  color: #FFFFFF; font-size: 16px; font-weight: 900; letter-spacing: 0.4px;
  transform: translateY(-4px);
  text-shadow: 0 2.5px 0 rgba(13,11,24,0.68);
  transition: transform 0.05s, color 0.05s, text-shadow 0.05s;
}
.kCap.w span, .kCap.sp span { font-size: 12px; letter-spacing: 0.7px; }
.kCap.on {
  transform: rotate(var(--rot, 0deg)) scale(0.95);
  filter: drop-shadow(0 0 11px var(--accent));
}
.kCap.on span {
  transform: translateY(2px);
  color: #0D0B18;
  text-shadow: 0 1px 0 rgba(255,255,255,0.75);
}

/* Mouse Movement Pad */
.msPad {
  position: relative; width: 158px; height: 158px; flex-shrink: 0;
  border-radius: 50%;
  background: radial-gradient(circle at 50% 50%, rgba(255,255,255,0.06) 0%, rgba(13,11,24,0.42) 100%);
  border: 2px solid rgba(255,255,255,0.14);
  box-shadow: inset 0 0 22px rgba(0,0,0,0.45);
  display: flex; align-items: center; justify-content: center;
  transition: border-color 0.12s;
}
.msPad.moving {
  border-color: color-mix(in srgb, var(--accent) 75%, rgba(255,255,255,0.2));
}
.msPad::before, .msPad::after {
  content: ''; position: absolute; background: rgba(255,255,255,0.08); pointer-events: none;
}
.msPad::before { width: 1px; height: 74%; }
.msPad::after  { height: 1px; width: 74%; }
#msTrail {
  position: absolute; width: 34px; height: 34px; border-radius: 50%;
  background: radial-gradient(circle, var(--accent) 0%, transparent 72%);
  opacity: 0; pointer-events: none;
}
.msBox {
  position: relative; width: 92px; height: 92px; z-index: 2;
  will-change: transform;
}
.msBox.on { filter: drop-shadow(0 0 12px var(--accent)); }
.msBox img { width: 100%; height: 100%; object-fit: contain; pointer-events: none; }

/* Gamepad Mode (PS5 / Xbox) with Dual Sticks */
#gpView {
  display: none; align-items: center; justify-content: space-between;
  width: 590px; height: 186px; padding: 4px 8px;
}
.gpCol { display: flex; flex-direction: column; align-items: center; gap: 6px; }
.gpRow { display: flex; align-items: center; gap: 8px; }
.spBtn {
  width: 56px; height: 56px; object-fit: contain;
  transition: transform 0.06s cubic-bezier(.22,1,.36,1), filter 0.06s, opacity 0.08s;
  opacity: 0.80;
}
.spBtn.sm { width: 50px; height: 40px; }
.spBtn.lg { width: 76px; height: 76px; opacity: 0.96; }
.spBtn.on {
  opacity: 1;
  transform: scale(0.84) translateY(4px);
  filter: drop-shadow(0 0 12px var(--accent)) brightness(1.18);
}
.faceGrid {
  display: grid; grid-template-columns: 44px 44px 44px; grid-template-rows: 40px 40px 40px;
  align-items: center; justify-items: center;
}
.faceGrid img { width: 48px; height: 48px; }
.fTop { grid-column: 2; grid-row: 1; }
.fLeft { grid-column: 1; grid-row: 2; }
.fRight { grid-column: 3; grid-row: 2; }
.fBot { grid-column: 2; grid-row: 3; }

/* Active key badges strip */
#badges {
  height: 26px; margin-top: 4px;
  display: flex; align-items: center; justify-content: center; gap: 6px; overflow: hidden;
}
.kPill {
  background: color-mix(in srgb, var(--accent) 24%, rgba(15,23,42,0.88));
  border: 1px solid color-mix(in srgb, var(--accent) 75%, transparent);
  color: #FFF; font-size: 11px; font-weight: 800; letter-spacing: 0.6px;
  padding: 2px 9px; border-radius: 7px;
  box-shadow: 0 2px 8px rgba(0,0,0,0.35);
}

/* Visibility Mode 1: Semi-transparent idle, vivid active */
#wrap.vis-ghost .kCap { opacity: 0.24; }
#wrap.vis-ghost .kCap.on { opacity: 1; }
#wrap.vis-ghost .spBtn { opacity: 0.24; }
#wrap.vis-ghost .spBtn.on, #wrap.vis-ghost .spBtn.active { opacity: 1; }
#wrap.vis-ghost .msPad { opacity: 0.26; }
#wrap.vis-ghost .msPad.active { opacity: 1; }

/* Visibility Mode 2: Active-only + Playful Gamepad-style Keyboard Scatter */
#wrap.vis-active .kCap {
  opacity: 0;
  transform: rotate(var(--rot, 0deg)) scale(0.64);
  transition: transform 0.14s cubic-bezier(.34,1.56,.64,1), opacity 0.08s ease-out, filter 0.08s;
}
#wrap.vis-active .kCap.on {
  opacity: 1;
  transform: rotate(var(--rot, 0deg)) scale(1.08);
}
#wrap.vis-active .spBtn {
  opacity: 0;
  transform: scale(0.64);
  transition: transform 0.14s cubic-bezier(.34,1.56,.64,1), opacity 0.08s ease-out, filter 0.08s;
}
#wrap.vis-active .spBtn.on, #wrap.vis-active .spBtn.active {
  opacity: 1;
}
#wrap.vis-active .msPad {
  opacity: 0;
  background: transparent;
  border-color: transparent;
  box-shadow: none;
  transition: opacity 0.12s ease-out;
}
#wrap.vis-active .msPad::before, #wrap.vis-active .msPad::after { opacity: 0; }
#wrap.vis-active .msPad.active { opacity: 1; }

#gpView.no-rstick { justify-content: space-around; width: 520px; }
</style>
</head>
<body>
<div id="wrap" class="backdrop">
  <!-- Mode 0: Keycap Cluster + Mouse Motion Pad -->
  <div id="kbView">
    <div class="keyCluster">
      <div class="kRow">
        <div class="kCap w" data-k="tab" data-t="wide"><img src="/input-pack/key_wide.png"><span>TAB</span></div>
        <div class="kCap"   data-k="q"   data-t="1u"><img src="/input-pack/key_1u.png"><span>Q</span></div>
        <div class="kCap"   data-k="w"   data-t="1u"><img src="/input-pack/key_1u.png"><span>W</span></div>
        <div class="kCap"   data-k="e"   data-t="1u"><img src="/input-pack/key_1u.png"><span>E</span></div>
        <div class="kCap"   data-k="r"   data-t="1u"><img src="/input-pack/key_1u.png"><span>R</span></div>
      </div>
      <div class="kRow">
        <div class="kCap w" data-k="shift" data-t="wide"><img src="/input-pack/key_wide.png"><span>SHIFT</span></div>
        <div class="kCap"   data-k="a"     data-t="1u"><img src="/input-pack/key_1u.png"><span>A</span></div>
        <div class="kCap"   data-k="s"     data-t="1u"><img src="/input-pack/key_1u.png"><span>S</span></div>
        <div class="kCap"   data-k="d"     data-t="1u"><img src="/input-pack/key_1u.png"><span>D</span></div>
        <div class="kCap"   data-k="f"     data-t="1u"><img src="/input-pack/key_1u.png"><span>F</span></div>
      </div>
      <div class="kRow">
        <div class="kCap w"  data-k="ctrl"  data-t="wide"><img src="/input-pack/key_wide.png"><span>CTRL</span></div>
        <div class="kCap sp" data-k="space" data-t="space"><img src="/input-pack/key_space.png"><span>SPACE</span></div>
        <div class="kCap"    data-k="alt"   data-t="1u"><img src="/input-pack/key_1u.png"><span>ALT</span></div>
      </div>
    </div>
    <div id="msPad" class="msPad">
      <div id="msTrail"></div>
      <div id="msBox" class="msBox">
        <img id="msImg" src="/input-pack/m_neutral.png" alt="">
      </div>
    </div>
  </div>
)INP";

    static const char kHtmlPart2[] = R"INP(
  <!-- Mode 1 (PS5) & Mode 2 (Xbox) Virtual/Real Gamepad -->
  <div id="gpView">
    <div class="gpCol">
      <div class="gpRow">
        <img id="gL2" class="spBtn sm" src="/input-pack/ps_l2.png" alt="">
        <img id="gL1" class="spBtn sm" src="/input-pack/ps_l1.png" alt="">
      </div>
      <div class="gpRow" style="gap:10px;">
        <img id="gJoy"  class="spBtn lg" src="/input-pack/joy_n.png" alt="">
        <img id="gDpad" class="spBtn lg" src="/input-pack/ps_dn.png" alt="">
      </div>
    </div>
    <div id="gJoyRCol" class="gpCol" style="justify-content:flex-end; padding-top:34px;">
      <img id="gJoyR" class="spBtn lg" src="/input-pack/joy_n.png" alt="">
    </div>
    <div class="gpCol">
      <div class="gpRow">
        <img id="gR1" class="spBtn sm" src="/input-pack/ps_r1.png" alt="">
        <img id="gR2" class="spBtn sm" src="/input-pack/ps_r2.png" alt="">
      </div>
      <div class="faceGrid">
        <img id="gY" class="spBtn fTop"   src="/input-pack/ps_tri.png" alt="">
        <img id="gX" class="spBtn fLeft"  src="/input-pack/ps_square.png" alt="">
        <img id="gB" class="spBtn fRight" src="/input-pack/ps_circle.png" alt="">
        <img id="gA" class="spBtn fBot"   src="/input-pack/ps_cross.png" alt="">
      </div>
    </div>
  </div>

  <div id="badges"></div>
</div>
<script>
const wrap = document.getElementById('wrap');
const kbView = document.getElementById('kbView');
const gpView = document.getElementById('gpView');
const gJoyRCol = document.getElementById('gJoyRCol');
const msPad = document.getElementById('msPad');
const msTrail = document.getElementById('msTrail');
const msBox = document.getElementById('msBox');
const msImg = document.getElementById('msImg');
const badges = document.getElementById('badges');

const keyEls = {};
document.querySelectorAll('.kCap').forEach(el => {
  keyEls[el.dataset.k] = {
    el,
    img: el.querySelector('img'),
    type: el.dataset.t,
    on: false
  };
});

const gpEls = {
  l1: document.getElementById('gL1'), r1: document.getElementById('gR1'),
  l2: document.getElementById('gL2'), r2: document.getElementById('gR2'),
  joy: document.getElementById('gJoy'), joyR: document.getElementById('gJoyR'),
  dpad: document.getElementById('gDpad'),
  a: document.getElementById('gA'), b: document.getElementById('gB'),
  x: document.getElementById('gX'), y: document.getElementById('gY')
};

let curMode = -1;
let lastMsSrc = '';
let lastJoySrc = '';
let lastJoyRSrc = '';
let lastDpadSrc = '';
let lastBadgeKey = '';

// Smooth 60fps spring state for Mouse Motion Pad & Right Stick
let targetMx = 0, targetMy = 0, curMx = 0, curMy = 0;
let targetRx = 0, targetRy = 0, curRx = 0, curRy = 0;
let msBtnOn = false;

function animateMotion() {
  curMx += (targetMx - curMx) * 0.28;
  curMy += (targetMy - curMy) * 0.28;
  targetMx *= 0.78;
  targetMy *= 0.78;

  const mag = Math.hypot(curMx, curMy);
  if (curMode === 0) {
    const px = curMx * 28;
    const py = curMy * 28;
    const rot = curMx * 14;
    const sc = msBtnOn ? 0.93 : 1.0;
    msBox.style.transform = `translate(${px.toFixed(1)}px, ${py.toFixed(1)}px) rotate(${rot.toFixed(1)}deg) scale(${sc})`;
    msTrail.style.transform = `translate(${(px * 0.65).toFixed(1)}px, ${(py * 0.65).toFixed(1)}px) scale(${(0.7 + mag * 1.1).toFixed(2)})`;
    msTrail.style.opacity = Math.min(0.85, mag * 1.2).toFixed(2);
    msPad.classList.toggle('moving', mag > 0.08);
    msPad.classList.toggle('active', msBtnOn || mag > 0.06);
  } else if (curMode > 0) {
    curRx += (targetRx - curRx) * 0.30;
    curRy += (targetRy - curRy) * 0.30;
    targetRx *= 0.80;
    targetRy *= 0.80;
    const rMag = Math.hypot(curRx, curRy);
    let jrSrc = '/input-pack/joy_n.png';
    if (rMag > 0.14) {
      if (Math.abs(curRx) > Math.abs(curRy)) jrSrc = curRx > 0 ? '/input-pack/joy_r.png' : '/input-pack/joy_l.png';
      else jrSrc = curRy > 0 ? '/input-pack/joy_d.png' : '/input-pack/joy_u.png';
    }
    lastJoyRSrc = setSrc(gpEls.joyR, jrSrc, lastJoyRSrc);
    const rAct = rMag > 0.14;
    gpEls.joyR.classList.toggle('active', rAct);
    gpEls.joyR.style.transform = `translate(${(curRx * 10).toFixed(1)}px, ${(curRy * 10).toFixed(1)}px) scale(${rAct ? 1.05 : 1})`;
    gpEls.joyR.style.filter = rAct ? 'drop-shadow(0 0 10px var(--accent))' : '';
  }
  requestAnimationFrame(animateMotion);
}
requestAnimationFrame(animateMotion);

function setSrc(el, src, cache) {
  if (cache !== src) el.src = src;
  return src;
}

function applyGamepadSkin(isXbox) {
  const p = isXbox ? 'xb' : 'ps';
  gpEls.l1.src = `/input-pack/${p}_${isXbox ? 'lb' : 'l1'}.png`;
  gpEls.r1.src = `/input-pack/${p}_${isXbox ? 'rb' : 'r1'}.png`;
  gpEls.l2.src = `/input-pack/${p}_${isXbox ? 'lt' : 'l2'}.png`;
  gpEls.r2.src = `/input-pack/${p}_${isXbox ? 'rt' : 'r2'}.png`;
  gpEls.a.src  = `/input-pack/${p}_${isXbox ? 'a' : 'cross'}.png`;
  gpEls.b.src  = `/input-pack/${p}_${isXbox ? 'b' : 'circle'}.png`;
  gpEls.x.src  = `/input-pack/${p}_${isXbox ? 'x' : 'square'}.png`;
  gpEls.y.src  = `/input-pack/${p}_${isXbox ? 'y' : 'tri'}.png`;
  lastDpadSrc = '';
}

let busy = false;
async function poll() {
  if (busy) return;
  busy = true;
  try {
    const r = await fetch('/api/input-state', { cache: 'no-store' });
    if (!r.ok) return;
    const d = await r.json();
    if (d.accent) document.documentElement.style.setProperty('--accent', d.accent);
    wrap.classList.toggle('backdrop', d.showBackdrop !== false);
    const vis = Number(d.visMode || 0);
    wrap.classList.toggle('vis-ghost', vis === 1);
    wrap.classList.toggle('vis-active', vis === 2);
    const showMouse = (d.showMouse !== false);
    msPad.style.display = showMouse ? 'flex' : 'none';
    gJoyRCol.style.display = showMouse ? 'flex' : 'none';
    gpView.classList.toggle('no-rstick', !showMouse);

    const mode = Number(d.mode || 0);
    if (mode !== curMode) {
      curMode = mode;
      kbView.style.display = (mode === 0) ? 'flex' : 'none';
      gpView.style.display = (mode !== 0) ? 'flex' : 'none';
      if (mode !== 0) applyGamepadSkin(mode === 2);
    }

    if (mode === 0) {
      const kb = d.kb || {};
      for (const k of Object.keys(keyEls)) {
        const item = keyEls[k];
        const on = !!kb[k];
        if (item.on !== on) {
          item.on = on;
          item.el.classList.toggle('on', on);
          item.img.src = `/input-pack/key_${item.type}${on ? '_p' : ''}.png`;
        }
      }

      const ms = d.ms || {};
      if (Math.abs(ms.mx || 0) > 0.02 || Math.abs(ms.my || 0) > 0.02) {
        targetMx = Math.max(-1, Math.min(1, Number(ms.mx || 0)));
        targetMy = Math.max(-1, Math.min(1, Number(ms.my || 0)));
      }
      let mSrc = '/input-pack/m_neutral.png';
      let anyMs = true;
      if (ms.l) mSrc = '/input-pack/m_lmb.png';
      else if (ms.r) mSrc = '/input-pack/m_rmb.png';
      else if (ms.m) mSrc = '/input-pack/m_mid.png';
      else if (ms.wh > 0) mSrc = '/input-pack/m_scu.png';
      else if (ms.wh < 0) mSrc = '/input-pack/m_scd.png';
      else if (ms.fwd) mSrc = '/input-pack/m_fwd.png';
      else if (ms.back) mSrc = '/input-pack/m_back.png';
      else anyMs = false;
      msBtnOn = anyMs;
      lastMsSrc = setSrc(msImg, mSrc, lastMsSrc);
      msBox.classList.toggle('on', anyMs);
    } else {
      const gp = d.gp || {};
      const p = (mode === 2) ? 'xb' : 'ps';

      if (Math.abs(gp.rx || 0) > 0.02 || Math.abs(gp.ry || 0) > 0.02) {
        targetRx = Math.max(-1, Math.min(1, Number(gp.rx || 0)));
        targetRy = Math.max(-1, Math.min(1, Number(gp.ry || 0)));
      }

      let jSrc = '/input-pack/joy_n.png';
      if (gp.l3) jSrc = '/input-pack/joy_press.png';
      else if (gp.ju) jSrc = '/input-pack/joy_u.png';
      else if (gp.jd) jSrc = '/input-pack/joy_d.png';
      else if (gp.jl) jSrc = '/input-pack/joy_l.png';
      else if (gp.jr) jSrc = '/input-pack/joy_r.png';
      lastJoySrc = setSrc(gpEls.joy, jSrc, lastJoySrc);
      const jx = (gp.jr ? 7 : 0) - (gp.jl ? 7 : 0);
      const jy = (gp.jd ? 7 : 0) - (gp.ju ? 7 : 0);
      const jActive = (jx !== 0 || jy !== 0 || gp.l3);
      gpEls.joy.classList.toggle('active', jActive);
      gpEls.joy.style.transform = `translate(${jx}px, ${jy}px) scale(${gp.l3 ? 0.88 : (jActive ? 1.04 : 1)})`;
      gpEls.joy.style.filter = jActive ? 'drop-shadow(0 0 10px var(--accent))' : '';

      let dSrc = `/input-pack/${p}_dn.png`;
      if (gp.du) dSrc = `/input-pack/${p}_du.png`;
      else if (gp.dd) dSrc = `/input-pack/${p}_dd.png`;
      else if (gp.dl) dSrc = `/input-pack/${p}_dl.png`;
      else if (gp.dr) dSrc = `/input-pack/${p}_dr.png`;
      lastDpadSrc = setSrc(gpEls.dpad, dSrc, lastDpadSrc);
      gpEls.dpad.classList.toggle('on', !!(gp.du || gp.dd || gp.dl || gp.dr));

      for (const k of ['l1','r1','l2','r2','a','b','x','y']) {
        gpEls[k].classList.toggle('on', !!gp[k]);
      }
    }

    if (d.showBadges !== false && Array.isArray(d.keys)) {
      const slice = d.keys.slice(0, 7);
      const bk = slice.join(',');
      if (bk !== lastBadgeKey) {
        lastBadgeKey = bk;
        badges.innerHTML = '';
        for (const k of slice) {
          const sp = document.createElement('span');
          sp.className = 'kPill';
          sp.textContent = String(k);
          badges.appendChild(sp);
        }
      }
      badges.style.display = 'flex';
    } else {
      badges.style.display = 'none';
    }
  } catch (e) {}
  finally { busy = false; }
}
setInterval(poll, 30);
poll();
</script>
</body>
</html>
)INP";
    return QByteArray(kHtmlPart1) + QByteArray(kHtmlPart2);
}

bool applyToScene(const InputConfig &cfg, QString &summaryOut)
{
    saveConfig(cfg);
    if (!UbiqueRemote::isRunning()) {
        auto rc = UbiqueRemote::getConfig();
        rc.enabled = true;
        UbiqueRemote::applyConfig(rc);
    }
    int port = UbiqueRemote::getConfig().port;
    if (port < 1024 || port > 65535) port = 7842;

    obs_source_t *sceneSrc = nullptr;
    if (!cfg.sceneName.trimmed().isEmpty()) {
        sceneSrc = obs_get_source_by_name(cfg.sceneName.trimmed().toUtf8().constData());
    }
    if (!sceneSrc) {
        sceneSrc = obs_frontend_get_current_scene();
    }
    if (!sceneSrc) {
        summaryOut = "Не найдена сцена OBS для добавления оверлея клавиш.";
        return false;
    }
    obs_scene_t *scene = obs_scene_from_source(sceneSrc);
    if (!scene) {
        obs_source_release(sceneSrc);
        summaryOut = "Выбранный источник не является сценой OBS.";
        return false;
    }

    QString url = QString("http://127.0.0.1:%1/input-overlay").arg(port);
    obs_source_t *br = obs_get_source_by_name(kOverlaySourceName);
    obs_data_t *bs = obs_data_create();
    obs_data_set_bool(bs, "is_local_file", false);
    obs_data_set_string(bs, "url", url.toUtf8().constData());
    obs_data_set_int(bs, "width", 640);
    obs_data_set_int(bs, "height", 240);
    obs_data_set_bool(bs, "shutdown", true);
    obs_data_set_bool(bs, "restart_when_active", true);
    if (br) obs_source_update(br, bs);
    else br = obs_source_create("browser_source", kOverlaySourceName, bs, nullptr);
    obs_data_release(bs);

    if (!br) {
        obs_source_release(sceneSrc);
        summaryOut = "Не удалось создать browser_source для оверлея клавиш.";
        return false;
    }

    obs_video_info ovi{};
    float W = 1920.0f, H = 1080.0f;
    if (obs_get_video_info(&ovi) && ovi.base_width >= 640 && ovi.base_height >= 360) {
        W = (float)ovi.base_width;
        H = (float)ovi.base_height;
    }

    const float boxW = W * (std::clamp(cfg.sizePct, 15, 65) / 100.0f);
    const float boxH = boxW * (240.0f / 640.0f);
    const float x = (W - boxW) * (std::clamp(cfg.posXPct, 0, 100) / 100.0f);
    const float y = (H - boxH) * (std::clamp(cfg.posYPct, 0, 100) / 100.0f);

    obs_sceneitem_t *it = obs_scene_find_source(scene, kOverlaySourceName);
    if (!it) it = obs_scene_add(scene, br);
    if (it) {
        struct vec2 pos = {x, y};
        struct vec2 bnd = {boxW, boxH};
        struct vec2 one = {1.0f, 1.0f};
        obs_sceneitem_set_rot(it, 0.0f);
        obs_sceneitem_set_scale(it, &one);
        obs_sceneitem_set_pos(it, &pos);
        obs_sceneitem_set_bounds_type(it, OBS_BOUNDS_SCALE_INNER);
        obs_sceneitem_set_bounds(it, &bnd);
        obs_sceneitem_set_bounds_alignment(it, OBS_ALIGN_CENTER);
        obs_sceneitem_set_bounds_crop(it, false);
        obs_sceneitem_set_order(it, OBS_ORDER_MOVE_TOP);
    }

    const char *scTitle = obs_source_get_name(sceneSrc);
    summaryOut = QString("Оверлей клавиш обновлён на сцене «%1»!").arg(scTitle ? QString::fromUtf8(scTitle) : cfg.sceneName);
    obs_source_release(br);
    obs_source_release(sceneSrc);
    return true;
}

bool removeFromScene(const QString &sceneName, QString &summaryOut)
{
    obs_source_t *sceneSrc = !sceneName.trimmed().isEmpty()
        ? obs_get_source_by_name(sceneName.trimmed().toUtf8().constData())
        : obs_frontend_get_current_scene();
    if (!sceneSrc) {
        summaryOut = "Сцена не найдена.";
        return false;
    }
    obs_scene_t *scene = obs_scene_from_source(sceneSrc);
    if (scene) {
        if (obs_sceneitem_t *it = obs_scene_find_source(scene, kOverlaySourceName)) {
            obs_sceneitem_remove(it);
            summaryOut = "Оверлей клавиш убран со сцены.";
            obs_source_release(sceneSrc);
            return true;
        }
    }
    obs_source_release(sceneSrc);
    summaryOut = "На этой сцене оверлей не найден.";
    return false;
}

} // namespace UbiqueInput
