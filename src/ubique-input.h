#pragma once

#include <QByteArray>
#include <QString>

namespace UbiqueInput {

struct InputConfig {
    QString sceneName;           // Target OBS scene
    int deviceMode = 0;          // 0 = Key Cluster + Mouse, 1 = Gamepad PS5, 2 = Gamepad Xbox
    int visibilityMode = 0;      // 0 = Normal, 1 = Semi-transparent idle, 2 = Active-only (playful KB scatter)
    bool showMouseOrRStick = true; // Show Mouse (KB mode) or Right Stick (Gamepad mode)
    int sizePct = 30;            // 15..65% of canvas width
    int posXPct = 82;            // 0..100% horizontal center
    int posYPct = 86;            // 0..100% vertical center
    bool showBackdrop = true;    // Soft dark rounded glass backdrop
    bool showKeyBadges = true;   // Show live pressed key badges under keyboard/gamepad
    QString accentHex = "#F43F5E";
};

InputConfig loadConfig();
void saveConfig(const InputConfig &cfg);

// Live JSON state of pressed keys + mouse + virtual/real gamepad (polled by /input-overlay)
QByteArray getLiveStateJson();

// 640x240 transparent HTML/CSS/JS animated overlay page
QByteArray getOverlayHtml();

// Place/update or remove "[UBIQUE] Оверлей клавиш" on target OBS scene
bool applyToScene(const InputConfig &cfg, QString &summaryOut);
bool removeFromScene(const QString &sceneName, QString &summaryOut);

} // namespace UbiqueInput
