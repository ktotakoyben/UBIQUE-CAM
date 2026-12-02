#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace UbiqueScenes {

struct CamOption {
    QString label;
    QString kind;  // "dshow", "existing", "pngtuber", "none"
    QString value; // device_id for dshow, source name for existing
};

struct SceneConfig {
    int style = 0; // 0=NOIR SWISS, 1=CYBER TACTICAL, 2=COZY LO-FI, 3=SYNTH NEON
    QString nick = "ktotakoyben";
    QString subtitle = "Заваривай чай — скоро начинаем стрим";
    QString subtitleBrb = "Отошёл на пару минут — не переключайся!";
    QString subtitleEnding = "Увидимся на следующем эфире · Подписывайся на соцсети";
    QString titleStarting = "Скоро старт";
    QString titleBrb = "Скоро вернусь";
    QString titleEnding = "Спасибо за стрим!";
    QString twitchChannel;
    QString customChatUrl;

    QString socialTwitch;
    QString socialTg;
    QString socialYt;
    QString socialDiscord;

    QString accentHex = "#38BDF8";
    int fontPreset = 0; // 0=Modern, 1=Cyber, 2=Cozy, 3=Poster, 4=Custom Windows Font
    QString customFont = "Segoe UI";

    int timerMinutes = 5; // 0=Off, 3, 5, 10
    int fxEffect = 0;     // 0=None, 1=Fire, 2=Skulls, 3=Hearts, 4=Snow/Bokeh, 5=Digital Rain, 6=Stardust
    int fxOpacityPct = 75; // 0..100 opacity of animated FX layer above background
    bool animateBg = true;
    bool showSocials = true;
    int camCorner = 1; // 0=BL, 1=BR, 2=TL, 3=TR

    // Camera selection: kind ("dshow", "existing", "pngtuber", "none") + value
    QString camKind = "pngtuber";
    QString camValue;
    QString micSourceName;

    // Optional per-scene custom background (image / GIF / mp4 / webm)
    QString bgStarting;
    QString bgChatting;
    QString bgBrb;
    QString bgEnding;

    // Redesigned "Экран / Реакт" (16:9 Screen + Chat + Webcam Bento Frame)
    QString reactBgHex = "#0D1017";
    QString reactPanelBgHex = "#0F131E";    // Panel backdrop for top bar, bottom bar, and chat
    QString reactAccentHex = "#38BDF8";
    QString reactFont;                      // Optional custom font family for Screen/React panels
    QString bgReact;               // Optional custom image behind React frame
    int reactBgOpacityPct = 40;    // 0..100% opacity of custom React image
    int reactPattern = 1;          // 0=Off, 1=Gamepads, 2=Circles, 3=Crosses, 4=Stars, 5=Fish
    double reactPatternSpeed = 1.0;// 0.2..3.0x
    int reactPatternOpacityPct = 14; // 0..60%
    QString reactCamBgColorHex = "#141926"; // Webcam slot BG color in React scene
    QString reactCamBgImage;                // Webcam slot custom BG image in React scene
    double reactCamBgZoom = 1.0;            // 1.0..3.0x
    int reactCamBgPosX = 0;                 // -100..+100
    int reactCamBgPosY = 0;                 // -100..+100
    struct ReactAdSlot {
        QString path;
        int fitMode = 0;       // 0 = Auto-fit frame to banner aspect (no crop), 1 = Fill slot (cover/crop)
        int scalePct = 100;    // 50..200%
        int posX = 0;          // -100..+100
        int posY = 0;          // -100..+100
        int radiusPx = 12;     // 0..28 px
        bool showFrame = true; // Show border & subtle backdrop around banner
    };
    ReactAdSlot reactAds[3];                // 3 fixed-width (1/3 each) bottom ad banner slots
    bool reactShowSocials = true;           // Compact vertical socials column on bottom-left

    bool scStarting = true;
    bool scChatting = true;
    bool scGame = true;
    bool scDesktop = true;
    bool scBrb = true;
    bool scEnding = true;
    bool scZoom = false;
    bool createNewCollection = false;
};

SceneConfig loadConfig();
void saveConfig(const SceneConfig &cfg);
QString getOutputDir();
QString getCustomBgPath(const QString &slot); // "starting", "chatting", "brb", "ending", "react"
QByteArray getReactConfigJson();
QByteArray getReactHtml();

bool generateHtmlFiles(const SceneConfig &cfg, QString &errOut);
bool createObsScenes(const SceneConfig &cfg, QString &summaryOut);
bool refreshExistingOverlays(const SceneConfig &cfg, QString &summaryOut);

QList<CamOption> listCameraOptions();
QStringList listAudioSources();
QStringList listObsScenes();

// Interactive Retention Widget ("Залипалка": Escape Rings + Twitch Chat Race !шар)
struct ToyboxConfig {
    int gameType = 0;        // 0 = Escape Rings, 1 = DVD Corner Hit
    QString dvdText = "DVD"; // Custom text on DVD bouncing logo
    int mode = 0;            // Reserved (0 = Solo)
    int pattern = 0;         // 0=Spiral, 1=Vortex, 2=Pendulum, 3=DoubleGate, 4=Pulse, 5=Random
    int ringCount = 22;      // 10..36 (auto-fits compact canvas without growing widget size)
    int roundSeconds = 60;   // 30..120 (used only in Chat Race mode)
    bool soundEnabled = false;
    int soundVolumePct = 80; // 0..100% ASMR volume
    bool monitorLocal = false; // false = stream only (hidden from streamer), true = monitor & output
    bool showBgCard = true;  // Soft frosted backdrop or pure transparent
    QString bgCardColorHex = "#0E1320"; // Custom backdrop color
    int bgCardOpacityPct = 88;          // 10..100% backdrop opacity
    int bgCardPaddingPx = 14;           // 0..36 px backdrop padding/size
    int bgCardRadiusPx = 26;            // 0..60 px backdrop corner radius
    bool showText = true;    // Show/hide all text (title, subtitle, timer, banner)
    QString ballColorHex = "#38BDF8";
    QString ringColor1Hex = "#FACC15"; // Inner ring gradient color
    QString ringColor2Hex = "#22D3EE"; // Outer ring gradient color
    double ballSpeed = 1.0;  // 0.4..2.5x speed multiplier
    QString accentHex = "#4ADE80";
    QString twitchChannel;   // Optional override (falls back to Scene/HUD Twitch channel)
    QString targetScene;     // OBS scene name to place widget on
    int sizePct = 28;        // 14..55% of canvas height (compact by default!)
    int posXPct = 76;        // 0..100% horizontal anchor
    int posYPct = 64;        // 0..100% vertical anchor
};

ToyboxConfig loadToyboxConfig();
void saveToyboxConfig(const ToyboxConfig &cfg);
QByteArray getToyboxConfigJson();
QByteArray getToyboxHtml();
bool addOrUpdateToyboxInScene(const ToyboxConfig &cfg, QString &summaryOut);
bool removeToyboxFromScene(const QString &sceneName, QString &summaryOut);
bool readToyboxTransformFromScene(const QString &sceneName, int &outSizePct, int &outPosXPct, int &outPosYPct);

} // namespace UbiqueScenes
