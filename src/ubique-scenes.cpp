#include "ubique-scenes.h"
#include "ubique-hud.h"
#include "ubique-remote.h"

#include <obs.h>
#include <obs-frontend-api.h>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

#include <algorithm>
#include <cstring>

namespace UbiqueScenes {

static QString escHtml(const QString &s)
{
    QString out = s;
    out.replace('&', "&amp;");
    out.replace('<', "&lt;");
    out.replace('>', "&gt;");
    out.replace('"', "&quot;");
    out.replace('\'', "&#39;");
    return out;
}

static QString escCssFont(const QString &s)
{
    QString out = s;
    out.remove('\'');
    out.remove('"');
    out.remove(';');
    out.remove('{');
    out.remove('}');
    return out.trimmed();
}

static QString resolveFontStack(const SceneConfig &cfg)
{
    switch (cfg.fontPreset) {
    case 1: return "'UbiqueUnbounded', 'Unbounded', 'Segoe UI', sans-serif";
    case 2: return "'UbiqueRussoOne', 'Russo One', 'Segoe UI', sans-serif";
    case 3: return "'UbiqueBalsamiq', 'Balsamiq Sans', 'Segoe UI', cursive, sans-serif";
    case 4: return "'UbiqueDelaGothic', 'Dela Gothic One', 'Segoe UI', sans-serif";
    default: return "'UbiqueInter', 'Inter', 'Segoe UI', -apple-system, sans-serif";
    }
}

static QString buildBundledFontsCss(int port)
{
    const QString base = QString("http://127.0.0.1:%1/fonts").arg(port);
    return QString(
        "@font-face { font-family: 'UbiqueInter'; src: url('%1/Inter.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }\n"
        "@font-face { font-family: 'UbiqueUnbounded'; src: url('%1/Unbounded.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }\n"
        "@font-face { font-family: 'UbiqueRussoOne'; src: url('%1/RussoOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }\n"
        "@font-face { font-family: 'UbiqueBalsamiq'; src: url('%1/BalsamiqSans.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }\n"
        "@font-face { font-family: 'UbiqueDelaGothic'; src: url('%1/DelaGothicOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }\n"
    ).arg(base);
}

QString getOutputDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = QDir::homePath();
    QDir d(base);
    QString dirPath = d.filePath("ubique-scenes");
    QDir().mkpath(dirPath);
    return dirPath;
}

SceneConfig loadConfig()
{
    SceneConfig c;
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("SceneStudio");
    c.style = std::clamp(s.value("style", 0).toInt(), 0, 3);
    c.nick = s.value("nick", "ktotakoyben").toString();
    c.subtitle = s.value("subtitle", "Заваривай чай — скоро начинаем стрим").toString();
    c.subtitleBrb = s.value("subtitleBrb", "Отошёл на пару минут — не переключайся!").toString();
    c.subtitleEnding = s.value("subtitleEnding", "Увидимся на следующем эфире · Подписывайся на соцсети").toString();
    c.titleStarting = s.value("titleStarting", "Скоро старт").toString();
    c.titleBrb = s.value("titleBrb", "Скоро вернусь").toString();
    c.titleEnding = s.value("titleEnding", "Спасибо за стрим!").toString();
    c.twitchChannel = s.value("twitchChannel", "").toString();
    c.customChatUrl = s.value("customChatUrl", "").toString();
    c.socialTwitch = s.value("socialTwitch", "").toString();
    c.socialTg = s.value("socialTg", "").toString();
    c.socialYt = s.value("socialYt", "").toString();
    c.socialDiscord = s.value("socialDiscord", "").toString();
    c.accentHex = s.value("accentHex", "#38BDF8").toString();
    c.fontPreset = std::clamp(s.value("fontPreset", 0).toInt(), 0, 4);
    c.customFont = s.value("customFont", "Segoe UI").toString();
    c.timerMinutes = std::clamp(s.value("timerMinutes", 5).toInt(), 0, 60);
    c.fxEffect = std::clamp(s.value("fxEffect", 0).toInt(), 0, 6);
    c.fxOpacityPct = std::clamp(s.value("fxOpacityPct", 75).toInt(), 0, 100);
    c.animateBg = s.value("animateBg", true).toBool();
    c.showSocials = s.value("showSocials", true).toBool();
    c.camCorner = std::clamp(s.value("camCorner", 1).toInt(), 0, 3);
    c.camKind = s.value("camKind", "dshow").toString();
    c.camValue = s.value("camValue", "").toString();
    c.micSourceName = s.value("micSourceName", "").toString();
    c.bgStarting = s.value("bgStarting", "").toString();
    c.bgChatting = s.value("bgChatting", "").toString();
    c.bgBrb = s.value("bgBrb", "").toString();
    c.bgEnding = s.value("bgEnding", "").toString();
    c.reactBgHex = s.value("reactBgHex", "#0D1017").toString();
    c.reactPanelBgHex = s.value("reactPanelBgHex", "#0F131E").toString();
    c.reactAccentHex = s.value("reactAccentHex", "#38BDF8").toString();
    c.reactFont = s.value("reactFont", "").toString();
    c.bgReact = s.value("bgReact", "").toString();
    c.reactBgOpacityPct = std::clamp(s.value("reactBgOpacityPct", 40).toInt(), 0, 100);
    c.reactPattern = std::clamp(s.value("reactPattern", 1).toInt(), 0, 5);
    c.reactPatternSpeed = std::clamp(s.value("reactPatternSpeed", 1.0).toDouble(), 0.2, 3.0);
    c.reactPatternOpacityPct = std::clamp(s.value("reactPatternOpacityPct", 14).toInt(), 0, 60);
    c.reactCamBgColorHex = s.value("reactCamBgColorHex", "#141926").toString();
    c.reactCamBgImage = s.value("reactCamBgImage", "").toString();
    c.reactCamBgZoom = std::clamp(s.value("reactCamBgZoom", 1.0).toDouble(), 1.0, 3.0);
    c.reactCamBgPosX = std::clamp(s.value("reactCamBgPosX", 0).toInt(), -100, 100);
    c.reactCamBgPosY = std::clamp(s.value("reactCamBgPosY", 0).toInt(), -100, 100);
    for (int i = 0; i < 3; ++i) {
        QString pfx = QString("reactAd%1").arg(i + 1);
        c.reactAds[i].path      = s.value(pfx, "").toString();
        c.reactAds[i].fitMode   = std::clamp(s.value(pfx + "_fit", 0).toInt(), 0, 1);
        c.reactAds[i].scalePct  = std::clamp(s.value(pfx + "_scale", 100).toInt(), 50, 200);
        c.reactAds[i].posX      = std::clamp(s.value(pfx + "_x", 0).toInt(), -100, 100);
        c.reactAds[i].posY      = std::clamp(s.value(pfx + "_y", 0).toInt(), -100, 100);
        c.reactAds[i].radiusPx  = std::clamp(s.value(pfx + "_rad", 12).toInt(), 0, 28);
        c.reactAds[i].showFrame = s.value(pfx + "_frame", true).toBool();
    }
    c.reactShowSocials = s.value("reactShowSocials", true).toBool();
    c.scStarting = s.value("scStarting", true).toBool();
    c.scChatting = s.value("scChatting", true).toBool();
    c.scGame = s.value("scGame", true).toBool();
    c.scDesktop = s.value("scDesktop", true).toBool();
    c.scBrb = s.value("scBrb", true).toBool();
    c.scEnding = s.value("scEnding", true).toBool();
    c.scZoom = s.value("scZoom", false).toBool();
    c.createNewCollection = s.value("createNewCollection", false).toBool();
    s.endGroup();
    return c;
}

static uint32_t sceneHexToObsAbgr(const QString &hex)
{
    QString h = hex.trimmed();
    if (h.startsWith('#')) h = h.mid(1);
    if (h.length() != 6) return 0xFF261914u;
    bool ok = false;
    uint32_t rgb = h.toUInt(&ok, 16);
    if (!ok) return 0xFF261914u;
    uint32_t r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
    return 0xFF000000u | (b << 16) | (g << 8) | r;
}

static void applyReactCamBgCrop(obs_sceneitem_t *it, obs_source_t *imgSrc, const QString &imgPath,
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
        // posX in [-100..+100]: +100 shifts image right (crop.left -> 0), -100 shifts image left (crop.left -> maxLeft)
        double fracX = 0.5 - (std::clamp(posX, -100, 100) / 200.0);
        double fracY = 0.5 - (std::clamp(posY, -100, 100) / 200.0);
        crop.left   = std::clamp((int)std::round(fracX * (double)maxLeft), 0, maxLeft);
        crop.right  = maxLeft - crop.left;
        crop.top    = std::clamp((int)std::round(fracY * (double)maxTop), 0, maxTop);
        crop.bottom = maxTop - crop.top;
    }
    obs_sceneitem_set_crop(it, &crop);
}

static void syncReactCamBgLive(const SceneConfig &c)
{
    const char *rBgColName = "[UBIQUE] Экран · Фон вебки (Цвет)";
    const char *rBgImgName = "[UBIQUE] Экран · Фон вебки (Картинка)";
    const bool useImg = !c.reactCamBgImage.isEmpty() && QFileInfo::exists(c.reactCamBgImage);

    obs_source_t *scSrc = obs_get_source_by_name("Экран");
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
            if (obs_sceneitem_t *oldC = obs_scene_find_source(sc, rBgColName))
                obs_sceneitem_remove(oldC);
        }
        obs_source_t *imgSrc = obs_get_source_by_name(rBgImgName);
        if (imgSrc) {
            // Only reload image texture when file path actually changed!
            obs_data_t *curSet = obs_source_get_settings(imgSrc);
            QString curFile = curSet ? QString::fromUtf8(obs_data_get_string(curSet, "file")) : QString();
            if (curSet) obs_data_release(curSet);
            if (curFile != c.reactCamBgImage) {
                obs_data_t *is = obs_data_create();
                obs_data_set_string(is, "file", c.reactCamBgImage.toUtf8().constData());
                obs_source_update(imgSrc, is);
                obs_data_release(is);
            }
        } else if (sc) {
            obs_data_t *is = obs_data_create();
            obs_data_set_string(is, "file", c.reactCamBgImage.toUtf8().constData());
            imgSrc = obs_source_create("image_source", rBgImgName, is, nullptr);
            obs_data_release(is);
        }
        if (imgSrc) {
            if (sc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, rBgImgName);
                if (!it) {
                    it = obs_scene_add(sc, imgSrc);
                    setCamBgBounds(it);
                }
                if (it) {
                    applyReactCamBgCrop(it, imgSrc, c.reactCamBgImage, c.reactCamBgZoom, c.reactCamBgPosX, c.reactCamBgPosY);
                }
            }
            obs_source_release(imgSrc);
        }
    } else {
        if (sc) {
            if (obs_sceneitem_t *oldI = obs_scene_find_source(sc, rBgImgName))
                obs_sceneitem_remove(oldI);
        }
        obs_source_t *colSrc = obs_get_source_by_name(rBgColName);
        obs_data_t *cs = obs_data_create();
        obs_data_set_int(cs, "color", static_cast<long long>(sceneHexToObsAbgr(c.reactCamBgColorHex)));
        obs_data_set_int(cs, "width", 420);
        obs_data_set_int(cs, "height", 398);
        if (colSrc) obs_source_update(colSrc, cs);
        else if (sc) colSrc = obs_source_create("color_source_v3", rBgColName, cs, nullptr);
        obs_data_release(cs);
        if (colSrc) {
            if (sc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, rBgColName);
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

void saveConfig(const SceneConfig &c)
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("SceneStudio");
    s.setValue("style", c.style);
    s.setValue("nick", c.nick);
    s.setValue("subtitle", c.subtitle);
    s.setValue("subtitleBrb", c.subtitleBrb);
    s.setValue("subtitleEnding", c.subtitleEnding);
    s.setValue("titleStarting", c.titleStarting);
    s.setValue("titleBrb", c.titleBrb);
    s.setValue("titleEnding", c.titleEnding);
    s.setValue("twitchChannel", c.twitchChannel);
    s.setValue("customChatUrl", c.customChatUrl);
    s.setValue("socialTwitch", c.socialTwitch);
    s.setValue("socialTg", c.socialTg);
    s.setValue("socialYt", c.socialYt);
    s.setValue("socialDiscord", c.socialDiscord);
    s.setValue("accentHex", c.accentHex);
    s.setValue("fontPreset", c.fontPreset);
    s.setValue("customFont", c.customFont);
    s.setValue("timerMinutes", c.timerMinutes);
    s.setValue("fxEffect", c.fxEffect);
    s.setValue("fxOpacityPct", c.fxOpacityPct);
    s.setValue("animateBg", c.animateBg);
    s.setValue("showSocials", c.showSocials);
    s.setValue("camCorner", c.camCorner);
    s.setValue("camKind", c.camKind);
    s.setValue("camValue", c.camValue);
    s.setValue("micSourceName", c.micSourceName);
    s.setValue("bgStarting", c.bgStarting);
    s.setValue("bgChatting", c.bgChatting);
    s.setValue("bgBrb", c.bgBrb);
    s.setValue("bgEnding", c.bgEnding);
    s.setValue("reactBgHex", c.reactBgHex);
    s.setValue("reactPanelBgHex", c.reactPanelBgHex);
    s.setValue("reactAccentHex", c.reactAccentHex);
    s.setValue("reactFont", c.reactFont);
    s.setValue("bgReact", c.bgReact);
    s.setValue("reactBgOpacityPct", c.reactBgOpacityPct);
    s.setValue("reactPattern", c.reactPattern);
    s.setValue("reactPatternSpeed", c.reactPatternSpeed);
    s.setValue("reactPatternOpacityPct", c.reactPatternOpacityPct);
    s.setValue("reactCamBgColorHex", c.reactCamBgColorHex);
    s.setValue("reactCamBgImage", c.reactCamBgImage);
    s.setValue("reactCamBgZoom", c.reactCamBgZoom);
    s.setValue("reactCamBgPosX", c.reactCamBgPosX);
    s.setValue("reactCamBgPosY", c.reactCamBgPosY);
    for (int i = 0; i < 3; ++i) {
        QString pfx = QString("reactAd%1").arg(i + 1);
        s.setValue(pfx, c.reactAds[i].path);
        s.setValue(pfx + "_fit", c.reactAds[i].fitMode);
        s.setValue(pfx + "_scale", c.reactAds[i].scalePct);
        s.setValue(pfx + "_x", c.reactAds[i].posX);
        s.setValue(pfx + "_y", c.reactAds[i].posY);
        s.setValue(pfx + "_rad", c.reactAds[i].radiusPx);
        s.setValue(pfx + "_frame", c.reactAds[i].showFrame);
    }
    s.setValue("reactShowSocials", c.reactShowSocials);
    s.setValue("scStarting", c.scStarting);
    s.setValue("scChatting", c.scChatting);
    s.setValue("scGame", c.scGame);
    s.setValue("scDesktop", c.scDesktop);
    s.setValue("scBrb", c.scBrb);
    s.setValue("scEnding", c.scEnding);
    s.setValue("scZoom", c.scZoom);
    s.setValue("createNewCollection", c.createNewCollection);
    s.endGroup();

    syncReactCamBgLive(c);
}

QString getCustomBgPath(const QString &slot)
{
    SceneConfig c = loadConfig();
    if (slot == "starting") return c.bgStarting;
    if (slot == "chatting") return c.bgChatting;
    if (slot == "brb")      return c.bgBrb;
    if (slot == "ending")   return c.bgEnding;
    if (slot == "react")    return c.bgReact;
    if (slot == "ad1")      return c.reactAds[0].path;
    if (slot == "ad2")      return c.reactAds[1].path;
    if (slot == "ad3")      return c.reactAds[2].path;
    return QString();
}

QByteArray getReactConfigJson()
{
    SceneConfig c = loadConfig();
    QJsonObject o;
    o["nick"] = c.nick;
    o["subtitle"] = c.subtitle;
    o["reactShowSocials"] = c.reactShowSocials;
    o["socialTwitch"] = c.socialTwitch;
    o["socialTg"] = c.socialTg;
    o["socialYt"] = c.socialYt;
    o["socialDiscord"] = c.socialDiscord;
    o["reactBgHex"] = c.reactBgHex;
    o["reactPanelBgHex"] = c.reactPanelBgHex;
    o["reactAccentHex"] = c.reactAccentHex;
    o["reactFont"] = escCssFont(c.reactFont);
    o["hasBgImage"] = (!c.bgReact.isEmpty() && QFileInfo::exists(c.bgReact));
    o["bgImageVer"] = c.bgReact.isEmpty() ? 0 : (qint64)QFileInfo(c.bgReact).lastModified().toSecsSinceEpoch();
    o["reactBgOpacityPct"] = c.reactBgOpacityPct;
    o["reactPattern"] = c.reactPattern;
    o["reactPatternSpeed"] = c.reactPatternSpeed;
    o["reactPatternOpacityPct"] = c.reactPatternOpacityPct;

    auto addAdInfo = [&](const char *key, const SceneConfig::ReactAdSlot &ad) {
        QJsonObject ao;
        QFileInfo fi(ad.path);
        bool exists = (!ad.path.isEmpty() && fi.exists());
        ao["exists"] = exists;
        ao["ext"] = exists ? fi.suffix().toLower() : "";
        ao["ver"] = exists ? (qint64)fi.lastModified().toSecsSinceEpoch() : 0;
        ao["fitMode"] = ad.fitMode;
        ao["scalePct"] = ad.scalePct;
        ao["posX"] = ad.posX;
        ao["posY"] = ad.posY;
        ao["radiusPx"] = ad.radiusPx;
        ao["showFrame"] = ad.showFrame;
        o[key] = ao;
    };
    addAdInfo("ad1", c.reactAds[0]);
    addAdInfo("ad2", c.reactAds[1]);
    addAdInfo("ad3", c.reactAds[2]);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

QByteArray getReactHtml()
{
    static const char kReact1[] = R"REACT(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<style>
@font-face { font-family: 'UbiqueInter'; src: url('/fonts/Inter.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }
@font-face { font-family: 'UbiqueUnbounded'; src: url('/fonts/Unbounded.ttf') format('truetype'); font-weight: 100 900; font-display: swap; }
@font-face { font-family: 'UbiqueRussoOne'; src: url('/fonts/RussoOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
@font-face { font-family: 'UbiqueBalsamiq'; src: url('/fonts/BalsamiqSans.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
@font-face { font-family: 'UbiqueDelaGothic'; src: url('/fonts/DelaGothicOne.ttf') format('truetype'); font-weight: 400 900; font-display: swap; }
:root { --scene-bg: #0D1017; --panel-bg: #0F131E; --accent: #38BDF8; --ui-font: 'UbiqueInter', 'Inter', 'Segoe UI', sans-serif; }
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  width: 1920px; height: 1080px; overflow: hidden;
  background: transparent;
  font-family: var(--ui-font);
  color: #F8FAFC;
}
#bgSvg { position: absolute; inset: 0; width: 1920px; height: 1080px; pointer-events: none; }
.panel {
  position: absolute; border-radius: 16px;
  border: 1.5px solid color-mix(in srgb, var(--accent) 52%, transparent);
  box-shadow: 0 0 0 1px rgba(0,0,0,0.55), 0 10px 28px rgba(0,0,0,0.42);
  overflow: hidden;
}
#topBar {
  left: 20px; top: 14px; width: 1440px; height: 50px;
  background: color-mix(in srgb, var(--panel-bg) 93%, transparent);
  display: flex; align-items: center; justify-content: space-between; padding: 0 18px;
}
#nickLbl { font-weight: 800; font-size: 16px; letter-spacing: 0.4px; color: var(--accent); }
#subLbl { font-size: 13px; color: #CBD5E1; font-weight: 600; }
.liveDot {
  display: inline-flex; align-items: center; gap: 7px;
  background: #DC2626; color: #FFF; font-size: 12px; font-weight: 800;
  padding: 4px 12px; border-radius: 999px; letter-spacing: 0.7px;
}
.liveDot::before { content: ''; width: 7px; height: 7px; border-radius: 50%; background: #FFF; }
/* 16:9 Screen/Game transparent cutout frame: 1440 x 810 */
#screenFrame {
  left: 20px; top: 78px; width: 1440px; height: 810px;
  background: transparent; pointer-events: none;
  border: 2px solid color-mix(in srgb, var(--accent) 68%, transparent);
}
#bottomBar {
  left: 20px; top: 902px; width: 1440px; height: 160px;
  background: color-mix(in srgb, var(--panel-bg) 93%, transparent);
  display: flex; align-items: stretch; padding: 12px 16px; gap: 14px;
}
#socialsCol {
  width: 215px; flex-shrink: 0; display: flex; flex-direction: column; justify-content: center; gap: 5px;
  border-right: 1px solid color-mix(in srgb, var(--accent) 24%, transparent); padding-right: 14px;
}
.socLine {
  display: flex; align-items: center; gap: 7px; font-size: 12.5px; font-weight: 700; color: #E2E8F0;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
.socTag {
  display: inline-block; min-width: 28px; text-align: center; font-size: 10px; font-weight: 800;
  padding: 2px 5px; border-radius: 5px;
  background: color-mix(in srgb, var(--accent) 18%, transparent);
  color: var(--accent);
}
#adsRow {
  flex: 1; min-width: 0; height: 100%;
  display: grid; grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 14px; align-items: center;
}
.adCell {
  width: 100%; height: 100%; min-width: 0; min-height: 0;
  display: flex; align-items: center; justify-content: center; overflow: hidden;
}
.adCard {
  position: relative; display: inline-flex; align-items: center; justify-content: center;
  max-width: 100%; max-height: 100%; overflow: hidden;
  border-radius: 12px;
  background: rgba(255,255,255,0.035);
  border: 1.5px solid color-mix(in srgb, var(--accent) 38%, transparent);
  box-shadow: 0 4px 16px rgba(0,0,0,0.32);
}
.adCard.noFrame {
  background: transparent; border-color: transparent; box-shadow: none;
}
.adCard.fillMode {
  width: 100%; height: 100%;
}
.adMedia {
  display: block; max-width: 100%; max-height: 136px; width: auto; height: auto;
  object-fit: contain; transform-origin: center center;
}
.adCard.fillMode .adMedia {
  width: 100%; height: 100%; max-width: none; max-height: none; object-fit: cover;
}
/* Right Top: Live Twitch Chat */
#chatPanel {
  left: 1480px; top: 14px; width: 420px; height: 636px;
  background: color-mix(in srgb, var(--panel-bg) 94%, transparent); display: flex; flex-direction: column;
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
  background: rgba(255,255,255,0.045); border-radius: 10px; padding: 7px 10px;
  font-size: 14px; line-height: 1.35; overflow-wrap: anywhere; word-break: break-word;
  border-left: 3px solid color-mix(in srgb, var(--accent) 55%, transparent);
}
.cUser { font-weight: 800; margin-right: 6px; }
.emote { display: inline-block; height: 24px; width: auto; vertical-align: middle; margin: -4px 2px; object-fit: contain; }
/* Right Bottom: Webcam cutout frame */
#camFrame {
  left: 1480px; top: 664px; width: 420px; height: 398px;
  background: transparent; pointer-events: none;
  border: 2px solid color-mix(in srgb, var(--accent) 72%, transparent);
}
</style>
</head>
<body>
<svg id="bgSvg" viewBox="0 0 1920 1080" xmlns="http://www.w3.org/2000/svg">
  <defs>
    <!-- Dual rounded cutouts: 16:9 Screen (1440x810) + Webcam (420x398) -->
    <mask id="dualCutout">
      <rect width="1920" height="1080" fill="#FFFFFF"/>
      <rect x="20" y="78" width="1440" height="810" rx="16" ry="16" fill="#000000"/>
      <rect x="1480" y="664" width="420" height="398" rx="16" ry="16" fill="#000000"/>
    </mask>
    <!-- Pattern 1: Minimal Gamepads -->
    <pattern id="pat1" width="128" height="108" patternUnits="userSpaceOnUse">
      <g fill="none" stroke="var(--accent)" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
        <path d="M26 36 C26 28 32 24 40 24 L56 24 C64 24 70 28 70 36 L73 48 C74 54 68 58 63 54 L56 48 L40 48 L33 54 C28 58 22 54 23 48 Z"/>
        <path d="M37 33 v8 M33 37 h8"/>
        <circle cx="57" cy="34" r="1.5" fill="var(--accent)"/>
        <circle cx="62" cy="39" r="1.5" fill="var(--accent)"/>
      </g>
    </pattern>
    <!-- Pattern 2: Concentric Circles & Dots -->
    <pattern id="pat2" width="112" height="112" patternUnits="userSpaceOnUse">
      <g fill="none" stroke="var(--accent)" stroke-width="1.8">
        <circle cx="32" cy="32" r="16"/>
        <circle cx="32" cy="32" r="7" opacity="0.6"/>
        <circle cx="84" cy="80" r="10" opacity="0.8"/>
        <circle cx="84" cy="80" r="3" fill="var(--accent)"/>
      </g>
    </pattern>
    <!-- Pattern 3: Swiss Crosses & Diamonds -->
    <pattern id="pat3" width="96" height="96" patternUnits="userSpaceOnUse">
      <g fill="none" stroke="var(--accent)" stroke-width="2" stroke-linecap="round">
        <path d="M24 18 v12 M18 24 h12"/>
        <rect x="64" y="60" width="12" height="12" transform="rotate(45 70 66)" opacity="0.75"/>
      </g>
    </pattern>
    <!-- Pattern 4: 4-Point Sparkle Stars -->
    <pattern id="pat4" width="116" height="104" patternUnits="userSpaceOnUse">
      <g fill="var(--accent)">
        <path d="M32 16 Q32 30 46 30 Q32 30 32 44 Q32 30 18 30 Q32 30 32 16 Z"/>
        <path d="M88 64 Q88 73 97 73 Q88 73 88 82 Q88 73 79 73 Q88 73 88 64 Z" opacity="0.7"/>
        <circle cx="76" cy="24" r="2.2" opacity="0.55"/>
      </g>
    </pattern>
    <!-- Pattern 5: Pixel Fish -->
    <pattern id="pat5" width="128" height="96" patternUnits="userSpaceOnUse">
      <g fill="var(--accent)" shape-rendering="crispEdges">
        <rect x="20" y="24" width="4" height="4"/><rect x="24" y="28" width="4" height="4"/><rect x="20" y="32" width="4" height="4"/>
        <rect x="28" y="24" width="12" height="12"/><rect x="32" y="20" width="8" height="4"/><rect x="32" y="36" width="8" height="4"/><rect x="40" y="28" width="4" height="4"/>
        <rect x="84" y="68" width="3" height="3"/><rect x="87" y="71" width="3" height="3"/><rect x="84" y="74" width="3" height="3"/>
        <rect x="90" y="68" width="10" height="9"/><rect x="93" y="65" width="6" height="3"/><rect x="100" y="71" width="3" height="3"/>
      </g>
    </pattern>
  </defs>
  <g mask="url(#dualCutout)">
    <rect width="1920" height="1080" fill="var(--scene-bg)"/>
    <image id="customBgImg" x="0" y="0" width="1920" height="1080" preserveAspectRatio="xMidYMid slice" opacity="0" href=""/>
    <rect id="patRect" width="1920" height="1080" fill="url(#pat1)" opacity="0.14"/>
  </g>
</svg>

<div id="topBar" class="panel">
  <span id="nickLbl">UBIQUE STUDIO</span>
  <span class="liveDot">В ЭФИРЕ</span>
</div>
<div id="screenFrame" class="panel"></div>
<div id="bottomBar" class="panel">
  <div id="socialsCol"></div>
  <div id="adsRow">
    <div id="adSlot1" class="adCell"></div>
    <div id="adSlot2" class="adCell"></div>
    <div id="adSlot3" class="adCell"></div>
  </div>
</div>
<div id="chatPanel" class="panel">
  <div id="chatHdr"><span>💬 ЧАТ</span><span id="chatSt" style="font-size:11px;color:#94A3B8;">LIVE</span></div>
  <div id="chatList"></div>
</div>
<div id="camFrame" class="panel"></div>

<script>
)REACT";
    static const char kReact2[] = R"REACT(
const patRect = document.getElementById('patRect');
const customBgImg = document.getElementById('customBgImg');
const nickLbl = document.getElementById('nickLbl');
const socialsCol = document.getElementById('socialsCol');
const adEls = [document.getElementById('adSlot1'), document.getElementById('adSlot2'), document.getElementById('adSlot3')];
const chatList = document.getElementById('chatList');
const chatSt = document.getElementById('chatSt');

let cfg = { reactBgHex: '#0D1017', reactAccentHex: '#38BDF8', hasBgImage: false, bgImageVer: 0, reactBgOpacityPct: 40, reactPattern: 1, reactPatternSpeed: 1.0, reactPatternOpacityPct: 14, reactShowSocials: true };
let curBgVer = -1;
let adVers = [-1, -1, -1];
let patX = 0, patY = 0;

function applyCfg(d) {
  cfg = Object.assign(cfg, d);
  if (d.reactBgHex) document.documentElement.style.setProperty('--scene-bg', d.reactBgHex);
  if (d.reactPanelBgHex) document.documentElement.style.setProperty('--panel-bg', d.reactPanelBgHex);
  if (d.reactAccentHex) document.documentElement.style.setProperty('--accent', d.reactAccentHex);
  if (typeof d.reactFont === 'string') {
    const f = d.reactFont.trim();
    const map = {
      'UbiqueUnbounded': "'UbiqueUnbounded', 'Unbounded', sans-serif",
      'UbiqueRussoOne': "'UbiqueRussoOne', 'Russo One', sans-serif",
      'UbiqueBalsamiq': "'UbiqueBalsamiq', 'Balsamiq Sans', cursive, sans-serif",
      'UbiqueDelaGothic': "'UbiqueDelaGothic', 'Dela Gothic One', sans-serif"
    };
    document.documentElement.style.setProperty('--ui-font', map[f] || "'UbiqueInter', 'Inter', 'Segoe UI', sans-serif");
  }
  if (d.nick) nickLbl.textContent = d.nick.toUpperCase();

  if (d.hasBgImage) {
    if (curBgVer !== d.bgImageVer) {
      curBgVer = d.bgImageVer;
      customBgImg.setAttribute('href', `/scenes/bg/react?v=${d.bgImageVer}`);
    }
    customBgImg.setAttribute('opacity', Math.max(0, Math.min(1, (d.reactBgOpacityPct ?? 40) / 100)).toFixed(3));
  } else {
    customBgImg.setAttribute('opacity', '0');
  }

  const pIdx = Math.max(0, Math.min(5, d.reactPattern ?? 1));
  if (pIdx === 0) {
    patRect.setAttribute('opacity', '0');
  } else {
    patRect.setAttribute('fill', `url(#pat${pIdx})`);
    patRect.setAttribute('opacity', Math.max(0, Math.min(0.6, (d.reactPatternOpacityPct ?? 14) / 100)).toFixed(3));
  }

  // Compact vertical socials column on left
  const items = [];
  if (d.reactShowSocials) {
    if (d.socialTwitch) items.push(['TW', d.socialTwitch]);
    if (d.socialTg) items.push(['TG', d.socialTg]);
    if (d.socialYt) items.push(['YT', d.socialYt]);
    if (d.socialDiscord) items.push(['DS', d.socialDiscord]);
  }
  if (items.length > 0) {
    const esc = s => String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    socialsCol.style.display = 'flex';
    socialsCol.innerHTML = items.map(([k, v]) => `<div class="socLine"><span class="socTag">${k}</span><span>${esc(v)}</span></div>`).join('');
  } else {
    socialsCol.style.display = 'none';
  }

  // 3 Fixed-grid (1/3 each) Ad banner slots with auto-fit frame or cover/crop + live scale/pan
  const adKeys = ['ad1', 'ad2', 'ad3'];
  for (let i = 0; i < 3; i++) {
    const info = d[adKeys[i]];
    const cell = adEls[i];
    if (info && info.exists) {
      cell.style.visibility = 'visible';
      if (adVers[i] !== info.ver) {
        adVers[i] = info.ver;
        const url = `/scenes/bg/${adKeys[i]}?v=${info.ver}`;
        const isVid = (info.ext === 'mp4' || info.ext === 'webm');
        cell.innerHTML = `<div class="adCard">${isVid
          ? `<video class="adMedia" src="${url}" autoplay loop muted playsinline></video>`
          : `<img class="adMedia" src="${url}" alt="">`}</div>`;
      }
      const card = cell.querySelector('.adCard');
      const media = cell.querySelector('.adMedia');
      if (card && media) {
        const fit = Number(info.fitMode || 0);
        const sc = Math.max(50, Math.min(200, Number(info.scalePct ?? 100)));
        const px = Math.max(-100, Math.min(100, Number(info.posX ?? 0)));
        const py = Math.max(-100, Math.min(100, Number(info.posY ?? 0)));
        const rad = Math.max(0, Math.min(28, Number(info.radiusPx ?? 12)));
        const showFr = (info.showFrame !== false);

        card.classList.toggle('fillMode', fit === 1);
        card.classList.toggle('noFrame', !showFr);
        card.style.borderRadius = `${rad}px`;

        if (fit === 0) {
          // Smooth GPU-only scale + pan on the banner card (zero jump at 100%, zero layout reflow)
          media.style.maxHeight = '136px';
          media.style.maxWidth = '100%';
          media.style.objectPosition = '50% 50%';
          media.style.transform = '';
          card.style.transform = `translate(${(px * 0.48).toFixed(1)}px, ${(py * 0.32).toFixed(1)}px) scale(${(sc / 100).toFixed(3)})`;
        } else {
          // Fill entire 1/3 slot with cover crop + smooth GPU pan & zoom inside clipped frame
          card.style.transform = '';
          media.style.maxHeight = '';
          media.style.maxWidth = '';
          media.style.objectPosition = '50% 50%';
          media.style.transform = `translate(${(px * 0.5).toFixed(1)}%, ${(py * 0.5).toFixed(1)}%) scale(${(sc / 100).toFixed(3)})`;
        }
      }
    } else {
      cell.style.visibility = 'hidden';
      if (adVers[i] !== 0) { adVers[i] = 0; cell.innerHTML = ''; }
    }
  }
}

let cfgBusy = false, chatBusy = false;
async function fetchTO(url, ms) {
  const c = new AbortController();
  const id = setTimeout(() => c.abort(), ms);
  try { return await fetch(url, { cache: 'no-store', signal: c.signal }); }
  finally { clearTimeout(id); }
}

async function pollCfg() {
  if (cfgBusy) return;
  cfgBusy = true;
  try {
    const r = await fetchTO('/api/react-config', 3000);
    if (r.ok) applyCfg(await r.json());
  } catch (e) {}
  finally { cfgBusy = false; }
}

let thirdPartyEmotes = {};
let loadedEmotesVer = -1;
let emotesBusy = false;

async function syncEmotes(ver) {
  if (emotesBusy || ver === loadedEmotesVer) return;
  emotesBusy = true;
  try {
    const r = await fetchTO('/api/scene-emotes', 3000);
    if (r.ok) {
      const d = await r.json();
      if (d && d.map && typeof d.map === 'object') {
        thirdPartyEmotes = d.map;
        loadedEmotesVer = d.ver ?? ver;
      }
    }
  } catch (e) {}
  finally { emotesBusy = false; }
}

function escHtml(s) {
  return String(s || '').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');
}

function render3p(seg) {
  let out = '';
  for (const p of seg.split(/(\s+)/)) {
    if (!p) continue;
    const url = Object.prototype.hasOwnProperty.call(thirdPartyEmotes, p) ? thirdPartyEmotes[p] : null;
    out += url
      ? `<img class="emote" src="${escHtml(url)}" alt="${escHtml(p)}" onerror="this.replaceWith(document.createTextNode(this.alt))">`
      : escHtml(p);
  }
  return out;
}

function renderMsgHtml(text, emotesTag) {
  const chars = Array.from(String(text || ''));
  const spans = [];
  if (emotesTag) {
    for (const grp of String(emotesTag).split('/')) {
      const c = grp.indexOf(':');
      if (c <= 0) continue;
      const eid = grp.slice(0, c);
      for (const rng of grp.slice(c + 1).split(',')) {
        const d = rng.indexOf('-');
        if (d <= 0) continue;
        const s = parseInt(rng.slice(0, d), 10), e = parseInt(rng.slice(d + 1), 10);
        if (!isNaN(s) && !isNaN(e) && s >= 0 && e >= s && e < chars.length) spans.push({ s, e, eid });
      }
    }
    spans.sort((a, b) => a.s - b.s);
  }
  let html = '', cur = 0;
  for (const sp of spans) {
    if (sp.s < cur) continue;
    if (sp.s > cur) html += render3p(chars.slice(cur, sp.s).join(''));
    const code = chars.slice(sp.s, sp.e + 1).join('');
    const url = `https://static-cdn.jtvnw.net/emoticons/v2/${encodeURIComponent(sp.eid)}/default/dark/2.0`;
    html += `<img class="emote" src="${url}" alt="${escHtml(code)}" onerror="this.replaceWith(document.createTextNode(this.alt))">`;
    cur = sp.e + 1;
  }
  if (cur < chars.length) html += render3p(chars.slice(cur).join(''));
  return html;
}

let lastChatSig = '';
async function pollChat() {
  if (chatBusy) return;
  chatBusy = true;
  try {
    const r = await fetchTO('/api/scene-chat', 3000);
    if (!r.ok) return;
    const d = await r.json();
    if (d.channel) {
      chatSt.textContent = d.connected ? `● #${d.channel}` : `⟳ #${d.channel}`;
      chatSt.style.color = d.connected ? '#4ADE80' : '#FBBF24';
    }
    if (typeof d.emotesVer === 'number' && d.emotesVer !== loadedEmotesVer) {
      syncEmotes(d.emotesVer);
    }
    if (!Array.isArray(d.messages)) return;
    const slice = d.messages.slice(-14);
    const last = slice.length ? slice[slice.length - 1] : null;
    const sig = `${loadedEmotesVer}|${slice.length}|${last ? (last.id || last.ts || (last.u + ':' + last.t)) : ''}`;
    if (sig === lastChatSig) return;
    lastChatSig = sig;
    chatList.innerHTML = slice.map(m =>
      `<div class="cMsg"><span class="cUser" style="color:${escHtml(m.c || '#38BDF8')}">${escHtml(m.u)}</span><span>${renderMsgHtml(m.t, m.e)}</span></div>`
    ).join('');
  } catch (e) {}
  finally { chatBusy = false; }
}

let lastT = performance.now();
function loop(now) {
  const dt = Math.min(0.05, (now - lastT) / 1000);
  lastT = now;
  const pIdx = cfg.reactPattern ?? 1;
  if (pIdx > 0 && (cfg.reactPatternOpacityPct ?? 14) > 0) {
    const patEl = document.getElementById(`pat${pIdx}`);
    if (patEl) {
      const spd = Math.max(0.2, Math.min(3.0, cfg.reactPatternSpeed ?? 1.0));
      const pw = Number(patEl.getAttribute('width')) || 128;
      const ph = Number(patEl.getAttribute('height')) || 108;
      patX = (patX + dt * 20 * spd) % pw;
      patY = (patY - dt * 12 * spd + ph) % ph;
      patEl.setAttribute('patternTransform', `translate(${patX.toFixed(2)}, ${patY.toFixed(2)})`);
    }
  }
  requestAnimationFrame(loop);
}

pollCfg();
pollChat();
setInterval(pollCfg, 1500);
setInterval(pollChat, 1100);
requestAnimationFrame(loop);
</script>
</body>
</html>)REACT";
    return QByteArray(kReact1) + QByteArray(kReact2);
}

// ============================================================================
//  HTML / CSS / SVG Generator (1920x1080 Self-Contained Local Overlays)
// ============================================================================

static QString buildCommonCss(const SceneConfig &cfg)
{
    QString accent = cfg.accentHex.trimmed();
    if (!accent.startsWith('#') || accent.length() < 4) accent = "#38BDF8";
    QString fontStack = resolveFontStack(cfg);
    double fxOp = std::clamp(cfg.fxOpacityPct, 0, 100) / 100.0;
    int port = UbiqueRemote::getConfig().port;
    if (port < 1024 || port > 65535) port = 7842;

    QString css = buildBundledFontsCss(port) + QString(R"CSS(
:root { --accent: %1; --font: %2; --fx-op: %3; }
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  width: 100vw; height: 100vh; overflow: hidden;
  font-family: var(--font); color: #f8fafc; background: #090b10;
  user-select: none;
}
.stage { position: relative; width: 100%; height: 100%; overflow: hidden; }
.bg, .cbg, .scrim, .fx, .ui { position: absolute; inset: 0; }
.bg { z-index: 0; }
.cbg { z-index: 1; width: 100%; height: 100%; object-fit: cover; }
.scrim { z-index: 2; background: linear-gradient(135deg, rgba(6,8,14,0.58) 0%, rgba(6,8,14,0.38) 55%, rgba(6,8,14,0.62) 100%); }
.fx { z-index: 3; opacity: var(--fx-op); pointer-events: none; }
#fxC { position: absolute; inset: 0; width: 100%; height: 100%; z-index: 3; opacity: var(--fx-op); pointer-events: none; }
.ui { z-index: 4; display: flex; flex-direction: column; justify-content: space-between; padding: 54px 76px; }
@keyframes floatA { 0%,100%{transform:translate(0,0) scale(1)} 50%{transform:translate(3%,-4%) scale(1.06)} }
@keyframes floatB { 0%,100%{transform:translate(0,0) scale(1)} 50%{transform:translate(-4%,3%) scale(1.08)} }
@keyframes pulseDot { 0%,100%{opacity:1;transform:scale(1)} 50%{opacity:.4;transform:scale(.82)} }
@keyframes scanMove { 0%{transform:translateY(-100%)} 100%{transform:translateY(1100%)} }
@keyframes gridDrift { 0%{background-position:0 0} 100%{background-position:56px 56px} }
@keyframes shimmer { 0%{background-position:0% 50%} 50%{background-position:100% 50%} 100%{background-position:0% 50%} }
.top-bar { display:flex; align-items:center; justify-content:space-between; font-size:20px; font-weight:700; letter-spacing:2.4px; text-transform:uppercase; color:rgba(255,255,255,.84); }
.pill { display:inline-flex; align-items:center; gap:12px; padding:10px 22px; border-radius:999px; background:rgba(10,14,22,.52); border:1px solid rgba(255,255,255,.16); backdrop-filter:blur(10px); }
.pill .dot { width:11px; height:11px; border-radius:50%; background:var(--accent); box-shadow:0 0 14px var(--accent); animation:pulseDot 1.6s ease-in-out infinite; }
.hero { margin:auto 0; display:flex; flex-direction:column; align-items:flex-start; gap:18px; max-width:86%; min-width:0; }
.eyebrow { font-size:22px; font-weight:800; letter-spacing:4.5px; text-transform:uppercase; color:var(--accent); text-shadow:0 4px 18px rgba(0,0,0,.55); max-width:100%; overflow-wrap:break-word; }
.title { font-size:clamp(54px, 5.4vw, 108px); font-weight:900; line-height:1.05; letter-spacing:-1.5px; color:#fff; text-shadow:0 12px 36px rgba(0,0,0,.6); max-width:100%; overflow-wrap:break-word; word-break:break-word; }
.sub { font-size:clamp(22px, 1.75vw, 32px); line-height:1.38; color:rgba(241,245,249,.9); font-weight:500; text-shadow:0 4px 18px rgba(0,0,0,.55); max-width:100%; overflow-wrap:break-word; word-break:break-word; display:-webkit-box; -webkit-line-clamp:3; -webkit-box-orient:vertical; overflow:hidden; }
.timer-box { margin-top:16px; display:inline-flex; align-items:center; justify-content:flex-start; gap:20px; width:470px; padding:18px 34px; border-radius:20px; background:rgba(10,14,22,.56); border:1px solid rgba(255,255,255,.16); backdrop-filter:blur(14px); }
.timer-val { display:inline-block; width:212px; text-align:left; font-size:68px; font-weight:800; font-variant-numeric:tabular-nums; letter-spacing:3px; color:#fff; }
.timer-lbl { font-size:19px; color:rgba(255,255,255,.68); text-transform:uppercase; letter-spacing:2.5px; white-space:nowrap; }
.bottom-bar { display:flex; align-items:center; justify-content:space-between; gap:18px; }
.socials { display:flex; gap:14px; flex-wrap:wrap; }
.soc { display:inline-flex; align-items:center; gap:10px; padding:10px 20px; border-radius:999px; background:rgba(10,14,22,.54); border:1px solid rgba(255,255,255,.16); font-size:20px; font-weight:700; color:#f1f5f9; backdrop-filter:blur(8px); }
.soc span { color:var(--accent); font-weight:800; }
.wm { font-size:18px; font-weight:800; letter-spacing:3.2px; color:rgba(255,255,255,.45); text-transform:uppercase; }
)CSS").arg(accent, fontStack, QString::number(fxOp, 'f', 2));

    if (cfg.style == 0) {
        css += R"CSS(
.bg { background: radial-gradient(circle at 20% 20%, color-mix(in srgb, var(--accent) 18%, #090b10), #090b10 62%); }
.grid { position:absolute; inset:0; background-image:linear-gradient(rgba(255,255,255,.035) 1px,transparent 1px),linear-gradient(90deg,rgba(255,255,255,.035) 1px,transparent 1px); background-size:56px 56px; animation:gridDrift 14s linear infinite; }
.orb1 { position:absolute; width:820px; height:820px; border-radius:50%; left:-180px; top:-200px; background:radial-gradient(circle, color-mix(in srgb, var(--accent) 34%, transparent), transparent 68%); filter:blur(32px); animation:floatA 9s ease-in-out infinite; }
.orb2 { position:absolute; width:760px; height:760px; border-radius:50%; right:-150px; bottom:-240px; background:radial-gradient(circle, color-mix(in srgb, var(--accent) 22%, transparent), transparent 70%); filter:blur(36px); animation:floatB 11s ease-in-out infinite; }
)CSS";
    } else if (cfg.style == 1) {
        css += R"CSS(
.bg { background: linear-gradient(135deg, #070a0e 0%, #0d1219 55%, #07090d 100%); }
.grid { position:absolute; inset:0; background-image:repeating-linear-gradient(0deg,rgba(255,255,255,.025) 0 1px,transparent 1px 4px),linear-gradient(90deg, color-mix(in srgb, var(--accent) 9%, transparent) 1px, transparent 1px); background-size:100% 4px, 72px 72px; }
.scan { position:absolute; left:0; right:0; height:10%; background:linear-gradient(180deg,transparent,color-mix(in srgb, var(--accent) 18%, transparent),transparent); animation:scanMove 6s linear infinite; }
.hc { position:absolute; width:44px; height:44px; border-color:var(--accent); border-style:solid; opacity:.88; }
.tl{top:34px;left:34px;border-width:3px 0 0 3px} .tr{top:34px;right:34px;border-width:3px 3px 0 0}
.bl{bottom:34px;left:34px;border-width:0 0 3px 3px} .br{bottom:34px;right:34px;border-width:0 3px 3px 0}
.pill, .soc { border-radius:4px; border-color:color-mix(in srgb, var(--accent) 45%, rgba(255,255,255,.14)); }
.title { text-transform:uppercase; letter-spacing:3px; font-size:96px; }
.timer-box { border-radius:4px; border-left:5px solid var(--accent); background:rgba(0,0,0,.58); }
)CSS";
    } else if (cfg.style == 2) {
        css += R"CSS(
.bg { background: linear-gradient(135deg, #1b162a 0%, #241b35 45%, #1d1a2c 100%); }
.orb1 { position:absolute; width:1050px; height:1050px; border-radius:50%; left:-220px; top:-240px; background:radial-gradient(circle, color-mix(in srgb, var(--accent) 44%, #f472b6 30%), transparent 68%); filter:blur(48px); animation:floatA 10s ease-in-out infinite; }
.orb2 { position:absolute; width:960px; height:960px; border-radius:50%; right:-200px; bottom:-280px; background:radial-gradient(circle, rgba(251,191,36,.28), transparent 68%); filter:blur(52px); animation:floatB 12s ease-in-out infinite; }
.dots { position:absolute; inset:0; background-image:radial-gradient(rgba(255,255,255,.09) 1.5px, transparent 1.5px); background-size:34px 34px; }
.hero { align-items:center; text-align:center; margin:auto; }
.timer-box { border-radius:999px; justify-content:center; padding:18px 34px; background:rgba(15,18,30,.52); }
.timer-val { text-align:center; }
)CSS";
    } else {
        css += R"CSS(
.bg { background: radial-gradient(ellipse at 50% 0%, color-mix(in srgb, var(--accent) 34%, #0c061d), #070412 72%); }
.orb1 { position:absolute; width:1240px; height:520px; left:340px; bottom:-200px; background:radial-gradient(ellipse, color-mix(in srgb, var(--accent) 48%, #06b6d4 30%), transparent 70%); filter:blur(48px); animation:floatA 7s ease-in-out infinite; }
.nframe { position:absolute; inset:32px; border-radius:24px; padding:3px; background:linear-gradient(120deg, var(--accent), #38bdf8, #f472b6, var(--accent)); background-size:260% 260%; animation:shimmer 6s ease infinite; -webkit-mask:linear-gradient(#000 0 0) content-box, linear-gradient(#000 0 0); -webkit-mask-composite:xor; mask-composite:exclude; opacity:.75; }
.hero { align-items:center; text-align:center; margin:auto; }
.timer-box { justify-content:center; }
.timer-val { text-align:center; }
)CSS";
    }

    if (cfg.fontPreset == 1 || cfg.fontPreset == 4) {
        css += "\n.title { letter-spacing: 0px; }\n";
    }

    if (!cfg.animateBg) {
        css += "\n* { animation-play-state: paused !important; }\n";
    }
    return css;
}

static QString buildCustomBgHtml(const QString &filePath, const QString &slot, bool servedViaHttp)
{
    QString p = filePath.trimmed();
    if (p.isEmpty() || !QFile::exists(p)) return QString();

    QString ext = QFileInfo(p).suffix().toLower();
    bool isVideo = (ext == "mp4" || ext == "webm" || ext == "mov" || ext == "mkv");

    const qint64 stamp = QDateTime::currentMSecsSinceEpoch();
    QString srcUrl;
    if (servedViaHttp) {
        srcUrl = QString("/scenes/bg/%1?v=%2").arg(slot).arg(stamp);
    } else {
        QString norm = QDir::fromNativeSeparators(p);
        srcUrl = QString("http://absolute/%1?v=%2")
                     .arg(QString::fromUtf8(QUrl::toPercentEncoding(norm, "/:")))
                     .arg(stamp);
    }

    if (isVideo) {
        return QString("<video class='cbg' src='%1' autoplay loop muted playsinline></video><div class='scrim'></div>").arg(srcUrl);
    }
    return QString("<img class='cbg' src='%1' alt='' /><div class='scrim'></div>").arg(srcUrl);
}

static QString buildFxHtml(const SceneConfig &cfg, bool /*hasCustomBg*/)
{
    if (cfg.style == 0) return "<div class='orb1'></div><div class='orb2'></div><div class='grid'></div>";
    if (cfg.style == 1) return "<div class='grid'></div><div class='scan'></div><div class='hc tl'></div><div class='hc tr'></div><div class='hc bl'></div><div class='hc br'></div>";
    if (cfg.style == 2) return "<div class='orb1'></div><div class='orb2'></div><div class='dots'></div>";
    return "<div class='orb1'></div><div class='nframe'></div>";
}

static QString buildSocialsHtml(const SceneConfig &cfg)
{
    if (!cfg.showSocials) return "<div class='socials'></div>";
    QString out = "<div class='socials'>";
    if (!cfg.socialTwitch.trimmed().isEmpty())
        out += QString("<div class='soc'><span>TW</span>%1</div>").arg(escHtml(cfg.socialTwitch.trimmed()));
    if (!cfg.socialTg.trimmed().isEmpty())
        out += QString("<div class='soc'><span>TG</span>%1</div>").arg(escHtml(cfg.socialTg.trimmed()));
    if (!cfg.socialYt.trimmed().isEmpty())
        out += QString("<div class='soc'><span>YT</span>%1</div>").arg(escHtml(cfg.socialYt.trimmed()));
    if (!cfg.socialDiscord.trimmed().isEmpty())
        out += QString("<div class='soc'><span>DC</span>%1</div>").arg(escHtml(cfg.socialDiscord.trimmed()));
    out += "</div>";
    return out;
}

static bool writeUtf8File(const QString &path, const QString &content, QString &errOut)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        errOut = "Не удалось записать файл: " + path;
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    ts << content;
    f.close();
    return true;
}

static QString buildFxCanvasHtml(const SceneConfig &cfg)
{
    if (cfg.fxEffect <= 0 || cfg.fxOpacityPct <= 0) return QString();
    QString accent = cfg.accentHex.trimmed();
    if (!accent.startsWith('#') || accent.length() < 4) accent = "#38BDF8";

    // Lightweight 30 FPS canvas FX layer (dpr=1, <= 28 particles)
    return QString(R"FX(<canvas id="fxC"></canvas><script>
(function(){
  const c = document.getElementById('fxC'); if(!c) return;
  const x = c.getContext('2d');
  const W = c.width = 1920, H = c.height = 1080;
  const mode = %1, anim = %2, acc = '%3';
  const N = mode===1 ? 30 : (mode===5 ? 26 : 24);
  const pts = [];
  for(let i=0;i<N;i++) pts.push({
    x: Math.random()*W, y: Math.random()*H,
    vx: (Math.random()-0.5)*(mode===4?1.2:0.9),
    vy: mode===1 ? -(1.8+Math.random()*3.0) : (mode===4||mode===5 ? (1.4+Math.random()*2.6) : -(0.7+Math.random()*1.5)),
    s: mode===2 ? (22+Math.random()*26) : (mode===3 ? (16+Math.random()*22) : (mode===1 ? (10+Math.random()*28) : (4+Math.random()*10))),
    a: 0.25+Math.random()*0.65, ph: Math.random()*6.28, rot: (Math.random()-0.5)*0.5
  });
  function drawSkull(cx,cy,sz,rot,al){
    x.save(); x.translate(cx,cy); x.rotate(rot); x.scale(sz/100, sz/100); x.globalAlpha = al;
    x.fillStyle = '#f8fafc';
    x.beginPath(); x.arc(0,-6,34,0,6.283); x.fill();
    x.fillStyle = '#090b10';
    x.beginPath(); x.arc(-12,-4,9,0,6.283); x.arc(12,-4,8,0,6.283); x.fill();
    x.beginPath(); x.moveTo(0,8); x.lineTo(5,18); x.lineTo(-5,18); x.closePath(); x.fill();
    x.restore();
  }
  function drawHeart(cx,cy,sz,rot,al){
    x.save(); x.translate(cx,cy); x.rotate(rot); x.globalAlpha = al; x.fillStyle = acc;
    x.beginPath(); x.moveTo(0, sz*0.3);
    x.bezierCurveTo(-sz, -sz*0.35, -sz*0.5, -sz, 0, -sz*0.35);
    x.bezierCurveTo(sz*0.5, -sz, sz, -sz*0.35, 0, sz*0.3);
    x.fill(); x.restore();
  }
  let last = 0;
  function step(ts){
    if(anim && ts - last < 33){ requestAnimationFrame(step); return; }
    last = ts;
    x.clearRect(0,0,W,H);
    if(mode===1){
      const g = x.createLinearGradient(0,H,0,H-340);
      g.addColorStop(0,'rgba(255,90,20,0.58)'); g.addColorStop(0.5,'rgba(255,150,30,0.22)'); g.addColorStop(1,'rgba(255,90,20,0)');
      x.fillStyle = g; x.fillRect(0,H-340,W,340);
    }
    for(const p of pts){
      if(anim){
        p.x += p.vx + Math.sin(ts*0.001 + p.ph)*0.45;
        p.y += p.vy;
        if(p.y < -60){ p.y = H + 40; p.x = Math.random()*W; }
        if(p.y > H + 60){ p.y = -40; p.x = Math.random()*W; }
        if(p.x < -60) p.x = W + 40; if(p.x > W + 60) p.x = -40;
      }
      if(mode===1){
        const fy = H - ((H - p.y) % 420);
        const fade = Math.max(0, 1 - (H - fy)/420);
        const rg = x.createRadialGradient(p.x,fy,1,p.x,fy,p.s*1.6);
        rg.addColorStop(0,`rgba(255,220,110,${fade*0.85})`);
        rg.addColorStop(0.5,`rgba(255,95,20,${fade*0.45})`);
        rg.addColorStop(1,'rgba(255,60,0,0)');
        x.fillStyle = rg; x.beginPath(); x.arc(p.x,fy,p.s*1.6,0,6.283); x.fill();
      } else if(mode===2){
        drawSkull(p.x, p.y, p.s, p.rot + Math.sin(ts*0.0008+p.ph)*0.18, p.a*0.55);
      } else if(mode===3){
        drawHeart(p.x, p.y, p.s, p.rot + Math.sin(ts*0.001+p.ph)*0.2, p.a*0.75);
      } else if(mode===4){
        const rg = x.createRadialGradient(p.x,p.y,0,p.x,p.y,p.s);
        rg.addColorStop(0,`rgba(255,255,255,${p.a*0.85})`); rg.addColorStop(1,'rgba(255,255,255,0)');
        x.fillStyle = rg; x.beginPath(); x.arc(p.x,p.y,p.s,0,6.283); x.fill();
      } else if(mode===5){
        const g = x.createLinearGradient(p.x,p.y-70,p.x,p.y);
        g.addColorStop(0,'rgba(0,0,0,0)'); g.addColorStop(1, acc);
        x.strokeStyle = g; x.globalAlpha = p.a*0.75; x.lineWidth = 2.5;
        x.beginPath(); x.moveTo(p.x,p.y-70); x.lineTo(p.x,p.y); x.stroke(); x.globalAlpha = 1;
      } else if(mode===6){
        const tw = 0.35 + 0.65*Math.abs(Math.sin(ts*0.002 + p.ph));
        x.fillStyle = '#ffffff'; x.globalAlpha = p.a*tw;
        x.beginPath(); x.arc(p.x,p.y,p.s*0.35,0,6.283); x.fill(); x.globalAlpha = 1;
      }
    }
    if(anim) requestAnimationFrame(step);
  }
  requestAnimationFrame(step);
})();
</script>)FX").arg(cfg.fxEffect).arg(cfg.animateBg ? "true" : "false", accent);
}

static QString buildBannerPage(const SceneConfig &cfg, const QString &slot,
                               const QString &bgPath, const QString &badgeText,
                               const QString &mainTitle, const QString &subText,
                               bool withTimer)
{
    QString nick = escHtml(cfg.nick.trimmed().isEmpty() ? "UBIQUE" : cfg.nick.trimmed());
    QString customBg = buildCustomBgHtml(bgPath, slot, false);
    QString timerHtml;
    QString timerJs;
    if (withTimer && cfg.timerMinutes > 0) {
        int totalSec = std::clamp(cfg.timerMinutes, 1, 60) * 60;
        timerHtml = QString("<div class='timer-box'><span class='timer-val' id='tm'>%1:00</span><span class='timer-lbl'>до начала</span></div>")
                        .arg(cfg.timerMinutes, 2, 10, QChar('0'));
        timerJs = QString(R"JS(
<script>
let s = %1;
const el = document.getElementById('tm');
setInterval(() => {
  if (s > 0) s--;
  const m = String(Math.floor(s / 60)).padStart(2, '0');
  const r = String(s % 60).padStart(2, '0');
  if (el) el.textContent = m + ':' + r;
}, 1000);
</script>)JS").arg(totalSec);
    }

    QString html = QString::fromUtf8(R"HTML(<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8"><style>@@CSS@@</style></head>
<body><div class="stage"><div class="bg"></div>@@CUSTOM_BG@@<div class="fx">@@FX_HTML@@</div>@@FX_CANVAS@@
<div class="ui">
  <div class="top-bar"><div class="pill"><span class="dot"></span>@@BADGE@@</div><div>@@NICK@@</div></div>
  <div class="hero">
    <div class="eyebrow">@@NICK@@</div>
    <div class="title">@@TITLE@@</div>
    <div class="sub">@@SUB@@</div>
    @@TIMER_HTML@@
  </div>
  <div class="bottom-bar">@@SOCIALS@@<div class="wm">UBIQUE STUDIO</div></div>
</div></div>@@TIMER_JS@@</body></html>)HTML");
    html.replace("@@CSS@@", buildCommonCss(cfg));
    html.replace("@@CUSTOM_BG@@", customBg);
    html.replace("@@FX_HTML@@", buildFxHtml(cfg, !customBg.isEmpty()));
    html.replace("@@FX_CANVAS@@", buildFxCanvasHtml(cfg));
    html.replace("@@BADGE@@", escHtml(badgeText));
    html.replace("@@NICK@@", nick);
    html.replace("@@TITLE@@", escHtml(mainTitle));
    html.replace("@@SUB@@", escHtml(subText));
    html.replace("@@TIMER_HTML@@", timerHtml);
    html.replace("@@SOCIALS@@", buildSocialsHtml(cfg));
    html.replace("@@TIMER_JS@@", timerJs);
    return html;
}

static QString buildChattingPage(const SceneConfig &cfg)
{
    QString nick = escHtml(cfg.nick.trimmed().isEmpty() ? "UBIQUE" : cfg.nick.trimmed());
    QString badge = (cfg.style == 1) ? "LIVE // COMMS ACTIVE" : "В ЭФИРЕ · ОБЩЕНИЕ";
    QString customBg = buildCustomBgHtml(cfg.bgChatting, "chatting", true);

    QString chatRadius = (cfg.style == 1) ? "6px" : (cfg.style == 2 ? "28px" : "20px");
    QString extraCss = QString(R"CSS(
.chat-wrap {
  position: absolute; top: 132px; right: 76px; bottom: 124px; width: 510px;
  border-radius: %1; padding: 26px 26px 22px;
  background: rgba(10, 14, 22, 0.64); border: 1px solid rgba(255,255,255,0.14);
  backdrop-filter: blur(14px); display: flex; flex-direction: column; gap: 14px; overflow: hidden;
}
.chat-hdr { font-size: 18px; font-weight: 800; letter-spacing: 2.5px; text-transform: uppercase; color: var(--accent); display:flex; justify-content:space-between; align-items:center; }
.chat-list { flex: 1; display: flex; flex-direction: column; justify-content: flex-end; gap: 12px; overflow: hidden; min-height: 0; }
.cmsg { flex-shrink: 0; font-size: 22px; line-height: 1.38; color: rgba(241,245,249,0.95); overflow-wrap: anywhere; word-break: break-word; }
.cmsg b { margin-right: 8px; font-weight: 800; }
.emote { display: inline-block; height: 28px; width: auto; vertical-align: middle; margin: -4px 2px; object-fit: contain; }
.chat-empty { color: rgba(148,163,184,0.78); font-size: 20px; line-height: 1.5; }
)CSS").arg(chatRadius);

    QString chatScript;
    if (cfg.customChatUrl.trimmed().isEmpty()) {
        // Same-origin /api/chat when served from http://127.0.0.1:<port>/scenes/chatting.html
        chatScript = R"JS(
<script>
const list = document.getElementById('chatList');
const st = document.getElementById('chatSt');
let emMap = {}, emVer = -1, busy = false;
function esc(s){ return String(s||'').replace(/[&<>"]/g, c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); }
async function syncEm(v){
  try {
    const r = await fetch('/api/scene-emotes', { cache: 'no-store' });
    if (r.ok) { const d = await r.json(); if (d && d.map) { emMap = d.map; emVer = d.ver ?? v; } }
  } catch(e) {}
}
function r3p(seg){
  let o = '';
  for (const p of seg.split(/(\s+)/)) {
    if (!p) continue;
    const u = Object.prototype.hasOwnProperty.call(emMap, p) ? emMap[p] : null;
    o += u ? `<img class="emote" src="${esc(u)}" alt="${esc(p)}" onerror="this.replaceWith(document.createTextNode(this.alt))">` : esc(p);
  }
  return o;
}
function rMsg(t, eTag){
  const ch = Array.from(String(t||'')), sp = [];
  if (eTag) {
    for (const g of String(eTag).split('/')) {
      const c = g.indexOf(':'); if (c <= 0) continue;
      const eid = g.slice(0, c);
      for (const rng of g.slice(c+1).split(',')) {
        const d = rng.indexOf('-'); if (d <= 0) continue;
        const s = parseInt(rng.slice(0,d),10), e = parseInt(rng.slice(d+1),10);
        if (!isNaN(s) && !isNaN(e) && s >= 0 && e >= s && e < ch.length) sp.push({s,e,eid});
      }
    }
    sp.sort((a,b)=>a.s-b.s);
  }
  let h = '', cur = 0;
  for (const x of sp) {
    if (x.s < cur) continue;
    if (x.s > cur) h += r3p(ch.slice(cur, x.s).join(''));
    const code = ch.slice(x.s, x.e+1).join('');
    h += `<img class="emote" src="https://static-cdn.jtvnw.net/emoticons/v2/${encodeURIComponent(x.eid)}/default/dark/2.0" alt="${esc(code)}" onerror="this.replaceWith(document.createTextNode(this.alt))">`;
    cur = x.e + 1;
  }
  if (cur < ch.length) h += r3p(ch.slice(cur).join(''));
  return h;
}
let lastSig = '';
async function poll(){
  if (busy) return;
  busy = true;
  try {
    const r = await fetch('/api/scene-chat', { cache: 'no-store' });
    if (!r.ok) return;
    const d = await r.json();
    if (st) st.textContent = d.connected ? ('LIVE · ' + (d.channel || '')) : (d.channel ? 'ПОДКЛЮЧЕНИЕ...' : 'ОЖИДАНИЕ');
    if (typeof d.emotesVer === 'number' && d.emotesVer !== emVer) syncEm(d.emotesVer);
    if (Array.isArray(d.messages) && d.messages.length > 0) {
      const slice = d.messages.slice(-11);
      const last = slice[slice.length - 1];
      const sig = `${emVer}|${slice.length}|${last ? (last.id || last.ts || (last.u + ':' + last.t)) : ''}`;
      if (sig === lastSig) return;
      lastSig = sig;
      list.innerHTML = slice.map(m =>
        `<div class="cmsg"><b style="color:${esc(m.c||'#9146FF')}">${esc(m.u)}:</b>${rMsg(m.t, m.e)}</div>`
      ).join('');
    }
  } catch(e) {}
  finally { busy = false; }
}
poll();
setInterval(poll, 900);
</script>)JS";
    }

    QString chatInner = cfg.customChatUrl.trimmed().isEmpty()
        ? QString("<div class='chat-hdr'><span>Чат стрима</span><span id='chatSt' style='font-size:13px;opacity:.75'>%1</span></div>"
                  "<div class='chat-list' id='chatList'><div class='chat-empty'>Чат подключится автоматически, как только зрители напишут в Twitch.</div></div>")
              .arg(escHtml(cfg.twitchChannel.trimmed()))
        : "<div class='chat-hdr'><span>Чат стрима</span></div>";

    QString html = QString::fromUtf8(R"HTML(<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8"><style>@@CSS@@@@EXTRA_CSS@@</style></head>
<body><div class="stage"><div class="bg"></div>@@CUSTOM_BG@@<div class="fx">@@FX_HTML@@</div>@@FX_CANVAS@@
<div class="ui">
  <div class="top-bar"><div class="pill"><span class="dot"></span>@@BADGE@@</div><div>@@NICK@@</div></div>
  <div class="chat-wrap">@@CHAT_INNER@@</div>
  <div class="bottom-bar">@@SOCIALS@@<div class="wm">UBIQUE STUDIO</div></div>
</div></div>@@CHAT_JS@@</body></html>)HTML");
    html.replace("@@CSS@@", buildCommonCss(cfg));
    html.replace("@@EXTRA_CSS@@", extraCss);
    html.replace("@@CUSTOM_BG@@", customBg);
    html.replace("@@FX_HTML@@", buildFxHtml(cfg, !customBg.isEmpty()));
    html.replace("@@FX_CANVAS@@", buildFxCanvasHtml(cfg));
    html.replace("@@BADGE@@", escHtml(badge));
    html.replace("@@NICK@@", nick);
    html.replace("@@CHAT_INNER@@", chatInner);
    html.replace("@@SOCIALS@@", buildSocialsHtml(cfg));
    html.replace("@@CHAT_JS@@", chatScript);
    return html;
}

bool generateHtmlFiles(const SceneConfig &cfg, QString &errOut)
{
    QString dir = getOutputDir();
    QDir d(dir);

    QString startBadge = (cfg.style == 1) ? "STANDBY // SIGNAL READY" : "СКОРО В ЭФИРЕ";
    QString brbBadge   = (cfg.style == 1) ? "PAUSED // AFK MODE"      : "НЕБОЛЬШОЙ ПЕРЕРЫВ";
    QString endBadge   = (cfg.style == 1) ? "OFFLINE // END SIGNAL"   : "ЭФИР ЗАВЕРШЁН";

    QString tStart = cfg.titleStarting.trimmed().isEmpty() ? "Скоро старт" : cfg.titleStarting.trimmed();
    QString tBrb   = cfg.titleBrb.trimmed().isEmpty() ? "Скоро вернусь" : cfg.titleBrb.trimmed();
    QString tEnd   = cfg.titleEnding.trimmed().isEmpty() ? "Спасибо за стрим!" : cfg.titleEnding.trimmed();

    if (!writeUtf8File(d.filePath("starting.html"),
                       buildBannerPage(cfg, "starting", cfg.bgStarting, startBadge, tStart, cfg.subtitle, true), errOut))
        return false;
    if (!writeUtf8File(d.filePath("brb.html"),
                       buildBannerPage(cfg, "brb", cfg.bgBrb, brbBadge, tBrb, cfg.subtitleBrb, false), errOut))
        return false;
    if (!writeUtf8File(d.filePath("ending.html"),
                       buildBannerPage(cfg, "ending", cfg.bgEnding, endBadge, tEnd, cfg.subtitleEnding, false), errOut))
        return false;
    if (!writeUtf8File(d.filePath("chatting.html"), buildChattingPage(cfg), errOut))
        return false;

    // Ensure local HTTP bridge is running so chatting.html is served same-origin (no CORS/PNA block)
    auto rc = UbiqueRemote::getConfig();
    if (!rc.enabled) {
        rc.enabled = true;
        UbiqueRemote::applyConfig(rc);
    }
    UbiqueHud::setSceneChatChannel(cfg.twitchChannel.trimmed());
    return true;
}

// ============================================================================
//  OBS Source & Real Webcam Enumeration Helpers
// ============================================================================

QList<CamOption> listCameraOptions()
{
    QList<CamOption> out;

    // 1. Existing OBS video sources (excluding scenes & our own helpers)
    struct EnumCtx { QList<CamOption> *list; };
    EnumCtx ctx{&out};
    obs_enum_sources([](void *param, obs_source_t *src) -> bool {
        auto *c = static_cast<EnumCtx *>(param);
        uint32_t flags = obs_source_get_output_flags(src);
        const char *id = obs_source_get_unversioned_id(src);
        if ((flags & OBS_SOURCE_VIDEO) && id &&
            std::strcmp(id, "scene") != 0 &&
            std::strcmp(id, "browser_source") != 0 &&
            std::strcmp(id, "monitor_capture") != 0 &&
            std::strcmp(id, "game_capture") != 0 &&
            std::strcmp(id, "window_capture") != 0 &&
            std::strcmp(id, "image_source") != 0 &&
            std::strcmp(id, "color_source") != 0 &&
            std::strcmp(id, "color_source_v3") != 0 &&
            std::strcmp(id, "text_gdiplus") != 0 &&
            std::strcmp(id, "text_ft2_source") != 0) {
            const char *name = obs_source_get_name(src);
            if (name && *name) {
                QString qn = QString::fromUtf8(name);
                if (!qn.startsWith("[UBIQUE]") || qn == "[UBIQUE] Вебкамера" || qn == "[UBIQUE] PNGTuber") {
                    c->list->append({"🎬 Источник OBS: " + qn, "existing", qn});
                }
            }
        }
        return true;
    }, &ctx);

    // 2. Real physical Windows webcams via OBS dshow_input properties (exact OBS video_device_id!)
    obs_properties_t *props = obs_get_source_properties("dshow_input");
    if (props) {
        obs_property_t *devProp = obs_properties_get(props, "video_device_id");
        if (devProp) {
            size_t cnt = obs_property_list_item_count(devProp);
            for (size_t i = 0; i < cnt; i++) {
                const char *dn = obs_property_list_item_name(devProp, i);
                const char *dv = obs_property_list_item_string(devProp, i);
                if (dn && *dn && dv && *dv) {
                    out.append({"📷 Вебкамера: " + QString::fromUtf8(dn), "dshow", QString::fromUtf8(dv)});
                }
            }
        }
        obs_properties_destroy(props);
    }

    // 3. Explicit PNGTuber mode & None
    out.append({"👾 Режим PNGTuber (аватар)", "pngtuber", ""});
    out.append({"🚫 Не добавлять камеру", "none", ""});
    return out;
}

QStringList listAudioSources()
{
    QStringList out;
    auto cb = [](void *param, obs_source_t *src) -> bool {
        auto *list = static_cast<QStringList *>(param);
        uint32_t flags = obs_source_get_output_flags(src);
        const char *id = obs_source_get_unversioned_id(src);
        if ((flags & OBS_SOURCE_AUDIO) && id &&
            std::strstr(id, "wasapi_input") != nullptr) {
            const char *name = obs_source_get_name(src);
            if (name && *name) list->append(QString::fromUtf8(name));
        }
        return true;
    };
    obs_enum_sources(cb, &out);
    out.removeDuplicates();
    return out;
}

// ============================================================================
//  Native OBS Scene Builder
// ============================================================================

static obs_source_t *findOrCreateBrowser(const QString &name, const QString &localFilePath,
                                         int w, int h, bool shutdownWhenHidden,
                                         const QString &remoteUrl = QString(),
                                         bool rerouteAudio = false)
{
    QByteArray nameUtf8 = name.toUtf8();
    obs_source_t *src = obs_get_source_by_name(nameUtf8.constData());
    obs_data_t *s = obs_data_create();
    if (remoteUrl.isEmpty()) {
        obs_data_set_bool(s, "is_local_file", true);
        obs_data_set_string(s, "local_file", localFilePath.toUtf8().constData());
    } else {
        obs_data_set_bool(s, "is_local_file", false);
        obs_data_set_string(s, "url", remoteUrl.toUtf8().constData());
    }
    obs_data_set_int(s, "width", w);
    obs_data_set_int(s, "height", h);
    obs_data_set_bool(s, "shutdown", shutdownWhenHidden);
    obs_data_set_bool(s, "restart_when_active", true);
    if (rerouteAudio) {
        obs_data_set_bool(s, "reroute_audio", true);
    }

    if (src) {
        obs_source_update(src, s);
        obs_data_release(s);
        return src;
    }
    src = obs_source_create("browser_source", nameUtf8.constData(), s, nullptr);
    obs_data_release(s);
    return src;
}

static void placeBounds(obs_sceneitem_t *item, float x, float y, float w, float h,
                        enum obs_bounds_type bt = OBS_BOUNDS_SCALE_INNER)
{
    if (!item) return;
    struct vec2 pos = {x, y};
    struct vec2 bnd = {w, h};
    struct vec2 one = {1.0f, 1.0f};
    obs_sceneitem_set_rot(item, 0.0f);
    obs_sceneitem_set_scale(item, &one);
    obs_sceneitem_set_pos(item, &pos);
    obs_sceneitem_set_bounds_type(item, bt);
    obs_sceneitem_set_bounds(item, &bnd);
    obs_sceneitem_set_bounds_alignment(item, OBS_ALIGN_CENTER);
    obs_sceneitem_set_bounds_crop(item, false);
}

static bool sceneHasSource(obs_scene_t *scene, const QString &sourceName)
{
    QByteArray target = sourceName.toUtf8();
    struct Check { const char *name; bool found; } chk{target.constData(), false};
    obs_scene_enum_items(scene, [](obs_scene_t *, obs_sceneitem_t *item, void *param) -> bool {
        auto *c = static_cast<Check *>(param);
        obs_source_t *s = obs_sceneitem_get_source(item);
        const char *n = s ? obs_source_get_name(s) : nullptr;
        if (n && std::strcmp(n, c->name) == 0) {
            c->found = true;
            return false;
        }
        return true;
    }, &chk);
    return chk.found;
}

static obs_scene_t *findOrCreateScene(const QString &name, bool &wasCreated)
{
    QByteArray n = name.toUtf8();
    obs_source_t *existing = obs_get_source_by_name(n.constData());
    if (existing) {
        obs_scene_t *sc = obs_scene_from_source(existing);
        if (sc) {
            wasCreated = false;
            return sc;
        }
        obs_source_release(existing);
    }
    wasCreated = true;
    return obs_scene_create(n.constData());
}

static void releaseSceneHandle(obs_scene_t *sc, bool wasCreated)
{
    if (!sc) return;
    if (wasCreated) obs_scene_release(sc);
    else obs_source_release(obs_scene_get_source(sc));
}

static void ensureFilterOnSource(obs_source_t *src, const char *filterId,
                                 const char *filterName, const QByteArray &settingsJson = QByteArray(),
                                 bool forcePngMode = false)
{
    if (!src) return;
    struct HasFilter { const char *id; obs_source_t *found; } hf{filterId, nullptr};
    obs_source_enum_filters(src, [](obs_source_t *, obs_source_t *f, void *p) {
        auto *h = static_cast<HasFilter *>(p);
        const char *fid = obs_source_get_id(f);
        if (fid && std::strcmp(fid, h->id) == 0 && !h->found) h->found = f;
    }, &hf);

    if (!hf.found) {
        obs_data_t *s = !settingsJson.isEmpty()
            ? obs_data_create_from_json(settingsJson.constData())
            : obs_data_create();
        if (!s) s = obs_data_create();
        if (forcePngMode) obs_data_set_int(s, "mode", 1); // MODE_PNGTUBER
        obs_source_t *flt = obs_source_create(filterId, filterName, s, nullptr);
        obs_data_release(s);
        if (flt) {
            obs_source_filter_add(src, flt);
            obs_source_release(flt);
        }
    } else if (forcePngMode) {
        obs_data_t *s = obs_source_get_settings(hf.found);
        if (s) {
            obs_data_set_int(s, "mode", 1);
            obs_source_update(hf.found, s);
            obs_data_release(s);
        }
    }
}

bool createObsScenes(const SceneConfig &cfg, QString &summaryOut)
{
    saveConfig(cfg);
    QString err;
    if (!generateHtmlFiles(cfg, err)) {
        summaryOut = err;
        return false;
    }

    // Snapshot existing camera + UBIQUE CAM filter settings BEFORE any collection switch!
    QByteArray snapCamId;
    QByteArray snapCamSettings;
    QByteArray snapFilterSettings;
    if (cfg.camKind == "existing" && !cfg.camValue.isEmpty()) {
        obs_source_t *ex = obs_get_source_by_name(cfg.camValue.toUtf8().constData());
        if (ex) {
            const char *id = obs_source_get_id(ex);
            if (id) snapCamId = id;
            obs_data_t *s = obs_source_get_settings(ex);
            if (s) {
                const char *j = obs_data_get_json(s);
                if (j) snapCamSettings = j;
                obs_data_release(s);
            }
            obs_source_enum_filters(ex, [](obs_source_t *, obs_source_t *f, void *p) {
                auto *out = static_cast<QByteArray *>(p);
                const char *fid = obs_source_get_id(f);
                if (fid && std::strcmp(fid, "ubique_cam_filter") == 0 && out->isEmpty()) {
                    obs_data_t *fs = obs_source_get_settings(f);
                    if (fs) {
                        const char *fj = obs_data_get_json(fs);
                        if (fj) *out = fj;
                        obs_data_release(fs);
                    }
                }
            }, &snapFilterSettings);
            obs_source_release(ex);
        }
    }

    // Snapshot a valid monitor_id BEFORE switching to a brand-new empty collection
    QString snapMonitorId;
    obs_enum_sources([](void *p, obs_source_t *src) -> bool {
        auto *out = static_cast<QString *>(p);
        const char *id = obs_source_get_unversioned_id(src);
        if (id && std::strcmp(id, "monitor_capture") == 0) {
            obs_data_t *es = obs_source_get_settings(src);
            if (es) {
                const char *mid = obs_data_get_string(es, "monitor_id");
                if (mid && *mid && std::strstr(mid, "DUMMY") == nullptr) {
                    *out = QString::fromUtf8(mid);
                }
                obs_data_release(es);
            }
            if (!out->isEmpty()) return false;
        }
        return true;
    }, &snapMonitorId);
    if (snapMonitorId.isEmpty()) {
        if (obs_properties_t *mp = obs_get_source_properties("monitor_capture")) {
            if (obs_property_t *pMon = obs_properties_get(mp, "monitor_id")) {
                size_t cnt = obs_property_list_item_count(pMon);
                for (size_t i = 0; i < cnt; ++i) {
                    const char *v = obs_property_list_item_string(pMon, i);
                    if (v && *v && std::strstr(v, "DUMMY") == nullptr) {
                        snapMonitorId = QString::fromUtf8(v);
                        break;
                    }
                }
            }
            obs_properties_destroy(mp);
        }
    }

    if (cfg.createNewCollection) {
        obs_frontend_add_scene_collection("UBIQUE Studio");
    }

    obs_video_info ovi{};
    uint32_t baseW = 1920, baseH = 1080;
    if (obs_get_video_info(&ovi) && ovi.base_width >= 640 && ovi.base_height >= 360) {
        baseW = ovi.base_width;
        baseH = ovi.base_height;
    }
    const float W = (float)baseW;
    const float H = (float)baseH;

    // 1. Optional UBIQUE VOICE on chosen mic
    if (!cfg.micSourceName.trimmed().isEmpty()) {
        obs_source_t *mic = obs_get_source_by_name(cfg.micSourceName.toUtf8().constData());
        if (mic) {
            ensureFilterOnSource(mic, "ubique_voice_filter", "UBIQUE VOICE");
            obs_source_release(mic);
        }
    }

    // 2. Shared nested camera scene (only if user didn't choose "none")
    const bool wantCam = (cfg.camKind != "none");
    const QString camSceneName = "[UBIQUE] Камера";
    bool camScNew = false;
    obs_scene_t *camScene = nullptr;
    obs_source_t *camSceneSrc = nullptr;

    if (wantCam) {
        camScene = findOrCreateScene(camSceneName, camScNew);
        camSceneSrc = obs_scene_get_source(camScene);

        if (cfg.camKind == "existing" && !cfg.camValue.isEmpty()) {
            obs_source_t *camSrc = obs_get_source_by_name(cfg.camValue.toUtf8().constData());
            if (!camSrc && !snapCamId.isEmpty()) {
                // Recreate cloned camera inside the new collection!
                obs_data_t *cs = !snapCamSettings.isEmpty()
                    ? obs_data_create_from_json(snapCamSettings.constData())
                    : obs_data_create();
                camSrc = obs_source_create(snapCamId.constData(), cfg.camValue.toUtf8().constData(), cs, nullptr);
                if (cs) obs_data_release(cs);
            }
            if (camSrc) {
                ensureFilterOnSource(camSrc, "ubique_cam_filter", "UBIQUE CAM", snapFilterSettings, false);
                if (!sceneHasSource(camScene, cfg.camValue)) {
                    obs_sceneitem_t *it = obs_scene_add(camScene, camSrc);
                    placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_SCALE_INNER);
                }
                obs_source_release(camSrc);
            }
        } else if (cfg.camKind == "dshow" && !cfg.camValue.isEmpty()) {
            const QString webName = "[UBIQUE] Вебкамера";
            obs_source_t *camSrc = obs_get_source_by_name(webName.toUtf8().constData());
            if (!camSrc) {
                obs_data_t *ds = obs_data_create();
                obs_data_set_string(ds, "video_device_id", cfg.camValue.toUtf8().constData());
                obs_data_set_bool(ds, "deactivate_when_not_showing", false);
                camSrc = obs_source_create("dshow_input", webName.toUtf8().constData(), ds, nullptr);
                obs_data_release(ds);
            }
            if (camSrc) {
                ensureFilterOnSource(camSrc, "ubique_cam_filter", "UBIQUE CAM", QByteArray(), false);
                if (!sceneHasSource(camScene, webName)) {
                    obs_sceneitem_t *it = obs_scene_add(camScene, camSrc);
                    placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_SCALE_INNER);
                }
                obs_source_release(camSrc);
            }
        } else if (cfg.camKind == "pngtuber") {
            const QString pngName = "[UBIQUE] PNGTuber";
            obs_source_t *ph = obs_get_source_by_name(pngName.toUtf8().constData());
            if (!ph) {
                obs_data_t *cs = obs_data_create();
                obs_data_set_int(cs, "color", 0x00000000);
                obs_data_set_int(cs, "width", 1280);
                obs_data_set_int(cs, "height", 720);
                ph = obs_source_create("color_source_v3", pngName.toUtf8().constData(), cs, nullptr);
                obs_data_release(cs);
            }
            if (ph) {
                ensureFilterOnSource(ph, "ubique_cam_filter", "UBIQUE CAM", QByteArray(), true);
                if (!sceneHasSource(camScene, pngName)) {
                    obs_sceneitem_t *it = obs_scene_add(camScene, ph);
                    placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_SCALE_INNER);
                }
                obs_source_release(ph);
            }
        }
    }

    QDir outDir(getOutputDir());
    int port = UbiqueRemote::getConfig().port;
    if (port < 1024 || port > 65535) port = 7842;
    int createdCount = 0;

    // Corner camera geometry for Game / Desktop scenes
    const float camW = W * 0.23f;
    const float camH = camW * (9.0f / 16.0f);
    const float pad = W * 0.02f;
    float camX = pad, camY = H - camH - pad;
    if (cfg.camCorner == 1)      { camX = W - camW - pad; camY = H - camH - pad; }
    else if (cfg.camCorner == 2) { camX = pad;            camY = pad; }
    else if (cfg.camCorner == 3) { camX = W - camW - pad; camY = pad; }

    auto addBannerScene = [&](const QString &scName, const QString &srcName, const QString &file) {
        bool isNew = false;
        obs_scene_t *sc = findOrCreateScene(scName, isNew);
        if (isNew) createdCount++;
        // Always render HTML at 1920x1080 and scale cleanly on GPU to any canvas (720p/1080p/1440p/4K)
        obs_source_t *br = findOrCreateBrowser(srcName, outDir.filePath(file), 1920, 1080, true);
        if (br) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, srcName.toUtf8().constData());
            if (!it) it = obs_scene_add(sc, br);
            if (it) placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_STRETCH);
            obs_source_release(br);
        }
        releaseSceneHandle(sc, isNew);
    };

    if (cfg.scStarting) addBannerScene("Скоро старт", "[UBIQUE] Фон · Старт", "starting.html");

    if (cfg.scChatting) {
        bool isNew = false;
        obs_scene_t *sc = findOrCreateScene("Общение", isNew);
        if (isNew) createdCount++;
        // Served via localhost HTTP at fixed 1920x1080, scaled cleanly on GPU to W x H
        QString chatPageUrl = QString("http://127.0.0.1:%1/scenes/chatting.html").arg(port);
        obs_source_t *bg = findOrCreateBrowser("[UBIQUE] Фон · Общение", QString(), 1920, 1080, true, chatPageUrl);
        if (bg) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, "[UBIQUE] Фон · Общение");
            if (!it) it = obs_scene_add(sc, bg);
            if (it) placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_STRETCH);
            obs_source_release(bg);
        }
        if (wantCam && camSceneSrc && !sceneHasSource(sc, camSceneName)) {
            obs_sceneitem_t *it = obs_scene_add(sc, camSceneSrc);
            placeBounds(it, W * (76.0f / 1920.0f), H * (132.0f / 1080.0f),
                        W * (1210.0f / 1920.0f), H * (681.0f / 1080.0f), OBS_BOUNDS_SCALE_INNER);
        }
        if (!cfg.customChatUrl.trimmed().isEmpty()) {
            const QString cName = "[UBIQUE] Виджет чата";
            obs_source_t *cw = findOrCreateBrowser(cName, QString(), 460, 740, true, cfg.customChatUrl.trimmed());
            if (cw) {
                if (!sceneHasSource(sc, cName)) {
                    obs_sceneitem_t *it = obs_scene_add(sc, cw);
                    placeBounds(it, W * (1358.0f / 1920.0f), H * (190.0f / 1080.0f),
                                W * (460.0f / 1920.0f), H * (740.0f / 1080.0f), OBS_BOUNDS_SCALE_INNER);
                }
                obs_source_release(cw);
            }
        }
        releaseSceneHandle(sc, isNew);
    }

    if (cfg.scGame) {
        bool isNew = false;
        obs_scene_t *sc = findOrCreateScene("Игра", isNew);
        if (isNew) createdCount++;
        const QString gName = "[UBIQUE] Захват игры";
        obs_source_t *gc = obs_get_source_by_name(gName.toUtf8().constData());
        if (!gc) {
            obs_data_t *gs = obs_data_create();
            obs_data_set_string(gs, "capture_mode", "any_fullscreen");
            gc = obs_source_create("game_capture", gName.toUtf8().constData(), gs, nullptr);
            obs_data_release(gs);
        }
        if (gc) {
            if (!sceneHasSource(sc, gName)) {
                obs_sceneitem_t *it = obs_scene_add(sc, gc);
                placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_SCALE_INNER);
            }
            obs_source_release(gc);
        }
        if (wantCam && camSceneSrc && !sceneHasSource(sc, camSceneName)) {
            obs_sceneitem_t *it = obs_scene_add(sc, camSceneSrc);
            placeBounds(it, camX, camY, camW, camH, OBS_BOUNDS_SCALE_INNER);
        }
        releaseSceneHandle(sc, isNew);
    }

    if (cfg.scDesktop) {
        bool isNew = false;
        obs_scene_t *sc = findOrCreateScene("Экран", isNew);
        if (isNew) createdCount++;
        const float sx = W / 1920.0f, sy = H / 1080.0f;

        // 1a. 16:9 Game capture in left Bento window (x:20, y:78, 1440x810) — sits above Display capture
        const QString gReactName = "[UBIQUE] Захват игры";
        obs_source_t *gcReact = obs_get_source_by_name(gReactName.toUtf8().constData());
        if (!gcReact) {
            obs_data_t *gs = obs_data_create();
            obs_data_set_string(gs, "capture_mode", "any_fullscreen");
            gcReact = obs_source_create("game_capture", gReactName.toUtf8().constData(), gs, nullptr);
            obs_data_release(gs);
        }
        if (gcReact) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, gReactName.toUtf8().constData());
            if (!it) it = obs_scene_add(sc, gcReact);
            if (it) {
                placeBounds(it, 20.0f * sx, 78.0f * sy, 1440.0f * sx, 810.0f * sy, OBS_BOUNDS_SCALE_INNER);
                obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
            }
            obs_source_release(gcReact);
        }

        // 1b. 16:9 Screen / Display capture in left Bento window (x:20, y:78, 1440x810) — sits right under Game capture
        const QString dName = "[UBIQUE] Захват экрана";
        obs_source_t *dc = obs_get_source_by_name(dName.toUtf8().constData());
        if (!dc) {
            obs_data_t *ds = obs_data_create();
            obs_data_set_int(ds, "method", 0); // Automatic (DXGI/WGC)
            obs_data_set_int(ds, "monitor", 0);
            if (!snapMonitorId.isEmpty()) {
                obs_data_set_string(ds, "monitor_id", snapMonitorId.toUtf8().constData());
            }
            dc = obs_source_create("monitor_capture", dName.toUtf8().constData(), ds, nullptr);
            obs_data_release(ds);
        }
        if (dc) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, dName.toUtf8().constData());
            if (!it) it = obs_scene_add(sc, dc);
            if (it) {
                placeBounds(it, 20.0f * sx, 78.0f * sy, 1440.0f * sx, 810.0f * sy, OBS_BOUNDS_SCALE_INNER);
                obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
            }
            obs_source_release(dc);
        }

        // 1b. Webcam Background (color or custom image with zoom/pan crop) behind webcam slot
        const char *rBgColName = "[UBIQUE] Экран · Фон вебки (Цвет)";
        const char *rBgImgName = "[UBIQUE] Экран · Фон вебки (Картинка)";
        const bool useReactCamImg = !cfg.reactCamBgImage.isEmpty() && QFileInfo::exists(cfg.reactCamBgImage);
        if (useReactCamImg) {
            if (obs_sceneitem_t *oldC = obs_scene_find_source(sc, rBgColName)) obs_sceneitem_remove(oldC);
            obs_source_t *imgSrc = obs_get_source_by_name(rBgImgName);
            obs_data_t *is = obs_data_create();
            obs_data_set_string(is, "file", cfg.reactCamBgImage.toUtf8().constData());
            if (imgSrc) obs_source_update(imgSrc, is);
            else imgSrc = obs_source_create("image_source", rBgImgName, is, nullptr);
            obs_data_release(is);
            if (imgSrc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, rBgImgName);
                if (!it) it = obs_scene_add(sc, imgSrc);
                if (it) {
                    placeBounds(it, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_STRETCH);
                    applyReactCamBgCrop(it, imgSrc, cfg.reactCamBgImage, cfg.reactCamBgZoom, cfg.reactCamBgPosX, cfg.reactCamBgPosY);
                    obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
                }
                obs_source_release(imgSrc);
            }
        } else {
            if (obs_sceneitem_t *oldI = obs_scene_find_source(sc, rBgImgName)) obs_sceneitem_remove(oldI);
            obs_source_t *colSrc = obs_get_source_by_name(rBgColName);
            obs_data_t *cs = obs_data_create();
            obs_data_set_int(cs, "color", static_cast<long long>(sceneHexToObsAbgr(cfg.reactCamBgColorHex)));
            obs_data_set_int(cs, "width", 420);
            obs_data_set_int(cs, "height", 398);
            if (colSrc) obs_source_update(colSrc, cs);
            else colSrc = obs_source_create("color_source_v3", rBgColName, cs, nullptr);
            obs_data_release(cs);
            if (colSrc) {
                obs_sceneitem_t *it = obs_scene_find_source(sc, rBgColName);
                if (!it) it = obs_scene_add(sc, colSrc);
                if (it) {
                    placeBounds(it, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_STRETCH);
                    obs_sceneitem_set_order(it, OBS_ORDER_MOVE_BOTTOM);
                }
                obs_source_release(colSrc);
            }
        }

        // 2. Webcam in right-bottom Bento slot (x:1480, y:664, 420x398) — SCALE_INNER preserves aspect ratio!
        if (wantCam && camSceneSrc) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, camSceneName.toUtf8().constData());
            if (!it) it = obs_scene_add(sc, camSceneSrc);
            if (it) {
                placeBounds(it, 1480.0f * sx, 664.0f * sy, 420.0f * sx, 398.0f * sy, OBS_BOUNDS_SCALE_INNER);
            }
        }

        // 3. Top Bento Overlay (always 1920x1080 HTML, scaled cleanly on GPU to W x H)
        const QString ovName = "[UBIQUE] Фон · Экран";
        QString reactUrl = QString("http://127.0.0.1:%1/scenes/react.html").arg(port);
        obs_source_t *br = findOrCreateBrowser(ovName, QString(), 1920, 1080, true, reactUrl);
        if (br) {
            obs_sceneitem_t *it = obs_scene_find_source(sc, ovName.toUtf8().constData());
            if (!it) it = obs_scene_add(sc, br);
            if (it) {
                placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_STRETCH);
                obs_sceneitem_set_order(it, OBS_ORDER_MOVE_TOP);
            }
            obs_source_release(br);
        }
        releaseSceneHandle(sc, isNew);
    }

    if (cfg.scBrb)    addBannerScene("Перерыв", "[UBIQUE] Фон · Перерыв", "brb.html");
    if (cfg.scEnding) addBannerScene("Конец стрима", "[UBIQUE] Фон · Конец", "ending.html");

    if (cfg.scZoom && wantCam && camSceneSrc) {
        bool isNew = false;
        obs_scene_t *sc = findOrCreateScene("Крупный план", isNew);
        if (isNew) createdCount++;
        if (!sceneHasSource(sc, camSceneName)) {
            obs_sceneitem_t *it = obs_scene_add(sc, camSceneSrc);
            placeBounds(it, 0.0f, 0.0f, W, H, OBS_BOUNDS_SCALE_INNER);
        }
        releaseSceneHandle(sc, isNew);
    }

    if (camScene) releaseSceneHandle(camScene, camScNew);

    summaryOut = QString("Готово! Создано новых сцен: %1 (оформление и слои обновлены).").arg(createdCount);
    return true;
}

bool refreshExistingOverlays(const SceneConfig &cfg, QString &summaryOut)
{
    saveConfig(cfg);
    QString err;
    if (!generateHtmlFiles(cfg, err)) {
        summaryOut = err;
        return false;
    }

    const QStringList names = {
        "[UBIQUE] Фон · Старт",
        "[UBIQUE] Фон · Общение",
        "[UBIQUE] Фон · Перерыв",
        "[UBIQUE] Фон · Конец"
    };
    int updated = 0;
    for (const QString &n : names) {
        obs_source_t *src = obs_get_source_by_name(n.toUtf8().constData());
        if (src) {
            obs_properties_t *props = obs_source_properties(src);
            if (props) {
                obs_property_t *p = obs_properties_get(props, "refreshnocache");
                if (p) obs_property_button_clicked(p, src);
                obs_properties_destroy(props);
            }
            obs_source_release(src);
            updated++;
        }
    }
    summaryOut = updated > 0
        ? QString("Оформление обновлено на %1 заставках без пересоздания сцен!").arg(updated)
        : "HTML-шаблоны обновлены. Нажми «Собрать сцены в OBS», чтобы создать их.";
    return true;
}

// ============================================================================
//  INTERACTIVE RETENTION WIDGET ("ЗАЛИПАЛКА": ESCAPE RINGS + CHAT RACE !шар)
// ============================================================================
QStringList listObsScenes()
{
    QStringList out;
    obs_frontend_source_list scenes{};
    obs_frontend_get_scenes(&scenes);
    for (size_t i = 0; i < scenes.sources.num; i++) {
        const char *n = obs_source_get_name(scenes.sources.array[i]);
        if (n && n[0]) out << QString::fromUtf8(n);
    }
    obs_frontend_source_list_free(&scenes);
    return out;
}

ToyboxConfig loadToyboxConfig()
{
    ToyboxConfig c;
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("Toybox");
    c.gameType       = std::clamp(s.value("gameType", 0).toInt(), 0, 1);
    c.dvdText        = s.value("dvdText", "DVD").toString().trimmed();
    if (c.dvdText.isEmpty()) c.dvdText = "DVD";
    c.mode           = 0; // Solo Escape Rings only
    c.pattern        = std::clamp(s.value("pattern", 0).toInt(), 0, 5);
    c.ringCount     = std::clamp(s.value("ringCount", 22).toInt(), 10, 36);
    c.roundSeconds  = std::clamp(s.value("roundSeconds", 60).toInt(), 30, 120);
    c.soundEnabled   = s.value("soundEnabled", false).toBool();
    c.soundVolumePct = std::clamp(s.value("soundVolumePct", 80).toInt(), 0, 100);
    c.monitorLocal   = s.value("monitorLocal", false).toBool();
    c.showBgCard       = s.value("showBgCard", true).toBool();
    c.bgCardColorHex   = s.value("bgCardColorHex", "#0E1320").toString();
    c.bgCardOpacityPct = std::clamp(s.value("bgCardOpacityPct", 88).toInt(), 10, 100);
    c.bgCardPaddingPx  = std::clamp(s.value("bgCardPaddingPx", 14).toInt(), 0, 36);
    c.bgCardRadiusPx   = std::clamp(s.value("bgCardRadiusPx", 26).toInt(), 0, 60);
    c.showText      = s.value("showText", true).toBool();
    c.ballColorHex  = s.value("ballColorHex", "#38BDF8").toString();
    c.ringColor1Hex = s.value("ringColor1Hex", "#FACC15").toString();
    c.ringColor2Hex = s.value("ringColor2Hex", "#22D3EE").toString();
    c.ballSpeed     = std::clamp(s.value("ballSpeed", 1.0).toDouble(), 0.4, 2.5);
    c.accentHex     = s.value("accentHex", "#4ADE80").toString();
    c.twitchChannel = s.value("twitchChannel", "").toString();
    c.targetScene   = s.value("targetScene", "").toString();
    c.sizePct       = std::clamp(s.value("sizePct", 28).toInt(), 14, 100);
    c.posXPct       = std::clamp(s.value("posXPct", 76).toInt(), 0, 100);
    c.posYPct       = std::clamp(s.value("posYPct", 64).toInt(), 0, 100);
    s.endGroup();
    return c;
}

void saveToyboxConfig(const ToyboxConfig &c)
{
    QSettings s("UbiqueStudio", "UbiqueCam");
    s.beginGroup("Toybox");
    s.setValue("gameType", c.gameType);
    s.setValue("dvdText", c.dvdText);
    s.setValue("mode", c.mode);
    s.setValue("pattern", c.pattern);
    s.setValue("ringCount", c.ringCount);
    s.setValue("roundSeconds", c.roundSeconds);
    s.setValue("soundEnabled", c.soundEnabled);
    s.setValue("soundVolumePct", c.soundVolumePct);
    s.setValue("monitorLocal", c.monitorLocal);
    s.setValue("showBgCard", c.showBgCard);
    s.setValue("bgCardColorHex", c.bgCardColorHex);
    s.setValue("bgCardOpacityPct", c.bgCardOpacityPct);
    s.setValue("bgCardPaddingPx", c.bgCardPaddingPx);
    s.setValue("bgCardRadiusPx", c.bgCardRadiusPx);
    s.setValue("showText", c.showText);
    s.setValue("ballColorHex", c.ballColorHex);
    s.setValue("ringColor1Hex", c.ringColor1Hex);
    s.setValue("ringColor2Hex", c.ringColor2Hex);
    s.setValue("ballSpeed", c.ballSpeed);
    s.setValue("accentHex", c.accentHex);
    s.setValue("twitchChannel", c.twitchChannel);
    s.setValue("targetScene", c.targetScene);
    s.setValue("sizePct", c.sizePct);
    s.setValue("posXPct", c.posXPct);
    s.setValue("posYPct", c.posYPct);
    s.endGroup();

    QString ch = c.twitchChannel.trimmed();
    if (ch.isEmpty()) ch = loadConfig().twitchChannel.trimmed();
    if (ch.isEmpty()) ch = UbiqueHud::getConfig().twitchChannel.trimmed();
    if (!ch.isEmpty()) UbiqueHud::setSceneChatChannel(ch);

    // Apply live OBS audio routing & monitoring to existing [UBIQUE] Залипалка source
    if (obs_source_t *br = obs_get_source_by_name("[UBIQUE] Залипалка")) {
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

QByteArray getToyboxConfigJson()
{
    ToyboxConfig c = loadToyboxConfig();
    QJsonObject o;
    o["gameType"] = c.gameType;
    o["dvdText"] = c.dvdText;
    o["mode"] = c.mode;
    o["pattern"] = c.pattern;
    o["ringCount"] = c.ringCount;
    o["roundSeconds"] = c.roundSeconds;
    o["soundEnabled"] = c.soundEnabled;
    o["soundVolumePct"] = c.soundVolumePct;
    o["showBgCard"] = c.showBgCard;
    o["bgCardColorHex"] = c.bgCardColorHex;
    o["bgCardOpacityPct"] = c.bgCardOpacityPct;
    o["bgCardPaddingPx"] = c.bgCardPaddingPx;
    o["bgCardRadiusPx"] = c.bgCardRadiusPx;
    o["showText"] = c.showText;
    o["ballColorHex"] = c.ballColorHex;
    o["ringColor1Hex"] = c.ringColor1Hex;
    o["ringColor2Hex"] = c.ringColor2Hex;
    o["ballSpeed"] = c.ballSpeed;
    o["accentHex"] = c.accentHex;
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

QByteArray getToyboxHtml()
{
    static const char *kHtml = R"TOY(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<style>
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body { width: 100vw; height: 100vh; overflow: hidden; background: transparent; font-family: 'Segoe UI', Inter, -apple-system, sans-serif; color: #F8FAFC; }
#wrap {
  width: 100vw; height: 100vh; position: relative; border-radius: 26px;
  display: flex; flex-direction: column; align-items: center; justify-content: space-between;
  padding: 14px; transition: background .25s, border-color .25s, border-radius .25s, padding .25s;
}
#wrap.card {
  background: rgba(14, 19, 32, 0.88);
  border: 1px solid rgba(255,255,255,0.14);
}
#wrap.dvdMode { justify-content: center; }
#wrap.dvdMode #hdrBox {
  position: absolute; top: 14px; left: 0; right: 0; pointer-events: none; z-index: 4;
}
#wrap.dvdMode #foot { display: none; }
#title {
  font-size: 16px; font-weight: 800; letter-spacing: -0.2px; text-align: center;
  color: #F8FAFC; text-shadow: 0 2px 10px rgba(0,0,0,0.85); line-height: 1.25;
}
#sub {
  font-size: 11px; font-weight: 700; letter-spacing: 0.6px; color: rgba(203,213,225,0.8);
  text-transform: uppercase; margin-top: 3px; text-align: center;
}
canvas { display: block; width: 100%; height: 100%; flex: 1; min-height: 0; object-fit: contain; }
#foot {
  display: flex; align-items: center; justify-content: center; gap: 10px; width: 100%;
}
#timer {
  font-family: 'Cascadia Mono', Consolas, monospace; font-size: 22px; font-weight: 800;
  letter-spacing: 1px; color: #FFFFFF; text-shadow: 0 2px 12px rgba(0,0,0,0.9);
  min-width: 82px; text-align: center;
}
#banner {
  position: absolute; left: 22px; right: 22px; top: 50%; transform: translateY(-50%) scale(0.92);
  padding: 14px 18px; border-radius: 16px; text-align: center; pointer-events: none;
  background: rgba(10, 14, 24, 0.92); border: 1.5px solid rgba(255,255,255,0.22);
  box-shadow: 0 12px 32px rgba(0,0,0,0.65); opacity: 0; transition: opacity .25s, transform .25s;
}
#banner.show { opacity: 1; transform: translateY(-50%) scale(1); }
#banner b { display: block; font-size: 18px; color: #FFFFFF; margin-bottom: 3px; }
#banner span { font-size: 12px; color: rgba(203,213,225,0.9); font-weight: 600; }
</style>
</head>
<body>
<div id="wrap" class="card">
  <div id="hdrBox">
    <div id="title">Успеет ли шарик вырваться за 60с?</div>
    <div id="sub">ESCAPE RINGS</div>
  </div>
  <canvas id="c" width="380" height="360"></canvas>
  <div id="foot"><div id="timer">60.00</div></div>
  <div id="banner"><b id="bTitle"></b><span id="bSub"></span></div>
</div>
<script>
const canvas = document.getElementById('c');
const ctx = canvas.getContext('2d');
let W = canvas.width, H = canvas.height;
let CX = W * 0.5, CY = H * 0.5;
const wrapEl = document.getElementById('wrap');
const hdrBoxEl = document.getElementById('hdrBox');
const footEl = document.getElementById('foot');
const titleEl = document.getElementById('title');
const subEl = document.getElementById('sub');
const timerEl = document.getElementById('timer');
const bannerEl = document.getElementById('banner');
const bTitleEl = document.getElementById('bTitle');
const bSubEl = document.getElementById('bSub');

let cfg = { gameType: 0, dvdText: 'DVD', mode: 0, pattern: 0, ringCount: 22, roundSeconds: 60, soundEnabled: false, soundVolumePct: 80, showBgCard: true, bgCardColorHex: '#0E1320', bgCardOpacityPct: 88, bgCardPaddingPx: 14, bgCardRadiusPx: 26, showText: true, ballColorHex: '#38BDF8', ringColor1Hex: '#FACC15', ringColor2Hex: '#22D3EE', ballSpeed: 1.0, accentHex: '#4ADE80' };
let activePattern = 0;
let rings = [], balls = [], sparks = [];
let timeLeft = 60, roundState = 'play', stateTimer = 0, simClock = 0;
let seenMsgs = new Set();
let audioCtx = null, keyBuf = null, keyOnsets = [], keyLoudest = 0, keyLoading = false;
let lastSoundMs = 0;

// Load user's real creamy mechanical keyboard .ogg pack and auto-slice individual keystrokes by peak detection
async function loadCreamyKeyPack() {
  if (keyBuf || keyLoading) return;
  keyLoading = true;
  try {
    if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    const resp = await fetch('/toybox/creamy_keys.ogg', { cache: 'force-cache' });
    if (!resp.ok) { keyLoading = false; return; }
    const ab = await resp.arrayBuffer();
    keyBuf = await audioCtx.decodeAudioData(ab);
    const ch = keyBuf.getChannelData(0);
    const sr = keyBuf.sampleRate;
    const win = Math.floor(sr * 0.006);
    const minGap = Math.floor(sr * 0.095);
    let maxPeak = 0.001;
    for (let i = 0; i < ch.length; i++) { const a = Math.abs(ch[i]); if (a > maxPeak) maxPeak = a; }
    const thresh = maxPeak * 0.22;
    const found = [];
    let bestAmp = 0, bestSec = 0;
    for (let i = 0; i < ch.length - win; i += Math.floor(win / 2)) {
      let pk = 0;
      for (let j = 0; j < win; j++) { const a = Math.abs(ch[i + j]); if (a > pk) pk = a; }
      if (pk > thresh) {
        const startIdx = Math.max(0, i - Math.floor(sr * 0.006));
        const sec = startIdx / sr;
        found.push(sec);
        if (pk > bestAmp) { bestAmp = pk; bestSec = sec; }
        i += minGap;
      }
    }
    keyOnsets = found.length > 0 ? found : [0.0];
    keyLoudest = bestSec;
  } catch (e) {}
  keyLoading = false;
}

function playPing(breakRing) {
  if (!cfg.soundEnabled) return;
  const nowMs = performance.now();
  if (nowMs - lastSoundMs < 46) return;
  lastSoundMs = nowMs;
  try {
    if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    if (audioCtx.state === 'suspended') audioCtx.resume();
    if (!keyBuf) { loadCreamyKeyPack(); return; }

    const t = audioCtx.currentTime;
    const src = audioCtx.createBufferSource();
    src.buffer = keyBuf;
    const g = audioCtx.createGain();

    const offset = breakRing
      ? keyLoudest
      : keyOnsets[Math.floor(Math.random() * keyOnsets.length)];
    const dur = breakRing ? 0.115 : 0.082;
    const rate = breakRing ? (0.82 + Math.random() * 0.06) : (0.95 + Math.random() * 0.11);
    src.playbackRate.setValueAtTime(rate, t);

    const masterVol = Math.max(0, Math.min(1, (cfg.soundVolumePct ?? 80) / 100));
    if (masterVol <= 0.005) return;
    const vol = (breakRing ? 0.95 : 0.72) * masterVol;
    g.gain.setValueAtTime(0.0005, t);
    g.gain.linearRampToValueAtTime(Math.max(0.001, vol), t + 0.003);
    g.gain.setValueAtTime(Math.max(0.001, vol), t + dur - 0.022);
    g.gain.exponentialRampToValueAtTime(0.0005, t + dur);

    src.connect(g);
    g.connect(audioCtx.destination);
    const safeOffset = Math.min(offset, Math.max(0, keyBuf.duration - 0.05));
    src.start(t, safeOffset, dur);
  } catch (e) {}
}

function parseHexRgb(hex, fb) {
  const m = /^#?([0-9a-f]{6})$/i.exec(String(hex || '').trim());
  if (!m) return fb;
  const v = parseInt(m[1], 16);
  return [(v >> 16) & 255, (v >> 8) & 255, v & 255];
}

function ringColor(i, total) {
  const c1 = parseHexRgb(cfg.ringColor1Hex, [250, 204, 21]);
  const c2 = parseHexRgb(cfg.ringColor2Hex, [34, 211, 238]);
  const t = total > 1 ? i / (total - 1) : 0;
  const r = Math.round(c1[0] + (c2[0] - c1[0]) * t);
  const g = Math.round(c1[1] + (c2[1] - c1[1]) * t);
  const b = Math.round(c1[2] + (c2[2] - c1[2]) * t);
  return `rgb(${r},${g},${b})`;
}

function spawnBall(name, color, isDemo) {
  const ang = Math.random() * Math.PI * 2;
  const spdMul = Math.max(0.4, Math.min(2.5, cfg.ballSpeed || 1.0));
  const spd = (2.5 + Math.random() * 1.1) * spdMul;
  const br = cfg.ringCount > 26 ? 5.6 : (cfg.mode === 1 ? 6.4 : 6.8);
  balls.push({
    x: CX + (Math.random() - 0.5) * 10,
    y: CY + (Math.random() - 0.5) * 10,
    vx: Math.cos(ang) * spd,
    vy: Math.sin(ang) * spd - 0.8 * spdMul,
    r: br,
    color: color || cfg.ballColorHex || '#38BDF8',
    name: name || '',
    isDemo: !!isDemo,
    trail: []
  });
}

const PATTERN_NAMES = ['СПИРАЛЬ', 'ВИХРЬ', 'МАЯТНИК', 'ДВОЙНОЙ ВЫХОД', 'ПУЛЬСАЦИЯ'];

function resetRound() {
  rings = [];
  balls = [];
  sparks = [];
  simClock = 0;
  timeLeft = cfg.roundSeconds;
  roundState = 'play';
  stateTimer = 0;
  bannerEl.classList.remove('show');

  activePattern = (cfg.pattern === 5) ? Math.floor(Math.random() * 5) : Math.max(0, Math.min(4, cfg.pattern));

  const n = Math.max(10, Math.min(36, cfg.ringCount));
  const minR = n > 26 ? 26 : 34;
  const maxR = 166;
  const step = (maxR - minR) / Math.max(1, n - 1);
  for (let i = 0; i < n; i++) {
    let baseAngle = i * 0.14;
    let speed = (0.011 + i * 0.00075) * (i % 2 === 0 ? 1 : -1);
    let gap = 0.56 - (i / n) * 0.10;
    let gates = 1;

    if (activePattern === 1) {
      // Vortex: all spin same direction, faster toward outside
      baseAngle = i * 0.22;
      speed = 0.010 + (i / n) * 0.022;
      gap = 0.52 - (i / n) * 0.08;
    } else if (activePattern === 2) {
      // Pendulum: harmonic swing
      baseAngle = (i % 2 === 0) ? 0.0 : Math.PI;
      speed = 0.9 + (i / n) * 0.9;
      gap = 0.58 - (i / n) * 0.08;
    } else if (activePattern === 3) {
      // Double Gate: 2 opposite exits per ring
      baseAngle = i * 0.19;
      speed = (0.012 + i * 0.0006) * (i % 2 === 0 ? 1 : -1);
      gap = 0.42 - (i / n) * 0.06;
      gates = 2;
    } else if (activePattern === 4) {
      // Pulse: breathing radii + accelerating spin
      baseAngle = i * 0.16;
      speed = (0.014 + i * 0.0008) * (i % 2 === 0 ? 1 : -1);
      gap = 0.54 - (i / n) * 0.08;
    }

    rings.push({
      baseR: minR + i * step,
      r: minR + i * step,
      baseAngle,
      angle: baseAngle,
      speed,
      gap,
      gates,
      idx: i,
      total: n,
      color: ringColor(i, n),
      alive: true
    });
  }
  spawnBall('', cfg.ballColorHex || '#38BDF8', true);
  updateHeader();
}

function updateHeader() {
  const isDvd = (cfg.gameType === 1);
  const wantW = isDvd ? 960 : 380;
  const wantH = isDvd ? 540 : 360;
  if (canvas.width !== wantW || canvas.height !== wantH) {
    canvas.width = wantW; canvas.height = wantH;
    W = wantW; H = wantH; CX = W * 0.5; CY = H * 0.5;
  }
  wrapEl.className = (cfg.showBgCard ? 'card' : '') + (isDvd ? ' dvdMode' : '');
  const padPx = Math.max(0, Math.min(36, cfg.bgCardPaddingPx ?? 14));
  const radPx = Math.max(0, Math.min(60, cfg.bgCardRadiusPx ?? 26));
  wrapEl.style.padding = (isDvd && !cfg.showBgCard) ? '0px' : `${padPx}px`;
  wrapEl.style.borderRadius = `${radPx}px`;
  if (cfg.showBgCard) {
    const rgb = parseHexRgb(cfg.bgCardColorHex, [14, 19, 32]);
    const op = Math.max(0.1, Math.min(1.0, (cfg.bgCardOpacityPct ?? 88) / 100));
    wrapEl.style.background = `rgba(${rgb[0]},${rgb[1]},${rgb[2]},${op.toFixed(2)})`;
  } else {
    wrapEl.style.background = 'transparent';
  }
  hdrBoxEl.style.visibility = cfg.showText ? '' : 'hidden';
  // Timer ONLY in Chat Race mode (mode === 1); hidden in Solo mode!
  footEl.style.visibility = (cfg.showText && cfg.mode === 1) ? '' : 'hidden';
  if (!cfg.showText) bannerEl.classList.remove('show');

  const pName = PATTERN_NAMES[activePattern] || 'ESCAPE RINGS';
  if (cfg.gameType === 1) {
    titleEl.textContent = 'DVD в угол';
    subEl.textContent = `УГЛОВ: ${dvd.corners}  •  ПОЧТИ: ${dvd.almost}`;
  } else {
    titleEl.textContent = 'Побег из колец';
    subEl.textContent = `${pName}  •  ${cfg.ringCount} КОЛЕЦ`;
  }
  for (const rg of rings) rg.color = ringColor(rg.idx, rg.total);
  for (const b of balls) {
    if (b.isDemo && cfg.ballColorHex) b.color = cfg.ballColorHex;
  }
}
)TOY";
    static const char kHtmlPart2[] = R"TOY(
function emitSparks(x, y, col, count) {
  for (let i = 0; i < count; i++) {
    const a = Math.random() * Math.PI * 2;
    const s = 1.2 + Math.random() * 3.4;
    sparks.push({ x, y, vx: Math.cos(a) * s, vy: Math.sin(a) * s, life: 1.0, col });
  }
}

function normAngle(a) {
  a = a % (Math.PI * 2);
  return a < 0 ? a + Math.PI * 2 : a;
}

function inGap(ang, ring) {
  const d1 = normAngle(ang - ring.angle);
  if (d1 < ring.gap) return true;
  if (ring.gates === 2) {
    const d2 = normAngle(ang - (ring.angle + Math.PI));
    if (d2 < ring.gap) return true;
  }
  return false;
}

function stepPhysics(dt) {
  simClock += dt;
  if (roundState === 'end') {
    stateTimer -= dt;
    if (stateTimer <= 0) resetRound();
    return;
  }

  // Countdown timer ONLY in Chat Race mode (mode === 1); Solo runs until all rings break!
  if (cfg.mode === 1) {
    timeLeft = Math.max(0, timeLeft - dt);
    if (timeLeft <= 0) {
      roundState = 'end';
      stateTimer = cfg.showText ? 3.2 : 1.0;
      if (cfg.showText) {
        bTitleEl.textContent = 'Время вышло!';
        bSubEl.textContent = 'Новый раунд через 3 секунды...';
        bannerEl.classList.add('show');
      }
      return;
    }
  }

  for (const rg of rings) {
    if (!rg.alive) continue;
    if (activePattern === 2) {
      // Pendulum harmonic swing
      rg.angle = normAngle(rg.baseAngle + Math.sin(simClock * rg.speed + rg.idx * 0.25) * 1.65);
    } else {
      rg.angle = normAngle(rg.angle + rg.speed * (dt * 60));
    }
    if (activePattern === 4) {
      // Breathing pulse without exceeding max canvas bounds
      const pulse = 1.0 + Math.sin(simClock * 2.6 - rg.idx * 0.22) * 0.035;
      rg.r = Math.min(168, rg.baseR * pulse);
    } else {
      rg.r = rg.baseR;
    }
  }

  const spdMul = Math.max(0.4, Math.min(2.5, cfg.ballSpeed || 1.0));
  const subSteps = 3;
  const subDt = (dt * 60 * spdMul) / subSteps;

  for (let s = 0; s < subSteps; s++) {
    for (const b of balls) {
      b.vy += 0.105 * subDt;
      b.x += b.vx * subDt;
      b.y += b.vy * subDt;

      const spd = Math.hypot(b.vx, b.vy);
      if (spd < 2.4 && spd > 0.01) { b.vx *= 2.4 / spd; b.vy *= 2.4 / spd; }
      if (spd > 6.8) { b.vx *= 6.8 / spd; b.vy *= 6.8 / spd; }

      const dx = b.x - CX, dy = b.y - CY;
      const dist = Math.hypot(dx, dy);
      const ang = normAngle(Math.atan2(dy, dx));

      let activeRing = null;
      for (let i = 0; i < rings.length; i++) {
        if (rings[i].alive) { activeRing = rings[i]; break; }
      }

      if (!activeRing) {
        if (dist > 176) {
          roundState = 'end';
          stateTimer = cfg.showText ? 3.0 : 0.9;
          if (cfg.showText) {
            bTitleEl.textContent = b.name ? `👑 ${b.name} вырвался!` : '🔥 Все кольца пробиты!';
            bSubEl.textContent = 'Новый раунд через пару секунд...';
            bannerEl.classList.add('show');
          }
          emitSparks(b.x, b.y, b.color, 36);
          playPing(true);
          return;
        }
        continue;
      }

      if (dist + b.r >= activeRing.r) {
        if (inGap(ang, activeRing)) {
          if (dist > activeRing.r + 2) {
            activeRing.alive = false;
            emitSparks(b.x, b.y, activeRing.color, 16);
            playPing(true);
          }
        } else {
          const nx = dx / Math.max(dist, 0.001);
          const ny = dy / Math.max(dist, 0.001);
          const overlap = (dist + b.r) - activeRing.r;
          b.x -= nx * overlap;
          b.y -= ny * overlap;
          const dot = b.vx * nx + b.vy * ny;
          if (dot > 0) {
            b.vx -= 2.02 * dot * nx;
            b.vy -= 2.02 * dot * ny;
            b.vx += (Math.random() - 0.5) * 0.22;
            playPing(false);
          }
        }
      }
    }
  }

  for (const b of balls) {
    b.trail.push({ x: b.x, y: b.y });
    if (b.trail.length > 14) b.trail.shift();
  }

  for (let i = sparks.length - 1; i >= 0; i--) {
    const sp = sparks[i];
    sp.x += sp.vx; sp.y += sp.vy;
    sp.vx *= 0.96; sp.vy *= 0.96;
    sp.life -= dt * 2.2;
    if (sp.life <= 0) sparks.splice(i, 1);
  }
}

function draw() {
  ctx.clearRect(0, 0, W, H);

  // Auto-scale ring stroke width so even 36 rings look crisp inside the compact canvas
  ctx.lineWidth = cfg.ringCount > 28 ? 1.55 : (cfg.ringCount > 20 ? 1.95 : 2.4);
  ctx.lineCap = 'round';
  for (const rg of rings) {
    if (!rg.alive) continue;
    ctx.strokeStyle = rg.color;
    if (rg.gates === 2) {
      ctx.beginPath();
      ctx.arc(CX, CY, rg.r, rg.angle + rg.gap, rg.angle + Math.PI);
      ctx.stroke();
      ctx.beginPath();
      ctx.arc(CX, CY, rg.r, rg.angle + Math.PI + rg.gap, rg.angle + Math.PI * 2);
      ctx.stroke();
    } else {
      ctx.beginPath();
      ctx.arc(CX, CY, rg.r, rg.angle + rg.gap, rg.angle + Math.PI * 2);
      ctx.stroke();
    }
  }

  for (const sp of sparks) {
    ctx.globalAlpha = Math.max(0, sp.life);
    ctx.fillStyle = sp.col;
    ctx.beginPath();
    ctx.arc(sp.x, sp.y, 2.2, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.globalAlpha = 1;

  for (const b of balls) {
    for (let i = 0; i < b.trail.length; i++) {
      const t = b.trail[i];
      const frac = (i + 1) / b.trail.length;
      ctx.globalAlpha = frac * 0.35;
      ctx.fillStyle = b.color;
      ctx.beginPath();
      ctx.arc(t.x, t.y, b.r * frac * 0.85, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.globalAlpha = 1;
    ctx.shadowColor = b.color;
    ctx.shadowBlur = 12;
    ctx.fillStyle = b.color;
    ctx.beginPath();
    ctx.arc(b.x, b.y, b.r, 0, Math.PI * 2);
    ctx.fill();
    ctx.shadowBlur = 0;

    if (b.name && cfg.showText) {
      ctx.font = '700 10px Segoe UI, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillStyle = 'rgba(0,0,0,0.85)';
      ctx.fillText(b.name, b.x + 1, b.y - b.r - 4);
      ctx.fillStyle = '#FFFFFF';
      ctx.fillText(b.name, b.x, b.y - b.r - 5);
    }
  }

  if (cfg.mode === 1) {
    const sec = Math.floor(timeLeft);
    const cs = Math.floor((timeLeft - sec) * 100);
    timerEl.textContent = `${String(sec).padStart(2, '0')}:${String(cs).padStart(2, '0')}`;
  }
}

async function pollConfig() {
  try {
    const r = await fetch('/api/toybox-config', { cache: 'no-store' });
    if (!r.ok) return;
    const d = await r.json();
    const needReset = (d.gameType !== cfg.gameType || d.pattern !== cfg.pattern || d.ringCount !== cfg.ringCount);
    cfg = Object.assign(cfg, d);
    if (cfg.soundEnabled && !keyBuf) loadCreamyKeyPack();
    updateHeader();
    if (needReset) {
      if (cfg.gameType === 1) resetDvd();
      else resetRound();
    }
  } catch (e) {}
}

// ============================================================================
//  GAME 2: NEON DVD CORNER HIT COUNTER
// ============================================================================
const dvd = {
  x: 110, y: 120, vx: 2.35, vy: 1.95, w: 112, h: 56,
  colorIdx: 0, color: '#38BDF8', corners: 0, almost: 0, hits: 0,
  toast: '', toastTimer: 0, flash: 0, trail: []
};

function dvdPalette() {
  return [
    cfg.ringColor1Hex || '#FACC15',
    cfg.ringColor2Hex || '#22D3EE',
    cfg.ballColorHex  || '#38BDF8',
    '#F43F5E', '#A855F7', '#4ADE80', '#FB923C'
  ];
}

function resetDvd() {
  dvd.x = 50 + Math.random() * (W - dvd.w - 100);
  dvd.y = 50 + Math.random() * (H - dvd.h - 100);
  const sx = Math.random() < 0.5 ? 1 : -1;
  const sy = Math.random() < 0.5 ? 1 : -1;
  dvd.vx = 2.35 * sx;
  dvd.vy = 1.92 * sy;
  dvd.trail = [];
  dvd.color = dvdPalette()[0];
  dvd.toast = '';
  dvd.toastTimer = 0;
  dvd.flash = 0;
  sparks = [];
  bannerEl.classList.remove('show');
  updateHeader();
}

function stepDvd(dt) {
  const spdMul = Math.max(0.4, Math.min(2.5, cfg.ballSpeed || 1.0));
  const stepScale = dt * 60 * spdMul;
  const pad = 10;
  const minX = pad, maxX = W - pad - dvd.w;
  const minY = pad, maxY = H - pad - dvd.h;

  dvd.x += dvd.vx * stepScale;
  dvd.y += dvd.vy * stepScale;

  let hitX = false, hitY = false;
  if (dvd.x <= minX) { dvd.x = minX; dvd.vx = Math.abs(dvd.vx); hitX = true; }
  else if (dvd.x >= maxX) { dvd.x = maxX; dvd.vx = -Math.abs(dvd.vx); hitX = true; }

  if (dvd.y <= minY) { dvd.y = minY; dvd.vy = Math.abs(dvd.vy); hitY = true; }
  else if (dvd.y >= maxY) { dvd.y = maxY; dvd.vy = -Math.abs(dvd.vy); hitY = true; }

  if (hitX || hitY) {
    dvd.hits++;
    const pal = dvdPalette();
    dvd.colorIdx = (dvd.colorIdx + 1) % pal.length;
    dvd.color = pal[dvd.colorIdx];

    const dxC = Math.min(Math.abs(dvd.x - minX), Math.abs(dvd.x - maxX));
    const dyC = Math.min(Math.abs(dvd.y - minY), Math.abs(dvd.y - maxY));
    const cx = (dvd.x - minX < maxX - dvd.x) ? minX : (W - pad);
    const cy = (dvd.y - minY < maxY - dvd.y) ? minY : (H - pad);

    if ((hitX && hitY) || (dxC <= 7 && dyC <= 7)) {
      dvd.corners++;
      dvd.flash = 1.0;
      dvd.toast = 'ТОЧНО В УГОЛ! 🎉';
      dvd.toastTimer = 2.4;
      playPing(true);
      emitSparks(cx, cy, dvd.color, 44);
      updateHeader();
    } else if (dxC <= 18 && dyC <= 18) {
      dvd.almost++;
      dvd.flash = 0.45;
      dvd.toast = 'ПОЧТИ! 😅';
      dvd.toastTimer = 1.25;
      playPing(false);
      emitSparks(cx, cy, dvd.color, 14);
      updateHeader();
    } else {
      playPing(false);
      emitSparks(dvd.x + dvd.w * 0.5, dvd.y + dvd.h * 0.5, dvd.color, 6);
    }
  }

  dvd.trail.push({ x: dvd.x, y: dvd.y, col: dvd.color });
  if (dvd.trail.length > 10) dvd.trail.shift();
  if (dvd.toastTimer > 0) dvd.toastTimer = Math.max(0, dvd.toastTimer - dt);
  if (dvd.flash > 0) dvd.flash = Math.max(0, dvd.flash - dt * 2.2);

  for (let i = sparks.length - 1; i >= 0; i--) {
    const s = sparks[i];
    s.x += s.vx; s.y += s.vy; s.vy += 0.06; s.life -= 0.025;
    if (s.life <= 0) sparks.splice(i, 1);
  }
}

function drawDvd() {
  ctx.clearRect(0, 0, W, H);
  const pad = 10;

  // Arena frame with corner glow on corner hit
  ctx.save();
  ctx.strokeStyle = dvd.flash > 0.05 ? dvd.color : 'rgba(255,255,255,0.16)';
  ctx.lineWidth = dvd.flash > 0.05 ? 3 : 1.5;
  ctx.beginPath();
  ctx.roundRect(pad, pad, W - pad * 2, H - pad * 2, 16);
  ctx.stroke();

  // Subtle corner target brackets
  const bLen = 14;
  ctx.strokeStyle = dvd.flash > 0.05 ? dvd.color : 'rgba(255,255,255,0.34)';
  ctx.lineWidth = 2.5;
  const corners = [
    [pad, pad, 1, 1], [W - pad, pad, -1, 1],
    [pad, H - pad, 1, -1], [W - pad, H - pad, -1, -1]
  ];
  for (const [cx, cy, dx, dy] of corners) {
    ctx.beginPath();
    ctx.moveTo(cx + dx * bLen, cy);
    ctx.lineTo(cx, cy);
    ctx.lineTo(cx, cy + dy * bLen);
    ctx.stroke();
  }
  ctx.restore();

  // Soft motion trail
  for (let i = 0; i < dvd.trail.length; i++) {
    const tr = dvd.trail[i];
    const a = ((i + 1) / dvd.trail.length) * 0.14;
    ctx.save();
    ctx.globalAlpha = a;
    ctx.fillStyle = tr.col;
    ctx.beginPath();
    ctx.roundRect(tr.x, tr.y, dvd.w, dvd.h, 14);
    ctx.fill();
    ctx.restore();
  }

  // Sparks / confetti
  for (const s of sparks) {
    ctx.globalAlpha = Math.max(0, s.life);
    ctx.fillStyle = s.col;
    ctx.beginPath();
    ctx.arc(s.x, s.y, 2.8, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.globalAlpha = 1;

  // Main neon DVD badge
  ctx.save();
  ctx.shadowColor = dvd.color;
  ctx.shadowBlur = 18;
  ctx.fillStyle = 'rgba(10, 14, 24, 0.88)';
  ctx.strokeStyle = dvd.color;
  ctx.lineWidth = 2.6;
  ctx.beginPath();
  ctx.roundRect(dvd.x, dvd.y, dvd.w, dvd.h, 14);
  ctx.fill();
  ctx.stroke();

  const label = (cfg.dvdText || 'DVD').slice(0, 10).toUpperCase();
  ctx.fillStyle = dvd.color;
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const isClassic = (label === 'DVD');
  ctx.font = isClassic
    ? 'italic 900 24px "Segoe UI", Arial, sans-serif'
    : `800 ${label.length > 6 ? 15 : 19}px "Segoe UI", Inter, sans-serif`;
  ctx.fillText(label, dvd.x + dvd.w * 0.5, dvd.y + (isClassic ? 21 : dvd.h * 0.5));

  if (isClassic) {
    // Classic DVD disc oval underneath
    ctx.beginPath();
    ctx.ellipse(dvd.x + dvd.w * 0.5, dvd.y + 42, 34, 6.5, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = 'rgba(10, 14, 24, 0.92)';
    ctx.beginPath();
    ctx.ellipse(dvd.x + dvd.w * 0.5, dvd.y + 42, 10, 2.2, 0, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.restore();

  // Toast overlay ("ПОЧТИ!" / "ТОЧНО В УГОЛ!")
  if (cfg.showText && dvd.toastTimer > 0 && dvd.toast) {
    ctx.save();
    ctx.globalAlpha = Math.min(1, dvd.toastTimer * 2.2);
    ctx.font = '800 16px "Segoe UI", Inter, sans-serif';
    ctx.textAlign = 'center';
    ctx.fillStyle = 'rgba(0,0,0,0.75)';
    ctx.fillText(dvd.toast, CX + 1, CY + 1);
    ctx.fillStyle = '#FFFFFF';
    ctx.fillText(dvd.toast, CX, CY);
    ctx.restore();
  }
}

let lastT = performance.now();
function loop(now) {
  const dt = Math.min(0.05, (now - lastT) / 1000);
  lastT = now;
  if (cfg.gameType === 1) {
    stepDvd(dt);
    drawDvd();
  } else {
    stepPhysics(dt);
    draw();
  }
  requestAnimationFrame(loop);
}

resetRound();
resetDvd();
pollConfig();
setInterval(pollConfig, 1500);
requestAnimationFrame(loop);
</script>
</body>
</html>)TOY";
    return QByteArray(kHtml) + QByteArray(kHtmlPart2);
}

bool addOrUpdateToyboxInScene(const ToyboxConfig &cfg, QString &summaryOut)
{
    saveToyboxConfig(cfg);

    // Ensure local HTTP bridge is running
    auto rc = UbiqueRemote::getConfig();
    if (!rc.enabled) {
        rc.enabled = true;
        UbiqueRemote::applyConfig(rc);
    }
    int port = rc.port;
    if (port < 1024 || port > 65535) port = 7842;

    QString targetName = cfg.targetScene.trimmed();
    if (targetName.isEmpty()) {
        if (obs_source_t *cur = obs_frontend_get_current_scene()) {
            targetName = QString::fromUtf8(obs_source_get_name(cur));
            obs_source_release(cur);
        }
    }
    if (targetName.isEmpty()) {
        summaryOut = "Не выбрана сцена OBS.";
        return false;
    }

    obs_source_t *scSrc = obs_get_source_by_name(targetName.toUtf8().constData());
    if (!scSrc) {
        summaryOut = QString("Сцена «%1» не найдена в OBS.").arg(targetName);
        return false;
    }
    obs_scene_t *sc = obs_scene_from_source(scSrc);
    if (!sc) {
        obs_source_release(scSrc);
        summaryOut = QString("«%1» не является сценой OBS.").arg(targetName);
        return false;
    }

    obs_video_info ovi{};
    float W = 1920.0f, H = 1080.0f;
    if (obs_get_video_info(&ovi) && ovi.base_width >= 640 && ovi.base_height >= 360) {
        W = (float)ovi.base_width;
        H = (float)ovi.base_height;
    }

    const QString srcName = "[UBIQUE] Залипалка";
    QString url = QString("http://127.0.0.1:%1/toybox").arg(port);
    const bool isDvd = (cfg.gameType == 1);
    const int brW = isDvd ? 960 : 420;
    const int brH = isDvd ? 540 : 480;
    obs_source_t *br = findOrCreateBrowser(srcName, QString(), brW, brH, true, url, true);
    if (!br) {
        obs_source_release(scSrc);
        summaryOut = "Не удалось создать источник браузера.";
        return false;
    }
    obs_source_set_monitoring_type(
        br, cfg.monitorLocal ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT : OBS_MONITORING_TYPE_NONE);

    // Find existing item in target scene or add new one
    obs_sceneitem_t *item = obs_scene_find_source(sc, srcName.toUtf8().constData());
    if (!item) {
        item = obs_scene_add(sc, br);
    }

    if (item) {
        int maxSz = isDvd ? 100 : 55;
        float boxH = H * (std::clamp(cfg.sizePct, 14, maxSz) / 100.0f);
        float boxW = boxH * ((float)brW / (float)brH);
        if (boxW > W) { boxW = W; boxH = boxW * ((float)brH / (float)brW); }
        float maxX = std::max(0.0f, W - boxW);
        float maxY = std::max(0.0f, H - boxH);
        float x = maxX * (std::clamp(cfg.posXPct, 0, 100) / 100.0f);
        float y = maxY * (std::clamp(cfg.posYPct, 0, 100) / 100.0f);
        placeBounds(item, x, y, boxW, boxH, OBS_BOUNDS_SCALE_INNER);
    }

    obs_source_release(br);
    obs_source_release(scSrc);
    summaryOut = QString("Залипалка добавлена и обновлена на сцене «%1»!").arg(targetName);
    return true;
}

bool removeToyboxFromScene(const QString &sceneName, QString &summaryOut)
{
    QString targetName = sceneName.trimmed();
    if (targetName.isEmpty()) {
        summaryOut = "Не выбрана сцена OBS.";
        return false;
    }
    obs_source_t *scSrc = obs_get_source_by_name(targetName.toUtf8().constData());
    if (!scSrc) {
        summaryOut = QString("Сцена «%1» не найдена.").arg(targetName);
        return false;
    }
    obs_scene_t *sc = obs_scene_from_source(scSrc);
    bool removed = false;
    if (sc) {
        obs_sceneitem_t *item = obs_scene_find_source(sc, "[UBIQUE] Залипалка");
        if (item) {
            obs_sceneitem_remove(item);
            removed = true;
        }
    }
    obs_source_release(scSrc);
    summaryOut = removed
        ? QString("Залипалка убрана со сцены «%1».").arg(targetName)
        : QString("На сцене «%1» нет залипалки.").arg(targetName);
    return removed;
}

bool readToyboxTransformFromScene(const QString &sceneName, int &outSizePct, int &outPosXPct, int &outPosYPct)
{
    QString targetName = sceneName.trimmed();
    if (targetName.isEmpty()) return false;
    obs_source_t *scSrc = obs_get_source_by_name(targetName.toUtf8().constData());
    if (!scSrc) return false;
    obs_scene_t *sc = obs_scene_from_source(scSrc);
    bool ok = false;
    if (sc) {
        obs_sceneitem_t *item = obs_scene_find_source(sc, "[UBIQUE] Залипалка");
        if (item) {
            obs_video_info ovi{};
            float W = 1920.0f, H = 1080.0f;
            if (obs_get_video_info(&ovi) && ovi.base_width >= 640 && ovi.base_height >= 360) {
                W = (float)ovi.base_width;
                H = (float)ovi.base_height;
            }
            struct vec2 pos{}, bounds{}, scale{};
            obs_sceneitem_get_pos(item, &pos);
            obs_sceneitem_get_bounds(item, &bounds);
            obs_sceneitem_get_scale(item, &scale);

            float boxW = bounds.x;
            float boxH = bounds.y;
            if (obs_sceneitem_get_bounds_type(item) == OBS_BOUNDS_NONE || boxH < 10.0f) {
                boxW = 420.0f * (scale.x > 0.01f ? scale.x : 1.0f);
                boxH = 480.0f * (scale.y > 0.01f ? scale.y : 1.0f);
            }
            float maxX = std::max(1.0f, W - boxW);
            float maxY = std::max(1.0f, H - boxH);
            outSizePct = std::clamp((int)std::round((boxH / H) * 100.0f), 14, 100);
            outPosXPct = std::clamp((int)std::round((pos.x / maxX) * 100.0f), 0, 100);
            outPosYPct = std::clamp((int)std::round((pos.y / maxY) * 100.0f), 0, 100);
            ok = true;
        }
    }
    obs_source_release(scSrc);
    return ok;
}

} // namespace UbiqueScenes
