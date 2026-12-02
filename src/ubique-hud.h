#pragma once
#include <QColor>
#include <QString>
#include <vector>

namespace UbiqueHud {

struct HudConfig {
    bool visible = false;
    bool hideFromCapture = true;
    bool clickThrough = true;
    bool showChat = true;
    bool autoFadeChat = true;
    bool showStatusBar = false; // Optional telemetry strip (OFF by default)
    bool darkTheme = true;
    bool alwaysDark = true;     // Keep HUD dark over games even when dialog is light
    int colorScheme = 0;        // UbiqueTheme::ColorScheme (0..4)
    int opacityPct = 92;        // 15..100
    int chatFontSize = 15;      // 11..18
    QString twitchChannel;
    QString daToken;            // DonationAlerts widget URL or secret token
    bool showDonations = true;  // Show DonationAlerts banner above chat
    bool pinLastDonation = false; // Keep last donation pinned instead of 15s popup
};

struct HudTelemetry {
    bool isStreaming = false;
    bool isRecording = false;
    int streamSeconds = 0;
    double fps = 60.0;
    int droppedFrames = 0;
    QString sceneName;
    bool micMuted = false;
    float micDb = -100.0f;
    bool isTalking = false;
    int camMode = 0;          // 0=CAM, 1=PNG
    bool privacyBlur = false;
    int voiceFx = 0;          // 0=Off, 1=Radio, 2=Hall, 3=Mega
    bool voiceEnabled = false;
};

void init();
void shutdown();

HudConfig getConfig();
void applyConfig(const HudConfig &cfg);

void toggleVisible();
void toggleClickThrough();
bool isVisible();
bool isClickThrough();

void snapToCorner(int corner); // 0=TL, 1=TR, 2=BL, 3=BR
void pushTelemetry(const HudTelemetry &t);
void triggerTestDonation();

// Live Twitch IRC bridge for OBS Scene Chat widgets (independent from HUD channel)
void setSceneChatChannel(const QString &channel);
QByteArray getSceneChatJson();
QByteArray getSceneEmotesJson();
QByteArray getRecentChatJson();

// Independent Twitch IRC bridge for PNGTuber floating SMS notifications (!смс)
struct SmsChatMsg {
    QString user;
    QString text;
    QColor color;
    qint64 timestampMs = 0;
};
void setSmsChatChannel(const QString &channel);
std::vector<SmsChatMsg> getSmsChatMessages();

} // namespace UbiqueHud
