#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace UbiqueFishing {

struct LootItem {
    QString id;
    QString name;
    QString rarity = "common"; // trash, common, rare, epic, legendary
    double weight = 10.0;      // Relative drop weight (0.5..100)
    double minKg = 0.5;
    double maxKg = 3.0;
    QString joke;
    QString imageFile;         // Builtin "carp.png" or custom filename in fishing_custom/
    bool isCustomImage = false;
    bool enabled = true;
};

struct FishingConfig {
    QString sceneName = "[UBIQUE] Рыбалка";
    QString twitchChannel;             // Optional override (falls back to HUD / Scenes Twitch channel)
    QString camSourceName;             // Existing OBS camera source to place in bottom-right slot
    QString camBgColorHex = "#141926"; // Background color behind webcam (visible with PNGTuber/chroma/letterbox)
    QString camBgImagePath;            // Optional custom PNG/JPG image behind webcam
    double camBgZoom = 1.0;            // 1.0..3.0x zoom for webcam background image
    int camBgPosX = 0;                 // -100..+100 horizontal pan
    int camBgPosY = 0;                 // -100..+100 vertical pan
    QString sceneBgHex = "#0D1017";    // Main outer frame background color
    QString panelBgHex = "#10141F";    // Panel backdrop for top bar, bottom bar, and chat
    QString accentHex = "#E7C878";     // Accent border/title/highlight color
    QString fontFamily;                // Optional custom font family for Fishing panels
    bool bgPatternEnabled = true;      // Animated floating pixel-fish background pattern
    double bgPatternSpeed = 1.0;       // 0.2..3.0x speed multiplier
    int bgPatternOpacityPct = 14;      // 0..60% opacity
    bool soundEnabled = true;
    int soundVolumePct = 75;           // 0..100
    bool monitorLocal = false;         // Stream only vs monitor in headphones
    int cooldownSec = 25;              // Per-viewer cooldown between !рыбалка casts
};

FishingConfig loadConfig();
void saveConfig(const FishingConfig &cfg);
QByteArray getStateJson();
QByteArray getLootJson();
QByteArray getFishingHtml();
void triggerTestCast();
void resetLeaderboard();
void setCurrentSceneName(const QString &sceneName);

QList<LootItem> defaultLootItems();
QList<LootItem> loadLootItems();
void saveLootItems(const QList<LootItem> &items);
void resetLootItems();
QString importCustomLootImage(const QString &srcPath);
QString saveCustomLootPng(const QByteArray &pngBytes);
QString getCustomLootDir();
QString resolveLootImagePath(const LootItem &item);

bool createOrUpdateFishingScene(const FishingConfig &cfg, QString &summaryOut);

} // namespace UbiqueFishing
