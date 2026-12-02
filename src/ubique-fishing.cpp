#include "ubique-fishing.h"
#include "ubique-hud.h"
#include "ubique-remote.h"
#include "ubique-scenes.h"

#include <obs.h>
#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>

namespace UbiqueFishing {

static std::atomic<int> g_testCastSeq{0};
static std::atomic<int> g_lootSeq{1};
static std::mutex g_chatBindMutex;
static QString g_lastBoundChannel;

static QString getLootJsonPath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = QDir::tempPath();
    QDir d(base);
    d.mkpath("UbiqueFishing");
    return d.filePath("UbiqueFishing/loot.json");
}

QString getCustomLootDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = QDir::tempPath();
    QDir d(base);
    d.mkpath("UbiqueFishing/custom");
    return d.filePath("UbiqueFishing/custom");
}

QList<LootItem> defaultLootItems()
{
    return {
        {"boot",        "Дырявый сапог",       "trash",     14.0, 0.4,   1.8,   "Зато с бесплатными водорослями!",          "boot.png",        false, true},
        {"carp",        "Карась Вася",         "common",    16.0, 0.5,   3.2,   "Классика вечерней зорьки",                  "carp.png",        false, true},
        {"perch",       "Окунь-нормис",        "common",    15.0, 0.3,   1.9,   "Полосатый речной разбойник",                "perch.png",       false, true},
        {"dima_sock",   "Носок Димы",          "common",    14.0, 0.08,  0.15,  "Пахнет аниме и лаймон фреш",                "dima_sock.png",   false, true},
        {"pike",        "Щука-босс",           "rare",      5.0,  3.5,   11.4,  "Чуть не откусила поплавок!",                "pike.png",        false, true},
        {"catfish",     "Сом-гигант",          "rare",      4.5,  8.0,   28.0,  "Усы длиннее, чем этот стрим",               "catfish.png",     false, true},
        {"eel",         "Неоновый угорь",      "rare",      4.0,  1.5,   5.5,   "Заряжает смартфон на 100%",                 "eel.png",         false, true},
        {"blobfish",    "Рыба-капля",          "rare",      4.0,  1.2,   4.1,   "Лицо чата, когда стрим оффлайн",            "blobfish.png",    false, true},
        {"cat_petya",   "Кот Петя",            "rare",      5.5,  4.2,   6.8,   "Табах бар?",                                "cat_petya.png",   false, true},
        {"arsen",       "Арсен Маркарян",      "rare",      5.5,  82.0,  95.0,  "УМЕНЬШАЕТ! УМЕНЬШАЕТ!",                     "arsen.png",       false, true},
        {"fox_lizka",   "Лиса Лизка",          "rare",      5.5,  5.0,   9.0,   "Легенда чата",                              "fox_lizka.png",   false, true},
        {"art_bike",    "Велосипед Арта",      "rare",      5.0,  9.5,   13.5,  "А где Арт?",                                "art_bike.png",    false, true},
        {"gpu",         "Мокрая RTX 5090",     "epic",      3.5,  2.4,   2.6,   "Просушить в рисе — и потянет Cyberpunk!",   "gpu.png",         false, true},
        {"cat_diver",   "Кот в акваланге",     "epic",      3.5,  4.2,   6.1,   "Он просто искал вкусняшки на дне",          "cat_diver.png",   false, true},
        {"dima_briefs", "Трусы Димы",          "epic",      4.0,  0.05,  0.09,  "Оставим без комментариев",                  "dima_briefs.png", false, true},
        {"golden_koi",  "Золотой Карп UBIQUE", "legendary", 1.4,  15.0,  42.0,  "+1000 к удаче на весь стрим!",              "golden_koi.png",  false, true},
        {"blahaj",      "Акула Блохэй (ИКЕА)", "legendary", 1.1,  99.9,  99.9,  "Легендарный мягкий хищник!",                "blahaj.png",      false, true},
        {"kraken",      "Кракен Чата",         "legendary", 1.0,  150.0, 320.0, "Древний владыка всех модераторов!",         "kraken.png",      false, true},
        {"anime_girl",  "Аниме девочка",       "legendary", 1.5,  48.0,  52.0,  "Мяу, Муррррр!",                             "anime_girl.png",  false, true}
    };
}

QList<LootItem> loadLootItems()
{
    QFile f(getLootJsonPath());
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) {
        return defaultLootItems();
    }
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isArray()) return defaultLootItems();

    QList<LootItem> out;
    for (const QJsonValue &v : doc.array()) {
        if (!v.isObject()) continue;
        QJsonObject o = v.toObject();
        LootItem it;
        it.id            = o.value("id").toString().trimmed();
        it.name          = o.value("name").toString().trimmed();
        it.rarity        = o.value("rarity").toString("common");
        it.weight        = std::clamp(o.value("weight").toDouble(5.0), 0.1, 200.0);
        it.minKg         = std::clamp(o.value("minKg").toDouble(0.5), 0.01, 9999.0);
        it.maxKg         = std::clamp(o.value("maxKg").toDouble(2.0), it.minKg, 9999.0);
        it.joke          = o.value("joke").toString();
        it.imageFile     = o.value("imageFile").toString("carp.png");
        it.isCustomImage = o.value("isCustomImage").toBool(false);
        it.enabled       = o.value("enabled").toBool(true);
        if (it.id.isEmpty()) it.id = "custom_" + QUuid::createUuid().toString(QUuid::Id128).left(8);
        if (!it.name.isEmpty()) out.append(it);
    }
    return out.isEmpty() ? defaultLootItems() : out;
}

void saveLootItems(const QList<LootItem> &items)
{
    QJsonArray arr;
    for (const auto &it : items) {
        QJsonObject o;
        o["id"]            = it.id;
        o["name"]          = it.name;
        o["rarity"]        = it.rarity;
        o["weight"]        = it.weight;
        o["minKg"]         = it.minKg;
        o["maxKg"]         = it.maxKg;
        o["joke"]          = it.joke;
        o["imageFile"]     = it.imageFile;
        o["isCustomImage"] = it.isCustomImage;
        o["enabled"]       = it.enabled;
        arr.append(o);
    }
    QFile f(getLootJsonPath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        f.close();
    }
    g_lootSeq.fetch_add(1, std::memory_order_relaxed);
}

void resetLootItems()
{
    QFile::remove(getLootJsonPath());
    g_lootSeq.fetch_add(1, std::memory_order_relaxed);
}

QString importCustomLootImage(const QString &srcPath)
{
    QFileInfo fi(srcPath);
    if (!fi.exists()) return QString();
    QString ext = fi.suffix().toLower();
    if (ext != "png" && ext != "jpg" && ext != "jpeg" && ext != "webp" && ext != "gif") ext = "png";
    QString fname = "loot_" + QUuid::createUuid().toString(QUuid::Id128).left(10) + "." + ext;
    QString dst = QDir(getCustomLootDir()).filePath(fname);
    QFile::remove(dst);
    if (QFile::copy(srcPath, dst)) return fname;
    return QString();
}

QString saveCustomLootPng(const QByteArray &pngBytes)
{
    if (pngBytes.isEmpty()) return QString();
    QString fname = "edit_" + QUuid::createUuid().toString(QUuid::Id128).left(10) + ".png";
    QString dst = QDir(getCustomLootDir()).filePath(fname);
    QFile f(dst);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(pngBytes);
        f.close();
        return fname;
    }
    return QString();
}

QString resolveLootImagePath(const LootItem &item)
{
    if (item.isCustomImage) {
        return QDir(getCustomLootDir()).filePath(item.imageFile);
    }
    QString rel = "fishing/" + item.imageFile;
    char *mp = obs_module_file(rel.toUtf8().constData());
    QString out = mp ? QString::fromUtf8(mp) : QString();
    if (mp) bfree(mp);
    return out;
}

QByteArray getLootJson()
{
    const auto items = loadLootItems();
    QJsonArray arr;
    for (const auto &it : items) {
        if (!it.enabled) continue;
        QJsonObject o;
        o["id"]     = it.id;
        o["name"]   = it.name;
        o["rarity"] = it.rarity;
        o["w"]      = it.weight;
        o["minKg"]  = it.minKg;
        o["maxKg"]  = it.maxKg;
        o["joke"]   = it.joke;
        o["imgUrl"] = it.isCustomImage
            ? ("/fishing/custom/" + it.imageFile)
            : ("/fishing/assets/" + it.imageFile);
        arr.append(o);
    }
    QJsonObject root;
    root["lootSeq"] = g_lootSeq.load(std::memory_order_relaxed);
    root["items"]   = arr;
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

static QString resolveTwitchChannel(const FishingConfig &c)
{
    QString ch = c.twitchChannel.trimmed();
    if (ch.isEmpty()) ch = UbiqueScenes::loadConfig().twitchChannel.trimmed();
    if (ch.isEmpty()) ch = UbiqueHud::getConfig().twitchChannel.trimmed();
    if (ch.startsWith('#') || ch.startsWith('@')) ch = ch.mid(1);
    return ch.trimmed().toLower();
}

static void ensureChatConnected(const FishingConfig &c)
{
    QString ch = resolveTwitchChannel(c);
    if (ch.isEmpty()) return;
    bool needBind = false;
    {
        std::lock_guard<std::mutex> lock(g_chatBindMutex);
        if (ch != g_lastBoundChannel) {
            g_lastBoundChannel = ch;
            needBind = true;
        }
    }
    if (needBind) {
        UbiqueHud::setSceneChatChannel(ch);
    }
}

static uint32_t hexToObsAbgr(const QString &hex)
{
    QColor col(hex);
    if (!col.isValid()) col = QColor("#141926");
    return 0xFF000000u |
           (static_cast<uint32_t>(col.blue())  << 16) |
           (static_cast<uint32_t>(col.green()) << 8)  |
           (static_cast<uint32_t>(col.red()));
}

static void applyCamBgCrop(obs_sceneitem_t *it, obs_source_t *imgSrc, const QString &imgPath,
                           double zoom, int posX, int posY)
{
    if (!it || !imgSrc) return;

    // Enforce exact bounds & stretch mode so legacy SCALE_OUTER / bounds_crop never fights crop
    struct obs_video_info ovi{};
    float sx = 1.0f, sy = 1.0f;
    if (obs_get_video_info(&ovi) && ovi.base_width > 0 && ovi.base_height > 0) {
        sx = (float)ovi.base_width / 1920.0f;
        sy = (float)ovi.base_height / 1080.0f;
    }
    struct vec2 pos{1480.0f * sx, 664.0f * sy};
    struct vec2 bnd{420.0f * sx, 398.0f * sy};
    obs_sceneitem_set_alignment(it, OBS_ALIGN_LEFT | OBS_ALIGN_TOP);
    obs_sceneitem_set_pos(it, &pos);
    obs_sceneitem_set_bounds_type(it, OBS_BOUNDS_STRETCH);
    obs_sceneitem_set_bounds_crop(it, false);
    obs_sceneitem_set_bounds_alignment(it, OBS_ALIGN_LEFT | OBS_ALIGN_TOP);
    obs_sceneitem_set_bounds(it, &bnd);

    uint32_t iw = obs_source_get_width(imgSrc);
    uint32_t ih = obs_source_get_height(imgSrc);
    if ((iw < 16 || ih < 16) && !imgPath.isEmpty()) {
        QSize sz = QImageReader(imgPath).size();
        if (sz.isValid() && sz.width() >= 16 && sz.height() >= 16) {
            iw = (uint32_t)sz.width();
            ih = (uint32_t)sz.height();
        }
    }

    struct obs_sceneitem_crop crop{};
    if (iw >= 16 && ih >= 16) {
        double z = std::clamp(zoom, 1.0, 3.0);
        double baseScale = std::max(420.0 / (double)iw, 398.0 / (double)ih);
        double sc = baseScale * z;
        int visW = std::clamp((int)std::round(420.0 / sc), 16, (int)iw);
        int visH = std::clamp((int)std::round(398.0 / sc), 16, (int)ih);
        int maxLeft = (int)iw - visW;
        int maxTop  = (int)ih - visH;
        double fracX = 0.5 - (std::clamp(posX, -100, 100) / 200.0);
        double fracY = 0.5 - (std::clamp(posY, -100, 100) / 200.0);
        crop.left   = std::clamp((int)std::round(fracX * (double)maxLeft), 0, maxLeft);
        crop.right  = maxLeft - crop.left;
        crop.top    = std::clamp((int)std::round(fracY * (double)maxTop), 0, maxTop);
        crop.bottom = maxTop - crop.top;
    }
    obs_sceneitem_set_crop(it, &crop);
}

static void updateCamBgLive(const FishingConfig &c)
{
    const char *fBgColName = "[UBIQUE] Рыбалка · Фон вебки (Цвет)";
    const char *fBgImgName = "[UBIQUE] Рыбалка · Фон вебки (Картинка)";
    const bool useImg = !c.camBgImagePath.isEmpty() && QFileInfo::exists(c.camBgImagePath);

    obs_source_t *scSrc = obs_get_source_by_name(c.sceneName.toUtf8().constData());
    obs_scene_t *sc = scSrc ? obs_scene_from_source(scSrc) : nullptr;
    struct obs_video_info ovi{};
    float sx = 1.0f, sy = 1.0f;
    if (obs_get_video_info(&ovi) && ovi.base_width > 0 && ovi.base_height > 0) {
        sx = (float)ovi.base_width / 1920.0f;
        sy = (float)ovi.base_height / 1080.0f;
    }

    auto setCamBgBounds = [&](obs_sceneitem_t *it) {
        if (!it) return;
        struct vec2 pos{1480.0f * sx, 664.0f * sy};
        struct vec2 bnd{420.0f * sx, 398.0f * sy};
        obs_sceneitem_set_alignment(it, OBS_ALIGN_LEFT | OBS_ALIGN_TOP);
        obs_sceneitem_set_pos(it, &pos);
        obs_sceneitem_set_bounds_type(it, OBS_BOUNDS_STRETCH);
        obs_sceneitem_set_bounds_crop(it, false);
        obs_sceneitem_set_bounds_alignment(it, OBS_ALIGN_LEFT | OBS_ALIGN_TOP);
        obs_sceneitem_set_bounds(it, &bnd);
        obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
    };

    if (useImg) {
        if (sc) {
            if (obs_sceneitem_t *oldC = obs_scene_find_source(sc, fBgColName))
                obs_sceneitem_remove(oldC);
        }
        obs_source_t *imgSrc = obs_get_source_by_name(fBgImgName);
        if (imgSrc) {
            obs_data_t *curSet = obs_source_get_settings(imgSrc);
            QString curFile = curSet ? QString::fromUtf8(obs_data_get_string(curSet, "file")) : QString();
            if (curSet) obs_data_release(curSet);
            if (curFile != c.camBgImagePath) {
                obs_data_t *is = obs_data_create();
                obs_data_set_string(is, "file", c.camBgImagePath.toUtf8().constData());
                obs_source_update(imgSrc, is);
                obs_data_release(is);
            }
        } else if (sc) {
            obs_data_t *is = obs_data_create();
            obs_data_set_string(is, "file", c.camBgImagePath.toUtf8().constData());
            imgSrc = obs_source_create("image_source", fBgImgName, is, nullptr);
            obs_data_release(is);
        }
        if (imgSrc) {
            if (sc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, fBgImgName);
                if (!it) {
                    it = obs_scene_add(sc, imgSrc);
                    setCamBgBounds(it);
                }
                if (it) {
                    applyCamBgCrop(it, imgSrc, c.camBgImagePath, c.camBgZoom, c.camBgPosX, c.camBgPosY);
                }
            }
            obs_source_release(imgSrc);
        }
    } else {
        if (sc) {
            if (obs_sceneitem_t *oldI = obs_scene_find_source(sc, fBgImgName))
                obs_sceneitem_remove(oldI);
        }
        obs_source_t *colSrc = obs_get_source_by_name(fBgColName);
        obs_data_t *cs = obs_data_create();
        obs_data_set_int(cs, "color", static_cast<long long>(hexToObsAbgr(c.camBgColorHex)));
        obs_data_set_int(cs, "width", 420);
        obs_data_set_int(cs, "height", 398);
        if (colSrc) obs_source_update(colSrc, cs);
        else if (sc) colSrc = obs_source_create("color_source_v3", fBgColName, cs, nullptr);
        obs_data_release(cs);
        if (colSrc) {
            if (sc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, fBgColName);
                if (!it) {
                    it = obs_scene_add(sc, colSrc);
                    setCamBgBounds(it);
                }
            }
            obs_source_release(colSrc);
        }
    }

    if (scSrc) obs_source_release(scSrc);
}

FishingConfig loadConfig()
{
    FishingConfig c;
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("Fishing");
    c.sceneName      = s.value("sceneName", "[UBIQUE] Рыбалка").toString().trimmed();
    if (c.sceneName.isEmpty()) c.sceneName = "[UBIQUE] Рыбалка";
    c.twitchChannel  = s.value("twitchChannel", "").toString().trimmed();
    c.camSourceName  = s.value("camSourceName", "").toString();
    c.camBgColorHex       = s.value("camBgColorHex", "#141926").toString();
    c.camBgImagePath      = s.value("camBgImagePath", "").toString();
    c.camBgZoom           = std::clamp(s.value("camBgZoom", 1.0).toDouble(), 1.0, 3.0);
    c.camBgPosX           = std::clamp(s.value("camBgPosX", 0).toInt(), -100, 100);
    c.camBgPosY           = std::clamp(s.value("camBgPosY", 0).toInt(), -100, 100);
    c.sceneBgHex          = s.value("sceneBgHex", "#0D1017").toString();
    c.panelBgHex          = s.value("panelBgHex", "#10141F").toString();
    c.accentHex           = s.value("accentHex", "#E7C878").toString();
    c.fontFamily          = s.value("fontFamily", "").toString();
    c.bgPatternEnabled    = s.value("bgPatternEnabled", true).toBool();
    c.bgPatternSpeed      = std::clamp(s.value("bgPatternSpeed", 1.0).toDouble(), 0.2, 3.0);
    c.bgPatternOpacityPct = std::clamp(s.value("bgPatternOpacityPct", 14).toInt(), 0, 60);
    c.soundEnabled        = s.value("soundEnabled", true).toBool();
    c.soundVolumePct = std::clamp(s.value("soundVolumePct", 75).toInt(), 0, 100);
    c.monitorLocal   = s.value("monitorLocal", false).toBool();
    c.cooldownSec    = std::clamp(s.value("cooldownSec", 25).toInt(), 5, 180);
    s.endGroup();
    return c;
}

void saveConfig(const FishingConfig &c)
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("Fishing");
    s.setValue("sceneName", c.sceneName);
    s.setValue("twitchChannel", c.twitchChannel);
    s.setValue("camSourceName", c.camSourceName);
    s.setValue("camBgColorHex", c.camBgColorHex);
    s.setValue("camBgImagePath", c.camBgImagePath);
    s.setValue("camBgZoom", c.camBgZoom);
    s.setValue("camBgPosX", c.camBgPosX);
    s.setValue("camBgPosY", c.camBgPosY);
    s.setValue("sceneBgHex", c.sceneBgHex);
    s.setValue("panelBgHex", c.panelBgHex);
    s.setValue("accentHex", c.accentHex);
    s.setValue("fontFamily", c.fontFamily);
    s.setValue("bgPatternEnabled", c.bgPatternEnabled);
    s.setValue("bgPatternSpeed", c.bgPatternSpeed);
    s.setValue("bgPatternOpacityPct", c.bgPatternOpacityPct);
    s.setValue("soundEnabled", c.soundEnabled);
    s.setValue("soundVolumePct", c.soundVolumePct);
    s.setValue("monitorLocal", c.monitorLocal);
    s.setValue("cooldownSec", c.cooldownSec);
    s.endGroup();

    ensureChatConnected(c);
    updateCamBgLive(c);

    // Live-update OBS audio routing & monitoring on existing overlay source
    if (obs_source_t *br = obs_get_source_by_name("[UBIQUE] Рыбалка · Оверлей")) {
        obs_data_t *bs = obs_source_get_settings(br);
        if (bs) {
            if (!obs_data_get_bool(bs, "reroute_audio")) {
                obs_data_set_bool(bs, "reroute_audio", true);
                obs_source_update(br, bs);
            }
            obs_data_release(bs);
        }
        obs_source_set_monitoring_type(
            br, c.monitorLocal ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT : OBS_MONITORING_TYPE_NONE);
        obs_source_release(br);
    }
}

void triggerTestCast()
{
    g_testCastSeq.fetch_add(1, std::memory_order_relaxed);
}

void resetLeaderboard()
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("Fishing");
    int seq = s.value("resetSeq", 0).toInt() + 1;
    s.setValue("resetSeq", seq);
    s.endGroup();
}

static std::mutex g_curSceneMutex;
static QString g_curSceneName;

void setCurrentSceneName(const QString &sceneName)
{
    std::lock_guard<std::mutex> lk(g_curSceneMutex);
    g_curSceneName = sceneName;
}

QByteArray getStateJson()
{
    FishingConfig c = loadConfig();
    ensureChatConnected(c);

    bool active = false;
    QString curName;
    {
        std::lock_guard<std::mutex> lk(g_curSceneMutex);
        curName = g_curSceneName;
    }
    if (!curName.isEmpty() && curName.compare(c.sceneName, Qt::CaseInsensitive) == 0) {
        active = true;
    }

    QSettings rs("UbiqueStudio", "UbiqueCam");
    rs.beginGroup("Fishing");
    int resetSeq = rs.value("resetSeq", 0).toInt();
    rs.endGroup();

    QJsonObject o;
    o["sceneActive"]    = active;
    o["sceneName"]      = c.sceneName;
    o["currentScene"]   = curName;
    o["twitchChannel"]  = resolveTwitchChannel(c);
    o["sceneBgHex"]          = c.sceneBgHex;
    o["panelBgHex"]          = c.panelBgHex;
    o["accentHex"]           = c.accentHex;
    QString cleanFont = c.fontFamily;
    cleanFont.remove('\'').remove('"').remove(';').remove('{').remove('}');
    o["fontFamily"]          = cleanFont.trimmed();
    o["bgPatternEnabled"]    = c.bgPatternEnabled;
    o["bgPatternSpeed"]      = c.bgPatternSpeed;
    o["bgPatternOpacityPct"] = c.bgPatternOpacityPct;
    o["soundEnabled"]        = c.soundEnabled;
    o["soundVolumePct"] = c.soundVolumePct;
    o["cooldownSec"]    = c.cooldownSec;
    o["testCastSeq"]    = g_testCastSeq.load(std::memory_order_relaxed);
    o["resetSeq"]       = resetSeq;
    o["lootSeq"]        = g_lootSeq.load(std::memory_order_relaxed);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

bool createOrUpdateFishingScene(const FishingConfig &cfg, QString &summaryOut)
{
    saveConfig(cfg);

    // Ensure local HTTP bridge is running
    auto rc = UbiqueRemote::getConfig();
    if (!rc.enabled) {
        rc.enabled = true;
        UbiqueRemote::applyConfig(rc);
    }
    int port = rc.port;
    if (port < 1024 || port > 65535) port = 7842;

    QString scName = cfg.sceneName.trimmed();
    if (scName.isEmpty()) scName = "[UBIQUE] Рыбалка";

    // Find or create target OBS scene
    bool createdScene = false;
    obs_scene_t *scene = nullptr;
    if (obs_source_t *ex = obs_get_source_by_name(scName.toUtf8().constData())) {
        scene = obs_scene_from_source(ex);
        if (!scene) {
            obs_source_release(ex);
            summaryOut = QString("Источник «%1» уже существует и не является сценой.").arg(scName);
            return false;
        }
    } else {
        scene = obs_scene_create(scName.toUtf8().constData());
        createdScene = true;
    }
    if (!scene) {
        summaryOut = "Не удалось создать сцену Рыбалки в OBS.";
        return false;
    }

    obs_video_info ovi{};
    float W = 1920.0f, H = 1080.0f;
    if (obs_get_video_info(&ovi) && ovi.base_width >= 640 && ovi.base_height >= 360) {
        W = static_cast<float>(ovi.base_width);
        H = static_cast<float>(ovi.base_height);
    }

    auto placeBounds = [](obs_sceneitem_t *it, float x, float y, float w, float h, enum obs_bounds_type bt) {
        if (!it) return;
        struct vec2 pos = {x, y};
        struct vec2 bnd = {w, h};
        obs_sceneitem_set_pos(it, &pos);
        obs_sceneitem_set_bounds_type(it, bt);
        obs_sceneitem_set_bounds(it, &bnd);
        obs_sceneitem_set_bounds_alignment(it, OBS_ALIGN_CENTER);
        obs_sceneitem_set_bounds_crop(it, bt == OBS_BOUNDS_SCALE_OUTER);
    };

    const float sx = W / 1920.0f, sy = H / 1080.0f;

    // 0. Place Webcam Background (color or custom image) behind the webcam slot (x: 1480..1900, y: 664..1062)
    const char *bgColName = "[UBIQUE] Рыбалка · Фон вебки (Цвет)";
    const char *bgImgName = "[UBIQUE] Рыбалка · Фон вебки (Картинка)";
    const bool useImgBg = !cfg.camBgImagePath.isEmpty() && QFileInfo::exists(cfg.camBgImagePath);

    if (useImgBg) {
        if (obs_sceneitem_t *oldCol = obs_scene_find_source(scene, bgColName))
            obs_sceneitem_remove(oldCol);
        obs_source_t *imgSrc = obs_get_source_by_name(bgImgName);
        obs_data_t *is = obs_data_create();
        obs_data_set_string(is, "file", cfg.camBgImagePath.toUtf8().constData());
        if (imgSrc) obs_source_update(imgSrc, is);
        else imgSrc = obs_source_create("image_source", bgImgName, is, nullptr);
        obs_data_release(is);
        if (imgSrc) {
            obs_sceneitem_t *it = obs_scene_find_source(scene, bgImgName);
            if (!it) it = obs_scene_add(scene, imgSrc);
            if (it) {
                placeBounds(it, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_STRETCH);
                applyCamBgCrop(it, imgSrc, cfg.camBgImagePath, cfg.camBgZoom, cfg.camBgPosX, cfg.camBgPosY);
                obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
            }
            obs_source_release(imgSrc);
        }
    } else {
        if (obs_sceneitem_t *oldImg = obs_scene_find_source(scene, bgImgName))
            obs_sceneitem_remove(oldImg);
        obs_source_t *colSrc = obs_get_source_by_name(bgColName);
        obs_data_t *cs = obs_data_create();
        obs_data_set_int(cs, "color", static_cast<long long>(hexToObsAbgr(cfg.camBgColorHex)));
        obs_data_set_int(cs, "width", 420);
        obs_data_set_int(cs, "height", 398);
        if (colSrc) obs_source_update(colSrc, cs);
        else colSrc = obs_source_create("color_source_v3", bgColName, cs, nullptr);
        obs_data_release(cs);
        if (colSrc) {
            obs_sceneitem_t *it = obs_scene_find_source(scene, bgColName);
            if (!it) it = obs_scene_add(scene, colSrc);
            if (it) {
                placeBounds(it, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_STRETCH);
                obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
            }
            obs_source_release(colSrc);
        }
    }

    // 1. Place Streamer Webcam in the bottom-right slot (above webcam background, below overlay frame)
    QString camName = cfg.camSourceName.trimmed();
    if (camName.isEmpty()) {
        // Auto-detect real webcam (dshow_input) or [UBIQUE] Камера — NEVER monitor_capture/game_capture!
        auto cams = UbiqueScenes::listCameraOptions();
        QString fallbackCam;
        for (const auto &opt : cams) {
            if (opt.kind != "existing" || opt.value.isEmpty()) continue;
            obs_source_t *s = obs_get_source_by_name(opt.value.toUtf8().constData());
            if (!s) continue;
            const char *id = obs_source_get_unversioned_id(s);
            bool isDshow = (id && (std::strcmp(id, "dshow_input") == 0 ||
                                   std::strcmp(id, "av_capture_input") == 0 ||
                                   std::strcmp(id, "v4l2_input") == 0));
            bool isCapture = (id && (std::strcmp(id, "monitor_capture") == 0 ||
                                     std::strcmp(id, "game_capture") == 0 ||
                                     std::strcmp(id, "window_capture") == 0));
            obs_source_release(s);
            if (isDshow) {
                camName = opt.value;
                break;
            }
            if (!isCapture && fallbackCam.isEmpty() &&
                (opt.value == "[UBIQUE] Камера" || opt.value == "[UBIQUE] Вебкамера" || opt.value == "[UBIQUE] PNGTuber")) {
                fallbackCam = opt.value;
            }
        }
        if (camName.isEmpty()) camName = fallbackCam;
    }
    if (!camName.isEmpty()) {
        if (obs_source_t *camSrc = obs_get_source_by_name(camName.toUtf8().constData())) {
            obs_sceneitem_t *camItem = obs_scene_find_source(scene, camName.toUtf8().constData());
            if (!camItem) camItem = obs_scene_add(scene, camSrc);
            if (camItem) {
                placeBounds(camItem, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_SCALE_INNER);
                obs_sceneitem_set_order(camItem, OBS_ORDER_MOVE_TOP);
            }
            obs_source_release(camSrc);
        }
    }

    // 2. Create or update the 1920x1080 Pixel-Art Fishing Overlay Browser Source (above webcam, transparent webcam cutout!)
    const char *ovName = "[UBIQUE] Рыбалка · Оверлей";
    QString url = QString("http://127.0.0.1:%1/fishing").arg(port);
    obs_source_t *br = obs_get_source_by_name(ovName);
    obs_data_t *bs = obs_data_create();
    obs_data_set_bool(bs, "is_local_file", false);
    obs_data_set_string(bs, "url", url.toUtf8().constData());
    obs_data_set_int(bs, "width", 1920);
    obs_data_set_int(bs, "height", 1080);
    obs_data_set_bool(bs, "shutdown", true);
    obs_data_set_bool(bs, "restart_when_active", true);
    obs_data_set_bool(bs, "reroute_audio", true);
    if (br) {
        obs_source_update(br, bs);
    } else {
        br = obs_source_create("browser_source", ovName, bs, nullptr);
    }
    obs_data_release(bs);

    if (br) {
        obs_source_set_monitoring_type(
            br, cfg.monitorLocal ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT : OBS_MONITORING_TYPE_NONE);
        obs_sceneitem_t *brItem = obs_scene_find_source(scene, ovName);
        if (!brItem) brItem = obs_scene_add(scene, br);
        if (brItem) {
            placeBounds(brItem, 0.0f, 0.0f, W, H, OBS_BOUNDS_STRETCH);
            obs_sceneitem_set_order(brItem, OBS_ORDER_MOVE_TOP);
        }
        obs_source_release(br);
    }

    if (createdScene) obs_scene_release(scene);
    else obs_source_release(obs_scene_get_source(scene));

    summaryOut = QString("Сцена «%1» готова! Переключись на неё в OBS — команда !рыбалка заработает автоматически.").arg(scName);
    return true;
}

// ============================================================================
//  1920x1080 PIXEL-ART FISHING SCENE (HTML5 CANVAS + QUEUE + TWITCH CHAT)
// ============================================================================
QByteArray getFishingHtml()
{
    static const char kPart1[] = R"FISH(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<style>
@font-face { font-family: 'UbiqueInter'; src: url('/fonts/Inter.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }
@font-face { font-family: 'UbiqueUnbounded'; src: url('/fonts/Unbounded.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }
@font-face { font-family: 'UbiqueRussoOne'; src: url('/fonts/RussoOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
@font-face { font-family: 'UbiqueBalsamiq'; src: url('/fonts/BalsamiqSans.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
@font-face { font-family: 'UbiqueDelaGothic'; src: url('/fonts/DelaGothicOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
:root {
  --scene-bg: #0D1017;
  --panel-bg: #10141F;
  --accent: #E7C878;
  --ui-font: 'UbiqueInter', 'Inter', 'Segoe UI', sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  width: 1920px; height: 1080px; overflow: hidden;
  background: transparent;
  font-family: var(--ui-font);
  color: #F8FAFC;
}
/* Outer matte frame with pixel-perfect rounded cutout for webcam at x:1480..1900, y:664..1062 */
#frameBgSvg {
  position: absolute; inset: 0; width: 1920px; height: 1080px; pointer-events: none;
}
.panel {
  position: absolute;
  border-radius: 16px;
  border: 1.5px solid color-mix(in srgb, var(--accent) 52%, transparent);
  box-shadow: 0 0 0 1px rgba(0,0,0,0.6), 0 10px 28px rgba(0,0,0,0.45);
  overflow: hidden;
}
/* Top status bar above fishing window */
#topBar {
  left: 20px; top: 14px; width: 1442px; height: 50px;
  background: color-mix(in srgb, var(--panel-bg) 95%, transparent);
  display: flex; align-items: center; justify-content: space-between;
  padding: 0 18px;
}
.brandTag {
  display: flex; align-items: center; gap: 10px;
  font-weight: 800; font-size: 16px; letter-spacing: 0.4px; color: var(--accent);
}
.cmdPill {
  background: color-mix(in srgb, var(--accent) 18%, transparent);
  border: 1px solid color-mix(in srgb, var(--accent) 52%, transparent);
  color: var(--accent); padding: 3px 10px; border-radius: 8px;
  font-family: 'Cascadia Mono', Consolas, monospace; font-size: 13px; font-weight: 700;
}
#queueInfo {
  display: flex; align-items: center; gap: 14px; font-size: 14px; font-weight: 600; color: #CBD5E1;
}
#queueInfo b { color: #38BDF8; }
.liveDot {
  display: inline-flex; align-items: center; gap: 7px;
  background: #DC2626; color: #FFF; font-size: 12px; font-weight: 800;
  padding: 4px 12px; border-radius: 999px; letter-spacing: 0.7px;
}
.liveDot::before {
  content: ''; width: 7px; height: 7px; border-radius: 50%; background: #FFF;
}

/* Main Pixel-Art Fishing Window */
#fishWin {
  left: 20px; top: 74px; width: 1442px; height: 854px;
  background: #0B1220;
}
#fishCanvas {
  width: 100%; height: 100%; display: block;
  image-rendering: pixelated;
}

/* Catch Reveal RPG Card */
#catchCard {
  position: absolute; left: 50%; top: 46%;
  transform: translate(-50%, -50%) scale(0.82);
  min-width: 410px; max-width: 520px;
  background: rgba(13, 17, 29, 0.94);
  border: 2.5px solid #E7C878;
  border-radius: 20px; padding: 20px 26px;
  text-align: center; pointer-events: none;
  opacity: 0; transition: opacity .28s ease, transform .28s cubic-bezier(.22,1,.36,1);
  box-shadow: 0 20px 55px rgba(0,0,0,0.75);
}
#catchCard.show { opacity: 1; transform: translate(-50%, -50%) scale(1); }
#catchRarity {
  display: inline-block; font-size: 11px; font-weight: 900; letter-spacing: 1.4px;
  text-transform: uppercase; padding: 4px 12px; border-radius: 999px; margin-bottom: 10px;
}
#catchImg {
  width: 148px; height: 148px; object-fit: contain; image-rendering: pixelated;
  display: block; margin: 2px auto 8px;
  filter: drop-shadow(0 8px 18px rgba(0,0,0,0.65));
}
#catchName { font-size: 24px; font-weight: 900; color: #FFFFFF; margin-bottom: 4px; }
#catchMeta { font-size: 14px; font-weight: 700; color: #FDE68A; margin-bottom: 6px; }
#catchJoke { font-size: 13px; color: #94A3B8; font-style: italic; }

/* Active fisher floating pill inside lake */
#fisherBanner {
  position: absolute; left: 18px; top: 16px;
  background: rgba(11, 15, 25, 0.84);
  border: 1px solid rgba(231, 200, 120, 0.42);
  border-radius: 12px; padding: 8px 14px;
  font-size: 14px; font-weight: 700; color: #F8FAFC;
  display: flex; align-items: center; gap: 8px;
  backdrop-filter: blur(4px);
}

/* Bottom bar: Top-3 Leaderboard + Recent Catches strip */
#bottomBar {
  left: 20px; top: 940px; width: 1442px; height: 124px;
  background: color-mix(in srgb, var(--panel-bg) 95%, transparent);
  display: flex; align-items: center; padding: 0 18px; gap: 20px;
}
#topBox {
  width: 440px; flex-shrink: 0; border-right: 1px solid rgba(231,200,120,0.22); padding-right: 18px;
}
.secHdr {
  font-size: 11px; font-weight: 800; letter-spacing: 1px; text-transform: uppercase;
  color: var(--accent); margin-bottom: 6px;
}
#topList { display: flex; flex-direction: column; gap: 4px; font-size: 13px; font-weight: 700; }
.topRow { display: flex; justify-content: space-between; color: #E2E8F0; }
.topRow span.pts { color: var(--accent); font-family: 'Cascadia Mono', Consolas, monospace; }

#recentBox { flex: 1; min-width: 0; }
#recentStrip { display: flex; align-items: center; gap: 12px; }
.recItem {
  width: 146px; background: rgba(255,255,255,0.04);
  border: 1px solid rgba(255,255,255,0.1); border-radius: 12px;
  padding: 6px 8px; display: flex; align-items: center; gap: 8px;
}
.recItem img { width: 46px; height: 46px; image-rendering: pixelated; object-fit: contain; flex-shrink: 0; }
.recTxt { min-width: 0; }
.recTxt b { display: block; font-size: 12px; color: #FFF; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.recTxt span { display: block; font-size: 11px; color: #94A3B8; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }

/* Right Top: Live Twitch Chat panel */
#chatPanel {
  left: 1480px; top: 14px; width: 420px; height: 636px;
  background: color-mix(in srgb, var(--panel-bg) 95%, transparent);
  display: flex; flex-direction: column;
}
#chatHdr {
  padding: 12px 16px; border-bottom: 1px solid color-mix(in srgb, var(--accent) 26%, transparent);
  display: flex; align-items: center; justify-content: space-between;
  font-size: 13px; font-weight: 800; letter-spacing: 0.8px; color: var(--accent);
}
#chatList {
  flex: 1; padding: 12px 14px; overflow: hidden;
  display: flex; flex-direction: column; justify-content: flex-end; gap: 8px;
  min-height: 0;
}
.cMsg {
  flex-shrink: 0;
  background: rgba(255,255,255,0.04); border-radius: 10px; padding: 7px 10px;
  font-size: 14px; line-height: 1.35; overflow-wrap: anywhere; word-break: break-word;
  border-left: 3px solid color-mix(in srgb, var(--accent) 52%, transparent);
}
.cMsg.cmd { background: color-mix(in srgb, var(--accent) 16%, transparent); border-left-color: var(--accent); }
.cUser { font-weight: 800; margin-right: 6px; }
.emote { display: inline-block; height: 24px; width: auto; vertical-align: middle; margin: -4px 2px; object-fit: contain; }

/* Right Bottom: Transparent Webcam Frame Overlay */
#camFrame {
  left: 1480px; top: 664px; width: 420px; height: 398px;
  background: transparent; pointer-events: none;
  border: 2px solid color-mix(in srgb, var(--accent) 72%, transparent);
}
</style>
</head>
<body>
<svg id="frameBgSvg" viewBox="0 0 1920 1080" xmlns="http://www.w3.org/2000/svg">
  <defs>
    <mask id="camCutout">
      <rect width="1920" height="1080" fill="#FFFFFF"/>
      <rect x="1480" y="664" width="420" height="398" rx="16" ry="16" fill="#000000"/>
    </mask>
    <!-- Seamless diagonal pixel-fish & bubble background pattern -->
    <pattern id="fishBgPat" width="128" height="96" patternUnits="userSpaceOnUse">
      <g fill="var(--accent)" shape-rendering="crispEdges">
        <!-- Pixel fish 1 (swimming right) -->
        <rect x="20" y="24" width="4" height="4"/>
        <rect x="24" y="28" width="4" height="4"/>
        <rect x="20" y="32" width="4" height="4"/>
        <rect x="28" y="24" width="12" height="12"/>
        <rect x="32" y="20" width="8" height="4"/>
        <rect x="32" y="36" width="8" height="4"/>
        <rect x="40" y="28" width="4" height="4"/>
        <!-- Tiny pixel bubbles -->
        <rect x="50" y="18" width="3" height="3" opacity="0.7"/>
        <rect x="56" y="12" width="2" height="2" opacity="0.5"/>
        <!-- Pixel fish 2 (offset, slightly smaller) -->
        <rect x="84" y="68" width="3" height="3"/>
        <rect x="87" y="71" width="3" height="3"/>
        <rect x="84" y="74" width="3" height="3"/>
        <rect x="90" y="68" width="10" height="9"/>
        <rect x="93" y="65" width="6" height="3"/>
        <rect x="100" y="71" width="3" height="3"/>
        <rect x="108" y="62" width="2" height="2" opacity="0.6"/>
      </g>
    </pattern>
  </defs>
  <g mask="url(#camCutout)">
    <rect width="1920" height="1080" fill="var(--scene-bg)"/>
    <rect id="fishPatRect" width="1920" height="1080" fill="url(#fishBgPat)" opacity="0.14"/>
  </g>
</svg>

<div id="topBar" class="panel">
  <div class="brandTag">
    <span>🎣 РЫБАЛКА</span>
  </div>
  <div id="queueInfo">
    <span id="qNow">Озеро спокойно — закидывай удочку!</span>
    <span id="qCount">В очереди: <b>0</b></span>
    <span class="liveDot">В ЭФИРЕ</span>
  </div>
</div>

<div id="fishWin" class="panel">
  <canvas id="fishCanvas" width="960" height="540"></canvas>
  <div id="fisherBanner">🌊 Пиши <span class="cmdPill" style="margin:0 2px;">!рыбалка</span> чтобы закинуть удочку</div>
  <div id="catchCard">
    <div id="catchRarity">РЕДКАЯ</div>
    <img id="catchImg" src="" alt="">
    <div id="catchName">Карась Вася</div>
    <div id="catchMeta">2.45 кг • Поймал @viewer</div>
    <div id="catchJoke">Классика утренней зорьки</div>
  </div>
</div>

<div id="bottomBar" class="panel">
  <div id="topBox">
    <div class="secHdr">🏆 Топ-3 рыбаков стрима</div>
    <div id="topList"><div class="topRow" style="color:#64748B;">Пока никто не поймал рыбу...</div></div>
  </div>
  <div id="recentBox">
    <div class="secHdr">🐟 Последние уловы</div>
    <div id="recentStrip"></div>
  </div>
</div>

<div id="chatPanel" class="panel">
  <div id="chatHdr">
    <span>💬 ЧАТ РЫБАКОВ</span>
    <span id="chatStatus" style="font-size:11px;color:#94A3B8;font-weight:700;">!рыбалка</span>
  </div>
  <div id="chatList"></div>
</div>

<div id="camFrame" class="panel"></div>

<script>
)FISH";

    static const char kPart2[] = R"FISH(
const canvas = document.getElementById('fishCanvas');
const ctx = canvas.getContext('2d');
const W = canvas.width, H = canvas.height;
const qNowEl = document.getElementById('qNow');
const qCountEl = document.getElementById('qCount');
const fisherBannerEl = document.getElementById('fisherBanner');
const catchCardEl = document.getElementById('catchCard');
const catchRarityEl = document.getElementById('catchRarity');
const catchImgEl = document.getElementById('catchImg');
const catchNameEl = document.getElementById('catchName');
const catchMetaEl = document.getElementById('catchMeta');
const catchJokeEl = document.getElementById('catchJoke');
const topListEl = document.getElementById('topList');
const recentStripEl = document.getElementById('recentStrip');
const chatListEl = document.getElementById('chatList');
const chatStatusEl = document.getElementById('chatStatus');
const fishBgPatEl = document.getElementById('fishBgPat');
const fishPatRectEl = document.getElementById('fishPatRect');
const pageLoadMs = Date.now();
let stateLoaded = false;
let patOffX = 0, patOffY = 0;

let stateCfg = { sceneActive: false, twitchChannel: '', sceneBgHex: '#0D1017', accentHex: '#E7C878', bgPatternEnabled: true, bgPatternSpeed: 1.0, bgPatternOpacityPct: 14, soundEnabled: true, soundVolumePct: 75, cooldownSec: 25, testCastSeq: 0 };
let lastTestSeq = -1;
let seenChat = new Set();
let chatHistory = [];
let queue = [];
let cooldowns = new Map();
let scores = new Map(); // user -> { pts, count }
let recentCatches = [];
let savedResetSeq = 0;

function loadLeaderboard() {
  try {
    const raw = localStorage.getItem('ubique_fishing_lb_v1');
    if (!raw) return;
    const obj = JSON.parse(raw);
    if (typeof obj.resetSeq === 'number') savedResetSeq = obj.resetSeq;
    if (Array.isArray(obj.scores)) scores = new Map(obj.scores);
    if (Array.isArray(obj.recent)) recentCatches = obj.recent;
  } catch (e) {}
}

function saveLeaderboard() {
  try {
    localStorage.setItem('ubique_fishing_lb_v1', JSON.stringify({
      resetSeq: savedResetSeq,
      scores: Array.from(scores.entries()),
      recent: recentCatches.slice(0, 8)
    }));
  } catch (e) {}
}

loadLeaderboard();

const RARITY = {
  trash:     { label: 'МУСОР / МЕМ', color: '#94A3B8', bg: 'rgba(148,163,184,0.2)', pts: 5 },
  common:    { label: 'ОБЫЧНАЯ',     color: '#38BDF8', bg: 'rgba(56,189,248,0.2)',  pts: 15 },
  rare:      { label: 'РЕДКАЯ',      color: '#C084FC', bg: 'rgba(192,132,252,0.22)', pts: 40 },
  epic:      { label: 'ЭПИК / МЕМ',  color: '#FB923C', bg: 'rgba(251,146,60,0.24)', pts: 100 },
  legendary: { label: 'ЛЕГЕНДАРНАЯ', color: '#FACC15', bg: 'rgba(250,204,21,0.26)', pts: 250 }
};

let LOOT = [
  { id: 'carp', name: 'Карась Вася', rarity: 'common', w: 16, minKg: 0.5, maxKg: 3.2, joke: 'Классика вечерней зорьки', imgUrl: '/fishing/assets/carp.png' }
];
let loadedLootSeq = -1;

const bgImg = new Image();
bgImg.src = '/fishing/assets/bg.png';
const spriteImgs = {};

function preloadLootSprites() {
  for (const item of LOOT) {
    const url = item.imgUrl || `/fishing/assets/${item.id}.png`;
    if (!spriteImgs[item.id] || spriteImgs[item.id]._srcUrl !== url) {
      const im = new Image();
      im._srcUrl = url;
      im.src = url;
      spriteImgs[item.id] = im;
    }
  }
}

async function fetchLootList() {
  try {
    const r = await fetch('/api/fishing-loot', { cache: 'no-store' });
    if (!r.ok) return;
    const d = await r.json();
    if (Array.isArray(d.items) && d.items.length > 0) {
      LOOT = d.items;
      loadedLootSeq = d.lootSeq ?? loadedLootSeq;
      preloadLootSprites();
    }
  } catch (e) {}
}
fetchLootList();

// Cozy retro WebAudio synthesizer (splash, bite ping, victory arpeggio)
let audioCtx = null;
function playSfx(kind) {
  if (!stateCfg.soundEnabled) return;
  const vol = Math.max(0, Math.min(1, (stateCfg.soundVolumePct ?? 75) / 100));
  if (vol <= 0.01) return;
  try {
    if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    if (audioCtx.state === 'suspended') audioCtx.resume();
    const t = audioCtx.currentTime;

    if (kind === 'splash') {
      const len = Math.floor(audioCtx.sampleRate * 0.18);
      const buf = audioCtx.createBuffer(1, len, audioCtx.sampleRate);
      const d = buf.getChannelData(0);
      for (let i = 0; i < len; i++) d[i] = (Math.random() * 2 - 1) * Math.exp(-i / (len * 0.35));
      const src = audioCtx.createBufferSource();
      src.buffer = buf;
      const flt = audioCtx.createBiquadFilter();
      flt.type = 'bandpass'; flt.frequency.setValueAtTime(950, t); flt.frequency.exponentialRampToValueAtTime(320, t + 0.16);
      const g = audioCtx.createGain();
      g.gain.setValueAtTime(0.38 * vol, t);
      g.gain.exponentialRampToValueAtTime(0.001, t + 0.18);
      src.connect(flt); flt.connect(g); g.connect(audioCtx.destination);
      src.start(t);
    } else if (kind === 'bite') {
      const osc = audioCtx.createOscillator();
      const g = audioCtx.createGain();
      osc.type = 'triangle';
      osc.frequency.setValueAtTime(520, t);
      osc.frequency.setValueAtTime(780, t + 0.06);
      g.gain.setValueAtTime(0.28 * vol, t);
      g.gain.exponentialRampToValueAtTime(0.001, t + 0.16);
      osc.connect(g); g.connect(audioCtx.destination);
      osc.start(t); osc.stop(t + 0.17);
    } else if (kind === 'catch' || kind === 'legendary') {
      const notes = kind === 'legendary' ? [523.25, 659.25, 783.99, 1046.5] : [440, 554.37, 659.25];
      notes.forEach((hz, idx) => {
        const osc = audioCtx.createOscillator();
        const g = audioCtx.createGain();
        osc.type = 'triangle';
        const st = t + idx * 0.075;
        osc.frequency.setValueAtTime(hz, st);
        g.gain.setValueAtTime(0.24 * vol, st);
        g.gain.exponentialRampToValueAtTime(0.001, st + 0.24);
        osc.connect(g); g.connect(audioCtx.destination);
        osc.start(st); osc.stop(st + 0.25);
      });
    }
  } catch (e) {}
}

function rollLoot() {
  const total = LOOT.reduce((a, b) => a + b.w, 0);
  let r = Math.random() * total;
  for (const item of LOOT) {
    r -= item.w;
    if (r <= 0) {
      const kg = +(item.minKg + Math.random() * (item.maxKg - item.minKg)).toFixed(2);
      return { ...item, kg };
    }
  }
  const fb = LOOT[LOOT.length - 1] || LOOT[0];
  return { ...fb, kg: fb ? fb.minKg : 1.25 };
}

// Fishing Animation State Machine
// idle -> cast (1.1s) -> wait (2.2..3.2s) -> bite (1.1s) -> reel (0.7s) -> reveal (3.4s) -> idle
const rodBase = { x: 282, y: 368 };
let phase = 'idle';
let phaseT = 0;
let waitDur = 2.4;
let curCast = null; // { user, color, loot, targetX, targetY }
let ripples = [];
let drops = [];
let fireflies = Array.from({ length: 18 }, () => ({
  x: Math.random() * W, y: 80 + Math.random() * 240,
  vx: (Math.random() - 0.5) * 12, vy: (Math.random() - 0.5) * 8,
  ph: Math.random() * 6.28
}));

function spawnSplash(x, y, count) {
  ripples.push({ x, y, r: 4, maxR: 48, life: 1.0 });
  for (let i = 0; i < count; i++) {
    const a = -Math.PI * (0.15 + Math.random() * 0.7);
    const s = 1.6 + Math.random() * 3.4;
    drops.push({ x, y, vx: Math.cos(a) * s, vy: Math.sin(a) * s - 1.2, life: 1.0, col: '#BAE6FD' });
  }
}

function spawnConfetti(x, y, col) {
  const cols = [col, '#FACC15', '#38BDF8', '#F472B6', '#4ADE80'];
  for (let i = 0; i < 42; i++) {
    const a = Math.random() * Math.PI * 2;
    const s = 2.0 + Math.random() * 5.2;
    drops.push({ x, y, vx: Math.cos(a) * s, vy: Math.sin(a) * s - 2.0, life: 1.4, col: cols[i % cols.length] });
  }
}

function updateQueueUi() {
  qCountEl.innerHTML = `В очереди: <b>${queue.length}</b>`;
  if (curCast) {
    qNowEl.innerHTML = `Сейчас ловит: <b style="color:${escHtml(curCast.color)}">${escHtml(curCast.user)}</b>`;
  } else if (!stateCfg.sceneActive) {
    qNowEl.textContent = 'Сцена в фоне (пауза)';
  } else {
    qNowEl.textContent = 'Озеро спокойно — закидывай удочку!';
  }
}

function renderTopAndRecent() {
  const arr = Array.from(scores.entries()).map(([u, v]) => ({ u, ...v }));
  arr.sort((a, b) => b.pts - a.pts);
  const top3 = arr.slice(0, 3);
  if (top3.length === 0) {
    topListEl.innerHTML = '<div class="topRow" style="color:#64748B;">Пока никто не поймал рыбу...</div>';
  } else {
    const medals = ['🥇', '🥈', '🥉'];
    topListEl.innerHTML = top3.map((r, i) =>
      `<div class="topRow"><span>${medals[i]} ${escHtml(r.u)} <small style="color:#94A3B8">(${r.count})</small></span><span class="pts">${r.pts} очк.</span></div>`
    ).join('');
  }

  recentStripEl.innerHTML = recentCatches.slice(0, 6).map(c => {
    const rar = RARITY[c.loot.rarity] || RARITY.common;
    const imgU = escHtml(c.loot.imgUrl || `/fishing/assets/${c.loot.id}.png`);
    return `<div class="recItem" style="border-color:${rar.color}55">
      <img src="${imgU}">
      <div class="recTxt">
        <b style="color:${rar.color}">${escHtml(c.loot.name)}</b>
        <span>${escHtml(c.user)} • ${c.loot.kg} кг</span>
      </div>
    </div>`;
  }).join('');
}

function startNextCast() {
  if (queue.length === 0) {
    curCast = null;
    phase = 'idle';
    fisherBannerEl.innerHTML = '🌊 Пиши <span class="cmdPill" style="margin:0 2px;">!рыбалка</span> чтобы закинуть удочку';
    updateQueueUi();
    return;
  }
  const next = queue.shift();
  curCast = {
    user: next.user,
    color: next.color || '#38BDF8',
    loot: rollLoot(),
    targetX: 520 + Math.random() * 260,
    targetY: 365 + Math.random() * 95
  };
  phase = 'cast';
  phaseT = 0;
  waitDur = 2.0 + Math.random() * 1.2;
  catchCardEl.classList.remove('show');
  fisherBannerEl.innerHTML = `🎣 <b style="color:${escHtml(curCast.color)}">${escHtml(curCast.user)}</b> закидывает удочку...`;
  updateQueueUi();
}

function enqueueUser(user, color, bypassCooldown) {
  const key = user.toLowerCase();
  if (!bypassCooldown) {
    if (curCast && curCast.user.toLowerCase() === key) return;
    if (queue.some(q => q.user.toLowerCase() === key)) return;
    const lastTs = cooldowns.get(key) || 0;
    if (Date.now() - lastTs < (stateCfg.cooldownSec || 25) * 1000) return;
  }
  if (queue.length >= 25) return;
  cooldowns.set(key, Date.now());
  queue.push({ user: user.slice(0, 18), color: color || '#38BDF8' });
  updateQueueUi();
}
)FISH";

    static const char kPart3[] = R"FISH(
function stepSim(dt) {
  for (const f of fireflies) {
    f.x += f.vx * dt; f.y += f.vy * dt; f.ph += dt * 3.2;
    if (f.x < 10) f.x = W - 10; if (f.x > W - 10) f.x = 10;
    if (f.y < 60) f.vy = Math.abs(f.vy); if (f.y > 310) f.vy = -Math.abs(f.vy);
  }
  for (let i = ripples.length - 1; i >= 0; i--) {
    const rp = ripples[i];
    rp.r += dt * 28; rp.life -= dt * 0.72;
    if (rp.life <= 0) ripples.splice(i, 1);
  }
  for (let i = drops.length - 1; i >= 0; i--) {
    const d = drops[i];
    d.x += d.vx; d.y += d.vy; d.vy += 0.14; d.life -= dt * 1.4;
    if (d.life <= 0) drops.splice(i, 1);
  }

  if (phase === 'idle') {
    if (queue.length > 0) startNextCast();
    return;
  }
  phaseT += dt;
  if (phase === 'cast' && phaseT >= 1.05) {
    phase = 'wait'; phaseT = 0;
    spawnSplash(curCast.targetX, curCast.targetY, 14);
    playSfx('splash');
  } else if (phase === 'wait') {
    if (Math.random() < dt * 1.1) ripples.push({ x: curCast.targetX, y: curCast.targetY, r: 3, maxR: 34, life: 0.7 });
    if (phaseT >= waitDur) {
      phase = 'bite'; phaseT = 0;
      spawnSplash(curCast.targetX, curCast.targetY, 20);
      playSfx('bite');
      fisherBannerEl.innerHTML = `❗ У <b style="color:${escHtml(curCast.color)}">${escHtml(curCast.user)}</b> КЛЮЁТ!!`;
    }
  } else if (phase === 'bite' && phaseT >= 1.05) {
    phase = 'reel'; phaseT = 0;
    spawnSplash(curCast.targetX, curCast.targetY, 22);
    playSfx('splash');
  } else if (phase === 'reel' && phaseT >= 0.72) {
    phase = 'reveal'; phaseT = 0;
    const loot = curCast.loot;
    const rar = RARITY[loot.rarity] || RARITY.common;
    catchCardEl.style.borderColor = rar.color;
    catchRarityEl.textContent = rar.label;
    catchRarityEl.style.color = rar.color;
    catchRarityEl.style.background = rar.bg;
    catchImgEl.src = loot.imgUrl || `/fishing/assets/${loot.id}.png`;
    catchNameEl.textContent = loot.name;
    catchMetaEl.textContent = `${loot.kg} кг  •  Поймал ${curCast.user}  (+${rar.pts} очк.)`;
    catchJokeEl.textContent = `«${loot.joke}»`;
    catchCardEl.classList.add('show');

    const prev = scores.get(curCast.user) || { pts: 0, count: 0 };
    scores.set(curCast.user, { pts: prev.pts + rar.pts, count: prev.count + 1 });
    recentCatches.unshift({ user: curCast.user, loot });
    if (recentCatches.length > 8) recentCatches.pop();
    saveLeaderboard();
    renderTopAndRecent();

    if (loot.rarity === 'legendary' || loot.rarity === 'epic') {
      spawnConfetti(W * 0.5, H * 0.45, rar.color);
      playSfx('legendary');
    } else {
      playSfx('catch');
    }
  } else if (phase === 'reveal' && phaseT >= 3.4) {
    catchCardEl.classList.remove('show');
    startNextCast();
  }
}

function drawScene(now) {
  ctx.clearRect(0, 0, W, H);
  if (bgImg.complete && bgImg.naturalWidth > 0) {
    ctx.drawImage(bgImg, 0, 0, W, H);
  }

  // Subtle animated lantern water shimmer
  const t = now * 0.003;
  ctx.fillStyle = 'rgba(253, 224, 71, 0.16)';
  for (let i = 0; i < 4; i++) {
    const sw = 18 - i * 3 + Math.sin(t + i) * 4;
    ctx.fillRect(334 - sw * 0.5, 428 + i * 10, sw, 3);
  }

  // Fireflies
  for (const f of fireflies) {
    const a = 0.25 + 0.65 * Math.max(0, Math.sin(f.ph));
    ctx.fillStyle = `rgba(254, 240, 138, ${a.toFixed(2)})`;
    ctx.fillRect(Math.round(f.x), Math.round(f.y), 4, 4);
  }

  // Water ripples
  for (const rp of ripples) {
    ctx.strokeStyle = `rgba(186, 230, 253, ${(rp.life * 0.65).toFixed(2)})`;
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.ellipse(rp.x, rp.y, rp.r, rp.r * 0.34, 0, 0, Math.PI * 2);
    ctx.stroke();
  }

  // Pixel Fishing Rod anchored on wooden pier
  let rodTipX = rodBase.x + 92;
  let rodTipY = rodBase.y - 82;
  let bend = 0;
  if (phase === 'cast') {
    const p = Math.min(1, phaseT / 0.45);
    const swing = p < 0.5 ? -p * 50 : (p - 0.5) * 80;
    rodTipX += swing * 0.5;
    rodTipY -= Math.sin(p * Math.PI) * 32;
  } else if (phase === 'bite') {
    bend = 18 + Math.sin(now * 0.045) * 9;
    rodTipX += 10; rodTipY += bend;
  } else if (phase === 'reel') {
    rodTipX -= 18; rodTipY -= 16; bend = 12;
  }

  // Draw rod shaft (2-pass dark outline + warm bamboo wood)
  ctx.lineCap = 'round';
  ctx.strokeStyle = '#1E1B18';
  ctx.lineWidth = 8;
  ctx.beginPath();
  ctx.moveTo(rodBase.x, rodBase.y);
  ctx.quadraticCurveTo((rodBase.x + rodTipX) * 0.5, (rodBase.y + rodTipY) * 0.5 - 14 + bend * 0.5, rodTipX, rodTipY);
  ctx.stroke();
  ctx.strokeStyle = '#D97706';
  ctx.lineWidth = 4;
  ctx.stroke();

  // Fishing line + bobber + flying fish
  if (curCast && (phase === 'cast' || phase === 'wait' || phase === 'bite' || phase === 'reel')) {
    let bx = curCast.targetX, by = curCast.targetY;
    if (phase === 'cast') {
      const u = Math.min(1, phaseT / 1.05);
      bx = rodTipX + (curCast.targetX - rodTipX) * u;
      by = rodTipY + (curCast.targetY - rodTipY) * u - Math.sin(u * Math.PI) * 145;
    } else if (phase === 'wait') {
      by += Math.sin(now * 0.006) * 3.5;
    } else if (phase === 'bite') {
      by += 6 + Math.sin(now * 0.05) * 5;
    } else if (phase === 'reel') {
      const u = Math.min(1, phaseT / 0.72);
      bx = curCast.targetX + (W * 0.5 - curCast.targetX) * u;
      by = curCast.targetY + (H * 0.45 - curCast.targetY) * u - Math.sin(u * Math.PI) * 130;
    }

    // Fishing line
    ctx.strokeStyle = 'rgba(226, 232, 240, 0.75)';
    ctx.lineWidth = 1.6;
    ctx.beginPath();
    ctx.moveTo(rodTipX, rodTipY);
    ctx.quadraticCurveTo((rodTipX + bx) * 0.5, Math.max(rodTipY, by) - (phase === 'bite' ? 0 : 12), bx, by);
    ctx.stroke();

    if (phase === 'reel') {
      const im = spriteImgs[curCast.loot.id];
      if (im && im.complete) {
        ctx.drawImage(im, bx - 44, by - 44, 88, 88);
      }
    } else {
      // Pixel red-and-white bobber
      ctx.fillStyle = '#0F172A';
      ctx.fillRect(Math.round(bx) - 7, Math.round(by) - 7, 14, 14);
      ctx.fillStyle = '#EF4444';
      ctx.fillRect(Math.round(bx) - 5, Math.round(by) - 5, 10, 5);
      ctx.fillStyle = '#F8FAFC';
      ctx.fillRect(Math.round(bx) - 5, Math.round(by), 10, 5);

      if (phase === 'bite') {
        // Exclamation mark above bobber
        ctx.fillStyle = '#EF4444';
        ctx.fillRect(Math.round(bx) - 4, Math.round(by) - 42, 8, 20);
        ctx.fillRect(Math.round(bx) - 4, Math.round(by) - 18, 8, 6);
      }
    }
  }

  // Water drops & confetti
  for (const d of drops) {
    ctx.globalAlpha = Math.max(0, Math.min(1, d.life));
    ctx.fillStyle = d.col;
    ctx.fillRect(Math.round(d.x), Math.round(d.y), 5, 5);
  }
  ctx.globalAlpha = 1;
}

let thirdPartyEmotes = {};
let loadedEmotesVer = -1;
let emotesBusy = false;

async function syncThirdPartyEmotes(ver) {
  if (emotesBusy || ver === loadedEmotesVer) return;
  emotesBusy = true;
  try {
    const r = await fetchWithTimeout('/api/scene-emotes', 3000);
    if (r.ok) {
      const d = await r.json();
      if (d && d.map && typeof d.map === 'object') {
        thirdPartyEmotes = d.map;
        loadedEmotesVer = d.ver ?? ver;
        renderChat();
      }
    }
  } catch (e) {}
  finally { emotesBusy = false; }
}

function escHtml(s) {
  return String(s || '').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');
}

function renderTextWith3p(seg) {
  const parts = seg.split(/(\s+)/);
  let out = '';
  for (const p of parts) {
    if (!p) continue;
    const url = thirdPartyEmotes[p];
    if (url) {
      out += `<img class="emote" src="${escHtml(url)}" alt="${escHtml(p)}" onerror="this.replaceWith(document.createTextNode(this.alt))">`;
    } else {
      out += escHtml(p);
    }
  }
  return out;
}

function renderMsgHtml(text, emotesTag) {
  const chars = Array.from(String(text || ''));
  const spans = [];
  if (emotesTag) {
    for (const grp of String(emotesTag).split('/')) {
      const colon = grp.indexOf(':');
      if (colon <= 0) continue;
      const eid = grp.slice(0, colon);
      for (const rng of grp.slice(colon + 1).split(',')) {
        const dash = rng.indexOf('-');
        if (dash <= 0) continue;
        const s = parseInt(rng.slice(0, dash), 10);
        const e = parseInt(rng.slice(dash + 1), 10);
        if (!isNaN(s) && !isNaN(e) && s >= 0 && e >= s && e < chars.length) {
          spans.push({ s, e, eid });
        }
      }
    }
    spans.sort((a, b) => a.s - b.s);
  }
  let html = '';
  let cur = 0;
  for (const sp of spans) {
    if (sp.s < cur) continue;
    if (sp.s > cur) html += renderTextWith3p(chars.slice(cur, sp.s).join(''));
    const code = chars.slice(sp.s, sp.e + 1).join('');
    const url = `https://static-cdn.jtvnw.net/emoticons/v2/${encodeURIComponent(sp.eid)}/default/dark/2.0`;
    html += `<img class="emote" src="${url}" alt="${escHtml(code)}" onerror="this.replaceWith(document.createTextNode(this.alt))">`;
    cur = sp.e + 1;
  }
  if (cur < chars.length) html += renderTextWith3p(chars.slice(cur).join(''));
  return html;
}

function renderChat() {
  chatListEl.innerHTML = chatHistory.slice(-14).map(m => {
    const isCmd = m.isCmd ? ' cmd' : '';
    return `<div class="cMsg${isCmd}"><span class="cUser" style="color:${escHtml(m.c || '#38BDF8')}">${escHtml(m.u)}</span><span>${renderMsgHtml(m.t, m.e)}</span></div>`;
  }).join('');
}

let stateInFlight = false;
let chatInFlight = false;
let lastMsgId = 0;

async function fetchWithTimeout(url, ms) {
  const ctrl = new AbortController();
  const tid = setTimeout(() => ctrl.abort(), ms);
  try {
    return await fetch(url, { cache: 'no-store', signal: ctrl.signal });
  } finally {
    clearTimeout(tid);
  }
}

async function pollState() {
  if (stateInFlight) return;
  stateInFlight = true;
  try {
    const r = await fetchWithTimeout('/api/fishing-state', 3000);
    if (!r.ok) return;
    const d = await r.json();
    stateCfg = Object.assign(stateCfg, d);
    stateLoaded = true;
    if (d.sceneBgHex) document.documentElement.style.setProperty('--scene-bg', d.sceneBgHex);
    if (d.panelBgHex) document.documentElement.style.setProperty('--panel-bg', d.panelBgHex);
    if (d.accentHex)  document.documentElement.style.setProperty('--accent', d.accentHex);
    if (typeof d.fontFamily === 'string') {
      const f = d.fontFamily.trim();
      const map = {
        'UbiqueUnbounded': "'UbiqueUnbounded', 'Unbounded', sans-serif",
        'UbiqueRussoOne': "'UbiqueRussoOne', 'Russo One', sans-serif",
        'UbiqueBalsamiq': "'UbiqueBalsamiq', 'Balsamiq Sans', cursive, sans-serif",
        'UbiqueDelaGothic': "'UbiqueDelaGothic', 'Dela Gothic One', sans-serif"
      };
      document.documentElement.style.setProperty('--ui-font', map[f] || "'UbiqueInter', 'Inter', 'Segoe UI', sans-serif");
    }
    if (fishPatRectEl) {
      const op = d.bgPatternEnabled ? Math.max(0, Math.min(0.6, (d.bgPatternOpacityPct ?? 14) / 100)) : 0;
      fishPatRectEl.setAttribute('opacity', op.toFixed(3));
    }
    if (chatStatusEl && !d.twitchChannel) {
      chatStatusEl.textContent = '⚠ Укажи канал Twitch';
      chatStatusEl.style.color = '#FBBF24';
    }
    if (typeof d.lootSeq === 'number' && d.lootSeq !== loadedLootSeq) {
      fetchLootList();
    }
    if (typeof d.resetSeq === 'number' && d.resetSeq !== savedResetSeq) {
      savedResetSeq = d.resetSeq;
      scores.clear();
      recentCatches = [];
      saveLeaderboard();
      renderTopAndRecent();
    }
    if (lastTestSeq >= 0 && d.testCastSeq !== lastTestSeq) {
      enqueueUser('Тест-Рыбак', '#FACC15', true);
    }
    lastTestSeq = d.testCastSeq;
    updateQueueUi();
  } catch (e) {
  } finally {
    stateInFlight = false;
  }
}

async function pollChat() {
  if (chatInFlight) return;
  chatInFlight = true;
  try {
    const r = await fetchWithTimeout('/api/scene-chat', 3000);
    if (!r.ok) return;
    const d = await r.json();
    if (chatStatusEl && d.channel) {
      chatStatusEl.textContent = d.connected ? `● #${d.channel}` : `⟳ #${d.channel}`;
      chatStatusEl.style.color = d.connected ? '#4ADE80' : '#FBBF24';
    }
    if (typeof d.emotesVer === 'number' && d.emotesVer !== loadedEmotesVer) {
      syncThirdPartyEmotes(d.emotesVer);
    }
    if (!Array.isArray(d.messages) || d.messages.length === 0) return;

    // Detect server/IRC reconnect where monotonic message IDs restarted
    let maxId = 0;
    for (const m of d.messages) {
      const mid = Number(m.id || 0);
      if (mid > maxId) maxId = mid;
    }
    if (maxId > 0 && maxId < lastMsgId) {
      lastMsgId = 0;
    }

    let changed = false;
    for (const m of d.messages) {
      const mid = Number(m.id || 0);
      const ts = Number(m.ts || 0);
      if (mid > 0) {
        if (mid <= lastMsgId) continue;
        lastMsgId = mid;
      } else {
        const key = `${ts}|${m.u}|${m.t}`;
        if (seenChat.has(key)) continue;
        seenChat.add(key);
        if (seenChat.size > 400) {
          const it = seenChat.values().next();
          if (!it.done) seenChat.delete(it.value);
        }
      }
      const txt = String(m.t || '').trim();
      if (!txt) continue;
      const low = txt.toLowerCase();
      const isCmd = (low === '!рыбалка' || low === '!рыба' || low === '!fish' || low === '!ловить' ||
                     low.startsWith('!рыбалка ') || low.startsWith('!fish '));
      chatHistory.push({ u: m.u, c: m.c || '#38BDF8', t: txt, e: m.e || '', isCmd });
      if (chatHistory.length > 30) chatHistory.shift();
      changed = true;
      // Ignore stale backlog messages sent before scene loaded; trigger only while Fishing scene is active in OBS
      const isFresh = (ts === 0 || ts >= pageLoadMs - 2500);
      if (isCmd && isFresh && stateCfg.sceneActive) {
        enqueueUser(String(m.u), m.c || '#38BDF8', false);
      }
    }
    if (changed) renderChat();
  } catch (e) {
  } finally {
    chatInFlight = false;
  }
}

let lastT = performance.now();
function loop(now) {
  const dt = Math.min(0.05, (now - lastT) / 1000);
  lastT = now;
  if (stateCfg.bgPatternEnabled && fishBgPatEl && (stateCfg.bgPatternOpacityPct ?? 14) > 0) {
    const spd = Math.max(0.2, Math.min(3.0, stateCfg.bgPatternSpeed ?? 1.0));
    patOffX = (patOffX + dt * 22 * spd) % 128;
    patOffY = (patOffY - dt * 11 * spd + 96) % 96;
    fishBgPatEl.setAttribute('patternTransform', `translate(${patOffX.toFixed(2)}, ${patOffY.toFixed(2)})`);
  }
  stepSim(dt);
  drawScene(now);
  requestAnimationFrame(loop);
}

renderTopAndRecent();
pollState();
setInterval(pollState, 900);
setInterval(pollChat, 500);
requestAnimationFrame(loop);
</script>
</body>
</html>)FISH";

    return QByteArray(kPart1) + QByteArray(kPart2) + QByteArray(kPart3);
}

} // namespace UbiqueFishing
