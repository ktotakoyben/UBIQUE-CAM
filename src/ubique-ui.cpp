#include "ubique-common.h"
#include "ubique-dshow.h"
#include "ubique-backup.h"
#include "ubique-hud.h"
#include "ubique-remote.h"
#include "ubique-scenes.h"
#include "ubique-fishing.h"
#include "ubique-input.h"
#include "ubique-keytyper.h"
#include "ubique-transition.h"
#include "ubique-theme.h"
#include "ubique-logo.hpp"
#include "ubique-pro-eq.hpp"
#include "ubique-widgets.hpp"
#include <obs-frontend-api.h>

#include <QAbstractItemView>
#include <QApplication>
#include <QBuffer>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLinearGradient>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMetaObject>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QRadialGradient>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

// ============================================================================
//  UBIQUE STUDIO — UNIFIED APPLE HIG SURFACE QSS (Light & Dark × 5 Palettes)
// ============================================================================
static const char *NODAL_LIGHT_QSS = R"(
QDialog#UbiqueStudioRoot {
    background-color: transparent;
    color: @TEXT_PRIMARY@;
    font-family: "Inter", "Segoe UI", sans-serif;
    font-size: 13px;
}
QDialog, QMessageBox {
    background-color: @CARD_BG@;
    color: @TEXT_PRIMARY@;
    font-family: "Inter", "Segoe UI", sans-serif;
    font-size: 13px;
}
QScrollArea {
    background: transparent;
    border: none;
}
QScrollArea > QWidget > QWidget {
    background: transparent;
}
QScrollBar:vertical {
    background: rgba(15, 23, 42, 0.04);
    border: none;
    border-radius: 3px;
    width: 6px;
    margin: 6px 2px 6px 2px;
}
QScrollBar::handle:vertical {
    background: rgba(100, 116, 139, 0.36);
    border: none;
    border-radius: 3px;
    min-height: 36px;
}
QScrollBar::handle:vertical:hover {
    background: @ACCENT@;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical,
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::up-arrow:vertical, QScrollBar::down-arrow:vertical {
    background: none;
    border: none;
    height: 0px;
    width: 0px;
}
QLabel {
    color: @TEXT_PRIMARY@;
    background: transparent;
    font-size: 13px;
}
QLabel[role="muted"] {
    color: @TEXT_MUTED@;
    font-size: 12px;
}
QLabel[role="cardTitle"] {
    color: @TEXT_PRIMARY@;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: -0.2px;
}
QLabel[role="cardSub"] {
    color: @TEXT_MUTED@;
    font-size: 10px;
    font-weight: 700;
    letter-spacing: 0.8px;
}
QLabel[role="valBadge"] {
    font-family: "Cascadia Mono", "Consolas", monospace;
    font-size: 11px;
    font-weight: 700;
    color: @TEXT_PRIMARY@;
    background-color: @VAL_BADGE_BG@;
    border: none;
    border-radius: 8px;
    padding: 4px 8px;
}
QFrame[role="navBar"] {
    background-color: @NAV_BG@;
    border: 1px solid rgba(255, 255, 255, 0.72);
    border-radius: 18px;
}
QFrame[role="segTrack"] {
    background-color: @CONTROL_BG@;
    border: none;
    border-radius: 13px;
}
QFrame[role="bentoCard"] {
    background-color: @CARD_BG@;
    border: 1px solid @CARD_BORDER@;
    border-radius: 18px;
}
QFrame[role="glassCard"] {
    background-color: rgba(255, 255, 255, 0.74);
    border: 1px solid rgba(255, 255, 255, 0.90);
    border-radius: 16px;
}
QPushButton {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 7px 14px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: @CONTROL_HOVER@;
}
QPushButton:pressed {
    background-color: @CONTROL_PRESSED@;
}
QPushButton[role="navPill"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: none;
    border-radius: 14px;
    padding: 7px 14px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="navPill"]:hover {
    color: @TEXT_PRIMARY@;
    background-color: rgba(15, 23, 42, 0.05);
}
QPushButton[role="navPill"]:checked {
    background-color: @PILL_ACTIVE_BG@;
    color: @PILL_ACTIVE_FG@;
    font-weight: 700;
}
QPushButton[role="modePill"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: none;
    border-radius: 10px;
    padding: 6px 13px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="modePill"]:hover {
    color: @TEXT_PRIMARY@;
    background-color: rgba(15, 23, 42, 0.05);
}
QPushButton[role="modePill"]:checked {
    background-color: @PILL_ACTIVE_BG@;
    color: @PILL_ACTIVE_FG@;
    font-weight: 700;
}
QPushButton[role="preset"] {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 7px 11px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="preset"]:hover {
    background-color: @ACCENT_SOFT@;
    color: @ACCENT@;
}
QPushButton[role="dangerGhost"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: 1px solid rgba(15, 23, 42, 0.14);
    border-radius: 10px;
    padding: 6px 12px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="dangerGhost"]:hover {
    background-color: rgba(239, 68, 68, 0.12);
    color: #DC2626;
    border: 1px solid rgba(239, 68, 68, 0.45);
}
QPushButton[role="primaryDark"] {
    background-color: @PRIMARY_BG@;
    color: @PRIMARY_FG@;
    border: none;
    border-radius: 11px;
    padding: 8px 18px;
    font-size: 12px;
    font-weight: 700;
}
QPushButton[role="primaryDark"]:hover {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
}
QPushButton[role="accentCoral"] {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
    border: none;
    border-radius: 11px;
    padding: 8px 16px;
    font-size: 12px;
    font-weight: 700;
}
QPushButton[role="accentCoral"]:hover {
    background-color: @ACCENT_HOVER@;
}
QPushButton[role="dangerGhost"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: 1px solid rgba(255, 255, 255, 0.14);
    border-radius: 10px;
    padding: 6px 12px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="dangerGhost"]:hover {
    background-color: rgba(239, 68, 68, 0.16);
    color: #F87171;
    border: 1px solid rgba(248, 113, 113, 0.45);
}
QComboBox {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 6px 28px 6px 12px;
    min-height: 22px;
    font-size: 12px;
    font-weight: 600;
}
QComboBox:hover {
    background-color: @CONTROL_HOVER@;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 26px;
    border: none;
    background: transparent;
}
QCheckBox {
    color: @TEXT_PRIMARY@;
    spacing: 9px;
    font-size: 13px;
    font-weight: 500;
}
QCheckBox::indicator {
    width: 18px;
    height: 18px;
    background-color: @CONTROL_BG@;
    border: none;
    border-radius: 6px;
}
QCheckBox::indicator:hover {
    background-color: @CONTROL_HOVER@;
}
QCheckBox::indicator:checked {
    background-color: @ACCENT@;
}
)";

static const char *NODAL_DARK_DIALOG_QSS = R"(
QDialog#UbiqueStudioRoot {
    background-color: transparent;
    color: @TEXT_PRIMARY@;
    font-family: "Inter", "Segoe UI", sans-serif;
    font-size: 13px;
}
QDialog, QMessageBox {
    background-color: @CARD_BG@;
    color: @TEXT_PRIMARY@;
    font-family: "Inter", "Segoe UI", sans-serif;
    font-size: 13px;
}
QScrollArea {
    background: transparent;
    border: none;
}
QScrollArea > QWidget > QWidget {
    background: transparent;
}
QLabel {
    color: @TEXT_PRIMARY@;
    background: transparent;
    font-size: 13px;
}
QLabel[role="muted"] {
    color: @TEXT_MUTED@;
    font-size: 12px;
}
QLabel[role="cardTitle"] {
    color: @TEXT_PRIMARY@;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: -0.2px;
}
QLabel[role="cardSub"] {
    color: @TEXT_MUTED@;
    font-size: 10px;
    font-weight: 700;
    letter-spacing: 0.8px;
}
QLabel[role="valBadge"] {
    font-family: "Cascadia Mono", "Consolas", monospace;
    font-size: 11px;
    font-weight: 700;
    color: @TEXT_PRIMARY@;
    background-color: @VAL_BADGE_BG@;
    border: none;
    border-radius: 8px;
    padding: 4px 8px;
}
QFrame[role="navBar"] {
    background-color: @NAV_BG@;
    border: 1px solid @CARD_BORDER@;
    border-radius: 18px;
}
QFrame[role="segTrack"] {
    background-color: @CONTROL_BG@;
    border: none;
    border-radius: 13px;
}
QFrame[role="bentoCard"] {
    background-color: @CARD_BG@;
    border: 1px solid @CARD_BORDER@;
    border-radius: 18px;
}
QFrame[role="glassCard"] {
    background-color: rgba(255, 255, 255, 0.06);
    border: 1px solid @CARD_BORDER@;
    border-radius: 16px;
}
QPushButton {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 7px 14px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: @CONTROL_HOVER@;
}
QPushButton:pressed {
    background-color: @CONTROL_PRESSED@;
}
QPushButton[role="navPill"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: none;
    border-radius: 14px;
    padding: 7px 14px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="navPill"]:hover {
    color: @TEXT_PRIMARY@;
    background-color: rgba(255, 255, 255, 0.06);
}
QPushButton[role="navPill"]:checked {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
    font-weight: 700;
}
QPushButton[role="modePill"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: none;
    border-radius: 10px;
    padding: 6px 13px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="modePill"]:hover {
    color: @TEXT_PRIMARY@;
    background-color: rgba(255, 255, 255, 0.06);
}
QPushButton[role="modePill"]:checked {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
    font-weight: 700;
}
QPushButton[role="preset"] {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 7px 11px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="preset"]:hover {
    background-color: @ACCENT_SOFT@;
    color: @TEXT_PRIMARY@;
}
QPushButton[role="primaryDark"] {
    background-color: @PRIMARY_BG@;
    color: @PRIMARY_FG@;
    border: none;
    border-radius: 11px;
    padding: 8px 18px;
    font-size: 12px;
    font-weight: 700;
}
QPushButton[role="primaryDark"]:hover {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
}
QPushButton[role="accentCoral"] {
    background-color: @ACCENT@;
    color: @ACCENT_FG@;
    border: none;
    border-radius: 11px;
    padding: 8px 16px;
    font-size: 12px;
    font-weight: 700;
}
QPushButton[role="accentCoral"]:hover {
    background-color: @ACCENT_HOVER@;
}
QPushButton[role="dangerGhost"] {
    background-color: transparent;
    color: @TEXT_MUTED@;
    border: 1px solid rgba(255, 255, 255, 0.14);
    border-radius: 10px;
    padding: 6px 12px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton[role="dangerGhost"]:hover {
    background-color: rgba(239, 68, 68, 0.16);
    color: #F87171;
    border: 1px solid rgba(248, 113, 113, 0.45);
}
QComboBox {
    background-color: @CONTROL_BG@;
    color: @TEXT_PRIMARY@;
    border: none;
    border-radius: 10px;
    padding: 6px 28px 6px 12px;
    min-height: 22px;
    font-size: 12px;
    font-weight: 600;
}
QComboBox:hover {
    background-color: @CONTROL_HOVER@;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 26px;
    border: none;
    background: transparent;
}
QCheckBox {
    color: @TEXT_PRIMARY@;
    spacing: 9px;
    font-size: 13px;
    font-weight: 500;
}
QCheckBox::indicator {
    width: 18px;
    height: 18px;
    background-color: @CONTROL_BG@;
    border: none;
    border-radius: 6px;
}
QCheckBox::indicator:hover {
    background-color: @CONTROL_HOVER@;
}
QCheckBox::indicator:checked {
    background-color: @ACCENT@;
}
)";

// ============================================================================
//  NODAL DARK THEME (OBS Dock Panel — harmonizes with OBS dark UI)
// ============================================================================
static const char *NODAL_DARK_DOCK_QSS = R"(
QWidget#UbiqueDockRoot {
    background-color: #14161B;
    color: #F8FAFC;
    font-family: "Inter", "Segoe UI", sans-serif;
    font-size: 13px;
}
QLabel {
    color: #F1F3F7;
    background: transparent;
}
QLabel[role="muted"] {
    color: #8B93A3;
    font-size: 11px;
}
QFrame[role="dockCard"] {
    background-color: #1B1E26;
    border: 1px solid #262A35;
    border-radius: 12px;
}
QPushButton {
    background-color: #20242E;
    color: #F1F3F7;
    border: 1px solid #2D3240;
    border-radius: 9px;
    padding: 6px 11px;
    font-size: 11px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: #292E3B;
    border-color: #3D4456;
}
QPushButton[role="modePill"] {
    background-color: #1B1E26;
    color: #8B93A3;
    border: 1px solid #2A2F3C;
    border-radius: 10px;
    padding: 7px 10px;
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.4px;
}
QPushButton[role="modePill"]:hover {
    color: #F1F3F7;
    border-color: #3E4558;
}
QPushButton[role="modePill"]:checked {
    background-color: #EC5B2A;
    color: #FFFFFF;
    border-color: #EC5B2A;
}
QPushButton[role="preset"] {
    background-color: #1B1E26;
    color: #C5CBD6;
    border: 1px solid #2A2F3C;
    border-radius: 9px;
    padding: 6px 8px;
    font-size: 11px;
    font-weight: 600;
}
QPushButton[role="preset"]:hover {
    border-color: #EC5B2A;
    color: #FFFFFF;
    background-color: #252020;
}
QPushButton[role="openMain"] {
    background-color: #F1F3F7;
    color: #111318;
    border: none;
    border-radius: 10px;
    padding: 8px 12px;
    font-size: 11px;
    font-weight: 700;
}
QPushButton[role="openMain"]:hover {
    background-color: #FFFFFF;
}
QComboBox {
    background-color: #1B1E26;
    color: #F1F3F7;
    border: 1px solid #2D3240;
    border-radius: 9px;
    padding: 5px 24px 5px 10px;
    min-height: 20px;
}
QComboBox:hover {
    border-color: #EC5B2A;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 22px;
    border-left: 1px solid #2A2F3C;
    background: transparent;
}
QComboBox::down-arrow {
    width: 0px;
    height: 0px;
    border-left: 4px solid transparent;
    border-right: 4px solid transparent;
    border-top: 5px solid #8B93A3;
}
)";

// ============================================================================
//  Thread-safe global filter registry
// ============================================================================
class UbiqueCamDialog;
static std::mutex g_registry_mutex;
static std::vector<struct ubique_cam_data *> g_filters;
static std::vector<struct ubique_voice_data *> g_voices;
static std::map<struct ubique_cam_data *, QPointer<UbiqueCamDialog>> g_dialogs;
static QPointer<UbiqueCamDialog> g_standalone_voice_dialog;

static bool isFilterAliveLocked(struct ubique_cam_data *filter)
{
    return filter && std::find(g_filters.begin(), g_filters.end(), filter) != g_filters.end();
}

// ============================================================================
//  PNGTuber Floating SMS Bubble Renderer (iMessage / macOS Glass Notification)
// ============================================================================
static QImage renderSmsBubbleRgba(const QString &user, const QString &text,
                                  const QColor &userColor, bool lightStyle,
                                  const QColor &accent)
{
    const int kW = 540;
    const int pad = 16;      // outer shadow margin
    const int cardPadX = 20;
    const int cardPadY = 16;

    QFont bodyFont("Inter");
    bodyFont.setPixelSize(18);
    bodyFont.setWeight(QFont::Medium);

    QFontMetrics fmBody(bodyFont);
    const int textMaxW = kW - pad * 2 - cardPadX * 2;
    QRect textBounds = fmBody.boundingRect(QRect(0, 0, textMaxW, 84), Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, text);
    int textH = std::clamp(textBounds.height() + 4, 24, 78);

    const int headerH = 26;
    const int cardH = cardPadY + headerH + 8 + textH + cardPadY;
    const int kH = cardH + pad * 2;

    QImage img(kW, kH, QImage::Format_RGBA8888);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    QRectF card(pad, pad, kW - pad * 2, cardH);

    // Multi-pass soft drop shadow
    p.setPen(Qt::NoPen);
    for (int s = 3; s >= 1; s--) {
        QColor sh(0, 0, 0, lightStyle ? (14 * (4 - s)) : (28 * (4 - s)));
        p.setBrush(sh);
        p.drawRoundedRect(card.adjusted(-s * 1.5, s * 2.5, s * 1.5, s * 4.5), 22.0 + s, 22.0 + s);
    }

    // Frosted glass card body
    QLinearGradient bgGrad(card.topLeft(), card.bottomLeft());
    if (lightStyle) {
        bgGrad.setColorAt(0.0, QColor(255, 255, 255, 246));
        bgGrad.setColorAt(1.0, QColor(242, 245, 252, 238));
    } else {
        bgGrad.setColorAt(0.0, QColor(26, 31, 44, 240));
        bgGrad.setColorAt(1.0, QColor(15, 19, 28, 234));
    }
    p.setBrush(bgGrad);
    p.setPen(QPen(lightStyle ? QColor(255, 255, 255, 250) : QColor(255, 255, 255, 38), 1.4));
    p.drawRoundedRect(card, 20.0, 20.0);

    // Top-left message badge icon (rounded square in accent tint)
    QRectF icoRect(card.left() + cardPadX, card.top() + cardPadY + 1, 24, 24);
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawRoundedRect(icoRect, 7.5, 7.5);
    // Tiny chat bubble glyph inside badge
    p.setBrush(UbiqueTheme::contrastInk(accent));
    p.drawRoundedRect(icoRect.adjusted(5.5, 6.0, -5.5, -7.5), 3.0, 3.0);
    QPainterPath tail;
    tail.moveTo(icoRect.left() + 8.0, icoRect.bottom() - 7.5);
    tail.lineTo(icoRect.left() + 6.0, icoRect.bottom() - 4.0);
    tail.lineTo(icoRect.left() + 11.5, icoRect.bottom() - 7.5);
    p.drawPath(tail);

    // Author name with contrast-adapted Twitch color
    QColor uCol = userColor.isValid() ? userColor : accent;
    int h = 0, s = 0, l = 0;
    uCol.getHsl(&h, &s, &l);
    if (!lightStyle && l < 155) uCol = QColor::fromHsl(h, std::max(s, 155), 175);
    else if (lightStyle && l > 120) uCol = QColor::fromHsl(h, std::max(s, 165), 98);

    QFont userFont("Inter");
    userFont.setPixelSize(16);
    userFont.setWeight(QFont::Bold);
    p.setFont(userFont);
    p.setPen(uCol);
    QRectF userRect(icoRect.right() + 10, card.top() + cardPadY, card.width() - cardPadX * 2 - 110, headerH);
    p.drawText(userRect, Qt::AlignVCenter | Qt::AlignLeft, QFontMetrics(userFont).elidedText(user, Qt::ElideRight, (int)userRect.width()));

    // Right subtle "СМС • сейчас" label
    QFont metaFont("Inter");
    metaFont.setPixelSize(12);
    metaFont.setWeight(QFont::DemiBold);
    p.setFont(metaFont);
    p.setPen(lightStyle ? QColor(100, 116, 139, 210) : QColor(148, 163, 184, 195));
    p.drawText(QRectF(card.right() - cardPadX - 96, card.top() + cardPadY, 96, headerH),
               Qt::AlignVCenter | Qt::AlignRight, "СМС • сейчас");

    // Message body text
    p.setFont(bodyFont);
    p.setPen(lightStyle ? QColor("#0F172A") : QColor("#F8FAFC"));
    QRectF bodyRect(card.left() + cardPadX, card.top() + cardPadY + headerH + 8, textMaxW, textH);
    p.drawText(bodyRect, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, text);

    return img;
}

static qint64 g_smsLastSeenTs = 0;
static qint64 g_smsLastFiredMs = 0;

static void pollPngSmsNotifications()
{
    QString targetChan;
    int smsMode = 0;
    QString smsCmd = "!смс";
    int smsPos = 0;
    int smsStyle = 0;
    float smsDur = 6.0f;
    float smsCooldown = 5.0f;
    std::vector<struct ubique_cam_data *> activeFilters;

    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *f : g_filters) {
            obs_source_t *src = ubique_get_source(f);
            if (!src) continue;
            obs_data_t *s = obs_source_get_settings(src);
            if (!s) continue;
            bool en = obs_data_get_bool(s, "sms_enable");
            QString ch = QString::fromUtf8(obs_data_get_string(s, "sms_channel")).trimmed();
            if (en && !ch.isEmpty()) {
                if (targetChan.isEmpty()) {
                    targetChan = ch;
                    smsMode = (int)obs_data_get_int(s, "sms_mode");
                    QString c = QString::fromUtf8(obs_data_get_string(s, "sms_command")).trimmed();
                    if (!c.isEmpty()) smsCmd = c;
                    smsPos = (int)obs_data_get_int(s, "sms_pos");
                    smsStyle = (int)obs_data_get_int(s, "sms_style");
                    smsDur = (float)obs_data_get_double(s, "sms_duration");
                    smsCooldown = (float)obs_data_get_double(s, "sms_cooldown");
                }
                activeFilters.push_back(f);
            }
            obs_data_release(s);
        }
    }

    if (activeFilters.empty() || targetChan.isEmpty()) {
        UbiqueHud::setSmsChatChannel(QString());
        return;
    }

    UbiqueHud::setSmsChatChannel(targetChan);
    auto msgs = UbiqueHud::getSmsChatMessages();
    if (msgs.empty()) return;

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (g_smsLastSeenTs == 0) {
        // Initialize watermark to latest existing message so old history doesn't fire on startup
        g_smsLastSeenTs = msgs.back().timestampMs;
        return;
    }

    const QString cmdLower = smsCmd.toLower();
    const QString mentionLower = "@" + targetChan.toLower();

    for (const auto &m : msgs) {
        if (m.timestampMs <= g_smsLastSeenTs) continue;
        g_smsLastSeenTs = m.timestampMs;

        QString body = m.text.trimmed();
        bool matched = false;
        if (smsMode == 0) {
            // Command mode (e.g. "!смс привет")
            if (body.toLower().startsWith(cmdLower)) {
                QString after = body.mid(cmdLower.length());
                if (after.isEmpty() || after[0].isSpace()) {
                    body = after.trimmed();
                    if (!body.isEmpty()) matched = true;
                }
            }
        } else if (smsMode == 1) {
            matched = !body.isEmpty();
        } else {
            // Mentions mode (@channel)
            if (body.toLower().contains(mentionLower)) matched = true;
        }

        if (!matched) continue;
        if (smsCooldown > 0.0f && (nowMs - g_smsLastFiredMs) < (qint64)(smsCooldown * 1000.0f)) {
            continue;
        }
        g_smsLastFiredMs = nowMs;

        QSettings prefs("UbiqueStudio", "UbiqueCam");
        int sch = std::clamp(prefs.value("colorScheme", 0).toInt(), 0, UbiqueTheme::SCHEME_COUNT - 1);
        bool lightStyle = (smsStyle == 1);
        auto pal = UbiqueTheme::getPalette(sch, !lightStyle);

        QImage bubble = renderSmsBubbleRgba(m.user, body, m.color, lightStyle, pal.accent);
        if (!bubble.isNull()) {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            for (auto *f : activeFilters) {
                if (isFilterAliveLocked(f)) {
                    ubique_set_sms_overlay(f, bubble.constBits(), (uint32_t)bubble.width(),
                                           (uint32_t)bubble.height(), smsDur, smsPos, 1.0f);
                }
            }
        }
        break;
    }
}

static bool isVoiceAliveLocked(struct ubique_voice_data *voice)
{
    return voice && std::find(g_voices.begin(), g_voices.end(), voice) != g_voices.end();
}

static QString getFilterDisplayLabelLocked(struct ubique_cam_data *filter)
{
    if (!isFilterAliveLocked(filter)) return "(Удалён)";
    obs_source_t *src = ubique_get_source(filter);
    if (!src) return "UBIQUE CAM";
    obs_source_t *parent = obs_filter_get_parent(src);
    QString filterName = QString::fromUtf8(obs_source_get_name(src));
    if (parent) {
        QString parentName = QString::fromUtf8(obs_source_get_name(parent));
        return QString("%1 — %2").arg(parentName, filterName);
    }
    return filterName;
}

static void styleCombo(QComboBox *combo, bool dark, const UbiqueTheme::Palette &themePal)
{
    auto *curStyle = dynamic_cast<UbiqueComboChevronStyle *>(combo->style());
    if (!curStyle) {
        curStyle = new UbiqueComboChevronStyle(dark);
        curStyle->setParent(combo);
        combo->setStyle(curStyle);
    } else {
        curStyle->setDark(dark);
    }

    QPalette pal = combo->palette();
    QColor bg = dark ? QColor("#1A1F2B") : QColor("#FFFFFF");
    QColor fg = themePal.textPrimary;
    QColor hiBg = themePal.accentSoft;
    QColor hiFg = dark ? QColor("#FFFFFF") : themePal.accent;

    pal.setColor(QPalette::Window, bg);
    pal.setColor(QPalette::Base, bg);
    pal.setColor(QPalette::Text, fg);
    pal.setColor(QPalette::WindowText, fg);
    pal.setColor(QPalette::ButtonText, fg);
    pal.setColor(QPalette::Highlight, hiBg);
    pal.setColor(QPalette::HighlightedText, hiFg);
    combo->setPalette(pal);

    combo->setCursor(Qt::PointingHandCursor);
    QString cbBg    = dark ? "rgba(255,255,255,0.075)" : "rgba(15,23,42,0.055)";
    QString cbHover = dark ? "rgba(255,255,255,0.125)" : "rgba(15,23,42,0.095)";
    QString cbBdr   = dark ? "rgba(255,255,255,0.20)"  : "rgba(15,23,42,0.20)";
    combo->setStyleSheet(QString(
        "QComboBox { background-color: %1; color: %2; border: 1px solid %3; border-radius: 10px; "
        "padding: 6px 30px 6px 12px; font-size: 12px; font-weight: 600; min-height: 20px; }"
        "QComboBox:hover { background-color: %4; border: 1px solid %5; }"
        "QComboBox:focus, QComboBox:on { border: 1.5px solid %5; }"
        "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 28px; border: none; background: transparent; }"
        "QComboBox::down-arrow { image: none; width: 0px; height: 0px; }")
        .arg(cbBg, fg.name(), cbBdr, cbHover, themePal.accent.name()));

    if (auto *v = combo->view()) {
        v->setPalette(pal);
        v->setStyleSheet(QString(
            "QAbstractItemView { background-color: %1; color: %2; border: 1px solid %3; outline: none; padding: 4px; border-radius: 10px; }"
            "QAbstractItemView::item { background-color: transparent; color: %2; padding: 6px 10px; min-height: 22px; border-radius: 7px; }"
            "QAbstractItemView::item:selected, QAbstractItemView::item:hover { background-color: %4; color: %5; }")
            .arg(bg.name(), fg.name(), UbiqueTheme::rgbaStr(themePal.border),
                 UbiqueTheme::rgbaStr(hiBg), hiFg.name()));
    }
}

static void styleCombo(QComboBox *combo, bool dark)
{
    styleCombo(combo, dark, UbiqueTheme::getPalette(UbiqueTheme::SCHEME_NODAL, dark));
}

// ============================================================================
//  CUSTOM WIDGET 1: TickSlider (Nodal "Trending Sectors" vertical tick slider)
// ============================================================================
class TickSlider : public QWidget {
public:
    TickSlider(int minV, int maxV, std::function<void(int)> onChanged, QWidget *parent = nullptr)
        : QWidget(parent), m_min(minV), m_max(std::max(minV + 1, maxV)), m_val(minV), m_onChanged(std::move(onChanged))
    {
        setFixedHeight(26);
        setMinimumWidth(120);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setValue(int v, bool emitSignal = false)
    {
        int clamped = std::clamp(v, m_min, m_max);
        if (clamped == m_val) return;
        m_val = clamped;
        update();
        if (emitSignal && m_onChanged) m_onChanged(m_val);
    }

    int value() const { return m_val; }
    void setDarkTheme(bool dark, const QColor &accent = QColor("#EC5B2A"))
    {
        if (m_dark != dark || m_accent != accent) {
            m_dark = dark;
            m_accent = accent;
            update();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int padX = 6;
        const int trackW = std::max(10, width() - padX * 2);
        const double t = (double)(m_val - m_min) / (double)(m_max - m_min);
        const double thumbX = padX + t * trackW;

        const int tickCount = std::clamp(trackW / 5, 20, 64);
        const int cy = height() / 2;

        for (int i = 0; i < tickCount; i++) {
            double frac = (double)i / (double)(tickCount - 1);
            double x = padX + frac * trackW;
            bool active = (x <= thumbX + 0.5);

            QColor col;
            if (active) {
                double proximity = (t > 0.001) ? std::clamp(frac / t, 0.0, 1.0) : 0.0;
                if (proximity > 0.45) {
                    double k = (proximity - 0.45) / 0.55;
                    int r = (int)((m_dark ? 110 : 168) + k * (m_accent.red() - (m_dark ? 110 : 168)));
                    int g = (int)((m_dark ? 120 : 176) + k * (m_accent.green() - (m_dark ? 120 : 176)));
                    int b = (int)((m_dark ? 140 : 192) + k * (m_accent.blue() - (m_dark ? 140 : 192)));
                    col = QColor(r, g, b);
                } else {
                    col = m_dark ? QColor("#64748B") : QColor("#A0A8B8");
                }
            } else {
                col = m_dark ? QColor("#2A303E") : QColor("#E2E6EE");
            }

            p.setPen(Qt::NoPen);
            p.setBrush(col);
            double tickH = active ? 13.0 : 11.0;
            p.drawRoundedRect(QRectF(x - 0.9, cy - tickH * 0.5, 1.8, tickH), 0.9, 0.9);
        }

        p.setPen(Qt::NoPen);
        p.setBrush(m_dark ? QColor("#F8FAFC") : QColor("#111318"));
        p.drawRoundedRect(QRectF(thumbX - 2.0, cy - 10.0, 4.0, 20.0), 2.0, 2.0);
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            m_dragging = true;
            updateFromX(e->position().x());
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (m_dragging) updateFromX(e->position().x());
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) m_dragging = false;
    }

    void wheelEvent(QWheelEvent *e) override
    {
        // Protect against accidental scroll-wheel changes while scrolling the panel;
        // hold Ctrl + Wheel to fine-tune slider intentionally.
        if (e->modifiers() & Qt::ControlModifier) {
            int step = std::max(1, (m_max - m_min) / 40);
            int delta = (e->angleDelta().y() > 0) ? step : -step;
            setValue(m_val + delta, true);
            e->accept();
            return;
        }
        e->ignore();
    }

private:
    int m_min;
    int m_max;
    int m_val;
    bool m_dragging = false;
    bool m_dark = false;
    QColor m_accent = QColor("#EC5B2A");
    std::function<void(int)> m_onChanged;

    void updateFromX(double x)
    {
        const double padX = 6.0;
        const double trackW = std::max(10.0, (double)width() - padX * 2.0);
        double t = std::clamp((x - padX) / trackW, 0.0, 1.0);
        int v = m_min + (int)std::round(t * (m_max - m_min));
        setValue(v, true);
    }
};

// ============================================================================
//  CUSTOM WIDGET 2: OrbitalPulseDial (Left Hero Sphere + Live Coral Arc)
// ============================================================================
class OrbitalPulseDial : public QWidget {
public:
    explicit OrbitalPulseDial(std::function<void()> onToggleMode, QWidget *parent = nullptr)
        : QWidget(parent), m_onToggleMode(std::move(onToggleMode))
    {
        setFixedSize(236, 266);
        setCursor(Qt::PointingHandCursor);
        setToolTip("Нажми на сферу, чтобы переключить Камера ↔ PNGTuber");
    }

    void setThemeColors(const QColor &accent, const QColor &signal, bool dark = false)
    {
        if (m_accent != accent || m_signal != signal || m_dark != dark) {
            m_accent = accent;
            m_signal = signal;
            m_dark = dark;
            update();
        }
    }

    void setState(float db, float threshDb, bool talking, int mode)
    {
        float norm = std::clamp((db + 75.0f) / 75.0f, 0.0f, 1.0f);
        m_smoothLevel += (norm - m_smoothLevel) * 0.28f;
        m_db = db;
        m_thresh = threshDb;
        m_talking = talking;
        m_mode = mode;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Dial center positioned cleanly in upper area; level capsule sits directly below
        const QPointF c(width() * 0.5, 114.0);
        const double outerR = 92.0;
        const double midR   = 74.0;
        const double sphereR = 62.0;

        // Soft ambient halo behind sphere
        QRadialGradient halo(c, outerR + 18);
        if (m_dark) {
            QColor g0 = m_accent; g0.setAlpha(46);
            QColor g1 = m_accent; g1.setAlpha(14);
            QColor g2 = m_accent; g2.setAlpha(0);
            halo.setColorAt(0.0, g0);
            halo.setColorAt(0.6, g1);
            halo.setColorAt(1.0, g2);
        } else {
            halo.setColorAt(0.0, QColor(255, 255, 255, 130));
            halo.setColorAt(0.58, QColor(255, 255, 255, 42));
            halo.setColorAt(1.0, QColor(255, 255, 255, 0));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(c, outerR + 18, outerR + 18);

        // Concentric fine orbital rings
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 34) : QColor(255, 255, 255, 120), 1.2));
        p.drawEllipse(c, outerR, outerR);
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 20) : QColor(255, 255, 255, 80), 1.0));
        p.drawEllipse(c, midR, midR);

        // Threshold tick mark on the orbital ring
        double threshNorm = std::clamp((m_thresh + 75.0f) / 75.0f, 0.0f, 1.0f);
        double startDeg = 220.0;
        double maxSweep = 260.0;
        double threshDeg = startDeg - (18.0 + threshNorm * (maxSweep - 18.0));
        double threshRad = threshDeg * 3.1415926535 / 180.0;
        QPointF tIn(c.x() + (outerR - 4.0) * std::cos(threshRad), c.y() - (outerR - 4.0) * std::sin(threshRad));
        QPointF tOut(c.x() + (outerR + 4.0) * std::cos(threshRad), c.y() - (outerR + 4.0) * std::sin(threshRad));
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 110) : QColor(15, 23, 42, 70), 1.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(tIn, tOut);

        // Live audio arc sweeping clockwise across top
        double sweepDeg = 22.0 + m_smoothLevel * (maxSweep - 22.0);
        QRectF arcRect(c.x() - outerR, c.y() - outerR, outerR * 2, outerR * 2);

        // Soft glow under arc
        QColor glowCol = m_accent;
        glowCol.setAlpha(m_dark ? 82 : 58);
        p.setPen(QPen(glowCol, 8.0, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arcRect, (int)(startDeg * 16), (int)(-sweepDeg * 16));

        // Crisp accent arc
        p.setPen(QPen(m_accent, 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arcRect, (int)(startDeg * 16), (int)(-sweepDeg * 16));

        // Glowing knob dot at the tip of the arc
        double endRad = (startDeg - sweepDeg) * 3.1415926535 / 180.0;
        QPointF tip(c.x() + outerR * std::cos(endRad), c.y() - outerR * std::sin(endRad));
        p.setPen(QPen(m_accent, 2.2));
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(tip, 4.6, 4.6);

        // Soft drop shadow under 3D glass sphere
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, m_dark ? 85 : 26));
        p.drawEllipse(QPointF(c.x(), c.y() + 6.0), sphereR - 2.0, sphereR - 2.0);

        // Central frosted 3D glass sphere
        QRadialGradient sphereGrad(c.x() - 18, c.y() - 20, sphereR * 1.55);
        if (m_dark) {
            sphereGrad.setColorAt(0.0, QColor(58, 66, 86, 250));
            sphereGrad.setColorAt(0.55, QColor(34, 39, 54, 248));
            sphereGrad.setColorAt(1.0, QColor(20, 24, 35, 245));
        } else {
            sphereGrad.setColorAt(0.0, QColor(255, 255, 255, 255));
            sphereGrad.setColorAt(0.55, QColor(238, 241, 248, 248));
            sphereGrad.setColorAt(1.0, QColor(202, 209, 228, 238));
        }
        p.setPen(QPen(m_hovered ? m_accent : (m_dark ? QColor(255, 255, 255, 48) : QColor(255, 255, 255, 235)),
                      m_hovered ? 2.2 : 1.5));
        p.setBrush(sphereGrad);
        p.drawEllipse(c, sphereR, sphereR);

        // Top specular glass highlight inside sphere
        QRadialGradient spec(c.x() - 16, c.y() - 26, sphereR * 0.72);
        spec.setColorAt(0.0, QColor(255, 255, 255, m_dark ? 44 : 160));
        spec.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(spec);
        p.drawEllipse(QPointF(c.x() - 10, c.y() - 18), sphereR * 0.62, sphereR * 0.42);

        // Current mode label + explicit clickable target action
        QColor priInk = m_dark ? QColor("#F8FAFC") : QColor("#141226");
        QColor subInk = m_hovered ? m_accent : (m_dark ? QColor("#94A3B8") : QColor("#475569"));

        QFont fMode("Inter");
        fMode.setPixelSize(14);
        fMode.setWeight(QFont::ExtraBold);
        p.setFont(fMode);
        p.setPen(priInk);
        QString modeTxt = (m_mode == MODE_WEBCAM) ? "КАМЕРА" : "PNGTUBER";
        p.drawText(QRectF(c.x() - 54, c.y() - 18, 108, 20), Qt::AlignCenter, modeTxt);

        QFont fAct("Inter");
        fAct.setPixelSize(11);
        fAct.setWeight(QFont::DemiBold);
        p.setFont(fAct);
        p.setPen(subInk);
        QString targetTxt = (m_mode == MODE_WEBCAM) ? "⇄ PNGTuber" : "⇄ Камера";
        p.drawText(QRectF(c.x() - 54, c.y() + 4, 108, 18), Qt::AlignCenter, targetTxt);

        // Unified level capsule directly BELOW the sphere
        const double pillW = 114.0;
        const double pillH = 26.0;
        QRectF pill((width() - pillW) * 0.5, c.y() + outerR + 18.0, pillW, pillH);
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 34) : QColor(255, 255, 255, 210), 1.0));
        p.setBrush(m_dark ? QColor(255, 255, 255, 20) : QColor(255, 255, 255, 165));
        p.drawRoundedRect(pill, 13.0, 13.0);

        p.setPen(Qt::NoPen);
        p.setBrush(m_talking ? m_accent : m_signal);
        p.drawEllipse(QPointF(pill.left() + 14.0, pill.center().y()), 3.6, 3.6);

        QFont fDb("Cascadia Mono");
        fDb.setPixelSize(11);
        fDb.setWeight(QFont::Bold);
        p.setFont(fDb);
        p.setPen(priInk);
        QString dbStr = (m_db <= -95.0f) ? "Тишина" : QString("%1 дБ").arg(m_db, 0, 'f', 1);
        p.drawText(pill.adjusted(22, 0, -10, 0), Qt::AlignVCenter | Qt::AlignCenter, dbStr);
    }

    void enterEvent(QEnterEvent *) override { m_hovered = true; update(); }
    void leaveEvent(QEvent *) override { m_hovered = false; update(); }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton && m_onToggleMode) {
            m_onToggleMode();
        }
    }

private:
    float m_db = -100.0f;
    float m_thresh = -38.0f;
    float m_smoothLevel = 0.0f;
    bool m_talking = false;
    bool m_hovered = false;
    bool m_dark = false;
    int m_mode = MODE_WEBCAM;
    QColor m_accent = QColor("#EC5B2A");
    QColor m_signal = QColor("#DDF85A");
    std::function<void()> m_onToggleMode;
};

// ============================================================================
//  CUSTOM WIDGET 3: BentoSpectrumChart (Nodal "Portfolio Performance" bars)
// ============================================================================
class BentoSpectrumChart : public QWidget {
public:
    explicit BentoSpectrumChart(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFixedHeight(112);
        std::fill(std::begin(m_bands), std::end(m_bands), 0.0f);
    }

    void setBands(const float bands[32], float db)
    {
        for (int i = 0; i < 32; i++) {
            float target = std::clamp(bands[i], 0.0f, 1.0f);
            float k = (target > m_bands[i]) ? 0.55f : 0.22f;
            m_bands[i] += (target - m_bands[i]) * k;
        }
        m_db = db;
        update();
    }

    void setDarkTheme(bool dark, const QColor &accent = QColor("#EC5B2A"))
    {
        if (m_dark != dark || m_accent != accent) {
            m_dark = dark;
            m_accent = accent;
            update();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int padL = 8, padR = 8, padT = 10, padB = 10;
        const int w = width() - padL - padR;
        const int h = height() - padT - padB;

        p.setPen(QPen(m_dark ? QColor("#252A36") : QColor("#EEF1F6"), 1.0));
        for (int i = 0; i <= 3; i++) {
            int y = padT + (h * i) / 3;
            p.drawLine(padL, y, padL + w, y);
        }

        const float step = (float)w / 32.0f;
        const float barW = std::max(2.5f, step * 0.44f);
        for (int i = 0; i < 32; i++) {
            float val = std::max(0.06f, m_bands[i]);
            float barH = val * h;
            float x = padL + i * step + (step - barW) * 0.5f;
            float yTop = padT + h - barH;

            p.setPen(Qt::NoPen);
            p.setBrush(m_dark ? QColor("#2E3545") : QColor("#DCE2EC"));
            p.drawRoundedRect(QRectF(x, yTop, barW, barH), barW * 0.5f, barW * 0.5f);

            if (m_bands[i] > 0.08f) {
                float capH = std::min(barH, std::max(8.0f, barH * 0.34f));
                p.setBrush(m_accent);
                p.drawRoundedRect(QRectF(x, yTop, barW, capH), barW * 0.5f, barW * 0.5f);
            }
        }

        QRectF tip(width() - 98, 6, 90, 22);
        p.setPen(Qt::NoPen);
        p.setBrush(m_dark ? QColor("#F8FAFC") : QColor("#111318"));
        p.drawRoundedRect(tip, 8, 8);
        p.setPen(m_dark ? QColor("#0F1117") : QColor("#FFFFFF"));
        p.setFont(QFont("Cascadia Mono", 8, QFont::Bold));
        QString txt = (m_db <= -95.0f) ? "LIVE • -∞" : QString("PEAK %1").arg(m_db, 0, 'f', 0);
        p.drawText(tip, Qt::AlignCenter, txt);
    }

private:
    bool m_dark = false;
    QColor m_accent = QColor("#EC5B2A");
    float m_bands[32];
    float m_db = -100.0f;
};

// ============================================================================
//  CUSTOM WIDGET 4: BentoVuMeter (Fine vertical ticks — Light or Dark mode)
// ============================================================================
class BentoVuMeter : public QWidget {
public:
    explicit BentoVuMeter(bool darkMode = false, QWidget *parent = nullptr)
        : QWidget(parent), m_dark(darkMode)
    {
        setFixedHeight(22);
    }

    void setDarkTheme(bool dark, const QColor &accent = QColor("#EC5B2A"))
    {
        if (m_dark != dark || m_accent != accent) {
            m_dark = dark;
            m_accent = accent;
            update();
        }
    }

    void setValues(float db, float thresholdDb, bool talking)
    {
        if (std::fabs(db - m_db) < 0.25f && std::fabs(thresholdDb - m_thresh) < 0.1f && talking == m_talking) {
            return;
        }
        m_db = db;
        m_thresh = thresholdDb;
        m_talking = talking;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        p.setBrush(m_dark ? QColor("#14161B") : QColor("#F4F6FA"));
        p.setPen(m_dark ? QColor("#262A35") : QColor("#E5E9F0"));
        p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 7, 7);

        int pad = 5;
        int innerW = width() - pad * 2;
        int innerH = height() - pad * 2;
        int segments = 36;
        float segW = (float)innerW / (float)segments;

        float normDb = std::clamp((m_db + 80.0f) / 80.0f, 0.0f, 1.0f);
        int activeSegs = (int)(normDb * segments);

        for (int i = 0; i < segments; i++) {
            QRectF r(pad + i * segW + 0.8, pad, std::max(1.5, segW - 1.8), innerH);
            bool lit = (i < activeSegs);
            QColor col;
            if (i < 24) {
                col = lit ? (m_dark ? QColor("#E2E8F0") : QColor("#1E293B"))
                          : (m_dark ? QColor("#242834") : QColor("#E2E6EE"));
            } else if (i < 31) {
                col = lit ? m_accent : (m_dark ? QColor("#2D2220") : QColor("#F4E1DA"));
            } else {
                col = lit ? QColor("#DC2626") : (m_dark ? QColor("#301E20") : QColor("#F5DADA"));
            }
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawRoundedRect(r, 1.2, 1.2);
        }

        float normT = std::clamp((m_thresh + 80.0f) / 80.0f, 0.0f, 1.0f);
        int tx = pad + (int)(normT * innerW);
        p.setPen(QPen(m_talking ? m_accent : (m_dark ? QColor("#94A3B8") : QColor("#111318")), 2));
        p.drawLine(tx, 2, tx, height() - 3);
    }

private:
    bool m_dark = false;
    QColor m_accent = QColor("#EC5B2A");
    float m_db = -100.0f;
    float m_thresh = -38.0f;
    bool m_talking = false;
};

// ============================================================================
//  CUSTOM WIDGET 5: AvatarDropSlot (Light Bento Drop Tile)
// ============================================================================
class AvatarDropSlot : public QFrame {
public:
    AvatarDropSlot(const QString &labelText, std::function<void(const QString &)> onChanged, QWidget *parent = nullptr)
        : QFrame(parent), m_onChanged(std::move(onChanged))
    {
        setAcceptDrops(true);
        setFixedSize(124, 134);
        setCursor(Qt::PointingHandCursor);
        setStyleSheet(
            "QFrame { background-color: #F4F6FA; border: 1.5px dashed #CBD5E1; border-radius: 14px; }"
            "QFrame:hover { border-color: #EC5B2A; background-color: #FFF7F4; }");

        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(7, 7, 7, 7);
        lay->setSpacing(5);

        m_preview = new QLabel("PNG\nперетащи\nили кликни", this);
        m_preview->setAlignment(Qt::AlignCenter);
        m_preview->setStyleSheet(
            "QLabel { border: none; border-radius: 10px; background-color: #FFFFFF; "
            "color: #94A3B8; font-size: 10px; font-weight: 600; }");
        m_preview->setFixedSize(108, 92);

        m_caption = new QLabel(labelText, this);
        m_caption->setAlignment(Qt::AlignCenter);
        m_caption->setStyleSheet(
            "QLabel { border: none; background: transparent; color: #111318; "
            "font-size: 10px; font-weight: 700; letter-spacing: 0.4px; }");

        lay->addWidget(m_preview);
        lay->addWidget(m_caption);
    }

    void setDarkTheme(bool dark, const QColor &accent = QColor("#EC5B2A"))
    {
        QString acc = accent.name();
        if (dark) {
            setStyleSheet(QString(
                "QFrame { background-color: #11131A; border: 1.5px dashed #334155; border-radius: 14px; }"
                "QFrame:hover { border-color: %1; background-color: #1A1D26; }").arg(acc));
            m_preview->setStyleSheet(
                "QLabel { border: none; border-radius: 10px; background-color: #171B24; "
                "color: #64748B; font-size: 10px; font-weight: 600; }");
            m_caption->setStyleSheet(
                "QLabel { border: none; background: transparent; color: #F1F5F9; "
                "font-size: 10px; font-weight: 700; letter-spacing: 0.4px; }");
        } else {
            setStyleSheet(QString(
                "QFrame { background-color: #F4F6FA; border: 1.5px dashed #CBD5E1; border-radius: 14px; }"
                "QFrame:hover { border-color: %1; background-color: #F8FAFC; }").arg(acc));
            m_preview->setStyleSheet(
                "QLabel { border: none; border-radius: 10px; background-color: #FFFFFF; "
                "color: #94A3B8; font-size: 10px; font-weight: 600; }");
            m_caption->setStyleSheet(
                "QLabel { border: none; background: transparent; color: #111318; "
                "font-size: 10px; font-weight: 700; letter-spacing: 0.4px; }");
        }
    }

    void setImagePath(const QString &path)
    {
        m_path = path;
        if (!path.isEmpty()) {
            QPixmap pix(path);
            if (!pix.isNull()) {
                m_preview->setPixmap(pix.scaled(100, 84, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                return;
            }
        }
        m_preview->setPixmap(QPixmap());
        m_preview->setText("PNG\nперетащи\nили кликни");
    }

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            QString f = QFileDialog::getOpenFileName(
                this, "Выбрать изображение PNG", m_path,
                "Изображения (*.png *.jpg *.jpeg *.webp *.bmp)");
            if (!f.isEmpty()) {
                setImagePath(f);
                if (m_onChanged) m_onChanged(f);
            }
        } else if (e->button() == Qt::RightButton) {
            setImagePath("");
            if (m_onChanged) m_onChanged("");
        }
    }

    void dragEnterEvent(QDragEnterEvent *e) override
    {
        if (e->mimeData()->hasUrls()) e->acceptProposedAction();
    }

    void dropEvent(QDropEvent *e) override
    {
        auto urls = e->mimeData()->urls();
        if (!urls.isEmpty()) {
            QString f = urls.first().toLocalFile();
            if (!f.isEmpty()) {
                setImagePath(f);
                if (m_onChanged) m_onChanged(f);
            }
        }
    }

private:
    QLabel *m_preview;
    QLabel *m_caption;
    QString m_path;
    std::function<void(const QString &)> m_onChanged;
};

// ============================================================================
//  INLINE PIXEL SPRITE EDITOR CANVAS (Eraser, Brush, Magic Wand, Picker, Text)
// ============================================================================
class PixelSpriteCanvas : public QWidget {
public:
    enum Tool { TOOL_ERASER = 0, TOOL_BRUSH = 1, TOOL_WAND = 2, TOOL_PICKER = 3, TOOL_TEXT = 4 };

    explicit PixelSpriteCanvas(const QImage &srcImg, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMouseTracking(true);
        setCursor(Qt::CrossCursor);
        if (!srcImg.isNull()) {
            m_img = srcImg.convertToFormat(QImage::Format_ARGB32);
            if (m_img.width() > 160 || m_img.height() > 160) {
                m_img = m_img.scaled(160, 160, Qt::KeepAspectRatio, Qt::FastTransformation);
            }
            // Center into a 160x160 transparent canvas
            QImage canvas(160, 160, QImage::Format_ARGB32);
            canvas.fill(Qt::transparent);
            QPainter p(&canvas);
            p.drawImage((160 - m_img.width()) / 2, (160 - m_img.height()) / 2, m_img);
            m_img = canvas;
        } else {
            m_img = QImage(160, 160, QImage::Format_ARGB32);
            m_img.fill(Qt::transparent);
        }
        setZoom(3); // 480x480 default crisp pixel zoom
    }

    void setTool(Tool t) { m_tool = t; update(); }
    void setBrushSize(int sz) { m_brushSize = std::clamp(sz, 1, 24); update(); }
    void setBrushColor(const QColor &c) { m_color = c; }
    void setStampText(const QString &t) { m_stampText = t; }
    void setTextSize(int px) { m_textSize = std::clamp(px, 8, 42); }
    void setOnColorPicked(std::function<void(const QColor &)> cb) { m_onPicked = std::move(cb); }
    void setOnZoomChanged(std::function<void(int)> cb) { m_onZoom = std::move(cb); }

    int zoom() const { return m_zoom; }
    void setZoom(int z)
    {
        int nz = std::clamp(z, 2, 10);
        if (nz == m_zoom && width() == m_img.width() * nz) return;
        m_zoom = nz;
        setFixedSize(m_img.width() * m_zoom, m_img.height() * m_zoom);
        if (m_onZoom) m_onZoom(m_zoom);
        update();
    }

    const QImage &image() const { return m_img; }

    void undo()
    {
        if (m_undo.empty()) return;
        m_img = m_undo.back();
        m_undo.pop_back();
        update();
    }

    // 0 = top-center, 1 = middle-center, 2 = bottom-center
    void stampTextCentered(int vPos)
    {
        if (m_stampText.trimmed().isEmpty()) return;
        pushUndo();
        int cx = m_img.width() / 2;
        int cy = (vPos == 0) ? 24 : (vPos == 2 ? (m_img.height() - 18) : (m_img.height() / 2));
        stampTextAt(QPoint(cx, cy));
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        // Checkerboard transparency grid
        const int sq = std::max(8, m_zoom * 4);
        for (int y = 0; y < height(); y += sq) {
            for (int x = 0; x < width(); x += sq) {
                bool dark = (((x / sq) + (y / sq)) & 1) != 0;
                p.fillRect(x, y, sq, sq, dark ? QColor(36, 40, 52) : QColor(52, 58, 74));
            }
        }
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.drawImage(rect(), m_img);

        // Subtle pixel grid when zoomed in >= 5x
        if (m_zoom >= 5) {
            p.setPen(QColor(255, 255, 255, 20));
            for (int x = 0; x <= width(); x += m_zoom) p.drawLine(x, 0, x, height());
            for (int y = 0; y <= height(); y += m_zoom) p.drawLine(0, y, width(), y);
        }

        // Border
        p.setPen(QPen(QColor(255, 255, 255, 45), 1));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        // Hover cursor preview for brush / eraser
        if (m_hover.x() >= 0 && (m_tool == TOOL_ERASER || m_tool == TOOL_BRUSH)) {
            double sc = (double)width() / (double)m_img.width();
            double r = std::max(3.0, (m_brushSize * 0.5) * sc);
            p.setPen(QPen(m_tool == TOOL_ERASER ? QColor("#F87171") : QColor("#FACC15"), 1.5));
            p.drawEllipse(QPointF(m_hover), r, r);
        }
    }

    void wheelEvent(QWheelEvent *e) override
    {
        int delta = e->angleDelta().y();
        if (delta > 0) setZoom(m_zoom + 1);
        else if (delta < 0) setZoom(m_zoom - 1);
        e->accept();
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::RightButton || e->button() == Qt::MiddleButton) {
            m_panning = true;
            m_panGlobalStart = e->globalPosition().toPoint();
            setCursor(Qt::ClosedHandCursor);
            e->accept();
            return;
        }
        if (e->button() != Qt::LeftButton) return;
        QPoint ip = toImgPt(e->pos());
        if (m_tool == TOOL_PICKER) {
            if (m_img.rect().contains(ip)) {
                QColor c = m_img.pixelColor(ip);
                if (c.alpha() > 0) {
                    m_color = c;
                    if (m_onPicked) m_onPicked(c);
                }
            }
            return;
        }
        pushUndo();
        if (m_tool == TOOL_WAND) {
            magicEraseAt(ip);
            update();
            return;
        }
        if (m_tool == TOOL_TEXT) {
            stampTextAt(ip);
            update();
            return;
        }
        m_drawing = true;
        m_lastImgPt = ip;
        dabAt(ip);
        update();
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (m_panning) {
            QPoint curG = e->globalPosition().toPoint();
            QPoint d = curG - m_panGlobalStart;
            m_panGlobalStart = curG;
            if (auto *sa = qobject_cast<QScrollArea *>(parentWidget() ? parentWidget()->parentWidget() : nullptr)) {
                sa->horizontalScrollBar()->setValue(sa->horizontalScrollBar()->value() - d.x());
                sa->verticalScrollBar()->setValue(sa->verticalScrollBar()->value() - d.y());
            }
            e->accept();
            return;
        }
        m_hover = e->pos();
        if (m_drawing && (m_tool == TOOL_ERASER || m_tool == TOOL_BRUSH)) {
            QPoint ip = toImgPt(e->pos());
            drawLineDabs(m_lastImgPt, ip);
            m_lastImgPt = ip;
        }
        update();
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::RightButton || e->button() == Qt::MiddleButton) {
            m_panning = false;
            setCursor(Qt::CrossCursor);
            return;
        }
        if (e->button() == Qt::LeftButton) m_drawing = false;
    }

    void leaveEvent(QEvent *) override
    {
        m_hover = QPoint(-1, -1);
        update();
    }

private:
    QPoint toImgPt(const QPoint &wp) const
    {
        int x = (int)std::floor((double)wp.x() * m_img.width() / std::max(1, width()));
        int y = (int)std::floor((double)wp.y() * m_img.height() / std::max(1, height()));
        return QPoint(std::clamp(x, 0, m_img.width() - 1), std::clamp(y, 0, m_img.height() - 1));
    }

    void pushUndo()
    {
        m_undo.push_back(m_img.copy());
        if (m_undo.size() > 24) m_undo.erase(m_undo.begin());
    }

    void dabAt(const QPoint &pt)
    {
        int half = m_brushSize / 2;
        int r2 = std::max(1, (m_brushSize * m_brushSize) / 4);
        QRgb pxVal = (m_tool == TOOL_ERASER) ? qRgba(0, 0, 0, 0) : m_color.rgba();
        for (int dy = -half; dy <= half; ++dy) {
            for (int dx = -half; dx <= half; ++dx) {
                if (m_brushSize > 2 && dx * dx + dy * dy > r2) continue;
                int nx = pt.x() + dx, ny = pt.y() + dy;
                if (nx >= 0 && ny >= 0 && nx < m_img.width() && ny < m_img.height()) {
                    m_img.setPixel(nx, ny, pxVal);
                }
            }
        }
    }

    void drawLineDabs(const QPoint &a, const QPoint &b)
    {
        int dx = b.x() - a.x(), dy = b.y() - a.y();
        int steps = std::max(std::abs(dx), std::abs(dy));
        if (steps == 0) { dabAt(b); return; }
        for (int i = 1; i <= steps; ++i) {
            int x = a.x() + (dx * i) / steps;
            int y = a.y() + (dy * i) / steps;
            dabAt(QPoint(x, y));
        }
    }

    void magicEraseAt(const QPoint &start)
    {
        if (!m_img.rect().contains(start)) return;
        QColor seed = m_img.pixelColor(start);
        if (seed.alpha() == 0) return;
        const int w = m_img.width(), h = m_img.height();
        std::vector<uint8_t> vis((size_t)w * (size_t)h, 0);
        std::vector<QPoint> q;
        q.reserve(1024);
        q.push_back(start);
        vis[(size_t)start.y() * w + start.x()] = 1;
        size_t head = 0;
        const int tol = 36;
        while (head < q.size()) {
            QPoint p = q[head++];
            m_img.setPixel(p.x(), p.y(), qRgba(0, 0, 0, 0));
            const int dxs[4] = {1, -1, 0, 0};
            const int dys[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                int nx = p.x() + dxs[k], ny = p.y() + dys[k];
                if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                size_t idx = (size_t)ny * w + nx;
                if (vis[idx]) continue;
                QColor c = m_img.pixelColor(nx, ny);
                if (c.alpha() > 0 &&
                    std::abs(c.red() - seed.red()) <= tol &&
                    std::abs(c.green() - seed.green()) <= tol &&
                    std::abs(c.blue() - seed.blue()) <= tol) {
                    vis[idx] = 1;
                    q.push_back(QPoint(nx, ny));
                }
            }
        }
    }

    void stampTextAt(const QPoint &pt)
    {
        QString txt = m_stampText.trimmed();
        if (txt.isEmpty()) return;
        QPainter p(&m_img);
        p.setRenderHint(QPainter::TextAntialiasing, false);
        QFont f("Consolas", m_textSize, QFont::Black);
        f.setStyleStrategy(QFont::NoAntialias);
        p.setFont(f);
        QFontMetrics fm(f);
        int tw = fm.horizontalAdvance(txt);
        int x = pt.x() - tw / 2;
        int y = pt.y() + fm.ascent() / 2;
        // Crisp 1px dark pixel outline
        p.setPen(QColor(10, 12, 18));
        for (int oy = -1; oy <= 1; ++oy) {
            for (int ox = -1; ox <= 1; ++ox) {
                if (ox != 0 || oy != 0) p.drawText(x + ox, y + oy, txt);
            }
        }
        p.setPen(m_color);
        p.drawText(x, y, txt);
    }

    QImage m_img;
    std::vector<QImage> m_undo;
    Tool m_tool = TOOL_ERASER;
    int m_zoom = 3;
    int m_brushSize = 4;
    int m_textSize = 16;
    QColor m_color = QColor("#FFFFFF");
    QString m_stampText = "TOP";
    bool m_drawing = false;
    bool m_panning = false;
    QPoint m_panGlobalStart;
    QPoint m_lastImgPt;
    QPoint m_hover{-1, -1};
    std::function<void(const QColor &)> m_onPicked;
    std::function<void(int)> m_onZoom;
};

static QColor obsIntToQColor(uint32_t abgr)
{
    int r = (abgr) & 0xFF;
    int g = (abgr >> 8) & 0xFF;
    int b = (abgr >> 16) & 0xFF;
    int a = (abgr >> 24) & 0xFF;
    return QColor(r, g, b, a);
}

static uint32_t qColorToObsInt(const QColor &c)
{
    return ((uint32_t)c.alpha() << 24) |
           ((uint32_t)c.blue() << 16) |
           ((uint32_t)c.green() << 8) |
           ((uint32_t)c.red());
}

static const char *PRESET_DOUBLE_KEYS[] = {
    "corner_radius", "zoom", "pan_x", "pan_y",
    "crop_left", "crop_right", "crop_top", "crop_bottom",
    "vignette", "contrast", "warmth",
    "border_width", "border_grad_speed", "glow_size", "glow_intensity",
    "border_react_strength", "shadow_blur", "shadow_offset_x", "shadow_offset_y",
    "spec_sensitivity", "spec_height", "spec_opacity",
    "avatar_scale", "avatar_offset_x", "avatar_offset_y",
    "anim_breath", "anim_bounce", "anim_sway", "bg_blur"
};

static const char *PRESET_INT_KEYS[] = {
    "mode", "transition_type", "border_style",
    "border_color", "border_color2", "glow_color", "peak_color", "shadow_color",
    "spec_layer", "spec_design", "spec_color", "bg_mode", "bg_color"
};

static const char *PRESET_BOOL_KEYS[] = {
    "flip_h", "border_audio_react", "shadow_enable"
};

static bool readHwSlotData(struct ubique_cam_data *filter, int slotIndex, QString &camIdOut, QString &jsonOut)
{
    std::lock_guard<std::mutex> lock(g_registry_mutex);
    if (!isFilterAliveLocked(filter)) return false;
    obs_source_t *src = ubique_get_source(filter);
    if (!src) return false;
    obs_data_t *s = obs_source_get_settings(src);
    if (!s) return false;
    camIdOut = QString::fromUtf8(obs_data_get_string(s, "hw_cam_device"));
    QString key = QString("hw_slot_%1").arg(slotIndex);
    jsonOut = QString::fromUtf8(obs_data_get_string(s, key.toUtf8().constData()));
    obs_data_release(s);
    return true;
}

static std::atomic<bool> g_shuttingDown{false};
static std::atomic<int> g_bgThreads{0};

static void applyHwCameraSlotAsync(struct ubique_cam_data *filter, int slotIndex,
                                   std::function<void(bool ok, const QString &err)> onDone,
                                   bool retryOnce = false)
{
    if (g_shuttingDown.load()) return;
    QString camId, json;
    if (!readHwSlotData(filter, slotIndex, camId, json)) {
        if (onDone) onDone(false, "Фильтр не найден");
        return;
    }

    g_bgThreads.fetch_add(1);
    std::thread([camId, json, retryOnce, onDone = std::move(onDone)]() {
        QString err;
        bool ok = UbiqueDShow::applyCameraSettingsJson(camId, json, &err);
        if (!ok && retryOnce && !camId.isEmpty() && !json.isEmpty() && !g_shuttingDown.load()) {
            for (int step = 0; step < 50 && !g_shuttingDown.load(); step++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            if (!g_shuttingDown.load()) {
                err.clear();
                ok = UbiqueDShow::applyCameraSettingsJson(camId, json, &err);
            }
        }
        if (onDone && !g_shuttingDown.load() && qApp) {
            QMetaObject::invokeMethod(qApp, [onDone, ok, err]() {
                if (!g_shuttingDown.load()) onDone(ok, err);
            }, Qt::QueuedConnection);
        }
        g_bgThreads.fetch_sub(1);
    }).detach();
}

// ============================================================================
//  OBS RNNoise Helper (finds/creates noise_suppress_filter_v2 before UBIQUE VOICE)
// ============================================================================
struct RnnoiseFindCtx {
    obs_source_t *found = nullptr;
};

static void findRnnoiseCb(obs_source_t *, obs_source_t *filter, void *param)
{
    auto *ctx = static_cast<RnnoiseFindCtx *>(param);
    if (ctx->found) return;
    const char *id = obs_source_get_id(filter);
    if (id && (strcmp(id, "noise_suppress_filter_v2") == 0 || strcmp(id, "noise_suppress_filter") == 0)) {
        ctx->found = filter;
    }
}

static obs_source_t *getVoiceParentSourceRef()
{
    std::lock_guard<std::mutex> lock(g_registry_mutex);
    if (g_voices.empty()) return nullptr;
    obs_source_t *vSrc = ubique_voice_get_source(g_voices.front());
    obs_source_t *parent = vSrc ? obs_filter_get_parent(vSrc) : nullptr;
    return parent ? obs_source_get_ref(parent) : nullptr;
}

static bool isObsRnnoiseEnabled()
{
    obs_source_t *parent = getVoiceParentSourceRef();
    if (!parent) return false;
    RnnoiseFindCtx ctx;
    obs_source_enum_filters(parent, findRnnoiseCb, &ctx);
    bool en = ctx.found && obs_source_enabled(ctx.found);
    obs_source_release(parent);
    return en;
}

static bool setObsRnnoiseEnabled(bool enable)
{
    obs_source_t *parent = getVoiceParentSourceRef();
    if (!parent) return false;
    RnnoiseFindCtx ctx;
    obs_source_enum_filters(parent, findRnnoiseCb, &ctx);

    if (ctx.found) {
        obs_source_set_enabled(ctx.found, enable);
        if (enable) {
            obs_data_t *s = obs_source_get_settings(ctx.found);
            if (s) {
                obs_data_set_string(s, "method", "rnnoise");
                obs_source_update(ctx.found, s);
                obs_data_release(s);
            }
            obs_source_filter_set_order(parent, ctx.found, OBS_ORDER_MOVE_TOP);
        }
        obs_source_release(parent);
        return true;
    }

    if (!enable) {
        obs_source_release(parent);
        return true;
    }

    // Create native OBS RNNoise filter and place it at the top (before UBIQUE VOICE)
    obs_data_t *s = obs_data_create();
    obs_data_set_string(s, "method", "rnnoise");
    obs_source_t *rn = obs_source_create("noise_suppress_filter_v2", "AI Шумодав (RNNoise)", s, nullptr);
    obs_data_release(s);
    if (!rn) {
        obs_source_release(parent);
        return false;
    }
    obs_source_filter_add(parent, rn);
    obs_source_filter_set_order(parent, rn, OBS_ORDER_MOVE_TOP);
    obs_source_release(rn);
    obs_source_release(parent);
    return true;
}

// ============================================================================
//  MAIN DIALOG: Nodal Atmospheric Glass + Bento Grid (Light & Dark Themes)
// ============================================================================
class UbiqueCamDialog : public QDialog {
public:
    UbiqueCamDialog(struct ubique_cam_data *filter, QWidget *parent, int initialTab = 0)
        : QDialog(parent), m_filter(filter)
    {
        QSettings prefs("UbiqueStudio", "UbiqueCam");
        m_darkTheme = prefs.value("darkTheme", false).toBool();
        m_scheme = std::clamp(prefs.value("colorScheme", 0).toInt(), 0, UbiqueTheme::SCHEME_COUNT - 1);

        setObjectName("UbiqueStudioRoot");
        setWindowTitle("UBIQUE CAM — Studio");
        setMinimumSize(880, 520);
        resize(1080, 640);

        static bool s_bundledFontsLoaded = false;
        if (!s_bundledFontsLoaded) {
            s_bundledFontsLoaded = true;
            const char *kFonts[5] = {
                "fonts/Inter.ttf", "fonts/Unbounded.ttf", "fonts/RussoOne.ttf",
                "fonts/BalsamiqSans.ttf", "fonts/DelaGothicOne.ttf"
            };
            for (const char *rel : kFonts) {
                if (char *mp = obs_module_file(rel)) {
                    QFontDatabase::addApplicationFont(QString::fromUtf8(mp));
                    bfree(mp);
                }
            }
        }

        auto *rootLay = new QVBoxLayout(this);
        rootLay->setContentsMargins(20, 16, 20, 16);
        rootLay->setSpacing(14);

        // 1. TOP HEADER BAR (Brand aligned to left col + Floating Pill Nav + Mode Switch)
        auto *topBar = new QHBoxLayout();
        topBar->setSpacing(16);

        auto *brandWrap = new QWidget(this);
        brandWrap->setFixedWidth(244);
        auto *brandRow = new QHBoxLayout(brandWrap);
        brandRow->setContentsMargins(6, 0, 0, 0);
        brandRow->setSpacing(9);
        auto *logoMark = new UbiqueLogoWidget(30, m_darkTheme, brandWrap);
        auto *logoText = new QLabel("UBIQUE", brandWrap);
        logoText->setProperty("heroRole", "brandTitle");
        logoText->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        auto *logoTag = new QLabel("Studio", brandWrap);
        logoTag->setProperty("heroRole", "brandTag");
        brandRow->addWidget(logoMark, 0, Qt::AlignVCenter);
        brandRow->addWidget(logoText, 0, Qt::AlignVCenter);
        brandRow->addWidget(logoTag, 0, Qt::AlignVCenter);
        brandRow->addStretch();
        topBar->addWidget(brandWrap);

        // Floating pill navigation bar
        auto *navBar = new QFrame(this);
        navBar->setProperty("role", "navBar");
        auto *navLay = new QHBoxLayout(navBar);
        navLay->setContentsMargins(4, 4, 4, 4);
        navLay->setSpacing(2);

        m_navGroup = new QButtonGroup(this);
        m_navGroup->setExclusive(true);

        const QStringList navNames = {
            "Камера и рамка", "Голос", "PNGTuber", "Сцены", "Переходы", "Игры", "HUD", "Система", "Прочее"
        };
        for (int i = 0; i < navNames.size(); i++) {
            auto *btn = new QPushButton(navNames[i], navBar);
            btn->setProperty("role", "navPill");
            btn->setCheckable(true);
            if (i == initialTab) btn->setChecked(true);
            m_navGroup->addButton(btn, i);
            navLay->addWidget(btn);
        }
        topBar->addWidget(navBar);
        topBar->addStretch(1);

        rootLay->addLayout(topBar);

        // 2. MAIN BODY: Left Atmospheric Hero Column + Right Bento Grid
        auto *body = new QHBoxLayout();
        body->setSpacing(16);

        // --- LEFT HERO COLUMN ---
        auto *leftCol = new QWidget(this);
        leftCol->setFixedWidth(244);
        auto *leftLay = new QVBoxLayout(leftCol);
        leftLay->setContentsMargins(0, 12, 0, 42);
        leftLay->setSpacing(14);

        m_orbitalDial = new OrbitalPulseDial([this]() {
            int cur = MODE_WEBCAM;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                auto *f = m_filter.load();
                if (isFilterAliveLocked(f)) cur = ubique_get_mode(f);
            }
            setMode(cur == MODE_WEBCAM ? MODE_PNGTUBER : MODE_WEBCAM);
        }, leftCol);
        leftLay->addWidget(m_orbitalDial, 0, Qt::AlignHCenter);

        leftLay->addSpacing(10);

        // Compact Frosted Glass Status Card
        auto *glassCard = new QFrame(leftCol);
        glassCard->setProperty("role", "glassCard");
        auto *gLay = new QVBoxLayout(glassCard);
        gLay->setContentsMargins(16, 14, 16, 14);
        gLay->setSpacing(9);

        auto *gHead = new QHBoxLayout();
        auto *gTitle = new QLabel("Статус", glassCard);
        gTitle->setProperty("heroRole", "glassTitle");
        m_statusBadge = new QLabel("LIVE", glassCard);
        gHead->addWidget(gTitle);
        gHead->addStretch();
        gHead->addWidget(m_statusBadge);
        gLay->addLayout(gHead);

        auto addGlassRow = [&](const QString &k, QLabel **valOut, const QString &initVal) {
            auto *row = new QHBoxLayout();
            auto *lk = new QLabel(k, glassCard);
            lk->setProperty("heroRole", "glassKey");
            auto *lv = new QLabel(initVal, glassCard);
            lv->setProperty("heroRole", "glassVal");
            lv->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            row->addWidget(lk);
            row->addStretch();
            row->addWidget(lv);
            gLay->addLayout(row);
            if (valOut) *valOut = lv;
        };

        addGlassRow("Режим", &m_glassModeVal, "Камера");
        addGlassRow("Порог", &m_glassThreshVal, "-38.0 дБ");
        addGlassRow("Версия", nullptr, QString("v%1").arg(UBIQUE_CAM_VERSION));

        leftLay->addWidget(glassCard);
        leftLay->addStretch(1);

        body->addWidget(leftCol);

        // --- RIGHT BENTO STACK ---
        auto *rightCol = new QWidget(this);
        auto *rightLay = new QVBoxLayout(rightCol);
        rightLay->setContentsMargins(0, 0, 0, 0);
        rightLay->setSpacing(10);

        auto stripSubPage = [](QWidget *sub) {
            if (auto *l = sub->layout()) {
                l->setContentsMargins(0, 0, 0, 0);
                if (l->count() > 0 && l->itemAt(l->count() - 1)->spacerItem()) {
                    delete l->takeAt(l->count() - 1);
                }
            }
            return sub;
        };
        auto makeStackPage = [&](const std::vector<QWidget *> &items) {
            auto *pg = new QWidget(this);
            auto *pl = new QVBoxLayout(pg);
            pl->setContentsMargins(2, 2, 10, 8);
            pl->setSpacing(12);
            for (QWidget *it : items) {
                if (it) {
                    it->setParent(pg);
                    pl->addWidget(it);
                }
            }
            pl->addStretch();
            return pg;
        };

        // Pre-build pages that export detached cards (Transitions, HUD, KeyTyper, Remote)
        QWidget *scenesPage = buildScenesPage();
        QWidget *sysPage    = buildHwCameraSaverPage();

        QWidget *camAndBorderPage = makeStackPage({
            stripSubPage(buildWebcamPage()),
            stripSubPage(buildBorderPage())
        });
        QWidget *transitionsPage = makeStackPage({ m_transitionsCard });
        QWidget *hudPage         = makeStackPage({ m_hudOnlyCard });
        QWidget *miscPage        = makeStackPage({
            buildInputOverlayCard(),
            stripSubPage(buildSpectrumPage()),
            m_miscKtCard,
            m_miscRemCard
        });

        m_pages = new QStackedWidget(rightCol);
        m_pages->addWidget(wrapScroll(camAndBorderPage)); // 0: Камера и рамка
        m_pages->addWidget(wrapScroll(buildVoicePage())); // 1: Голос
        m_pages->addWidget(wrapScroll(buildPngPage()));   // 2: PNGTuber
        m_pages->addWidget(wrapScroll(scenesPage));       // 3: Сцены
        m_pages->addWidget(wrapScroll(transitionsPage));  // 4: Переходы
        m_pages->addWidget(wrapScroll(buildGamesPage())); // 5: Игры
        m_pages->addWidget(wrapScroll(hudPage));          // 6: HUD
        m_pages->addWidget(wrapScroll(sysPage));          // 7: Система (Оформление + Конфиги + Камера + Бэкап)
        m_pages->addWidget(wrapScroll(miscPage));         // 8: Прочее (Спектр + Тайпинг + Веб-пульт)
        if (initialTab >= 0 && initialTab < m_pages->count()) {
            m_pages->setCurrentIndex(initialTab);
        }
        rightLay->addWidget(m_pages, 1);

        auto *bottom = new QHBoxLayout();
        bottom->setContentsMargins(4, 2, 2, 0);
        auto *liveDot = new QLabel("●", rightCol);
        liveDot->setStyleSheet("color: #22C55E; font-size: 10px;");
        auto *tip = new QLabel("Изменения применяются в реальном времени", rightCol);
        tip->setProperty("role", "muted");
        auto *btnClose = new QPushButton("Готово", rightCol);
        btnClose->setProperty("role", "primaryDark");
        connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
        bottom->addWidget(liveDot);
        bottom->addSpacing(5);
        bottom->addWidget(tip);
        bottom->addStretch();
        bottom->addWidget(btnClose);
        rightLay->addLayout(bottom);

        body->addWidget(rightCol, 1);
        rootLay->addLayout(body, 1);

        connect(m_navGroup, &QButtonGroup::idClicked, this, [this](int idx) {
            m_pages->setCurrentIndex(idx);
            loadFromSettings();
        });

        loadFromSettings();
        loadVoiceSettings();
        applyTheme(m_darkTheme);

        // Protect all ComboBoxes & SpinBoxes from accidental scroll-wheel changes while scrolling pages
        struct NoWheelFilter : QObject {
            explicit NoWheelFilter(QObject *p) : QObject(p) {}
            bool eventFilter(QObject *obj, QEvent *ev) override {
                if (ev->type() == QEvent::Wheel) {
                    ev->ignore();
                    return true;
                }
                return QObject::eventFilter(obj, ev);
            }
        };
        auto *wheelGuard = new NoWheelFilter(this);
        for (auto *cb : findChildren<QComboBox *>()) {
            cb->setFocusPolicy(Qt::StrongFocus);
            cb->installEventFilter(wheelGuard);
        }
        for (auto *sb : findChildren<QAbstractSpinBox *>()) {
            sb->setFocusPolicy(Qt::StrongFocus);
            sb->installEventFilter(wheelGuard);
        }
        for (auto *sl : findChildren<QSlider *>()) {
            sl->setFocusPolicy(Qt::StrongFocus);
            sl->installEventFilter(wheelGuard);
        }

        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;
            float db = -100.0f;
            float thresh = -38.0f;
            bool talk = false;
            int curMode = MODE_WEBCAM;
            int curEmo = 0;
            float bands[32] = {0};
            bool hasCam = false;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                auto *f = m_filter.load();
                if (isFilterAliveLocked(f)) {
                    hasCam = true;
                    db = ubique_get_current_db(f);
                    talk = ubique_is_talking(f);
                    thresh = ubique_get_threshold_db(f);
                    curMode = ubique_get_mode(f);
                    curEmo = ubique_get_active_emotion(f);
                    ubique_get_spectrum_bands(f, bands);
                }
            }
            if (hasCam) {
                if (m_orbitalDial) m_orbitalDial->setState(db, thresh, talk, curMode);
                if (m_vuMeter) m_vuMeter->setValues(db, thresh, talk);
                if (m_specChart) m_specChart->setBands(bands, db);
                updateModeButtons(curMode);
                updateEmotionButtons(curEmo);
                if (m_privBlurChk) {
                    bool pb = false;
                    {
                        std::lock_guard<std::mutex> lock(g_registry_mutex);
                        auto *f = m_filter.load();
                        if (isFilterAliveLocked(f)) pb = ubique_get_privacy_blur(f);
                    }
                    if (m_privBlurChk->isChecked() != pb) {
                        m_privBlurChk->blockSignals(true);
                        m_privBlurChk->setChecked(pb);
                        m_privBlurChk->blockSignals(false);
                    }
                }

                if (m_statusBadge) {
                    const auto pal = UbiqueTheme::getPalette(m_scheme, m_darkTheme);
                    m_statusBadge->setText(talk ? "ГОВОРИТ" : "LIVE");
                    m_statusBadge->setStyleSheet(talk
                        ? QString("background-color: %1; color: %2; border-radius: 7px; padding: 2px 9px; font-size: 10px; font-weight: 800; letter-spacing: 0.5px;").arg(pal.accent.name(), pal.accentFg.name())
                        : QString("background-color: %1; color: %2; border-radius: 7px; padding: 2px 9px; font-size: 10px; font-weight: 800; letter-spacing: 0.6px;").arg(UbiqueTheme::rgbaStr(pal.liveBg), pal.liveFg.name()));
                }
                if (m_glassModeVal) m_glassModeVal->setText(curMode == MODE_WEBCAM ? "Камера" : "PNGTuber");
                if (m_glassThreshVal) m_glassThreshVal->setText(QString("%1 дБ").arg(thresh, 0, 'f', 1));
                if (m_glassDbVal) m_glassDbVal->setText(db <= -95.0f ? "Тишина" : QString("%1 дБ").arg(db, 0, 'f', 1));
            }
            tickVoiceMeters();
            if (m_pages && m_pages->currentIndex() == 5 && m_syncToyboxFromObs) {
                if (++m_toySyncTick >= 6) {
                    m_toySyncTick = 0;
                    m_syncToyboxFromObs();
                }
            }
        });
        m_timer->start(33);
    }

    void selectTab(int idx)
    {
        if (m_pages && idx >= 0 && idx < m_pages->count()) {
            m_pages->setCurrentIndex(idx);
            if (m_navGroup) {
                if (auto *b = m_navGroup->button(idx)) b->setChecked(true);
            }
        }
    }

    void clearFilterAtomic() { m_filter.store(nullptr); }

    void detachAndClose()
    {
        stopMicMonitorIfActive();
        m_filter.store(nullptr);
        if (m_timer) m_timer->stop();
        close();
    }

    ~UbiqueCamDialog() override
    {
        stopMicMonitorIfActive();
    }

protected:
    void showEvent(QShowEvent *e) override
    {
        QDialog::showEvent(e);
        ubique_voice_set_rta_active(true);
        if (m_timer && !m_timer->isActive()) m_timer->start(33);
    }

    void hideEvent(QHideEvent *e) override
    {
        ubique_voice_set_rta_active(false);
        if (m_timer && m_timer->isActive()) m_timer->stop();
        QDialog::hideEvent(e);
    }

    void closeEvent(QCloseEvent *e) override
    {
        ubique_voice_set_rta_active(false);
        stopMicMonitorIfActive();
        if (m_timer && m_timer->isActive()) m_timer->stop();
        QDialog::closeEvent(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const auto pal = UbiqueTheme::getPalette(m_scheme, m_darkTheme);
        QLinearGradient bg(0, 0, width(), height() * 0.72);
        bg.setColorAt(0.0, pal.bg0);
        bg.setColorAt(0.38, pal.bg1);
        bg.setColorAt(1.0, pal.bg2);
        p.fillRect(rect(), bg);

        QRadialGradient bl(width() * 0.08, height() * 0.90, width() * 0.44);
        bl.setColorAt(0.0, pal.bgGlow);
        QColor glowEnd = pal.bgGlow;
        glowEnd.setAlpha(0);
        bl.setColorAt(1.0, glowEnd);
        p.fillRect(rect(), bl);
    }

private:
    std::atomic<struct ubique_cam_data *> m_filter;
    bool m_darkTheme = false;
    int m_scheme = UbiqueTheme::SCHEME_NODAL;
    QTimer *m_timer = nullptr;
    QButtonGroup *m_navGroup = nullptr;
    QStackedWidget *m_pages = nullptr;
    QWidget *m_transitionsCard = nullptr;
    QWidget *m_hudOnlyCard = nullptr;
    QWidget *m_miscKtCard = nullptr;
    QWidget *m_miscRemCard = nullptr;

    QPushButton *m_btnWebcam = nullptr;
    QPushButton *m_btnPng = nullptr;
    QPushButton *m_btnTheme = nullptr;
    QPushButton *m_emoBtns[UBIQUE_EMOTION_COUNT + 1] = {nullptr};
    OrbitalPulseDial *m_orbitalDial = nullptr;
    BentoVuMeter *m_vuMeter = nullptr;
    BentoSpectrumChart *m_specChart = nullptr;

    QLabel *m_statusBadge = nullptr;
    QLabel *m_glassModeVal = nullptr;
    QLabel *m_glassThreshVal = nullptr;
    QLabel *m_glassDbVal = nullptr;

    // UBIQUE VOICE tab state
    QWidget *m_voiceMissingCard = nullptr;
    QWidget *m_voiceActiveWrap = nullptr;
    BentoVuMeter *m_voiceInVu = nullptr;
    BentoVuMeter *m_voiceOutVu = nullptr;
    QLabel *m_voiceGrLbl = nullptr;
    QLabel *m_voiceHealthBadge = nullptr;
    QPushButton *m_voiceBypassBtn = nullptr;
    QPushButton *m_voiceMonitorBtn = nullptr;
    QPushButton *m_rnnoiseBtn = nullptr;
    QPushButton *m_voiceModeSimpleBtn = nullptr;
    QPushButton *m_voiceModeProBtn = nullptr;
    QStackedWidget *m_voiceModeStack = nullptr;
    QPushButton *m_voicePresetBtns[5] = {nullptr};
    QPushButton *m_voiceFxBtns[4] = {nullptr};
    QPushButton *m_voiceCalibBtn = nullptr;
    QLabel *m_voiceCalibStatus = nullptr;
    ProEqWidget *m_proEq = nullptr;

    // UBIQUE HUD tab controls (for live sync with Dock / Hotkeys)
    UbiqueSwitch *m_privBlurChk = nullptr;
    UbiqueSwitch *m_hudVisibleChk = nullptr;
    UbiqueSwitch *m_hudLockChk = nullptr;
    QWidget *m_camMissingCard = nullptr;
    std::function<void()> m_syncToyboxFromObs;
    int m_toySyncTick = 0;

    bool m_micMonitorActive = false;
    enum obs_monitoring_type m_origMonitorType = OBS_MONITORING_TYPE_NONE;

    int m_calibPhase = 0; // 0=idle, 1=measuring noise, 2=measuring speech
    int m_calibTicks = 0;
    float m_calibNoiseSum = 0.0f;
    int m_calibNoiseN = 0;
    float m_calibSpeechMax = -100.0f;
    float m_calibSpeechSum = 0.0f;
    int m_calibSpeechN = 0;
    float m_calibRtaSum[UBIQUE_VOICE_RTA_BINS] = {0};
    int m_calibRtaN = 0;
    bool m_hadVoiceFilter = false;

    std::vector<std::function<void(obs_data_t *)>> m_loaders;
    std::vector<std::function<void(obs_data_t *)>> m_voiceLoaders;

    void stopMicMonitorIfActive()
    {
        if (!m_micMonitorActive) return;
        m_micMonitorActive = false;
        obs_source_t *parent = getVoiceParentSourceRef();
        if (parent) {
            obs_source_set_monitoring_type(parent, m_origMonitorType);
            obs_source_release(parent);
        }
        if (m_voiceMonitorBtn) {
            m_voiceMonitorBtn->setChecked(false);
            m_voiceMonitorBtn->setText("🎧 Послушать себя");
        }
    }

    void applyTheme(bool dark, int scheme = -1)
    {
        m_darkTheme = dark;
        if (scheme >= 0 && scheme < UbiqueTheme::SCHEME_COUNT) {
            m_scheme = scheme;
        }
        QSettings prefs("UbiqueStudio", "UbiqueCam");
        prefs.setValue("darkTheme", m_darkTheme);
        prefs.setValue("colorScheme", m_scheme);

        const auto pal = UbiqueTheme::getPalette(m_scheme, m_darkTheme);
        QString qss = UbiqueTheme::applyTokens(
            QString::fromUtf8(m_darkTheme ? NODAL_DARK_DIALOG_QSS : NODAL_LIGHT_QSS), pal);
        setStyleSheet(qss);

        if (m_orbitalDial) m_orbitalDial->setThemeColors(pal.accent, pal.signal, m_darkTheme);

        const QString acc = pal.accent.name();
        const QString sbStyle = m_darkTheme
            ? QString("QScrollBar:vertical { background: rgba(255,255,255,0.08); border: none; border-radius: 5px; width: 11px; margin: 4px 1px 4px 3px; }"
                      "QScrollBar::handle:vertical { background: rgba(148,163,184,0.62); border: none; border-radius: 5px; min-height: 44px; }"
                      "QScrollBar::handle:vertical:hover, QScrollBar::handle:vertical:pressed { background: %1; }"
                      "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; border: none; }"
                      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { background: transparent; border: none; height: 0px; width: 0px; }"
                      "QScrollBar::up-arrow:vertical, QScrollBar::down-arrow:vertical { background: transparent; border: none; }").arg(acc)
            : QString("QScrollBar:vertical { background: rgba(15,23,42,0.08); border: none; border-radius: 5px; width: 11px; margin: 4px 1px 4px 3px; }"
                      "QScrollBar::handle:vertical { background: rgba(100,116,139,0.58); border: none; border-radius: 5px; min-height: 44px; }"
                      "QScrollBar::handle:vertical:hover, QScrollBar::handle:vertical:pressed { background: %1; }"
                      "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; border: none; }"
                      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { background: transparent; border: none; height: 0px; width: 0px; }"
                      "QScrollBar::up-arrow:vertical, QScrollBar::down-arrow:vertical { background: transparent; border: none; }").arg(acc);

        for (auto *w : findChildren<QWidget *>()) {
            if (auto *sl = dynamic_cast<TickSlider *>(w)) sl->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *sw = dynamic_cast<UbiqueSwitch *>(w)) sw->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *cw = dynamic_cast<UbiqueColorWell *>(w)) cw->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *st = dynamic_cast<UbiqueShapeTile *>(w)) st->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *ts = dynamic_cast<SceneThemeSwatch *>(w)) ts->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *fs = dynamic_cast<FadeScrollArea *>(w)) fs->setFadeColor(pal.fadeBottom);
            else if (auto *vu = dynamic_cast<BentoVuMeter *>(w)) vu->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *sp = dynamic_cast<BentoSpectrumChart *>(w)) sp->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *av = dynamic_cast<AvatarDropSlot *>(w)) av->setDarkTheme(m_darkTheme, pal.accent);
            else if (auto *lg = dynamic_cast<UbiqueLogoWidget *>(w)) lg->setDarkTheme(m_darkTheme);
            else if (auto *eq = dynamic_cast<ProEqWidget *>(w)) eq->setDarkTheme(m_darkTheme);
            else if (auto *cb = dynamic_cast<QComboBox *>(w)) styleCombo(cb, m_darkTheme, pal);
            else if (auto *sb = dynamic_cast<QScrollBar *>(w)) {
                sb->setStyleSheet(sbStyle);
                sb->setCursor(Qt::PointingHandCursor);
            }
            else if (auto *le = dynamic_cast<QLineEdit *>(w)) {
                QString leBdr = m_darkTheme ? "rgba(255,255,255,0.16)" : "rgba(15,23,42,0.16)";
                le->setStyleSheet(QString(
                    "QLineEdit { background-color: %1; color: %2; border: 1px solid %6; "
                    "border-radius: 10px; padding: 6px 11px; font-size: 12px; font-weight: 500; "
                    "selection-background-color: %3; selection-color: %4; }"
                    "QLineEdit:hover { background-color: %5; border: 1px solid %3; }"
                    "QLineEdit:focus { border: 1.5px solid %3; }")
                    .arg(UbiqueTheme::rgbaStr(pal.controlBg), pal.textPrimary.name(),
                         acc, pal.accentFg.name(), UbiqueTheme::rgbaStr(pal.controlHover), leBdr));
            }
            else if (auto *lbl = dynamic_cast<QLabel *>(w)) {
                QString hr = lbl->property("heroRole").toString();
                if (!hr.isEmpty()) {
                    QString pri = m_darkTheme ? "#FFFFFF" : pal.textPrimary.name();
                    QString mut = m_darkTheme ? "rgba(255,255,255,0.68)" : pal.textMuted.name();
                    if (hr == "brandTitle") {
                        lbl->setStyleSheet(QString("color: %1; font-size: 17px; font-weight: 800; letter-spacing: 1.4px;").arg(pri));
                    } else if (hr == "brandTag") {
                        lbl->setStyleSheet(QString("background-color: %1; color: %2; border-radius: 6px; padding: 2px 7px; font-size: 10px; font-weight: 700;")
                            .arg(UbiqueTheme::rgbaStr(pal.controlBg), mut));
                    } else if (hr == "glassTitle") {
                        lbl->setStyleSheet(QString("color: %1; font-size: 13px; font-weight: 700;").arg(pri));
                    } else if (hr == "glassKey") {
                        lbl->setStyleSheet(QString("color: %1; font-size: 12px;").arg(mut));
                    } else if (hr == "glassVal") {
                        lbl->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: 600; font-family: 'Cascadia Mono','Consolas',monospace;").arg(pri));
                    }
                }
            }
            else if (auto *fr = dynamic_cast<QFrame *>(w)) {
                QString frRole = fr->property("role").toString();
                if (frRole == "bentoCard") {
                    fr->setStyleSheet(QString(
                        "QFrame[role=\"bentoCard\"] { background-color: %1; border: 1px solid %2; border-radius: 18px; }")
                        .arg(UbiqueTheme::rgbaStr(pal.cardBg), UbiqueTheme::rgbaStr(pal.border)));
                    if (auto *sh = dynamic_cast<QGraphicsDropShadowEffect *>(fr->graphicsEffect())) {
                        sh->setColor(m_darkTheme ? QColor(0, 0, 0, 95) : QColor(15, 23, 42, 16));
                        sh->setBlurRadius(m_darkTheme ? 24 : 20);
                        sh->setOffset(0, m_darkTheme ? 6 : 4);
                    }
                } else if (frRole == "navBar") {
                    fr->setStyleSheet(QString(
                        "QFrame[role=\"navBar\"] { background-color: %1; border: 1px solid %2; border-radius: 18px; }")
                        .arg(UbiqueTheme::rgbaStr(pal.navBg),
                             m_darkTheme ? UbiqueTheme::rgbaStr(pal.border) : QString("rgba(255,255,255,0.75)")));
                } else if (frRole == "segTrack") {
                    fr->setStyleSheet(QString(
                        "QFrame[role=\"segTrack\"] { background-color: %1; border: none; border-radius: 13px; }")
                        .arg(UbiqueTheme::rgbaStr(pal.controlBg)));
                } else if (frRole == "glassCard") {
                    fr->setStyleSheet(QString(
                        "QFrame[role=\"glassCard\"] { background-color: %1; border: 1px solid %2; border-radius: 16px; }")
                        .arg(m_darkTheme ? QString("rgba(255,255,255,0.065)") : QString("rgba(255,255,255,0.74)"),
                             m_darkTheme ? UbiqueTheme::rgbaStr(pal.border) : QString("rgba(255,255,255,0.90)")));
                }
            }
            else if (auto *pb = dynamic_cast<QPushButton *>(w)) {
                QString role = pb->property("role").toString();
                if (role == "primaryDark") {
                    pb->setStyleSheet(QString(
                        "QPushButton { background-color: %1; color: %2; border: none; "
                        "border-radius: 11px; padding: 8px 18px; font-size: 12px; font-weight: 700; }"
                        "QPushButton:hover { background-color: %3; color: %4; }")
                        .arg(pal.primaryBg.name(), pal.primaryFg.name(), acc, pal.accentFg.name()));
                } else if (role == "accentCoral") {
                    pb->setStyleSheet(QString(
                        "QPushButton { background-color: %1; color: %2; border: none; "
                        "border-radius: 11px; padding: 8px 16px; font-size: 12px; font-weight: 700; }"
                        "QPushButton:hover { background-color: %3; color: %2; }")
                        .arg(acc, pal.accentFg.name(), pal.accentHover.name()));
                } else if (role == "preset") {
                    pb->setStyleSheet(QString(
                        "QPushButton { background-color: %1; color: %2; border: none; "
                        "border-radius: 10px; padding: 7px 11px; font-size: 12px; font-weight: 600; }"
                        "QPushButton:hover { background-color: %3; color: %4; }")
                        .arg(UbiqueTheme::rgbaStr(pal.controlBg), pal.textPrimary.name(),
                             UbiqueTheme::rgbaStr(pal.accentSoft), m_darkTheme ? QString("#FFFFFF") : acc));
                } else if (role == "segPill") {
                    pb->setStyleSheet(QString(
                        "QPushButton { background-color: transparent; color: %1; border: none; "
                        "border-radius: 10px; padding: 5px 12px; font-size: 12px; font-weight: 600; }"
                        "QPushButton:hover { color: %2; background-color: %3; }"
                        "QPushButton:checked { background-color: %4; color: %5; font-weight: 700; }")
                        .arg(pal.textMuted.name(), pal.textPrimary.name(),
                             UbiqueTheme::rgbaStr(pal.controlBg),
                             m_darkTheme ? acc : UbiqueTheme::rgbaStr(pal.pillActiveBg),
                             m_darkTheme ? pal.accentFg.name() : pal.pillActiveFg.name()));
                } else if (role == "modePill") {
                    if (m_darkTheme) {
                        pb->setStyleSheet(QString(
                            "QPushButton { background-color: %1; color: %2; border: none; "
                            "border-radius: 11px; padding: 7px 13px; font-size: 12px; font-weight: 600; }"
                            "QPushButton:hover { background-color: %3; color: #FFFFFF; }"
                            "QPushButton:checked { background-color: %4; color: %5; font-weight: 700; }")
                            .arg(UbiqueTheme::rgbaStr(pal.controlBg), pal.textPrimary.name(),
                                 UbiqueTheme::rgbaStr(pal.controlHover), acc, pal.accentFg.name()));
                    } else {
                        QColor softHi(pal.accent.red(), pal.accent.green(), pal.accent.blue(), 38);
                        pb->setStyleSheet(QString(
                            "QPushButton { background-color: %1; color: %2; border: none; "
                            "border-radius: 11px; padding: 7px 13px; font-size: 12px; font-weight: 600; }"
                            "QPushButton:hover { background-color: %3; color: %2; }"
                            "QPushButton:checked { background-color: %4; color: %5; font-weight: 700; }")
                            .arg(UbiqueTheme::rgbaStr(pal.controlBg), pal.textPrimary.name(),
                                 UbiqueTheme::rgbaStr(pal.controlHover),
                                 UbiqueTheme::rgbaStr(softHi), acc));
                    }
                } else if (role == "navPill") {
                    pb->setStyleSheet(QString(
                        "QPushButton { background-color: transparent; color: %1; border: none; "
                        "border-radius: 14px; padding: 7px 11px; font-size: 12px; font-weight: 600; }"
                        "QPushButton:hover { color: %2; background-color: %3; }"
                        "QPushButton:checked { background-color: %4; color: %5; font-weight: 700; }")
                        .arg(pal.textMuted.name(), pal.textPrimary.name(),
                             UbiqueTheme::rgbaStr(pal.controlBg),
                             m_darkTheme ? acc : UbiqueTheme::rgbaStr(pal.pillActiveBg),
                             m_darkTheme ? pal.accentFg.name() : pal.pillActiveFg.name()));
                }
            }
        }

        if (m_statusBadge) {
            m_statusBadge->setStyleSheet(QString(
                "background-color: %1; color: %2; border-radius: 7px; "
                "padding: 2px 9px; font-size: 10px; font-weight: 800; letter-spacing: 0.6px;")
                .arg(UbiqueTheme::rgbaStr(pal.liveBg), pal.liveFg.name()));
        }

        // Always sync HUD theme & color scheme cleanly!
        auto hudCfg = UbiqueHud::getConfig();
        if (hudCfg.darkTheme != m_darkTheme || hudCfg.colorScheme != m_scheme) {
            hudCfg.darkTheme = m_darkTheme;
            hudCfg.colorScheme = m_scheme;
            UbiqueHud::applyConfig(hudCfg);
        }
        update();
    }

    void updateEmotionButtons(int activeEmo)
    {
        for (int i = 0; i <= UBIQUE_EMOTION_COUNT; i++) {
            if (!m_emoBtns[i]) continue;
            bool on = (i == activeEmo);
            if (m_emoBtns[i]->isChecked() != on) m_emoBtns[i]->setChecked(on);
        }
    }

    FadeScrollArea *wrapScroll(QWidget *content)
    {
        auto *sa = new FadeScrollArea(this);
        sa->setWidgetResizable(true);
        sa->setFrameShape(QFrame::NoFrame);
        sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        sa->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        sa->setStyleSheet("QScrollArea { background: transparent; border: none; }");
        sa->viewport()->setStyleSheet("background: transparent;");
        sa->setWidget(content);
        return sa;
    }

    QFrame *makeBentoCard(QWidget *parent, const QString &title, const QString &sub, QVBoxLayout **outLay)
    {
        auto *card = new QFrame(parent);
        card->setProperty("role", "bentoCard");

        auto *shadow = new QGraphicsDropShadowEffect(card);
        shadow->setBlurRadius(22);
        shadow->setOffset(0, 5);
        shadow->setColor(QColor(15, 23, 42, 18));
        card->setGraphicsEffect(shadow);

        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(16, 14, 16, 14);
        lay->setSpacing(9);

        if (!title.isEmpty()) {
            auto *hdr = new QHBoxLayout();
            auto *tLbl = new QLabel(title, card);
            tLbl->setProperty("role", "cardTitle");
            hdr->addWidget(tLbl);
            hdr->addStretch();
            if (!sub.isEmpty()) {
                auto *sLbl = new QLabel(sub, card);
                sLbl->setProperty("role", "cardSub");
                hdr->addWidget(sLbl);
            }
            lay->addLayout(hdr);
        }

        *outLay = lay;
        return card;
    }

    void applyBatch(const std::function<void(obs_data_t *)> &fn, bool reloadUi = false)
    {
        obs_source_t *ref = nullptr;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            auto *f = m_filter.load();
            if (isFilterAliveLocked(f)) {
                obs_source_t *src = ubique_get_source(f);
                if (src) ref = obs_source_get_ref(src);
            }
        }
        if (!ref) return;
        if (obs_data_t *s = obs_source_get_settings(ref)) {
            fn(s);
            obs_source_update(ref, s);
            obs_data_release(s);
        }
        obs_source_release(ref);
        if (reloadUi) loadFromSettings();
    }

    void applyDouble(const char *key, double val)
    {
        applyBatch([key, val](obs_data_t *s) { obs_data_set_double(s, key, val); });
    }

    void applyInt(const char *key, long long val)
    {
        applyBatch([key, val](obs_data_t *s) { obs_data_set_int(s, key, val); });
    }

    void applyBool(const char *key, bool val)
    {
        applyBatch([key, val](obs_data_t *s) { obs_data_set_bool(s, key, val); });
    }

    void applyString(const char *key, const QString &val)
    {
        QByteArray utf8 = val.toUtf8();
        applyBatch([key, utf8](obs_data_t *s) { obs_data_set_string(s, key, utf8.constData()); });
    }

    void setMode(int mode)
    {
        applyInt("mode", mode);
        updateModeButtons(mode);
    }

    void updateModeButtons(int mode)
    {
        if (m_btnWebcam) {
            bool isWeb = (mode == MODE_WEBCAM);
            if (m_btnWebcam->isChecked() != isWeb) {
                m_btnWebcam->setChecked(isWeb);
                m_btnWebcam->setText(isWeb ? "● КАМЕРА" : "○ КАМЕРА");
            }
        }
        if (m_btnPng) {
            bool isWeb = (mode == MODE_WEBCAM);
            if (m_btnPng->isChecked() != !isWeb) {
                m_btnPng->setChecked(!isWeb);
                m_btnPng->setText(!isWeb ? "● PNGTUBER" : "○ PNGTUBER");
            }
        }
    }

    TickSlider *addSliderRow(QGridLayout *grid, int row, const QString &label,
                             const char *key, double minV, double maxV, double scale,
                             const QString &suffix)
    {
        auto *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: 500;");
        auto *valLbl = new QLabel(this);
        valLbl->setProperty("role", "valBadge");
        valLbl->setFixedWidth(72);
        valLbl->setAlignment(Qt::AlignCenter);

        auto *sl = new TickSlider(
            (int)std::round(minV * scale),
            (int)std::round(maxV * scale),
            [this, key, scale, valLbl, suffix](int v) {
                double realV = (double)v / scale;
                valLbl->setText(QString::number(realV, 'f', scale >= 100.0 ? 2 : (scale >= 10.0 ? 1 : 0)) + suffix);
                applyDouble(key, realV);
            },
            this);

        grid->addWidget(lbl, row, 0);
        grid->addWidget(sl, row, 1);
        grid->addWidget(valLbl, row, 2);

        m_loaders.push_back([sl, valLbl, key, scale, suffix](obs_data_t *s) {
            double realV = obs_data_get_double(s, key);
            sl->setValue((int)std::round(realV * scale), false);
            valLbl->setText(QString::number(realV, 'f', scale >= 100.0 ? 2 : (scale >= 10.0 ? 1 : 0)) + suffix);
        });
        return sl;
    }

    UbiqueSwitch *addCheckRow(QGridLayout *grid, int row, const QString &label, const char *key)
    {
        auto *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: 500;");
        auto *sw = new UbiqueSwitch(QString(), this);
        grid->addWidget(lbl, row, 0, 1, 2, Qt::AlignVCenter | Qt::AlignLeft);
        grid->addWidget(sw, row, 2, Qt::AlignVCenter | Qt::AlignRight);
        connect(sw, &QAbstractButton::toggled, this, [this, key](bool v) { applyBool(key, v); });
        m_loaders.push_back([sw, key](obs_data_t *s) {
            sw->blockSignals(true);
            sw->setChecked(obs_data_get_bool(s, key));
            sw->blockSignals(false);
        });
        return sw;
    }

    static QColor pickColorLive(const QColor &init, const QString &title, bool showAlpha,
                                std::function<void(const QColor &)> onLive)
    {
        const QColor safeInit = init.isValid() ? init : QColor("#FFFFFF");
        // Use nullptr parent + empty stylesheet so Qt 6.11 QColorDialog NEVER inherits dark black QSS!
        QColorDialog dlg(safeInit, nullptr);
        dlg.setWindowTitle(title);
        dlg.setStyleSheet("");
        dlg.setWindowFlag(Qt::WindowStaysOnTopHint, true);
        if (showAlpha) dlg.setOption(QColorDialog::ShowAlphaChannel, true);
        QColor pendingColor = safeInit;
        QTimer throttle(&dlg);
        throttle.setSingleShot(true);
        throttle.setInterval(40);
        if (onLive) {
            QObject::connect(&throttle, &QTimer::timeout, &dlg, [&pendingColor, onLive]() {
                if (pendingColor.isValid()) onLive(pendingColor);
            });
            QObject::connect(&dlg, &QColorDialog::currentColorChanged, &dlg, [&pendingColor, &throttle](const QColor &c) {
                if (c.isValid()) {
                    pendingColor = c;
                    if (!throttle.isActive()) throttle.start();
                }
            });
        }
        if (dlg.exec() == QDialog::Accepted) {
            throttle.stop();
            QColor res = dlg.selectedColor();
            if (res.isValid()) {
                if (onLive) onLive(res);
                return res;
            }
        } else if (onLive) {
            throttle.stop();
            onLive(safeInit);
        }
        return QColor();
    }

    UbiqueColorWell *addColorRow(QGridLayout *grid, int row, const QString &label, const char *key)
    {
        auto *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: 500;");
        grid->addWidget(lbl, row, 0);
        auto *well = new UbiqueColorWell(Qt::white, true, this);
        grid->addWidget(well, row, 1, 1, 2);

        connect(well, &QPushButton::clicked, this, [this, key, well]() {
            QColor cur = Qt::white;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                auto *f = m_filter.load();
                if (!isFilterAliveLocked(f)) return;
                obs_source_t *src = ubique_get_source(f);
                if (!src) return;
                obs_data_t *s = obs_source_get_settings(src);
                if (!s) return;
                cur = obsIntToQColor((uint32_t)obs_data_get_int(s, key));
                obs_data_release(s);
            }

            pickColorLive(cur, "Выбор цвета", true, [this, key, well](const QColor &c) {
                applyInt(key, (long long)qColorToObsInt(c));
                well->setColor(c);
            });
        });

        m_loaders.push_back([key, well](obs_data_t *s) {
            QColor cur = obsIntToQColor((uint32_t)obs_data_get_int(s, key));
            well->setColor(cur);
        });
        return well;
    }

    QComboBox *addComboRow(QGridLayout *grid, int row, const QString &label, const char *key,
                           const std::vector<std::pair<QString, int>> &items)
    {
        auto *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: 500;");
        grid->addWidget(lbl, row, 0);
        auto *combo = new QComboBox(this);
        for (const auto &it : items) combo->addItem(it.first, it.second);
        styleCombo(combo, false);
        grid->addWidget(combo, row, 1, 1, 2);

        connect(combo, &QComboBox::currentIndexChanged, this, [this, combo, key](int idx) {
            applyInt(key, combo->itemData(idx).toInt());
        });
        m_loaders.push_back([combo, key](obs_data_t *s) {
            int val = (int)obs_data_get_int(s, key);
            int idx = combo->findData(val);
            combo->blockSignals(true);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
            combo->blockSignals(false);
        });
        return combo;
    }

    // PAGE 1: WEBCAM
    QWidget *buildWebcamPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        {
            QVBoxLayout *obLay = nullptr;
            m_camMissingCard = makeBentoCard(w, "Источник камеры / PNGTuber", "CLEAN START", &obLay);

            auto *obRow = new QHBoxLayout();
            obRow->setSpacing(8);
            auto *camPick = new QComboBox(m_camMissingCard);
            auto populateCamPick = [this, camPick]() {
                camPick->clear();
                // Determine currently bound parent source name (never randomly jump to another source!)
                QString boundParent;
                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    auto *f = m_filter.load();
                    if (isFilterAliveLocked(f)) {
                        obs_source_t *fs = ubique_get_source(f);
                        obs_source_t *par = fs ? obs_filter_get_parent(fs) : nullptr;
                        if (par) boundParent = QString::fromUtf8(obs_source_get_name(par));
                    }
                }
                if (boundParent.isEmpty()) {
                    QSettings prefs("UbiqueStudio", "UbiqueCam");
                    boundParent = prefs.value("lastCamSource", "").toString();
                }

                // 1. Existing OBS video/camera sources (prefer boundParent, then real cameras before screen captures)
                int exactIdx = -1;
                int connectedCamIdx = -1;
                int connectedAnyIdx = -1;
                const auto opts = UbiqueScenes::listCameraOptions();
                for (const auto &o : opts) {
                    if (o.kind == "existing" && !o.value.isEmpty()) {
                        bool hasFlt = false;
                        bool isRealCam = false;
                        if (obs_source_t *s = obs_get_source_by_name(o.value.toUtf8().constData())) {
                            const char *sid = obs_source_get_id(s);
                            if (sid && (strcmp(sid, "dshow_input") == 0 || strcmp(sid, "av_capture_input") == 0)) {
                                isRealCam = true;
                            }
                            if (obs_source_t *f = obs_source_get_filter_by_name(s, "UBIQUE CAM")) {
                                hasFlt = true;
                                obs_source_release(f);
                            }
                            obs_source_release(s);
                        }
                        QString lbl = (hasFlt ? "✓ " : "● ") + o.label;
                        camPick->addItem(lbl, QString("existing:%1").arg(o.value));
                        int curIdx = camPick->count() - 1;
                        if (!boundParent.isEmpty() && o.value == boundParent) exactIdx = curIdx;
                        if (hasFlt && isRealCam && connectedCamIdx < 0) connectedCamIdx = curIdx;
                        if (hasFlt && connectedAnyIdx < 0) connectedAnyIdx = curIdx;
                    }
                }
                // 2. Physical DirectShow webcams (Clean Start: creates source in active scene!)
                for (const auto &o : opts) {
                    if (o.kind == "dshow" && !o.value.isEmpty()) {
                        camPick->addItem("📷 Создать в сцене: " + o.label, QString("dshow:%1").arg(o.value));
                    }
                }
                // 3. Pure PNGTuber canvas without physical webcam
                camPick->addItem("🎭 Создать холст PNGTuber (без вебки)", "pngtuber:");
                int pickIdx = (exactIdx >= 0) ? exactIdx
                            : (connectedCamIdx >= 0) ? connectedCamIdx : connectedAnyIdx;
                if (pickIdx >= 0) camPick->setCurrentIndex(pickIdx);
            };
            populateCamPick();
            auto *btnRefCam = new QPushButton("↻", m_camMissingCard);
            btnRefCam->setProperty("role", "preset");
            btnRefCam->setFixedWidth(32);
            btnRefCam->setToolTip("Обновить список камер");
            connect(btnRefCam, &QPushButton::clicked, this, populateCamPick);

            auto *obBtn = new QPushButton("✨ Подключить", m_camMissingCard);
            obBtn->setProperty("role", "accentCoral");
            obBtn->setFixedHeight(32);
            auto *obStatus = new QLabel(m_camMissingCard);
            obStatus->setProperty("role", "muted");
            obStatus->setVisible(false);

            connect(obBtn, &QPushButton::clicked, this, [this, camPick, obStatus, populateCamPick]() {
                QString raw = camPick->currentData().toString();
                int sep = raw.indexOf(':');
                QString kind = sep >= 0 ? raw.left(sep) : "";
                QString val  = sep >= 0 ? raw.mid(sep + 1) : "";

                obs_source_t *targetSrc = nullptr;
                bool startAsPng = false;

                if (kind == "existing" && !val.isEmpty()) {
                    targetSrc = obs_get_source_by_name(val.toUtf8().constData());
                } else if (kind == "dshow" || kind == "pngtuber") {
                    obs_source_t *curScSrc = obs_frontend_get_current_scene();
                    obs_scene_t *curSc = curScSrc ? obs_scene_from_source(curScSrc) : nullptr;
                    if (!curSc) {
                        if (curScSrc) obs_source_release(curScSrc);
                        obStatus->setText("⚠ Нет активной сцены OBS.");
                        obStatus->setVisible(true);
                        return;
                    }
                    if (kind == "dshow") {
                        const char *srcName = "[UBIQUE] Вебкамера";
                        targetSrc = obs_get_source_by_name(srcName);
                        if (!targetSrc) {
                            obs_data_t *ds = obs_data_create();
                            obs_data_set_string(ds, "video_device_id", val.toUtf8().constData());
                            targetSrc = obs_source_create("dshow_input", srcName, ds, nullptr);
                            obs_data_release(ds);
                        }
                        if (targetSrc && !obs_scene_find_source(curSc, srcName)) {
                            obs_scene_add(curSc, targetSrc);
                        }
                    } else {
                        startAsPng = true;
                        const char *srcName = "[UBIQUE] PNGTuber";
                        targetSrc = obs_get_source_by_name(srcName);
                        if (!targetSrc) {
                            obs_data_t *cs = obs_data_create();
                            obs_data_set_int(cs, "color", 0x00000000);
                            obs_data_set_int(cs, "width", 1280);
                            obs_data_set_int(cs, "height", 720);
                            targetSrc = obs_source_create("color_source_v3", srcName, cs, nullptr);
                            obs_data_release(cs);
                        }
                        if (targetSrc && !obs_scene_find_source(curSc, srcName)) {
                            obs_scene_add(curSc, targetSrc);
                        }
                    }
                    obs_source_release(curScSrc);
                }

                if (!targetSrc) {
                    obStatus->setText("⚠ Не удалось создать или найти источник камеры.");
                    obStatus->setVisible(true);
                    return;
                }

                obs_source_t *flt = obs_source_get_filter_by_name(targetSrc, "UBIQUE CAM");
                if (!flt) {
                    obs_data_t *fs = obs_data_create();
                    if (startAsPng) obs_data_set_int(fs, "mode", MODE_PNGTUBER);
                    flt = obs_source_create("ubique_cam_filter", "UBIQUE CAM", fs, nullptr);
                    obs_data_release(fs);
                    if (flt) obs_source_filter_add(targetSrc, flt);
                }
                if (flt) obs_source_release(flt);

                QString attachedName = QString::fromUtf8(obs_source_get_name(targetSrc));
                obs_source_release(targetSrc);
                {
                    QSettings prefs("UbiqueStudio", "UbiqueCam");
                    prefs.setValue("lastCamSource", attachedName);
                }

                struct ubique_cam_data *found = nullptr;
                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    for (auto *f : g_filters) {
                        obs_source_t *fs = ubique_get_source(f);
                        obs_source_t *parent = fs ? obs_filter_get_parent(fs) : nullptr;
                        if (parent && QString::fromUtf8(obs_source_get_name(parent)) == attachedName) {
                            found = f;
                            break;
                        }
                    }
                    if (!found && !g_filters.empty()) found = g_filters.front();
                }
                if (found) {
                    m_filter.store(found);
                    loadFromSettings();
                    obStatus->setText("✅ Подключено: " + attachedName);
                    obStatus->setVisible(true);
                    populateCamPick();
                }
            });

            obRow->addWidget(camPick, 1);
            obRow->addWidget(btnRefCam);
            obRow->addWidget(obBtn);
            obLay->addLayout(obRow);
            obLay->addWidget(obStatus);
            lay->addWidget(m_camMissingCard);
        }

        QVBoxLayout *pLay = nullptr;
        auto *pCard = makeBentoCard(w, "Пресеты формы", "AUTO ASPECT", &pLay);
        auto *pGrid = new QGridLayout();
        pGrid->setSpacing(8);

        struct ShapePreset {
            UbiqueShapeTile::IconKind icon;
            QString title;
            QString sub;
            double targetAspect;
            double extraMargin;
            double rad;
            double zoom;
        };
        const std::vector<ShapePreset> presets = {
            {UbiqueShapeTile::ICON_CIRCLE,       "Круг",         "",     1.0,        0.0,  500.0, 1.0},
            {UbiqueShapeTile::ICON_SQUARE_1_1,   "Квадрат",      "1:1",  1.0,        0.0,  40.0,  1.0},
            {UbiqueShapeTile::ICON_CLASSIC_4_3,  "Классика",     "4:3",  4.0 / 3.0,  0.0,  28.0,  1.0},
            {UbiqueShapeTile::ICON_PORTRAIT_3_4, "Портрет",      "3:4",  3.0 / 4.0,  0.0,  32.0,  1.0},
            {UbiqueShapeTile::ICON_WIDE_16_9,    "Кино",         "16:9", 16.0 / 9.0, 0.0,  32.0,  1.0},
            {UbiqueShapeTile::ICON_SHORTS_9_16,  "Шортс",        "9:16", 9.0 / 16.0, 0.0,  28.0,  1.0},
            {UbiqueShapeTile::ICON_ULTRA_21_9,   "Ультра",       "21:9", 21.0 / 9.0, 0.0,  24.0,  1.0},
            {UbiqueShapeTile::ICON_CAPSULE,      "Капсула",      "",     1.75,       10.0, 500.0, 1.0},
            {UbiqueShapeTile::ICON_CLOSEUP,      "Крупный",      "план", 1.0,        0.0,  500.0, 1.38},
            {UbiqueShapeTile::ICON_RESET,        "Сброс",        "",     0.0,        0.0,  32.0,  1.0}
        };

        auto *shapeGrp = new QButtonGroup(pCard);
        shapeGrp->setExclusive(true);

        for (int i = 0; i < (int)presets.size(); i++) {
            const auto &pr = presets[i];
            auto *tile = new UbiqueShapeTile(pr.icon, pr.title, pr.sub, pCard);
            if (pr.icon != UbiqueShapeTile::ICON_RESET) {
                shapeGrp->addButton(tile, i);
            } else {
                tile->setCheckable(false);
            }
            pGrid->addWidget(tile, i / 5, i % 5);
            connect(tile, &QPushButton::clicked, this, [this, pr, shapeGrp]() {
                if (pr.icon == UbiqueShapeTile::ICON_RESET) {
                    if (auto *chk = shapeGrp->checkedButton()) {
                        shapeGrp->setExclusive(false);
                        chk->setChecked(false);
                        shapeGrp->setExclusive(true);
                    }
                }
                uint32_t bw = 1920, bh = 1080;
                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    auto *f = m_filter.load();
                    if (isFilterAliveLocked(f)) ubique_get_target_base_size(f, &bw, &bh);
                }
                if (bw == 0 || bh == 0) { bw = 1920; bh = 1080; }

                double cl = 0.0, cr = 0.0, ct = 0.0, cb = 0.0;
                if (pr.targetAspect > 0.0) {
                    double srcAspect = (double)bw / (double)bh;
                    if (srcAspect > pr.targetAspect) {
                        double c = (1.0 - pr.targetAspect / srcAspect) * 50.0;
                        cl = cr = std::clamp(c, 0.0, 45.0);
                    } else if (srcAspect < pr.targetAspect) {
                        double c = (1.0 - srcAspect / pr.targetAspect) * 50.0;
                        ct = cb = std::clamp(c, 0.0, 45.0);
                    }
                    if (pr.extraMargin > 0.0) {
                        cl = std::clamp(cl + pr.extraMargin, 0.0, 45.0);
                        cr = std::clamp(cr + pr.extraMargin, 0.0, 45.0);
                        ct = std::clamp(ct + pr.extraMargin, 0.0, 45.0);
                        cb = std::clamp(cb + pr.extraMargin, 0.0, 45.0);
                    }
                }

                applyBatch([cl, cr, ct, cb, pr](obs_data_t *s) {
                    obs_data_set_double(s, "crop_left", cl);
                    obs_data_set_double(s, "crop_right", cr);
                    obs_data_set_double(s, "crop_top", ct);
                    obs_data_set_double(s, "crop_bottom", cb);
                    obs_data_set_double(s, "corner_radius", pr.rad);
                    obs_data_set_double(s, "zoom", pr.zoom);
                    obs_data_set_double(s, "pan_x", 0.0);
                    obs_data_set_double(s, "pan_y", 0.0);
                }, true);
            });
        }
        pLay->addLayout(pGrid);
        lay->addWidget(pCard);

        // 2-Column Bento Row: Geometry & Crop (left) + Optics & Transitions (right)
        auto *bentoRow = new QHBoxLayout();
        bentoRow->setSpacing(12);

        QVBoxLayout *gLay = nullptr;
        auto *gCard = makeBentoCard(w, "Геометрия и кроп", "GPU SDF", &gLay);
        auto *grid = new QGridLayout();
        grid->setVerticalSpacing(6);
        grid->setHorizontalSpacing(10);
        grid->setColumnMinimumWidth(0, 110);
        grid->setColumnStretch(1, 1);
        int r = 0;
        addSliderRow(grid, r++, "Скругление", "corner_radius", 0, 500, 1, "");
        addSliderRow(grid, r++, "Зум", "zoom", 1.0, 4.0, 100, "×");
        addSliderRow(grid, r++, "Сдвиг по X", "pan_x", -1.0, 1.0, 100, "");
        addSliderRow(grid, r++, "Сдвиг по Y", "pan_y", -1.0, 1.0, 100, "");
        addSliderRow(grid, r++, "Кроп слева", "crop_left", 0, 45, 2, "%");
        addSliderRow(grid, r++, "Кроп справа", "crop_right", 0, 45, 2, "%");
        addSliderRow(grid, r++, "Кроп сверху", "crop_top", 0, 45, 2, "%");
        addSliderRow(grid, r++, "Кроп снизу", "crop_bottom", 0, 45, 2, "%");
        gLay->addLayout(grid);
        gLay->addStretch();

        QVBoxLayout *oLay = nullptr;
        auto *oCard = makeBentoCard(w, "Оптика и переход", "COLOR & MORPH", &oLay);
        auto *oGrid = new QGridLayout();
        oGrid->setVerticalSpacing(8);
        oGrid->setHorizontalSpacing(10);
        oGrid->setColumnMinimumWidth(0, 102);
        oGrid->setColumnStretch(1, 1);
        int orow = 0;
        addCheckRow(oGrid, orow++, "Отзеркалить (Flip H)", "flip_h");
        addSliderRow(oGrid, orow++, "Виньетка", "vignette", 0.0, 1.0, 100, "");
        addSliderRow(oGrid, orow++, "Контраст", "contrast", 0.5, 1.6, 100, "");
        addSliderRow(oGrid, orow++, "Теплота", "warmth", -1.0, 1.0, 100, "");
        addComboRow(oGrid, orow++, "Переход", "transition_type", {
            {"Плавный (Crossfade)", TRANS_CROSSFADE},
            {"Размытие (Blur)", TRANS_BLUR},
            {"Глитч (RGB Split)", TRANS_GLITCH},
            {"CRT-схлопывание", TRANS_CRT}
        });
        addSliderRow(oGrid, orow++, "Скорость", "transition_speed", 0.0, 2.0, 20, " с");
        m_privBlurChk = addCheckRow(oGrid, orow++, "Privacy Blur (шторка)", "privacy_blur_enable");
        addSliderRow(oGrid, orow++, "Сила блюра", "privacy_blur_strength", 10, 120, 1, " px");
        oLay->addLayout(oGrid);
        oLay->addStretch();

        bentoRow->addWidget(gCard, 11);
        bentoRow->addWidget(oCard, 9);
        lay->addLayout(bentoRow);

        lay->addStretch();
        return w;
    }

    // PAGE 2: BORDER & SHADOW
    QWidget *buildBorderPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        QVBoxLayout *stLay = nullptr;
        auto *stCard = makeBentoCard(w, "Пресеты стиля", "1-CLICK LOOKS", &stLay);
        auto *stRow = new QHBoxLayout();
        stRow->setSpacing(7);

        auto addStyleBtn = [&](const QString &name, std::function<void(obs_data_t *)> fn) {
            auto *b = new QPushButton(name, stCard);
            b->setProperty("role", "preset");
            stRow->addWidget(b);
            connect(b, &QPushButton::clicked, this, [this, fn]() { applyBatch(fn, true); });
        };

        addStyleBtn("Nodal", [](obs_data_t *s) {
            obs_data_set_double(s, "border_width", 2.5);
            obs_data_set_int(s, "border_style", BORDER_SOLID);
            obs_data_set_int(s, "border_color", 0xFFF7F2EE);
            obs_data_set_double(s, "glow_size", 22.0);
            obs_data_set_double(s, "glow_intensity", 0.75);
            obs_data_set_int(s, "glow_color", 0xFF2A5BEC);
            obs_data_set_bool(s, "shadow_enable", true);
            obs_data_set_double(s, "shadow_blur", 28.0);
        });
        addStyleBtn("Clean", [](obs_data_t *s) {
            obs_data_set_double(s, "border_width", 0.0);
            obs_data_set_double(s, "glow_size", 0.0);
            obs_data_set_bool(s, "shadow_enable", true);
            obs_data_set_double(s, "shadow_blur", 30.0);
            obs_data_set_double(s, "corner_radius", 24.0);
        });
        addStyleBtn("Неон", [](obs_data_t *s) {
            obs_data_set_double(s, "border_width", 4.0);
            obs_data_set_int(s, "border_style", BORDER_ANIM_GRADIENT);
            obs_data_set_int(s, "border_color", 0xFFFF77FF);
            obs_data_set_int(s, "border_color2", 0xFFFFFF00);
            obs_data_set_double(s, "glow_size", 42.0);
            obs_data_set_double(s, "glow_intensity", 1.3);
            obs_data_set_int(s, "glow_color", 0xFFFF66AA);
        });
        addStyleBtn("Тактик", [](obs_data_t *s) {
            obs_data_set_double(s, "corner_radius", 6.0);
            obs_data_set_double(s, "border_width", 1.5);
            obs_data_set_int(s, "border_style", BORDER_SOLID);
            obs_data_set_int(s, "border_color", 0xFF9EA2A8);
            obs_data_set_double(s, "glow_size", 0.0);
            obs_data_set_bool(s, "shadow_enable", true);
            obs_data_set_double(s, "shadow_blur", 10.0);
        });
        addStyleBtn("Стикер", [](obs_data_t *s) {
            obs_data_set_double(s, "border_width", 0.0);
            obs_data_set_double(s, "glow_size", 0.0);
            obs_data_set_bool(s, "shadow_enable", false);
            obs_data_set_int(s, "bg_mode", BG_TRANSPARENT);
        });

        stLay->addLayout(stRow);
        lay->addWidget(stCard);

        // 2-Column Bento Row: Border + Shadow (left) | Audio Glow (right)
        auto *bentoRow = new QHBoxLayout();
        bentoRow->setSpacing(12);

        QVBoxLayout *bLay = nullptr;
        auto *bCard = makeBentoCard(w, "Рамка и градиент", "STROKE", &bLay);
        auto *bGrid = new QGridLayout();
        bGrid->setVerticalSpacing(6);
        bGrid->setHorizontalSpacing(10);
        bGrid->setColumnMinimumWidth(0, 110);
        bGrid->setColumnStretch(1, 1);
        int r = 0;
        addSliderRow(bGrid, r++, "Скругление", "corner_radius", 0, 500, 1, " px");
        addSliderRow(bGrid, r++, "Толщина", "border_width", 0, 40, 2, " px");
        addComboRow(bGrid, r++, "Тип рамки", "border_style", {
            {"Сплошной цвет", BORDER_SOLID},
            {"Градиент (2 цвета)", BORDER_GRADIENT},
            {"Анимация градиента", BORDER_ANIM_GRADIENT}
        });
        addColorRow(bGrid, r++, "Цвет рамки", "border_color");
        addColorRow(bGrid, r++, "Цвет 2", "border_color2");
        addSliderRow(bGrid, r++, "Вращение", "border_grad_speed", 0.1, 6.0, 10, "");
        bLay->addLayout(bGrid);
        bLay->addStretch();

        QVBoxLayout *gLay = nullptr;
        auto *gCard = makeBentoCard(w, "Свечение и аудио-реакция", "AUDIO GLOW", &gLay);
        auto *gGrid = new QGridLayout();
        gGrid->setVerticalSpacing(6);
        gGrid->setHorizontalSpacing(10);
        gGrid->setColumnMinimumWidth(0, 110);
        gGrid->setColumnStretch(1, 1);
        int gr = 0;
        addCheckRow(gGrid, gr++, "Аудио-реакция на микрофон", "border_audio_react");

        // Direct microphone selector right inside Audio Glow card (synced with audio_source)
        auto *gMicLbl = new QLabel("Микрофон", gCard);
        gMicLbl->setStyleSheet("font-weight: 500;");
        gGrid->addWidget(gMicLbl, gr, 0);
        auto *gMicCombo = new QComboBox(gCard);
        gMicCombo->addItem("(Не выбран)", "");
        obs_enum_sources(enumAudioCb, gMicCombo);
        styleCombo(gMicCombo, false);
        gGrid->addWidget(gMicCombo, gr++, 1, 1, 2);
        connect(gMicCombo, &QComboBox::currentIndexChanged, this, [this, gMicCombo](int idx) {
            applyString("audio_source", gMicCombo->itemData(idx).toString());
        });
        m_loaders.push_back([gMicCombo](obs_data_t *s) {
            QString cur = QString::fromUtf8(obs_data_get_string(s, "audio_source"));
            int idx = gMicCombo->findData(cur);
            gMicCombo->blockSignals(true);
            gMicCombo->setCurrentIndex(idx >= 0 ? idx : 0);
            gMicCombo->blockSignals(false);
        });

        addSliderRow(gGrid, gr++, "Сила реакции", "border_react_strength", 0.1, 2.5, 20, "x");
        addSliderRow(gGrid, gr++, "Радиус свечения", "glow_size", 0, 100, 1, " px");
        addSliderRow(gGrid, gr++, "Яркость свечения", "glow_intensity", 0.0, 2.0, 20, "");
        addColorRow(gGrid, gr++, "Цвет свечения", "glow_color");
        addSliderRow(gGrid, gr++, "Порог пика", "peak_threshold_db", -40, 0, 1, " дБ");
        addColorRow(gGrid, gr++, "Цвет пика", "peak_color");
        gLay->addLayout(gGrid);
        gLay->addStretch();

        bentoRow->addWidget(bCard, 1);
        bentoRow->addWidget(gCard, 1);
        lay->addLayout(bentoRow);

        QVBoxLayout *sLay = nullptr;
        auto *sCard = makeBentoCard(w, "Тень (Drop Shadow)", "DEPTH", &sLay);
        auto *sGrid = new QGridLayout();
        sGrid->setVerticalSpacing(6);
        sGrid->setHorizontalSpacing(10);
        sGrid->setColumnMinimumWidth(0, 114);
        sGrid->setColumnStretch(1, 1);
        int sr = 0;
        addCheckRow(sGrid, sr++, "Включить тень", "shadow_enable");
        addSliderRow(sGrid, sr++, "Мягкость тени", "shadow_blur", 0, 100, 1, " px");
        addSliderRow(sGrid, sr++, "Сдвиг X", "shadow_offset_x", -100, 100, 1, " px");
        addSliderRow(sGrid, sr++, "Сдвиг Y", "shadow_offset_y", -100, 100, 1, " px");
        addColorRow(sGrid, sr++, "Цвет тени", "shadow_color");
        sLay->addLayout(sGrid);
        lay->addWidget(sCard);

        lay->addStretch();
        return w;
    }

    static bool enumAudioCb(void *param, obs_source_t *src)
    {
        auto *combo = static_cast<QComboBox *>(param);
        if ((obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO) != 0) {
            QString name = QString::fromUtf8(obs_source_get_name(src));
            combo->addItem(name, name);
        }
        return true;
    }

    // =========================================================================
    //  INPUT OVERLAY CARD (Keyboard 60%+Mouse / Virtual PS5 / Xbox Gamepad)
    // =========================================================================
    QFrame *buildInputOverlayCard()
    {
        QVBoxLayout *lay = nullptr;
        auto *card = makeBentoCard(this, "Оверлей нажатий клавиш", "INPUT OVERLAY", &lay);

        auto cfgPtr = std::make_shared<UbiqueInput::InputConfig>(UbiqueInput::loadConfig());

        auto *form = new QGridLayout();
        form->setHorizontalSpacing(10);
        form->setVerticalSpacing(8);
        form->setColumnMinimumWidth(0, 128);
        form->setColumnStretch(1, 1);

        int r = 0;

        // 1. Target Scene picker + refresh
        auto *lblScene = new QLabel("Сцена OBS", card);
        lblScene->setProperty("role", "paramLabel");
        auto *sceneRow = new QHBoxLayout();
        sceneRow->setSpacing(6);
        auto *cmbScene = new QComboBox(card);
        auto *btnRef = new QPushButton("↻", card);
        btnRef->setFixedSize(30, 28);
        btnRef->setToolTip("Обновить список сцен OBS");
        sceneRow->addWidget(cmbScene, 1);
        sceneRow->addWidget(btnRef);
        form->addWidget(lblScene, r, 0);
        form->addLayout(sceneRow, r++, 1);

        auto refreshScenes = [cmbScene, cfgPtr]() {
            QString prev = cmbScene->currentText();
            if (prev.isEmpty()) prev = cfgPtr->sceneName;
            QSignalBlocker b(cmbScene);
            cmbScene->clear();
            struct obs_frontend_source_list scenes = {};
            obs_frontend_get_scenes(&scenes);
            for (size_t i = 0; i < scenes.sources.num; ++i) {
                const char *n = obs_source_get_name(scenes.sources.array[i]);
                if (n && *n) cmbScene->addItem(QString::fromUtf8(n));
            }
            obs_frontend_source_list_free(&scenes);

            int idx = prev.isEmpty() ? -1 : cmbScene->findText(prev);
            if (idx < 0) {
                obs_source_t *cur = obs_frontend_get_current_scene();
                if (cur) {
                    const char *cn = obs_source_get_name(cur);
                    if (cn && *cn) idx = cmbScene->findText(QString::fromUtf8(cn));
                    obs_source_release(cur);
                }
            }
            if (idx >= 0) cmbScene->setCurrentIndex(idx);
            cfgPtr->sceneName = cmbScene->currentText();
        };
        refreshScenes();
        connect(btnRef, &QPushButton::clicked, card, [refreshScenes]() { refreshScenes(); });
        connect(cmbScene, &QComboBox::currentTextChanged, card, [cfgPtr](const QString &t) {
            cfgPtr->sceneName = t;
            UbiqueInput::saveConfig(*cfgPtr);
        });

        // 2. Device mode
        auto *lblDev = new QLabel("Устройство", card);
        lblDev->setProperty("role", "paramLabel");
        auto *cmbDev = new QComboBox(card);
        cmbDev->addItem("Кластер клавиш + Движение мыши", 0);
        cmbDev->addItem("Геймпад PS5 (конвертация с клавы и мыши)", 1);
        cmbDev->addItem("Геймпад Xbox (конвертация с клавы и мыши)", 2);
        cmbDev->setCurrentIndex(qBound(0, cfgPtr->deviceMode, 2));
        form->addWidget(lblDev, r, 0);
        form->addWidget(cmbDev, r++, 1);
        connect(cmbDev, QOverload<int>::of(&QComboBox::currentIndexChanged), card, [cfgPtr, cmbDev](int idx) {
            cfgPtr->deviceMode = cmbDev->itemData(idx).toInt();
            UbiqueInput::saveConfig(*cfgPtr);
        });

        // 2b. Visibility mode
        auto *lblVis = new QLabel("Видимость кнопок", card);
        lblVis->setProperty("role", "paramLabel");
        auto *cmbVis = new QComboBox(card);
        cmbVis->addItem("Обычный (видны все кнопки)", 0);
        cmbVis->addItem("Полупрозрачный (акцент на нажатые)", 1);
        cmbVis->addItem("Только активные", 2);
        cmbVis->setCurrentIndex(qBound(0, cfgPtr->visibilityMode, 2));
        form->addWidget(lblVis, r, 0);
        form->addWidget(cmbVis, r++, 1);
        connect(cmbVis, QOverload<int>::of(&QComboBox::currentIndexChanged), card, [cfgPtr, cmbVis](int idx) {
            cfgPtr->visibilityMode = cmbVis->itemData(idx).toInt();
            UbiqueInput::saveConfig(*cfgPtr);
        });

        // 3. Accent glow color
        auto *lblAcc = new QLabel("Цвет подсветки", card);
        lblAcc->setProperty("role", "paramLabel");
        auto *accRow = new QHBoxLayout();
        accRow->setSpacing(8);
        auto *well = new QPushButton(card);
        well->setFixedSize(42, 24);
        well->setCursor(Qt::PointingHandCursor);
        auto *lblHex = new QLabel(cfgPtr->accentHex, card);
        lblHex->setProperty("role", "valueLabel");
        auto paintWell = [well, lblHex](const QString &hex) {
            well->setStyleSheet(QString("QPushButton { background: %1; border: 1px solid rgba(255,255,255,0.22); border-radius: 6px; }").arg(hex));
            lblHex->setText(hex.toUpper());
        };
        paintWell(cfgPtr->accentHex);
        accRow->addWidget(well);
        accRow->addWidget(lblHex);
        accRow->addStretch();
        form->addWidget(lblAcc, r, 0);
        form->addLayout(accRow, r++, 1);
        connect(well, &QPushButton::clicked, card, [cfgPtr, paintWell]() {
            QColor init(cfgPtr->accentHex);
            if (!init.isValid()) init = QColor("#F43F5E");
            pickColorLive(init, "Цвет подсветки нажатий", false, [cfgPtr, paintWell](const QColor &c) {
                if (!c.isValid()) return;
                cfgPtr->accentHex = c.name(QColor::HexRgb).toUpper();
                paintWell(cfgPtr->accentHex);
                UbiqueInput::saveConfig(*cfgPtr);
            });
        });

        // 4. Size / PosX / PosY sliders (TickSlider with built-in Ctrl+Wheel protection)
        auto addPctSlider = [&](const QString &label, int minV, int maxV, int initV, std::function<void(int)> onVal) {
            auto *l = new QLabel(label, card);
            l->setProperty("role", "paramLabel");
            auto *row = new QHBoxLayout();
            row->setSpacing(8);
            auto *val = new QLabel(QString::number(qBound(minV, initV, maxV)) + "%", card);
            val->setProperty("role", "valueLabel");
            val->setMinimumWidth(42);
            val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            auto *sl = new TickSlider(minV, maxV, [val, onVal](int v) {
                val->setText(QString::number(v) + "%");
                onVal(v);
            }, card);
            sl->setValue(qBound(minV, initV, maxV), false);
            row->addWidget(sl, 1);
            row->addWidget(val);
            form->addWidget(l, r, 0);
            form->addLayout(row, r++, 1);
        };

        addPctSlider("Размер на сцене", 15, 65, cfgPtr->sizePct, [cfgPtr](int v) {
            cfgPtr->sizePct = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });
        addPctSlider("Позиция X", 0, 100, cfgPtr->posXPct, [cfgPtr](int v) {
            cfgPtr->posXPct = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });
        addPctSlider("Позиция Y", 0, 100, cfgPtr->posYPct, [cfgPtr](int v) {
            cfgPtr->posYPct = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });

        // 5. Switches row (Backdrop + Key badges + Mouse/Right Stick)
        auto *lblOpt = new QLabel("Элементы", card);
        lblOpt->setProperty("role", "paramLabel");
        auto *optRow = new QHBoxLayout();
        optRow->setSpacing(14);
        auto *chkMouse = new UbiqueSwitch("Мышь / Правый стик", card);
        chkMouse->setChecked(cfgPtr->showMouseOrRStick);
        auto *chkBg = new UbiqueSwitch("Подложка", card);
        chkBg->setChecked(cfgPtr->showBackdrop);
        auto *chkBadges = new UbiqueSwitch("Плашки", card);
        chkBadges->setChecked(cfgPtr->showKeyBadges);
        optRow->addWidget(chkMouse);
        optRow->addWidget(chkBg);
        optRow->addWidget(chkBadges);
        optRow->addStretch();
        form->addWidget(lblOpt, r, 0);
        form->addLayout(optRow, r++, 1);
        connect(chkMouse, &QCheckBox::toggled, card, [cfgPtr](bool v) {
            cfgPtr->showMouseOrRStick = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });
        connect(chkBg, &QCheckBox::toggled, card, [cfgPtr](bool v) {
            cfgPtr->showBackdrop = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });
        connect(chkBadges, &QCheckBox::toggled, card, [cfgPtr](bool v) {
            cfgPtr->showKeyBadges = v;
            UbiqueInput::saveConfig(*cfgPtr);
        });

        lay->addLayout(form);

        // Mapping hint
        auto *hint = new QLabel(
            "Конвертация клавиатуры и мыши в геймпад (работает без контроллера и вместе с XInput): "
            "WASD → левый стик · Мышь → правый стик · Shift → L3 · Стрелки → крестовина · Space → ✕/A · "
            "C/Ctrl → ○/B · E/R/F → □/X · Q/Tab → △/Y · ПКМ/ЛКМ → L2/R2 · Z/MB4 → L1 · G/MB5 → R1",
            card);
        hint->setWordWrap(true);
        hint->setStyleSheet("color: rgba(255,255,255,0.52); font-size: 11px; padding: 4px 2px;");
        lay->addWidget(hint);

        // Action buttons
        auto *btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);
        auto *btnApply = new QPushButton("Добавить / Обновить на сцене", card);
        btnApply->setProperty("role", "accentCoral");
        btnApply->setMinimumHeight(34);
        auto *btnRemove = new QPushButton("Убрать со сцены", card);
        btnRemove->setProperty("role", "dangerGhost");
        btnRemove->setMinimumHeight(34);
        btnRow->addWidget(btnApply, 1);
        btnRow->addWidget(btnRemove);
        lay->addLayout(btnRow);

        auto *lblStatus = new QLabel("", card);
        lblStatus->setWordWrap(true);
        lblStatus->setStyleSheet("color: #34D399; font-size: 11px;");
        lblStatus->hide();
        lay->addWidget(lblStatus);

        connect(btnApply, &QPushButton::clicked, card, [cfgPtr, cmbScene, lblStatus]() {
            cfgPtr->sceneName = cmbScene->currentText();
            UbiqueInput::saveConfig(*cfgPtr);
            QString summary;
            bool ok = UbiqueInput::applyToScene(*cfgPtr, summary);
            lblStatus->setStyleSheet(ok
                ? "color: #34D399; font-size: 11px;"
                : "color: #FB7185; font-size: 11px;");
            lblStatus->setText(summary);
            lblStatus->show();
        });

        connect(btnRemove, &QPushButton::clicked, card, [cfgPtr, cmbScene, lblStatus]() {
            QString sName = cmbScene->currentText();
            QString summary;
            bool ok = UbiqueInput::removeFromScene(sName, summary);
            lblStatus->setStyleSheet(ok
                ? "color: #34D399; font-size: 11px;"
                : "color: #FBBF24; font-size: 11px;");
            lblStatus->setText(summary);
            lblStatus->show();
        });

        return card;
    }

    // PAGE 3: AUDIO SPECTRUM (with live Nodal Performance Chart!)
    QWidget *buildSpectrumPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        // Unified single card: Live Spectrum Graph + Source/Style (left) + Dynamics & Beat FX (right)
        QVBoxLayout *chLay = nullptr;
        auto *chCard = makeBentoCard(w, "Живой спектр (32 полосы)", "GOERTZEL 512", &chLay);
        m_specChart = new BentoSpectrumChart(chCard);
        chLay->addWidget(m_specChart);
        chLay->addSpacing(6);

        auto *bentoRow = new QHBoxLayout();
        bentoRow->setSpacing(20);

        // Left column: Source & Style
        auto *leftCol = new QVBoxLayout();
        leftCol->setSpacing(8);
        auto *leftHdr = new QLabel("Источник и стиль", chCard);
        leftHdr->setStyleSheet("font-weight: 700; font-size: 13px;");
        leftCol->addWidget(leftHdr);

        auto *grid = new QGridLayout();
        grid->setVerticalSpacing(8);
        grid->setHorizontalSpacing(10);
        grid->setColumnMinimumWidth(0, 96);
        grid->setColumnStretch(1, 1);
        int r = 0;

        auto *srcLbl = new QLabel("Источник", chCard);
        srcLbl->setStyleSheet("font-weight: 500;");
        grid->addWidget(srcLbl, r, 0);
        auto *spCombo = new QComboBox(chCard);
        spCombo->addItem("(Как у микрофона)", "");
        obs_enum_sources(enumAudioCb, spCombo);
        styleCombo(spCombo, false);
        grid->addWidget(spCombo, r++, 1, 1, 2);

        connect(spCombo, &QComboBox::currentIndexChanged, this, [this, spCombo](int idx) {
            applyString("spec_source", spCombo->itemData(idx).toString());
        });
        m_loaders.push_back([spCombo](obs_data_t *s) {
            QString cur = QString::fromUtf8(obs_data_get_string(s, "spec_source"));
            int idx = spCombo->findData(cur);
            spCombo->blockSignals(true);
            spCombo->setCurrentIndex(idx >= 0 ? idx : 0);
            spCombo->blockSignals(false);
        });

        addComboRow(grid, r++, "Слой", "spec_layer", {
            {"Выключен", SPEC_LAYER_OFF},
            {"За моделькой (PNGTuber)", SPEC_LAYER_BEHIND_AVATAR},
            {"Поверх изображения", SPEC_LAYER_OVERLAY},
            {"По периметру рамки", SPEC_LAYER_BORDER}
        });

        addComboRow(grid, r++, "Дизайн", "spec_design", {
            {"Studio Bars + Peak Hold", SPEC_DESIGN_BARS},
            {"Liquid Silk Wave (Siri)", SPEC_DESIGN_WAVE},
            {"Dual Mirror Pulse", SPEC_DESIGN_MIRROR},
            {"Cyber LED Matrix", SPEC_DESIGN_LED},
            {"Aurora Halo (Аура)", SPEC_DESIGN_AURORA},
            {"Floating Dots (Частицы)", SPEC_DESIGN_DOTS}
        });

        addColorRow(grid, r++, "Цвет 1 (низ)", "spec_color");
        addColorRow(grid, r++, "Цвет 2 (пик)", "spec_color2");
        addCheckRow(grid, r++, "Бас из центра (симметрия)", "spec_center_bass");
        leftCol->addLayout(grid);
        leftCol->addStretch();

        // Right column: Dynamics & Beat FX
        auto *rightCol = new QVBoxLayout();
        rightCol->setSpacing(8);
        auto *rightHdr = new QLabel("Динамика и Beat FX", chCard);
        rightHdr->setStyleSheet("font-weight: 700; font-size: 13px;");
        rightCol->addWidget(rightHdr);

        auto *dGrid = new QGridLayout();
        dGrid->setVerticalSpacing(7);
        dGrid->setHorizontalSpacing(10);
        dGrid->setColumnMinimumWidth(0, 122);
        dGrid->setColumnStretch(1, 1);
        int dr = 0;
        addSliderRow(dGrid, dr++, "Чувствительность", "spec_sensitivity", 0.2, 4.0, 20, "x");
        addSliderRow(dGrid, dr++, "Высота волны", "spec_height", 0.05, 1.0, 100, "");
        addSliderRow(dGrid, dr++, "Неоновый Glow", "spec_glow", 0.0, 1.5, 20, "");
        addSliderRow(dGrid, dr++, "Непрозрачность", "spec_opacity", 0.0, 1.0, 100, "");
        addSliderRow(dGrid, dr++, "Bass Beat Zoom", "beat_zoom_amp", 0.0, 0.12, 200, "");
        addSliderRow(dGrid, dr++, "Beat RGB Pulse", "beat_rgb_amp", 0.0, 1.0, 100, "");
        rightCol->addLayout(dGrid);

        auto *info = new QLabel(
            "Совет: выбери отдельный источник музыки (Chrome / Spotify) — спектр и Bass Beat FX будут "
            "пульсировать в такт музыке, пока моделька реагирует на твой микрофон.", chCard);
        info->setProperty("role", "muted");
        info->setWordWrap(true);
        rightCol->addWidget(info);
        rightCol->addStretch();

        bentoRow->addLayout(leftCol, 1);
        bentoRow->addLayout(rightCol, 1);
        chLay->addLayout(bentoRow);
        lay->addWidget(chCard);

        lay->addStretch();
        return w;
    }

    // PAGE 4: PNGTUBER
    QWidget *buildPngPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        QVBoxLayout *slLay = nullptr;
        auto *slCard = makeBentoCard(w, "Спрайты модельки", "DRAG & DROP", &slLay);
        auto *tilesRow = new QHBoxLayout();
        tilesRow->setSpacing(10);
        auto *sIdle = new AvatarDropSlot("01 МОЛЧИТ", [this](const QString &p) { applyString("img_idle", p); }, slCard);
        auto *sTalk = new AvatarDropSlot("02 ГОВОРИТ", [this](const QString &p) { applyString("img_talk", p); }, slCard);
        auto *sBlink = new AvatarDropSlot("03 МОРГАЕТ", [this](const QString &p) { applyString("img_blink", p); }, slCard);
        auto *sTB = new AvatarDropSlot("04 ГОВ+МОРГ", [this](const QString &p) { applyString("img_talk_blink", p); }, slCard);
        tilesRow->addWidget(sIdle);
        tilesRow->addWidget(sTalk);
        tilesRow->addWidget(sBlink);
        tilesRow->addWidget(sTB);
        tilesRow->addStretch();
        slLay->addLayout(tilesRow);
        auto *pngSlotHint = new QLabel("Перетащи PNG в слот или кликни для выбора  •  ПКМ по слоту — очистить", slCard);
        pngSlotHint->setProperty("role", "muted");
        slLay->addWidget(pngSlotHint);
        lay->addWidget(slCard);

        m_loaders.push_back([sIdle, sTalk, sBlink, sTB](obs_data_t *s) {
            sIdle->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_idle")));
            sTalk->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_talk")));
            sBlink->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_blink")));
            sTB->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_talk_blink")));
        });

        // Emotions card (4 Drag & Drop slots + quick switch pills)
        QVBoxLayout *emLay = nullptr;
        auto *emCard = makeBentoCard(w, "Эмоции по хоткеям (1–4)", "EXPRESSIONS", &emLay);
        auto *emTiles = new QHBoxLayout();
        emTiles->setSpacing(10);
        const QString emoLabels[UBIQUE_EMOTION_COUNT] = {
            "ЭМО 1 · СМЕХ", "ЭМО 2 · ЗЛОСТЬ", "ЭМО 3 · ШОК", "ЭМО 4 · AFK"
        };
        const char *emoKeys[UBIQUE_EMOTION_COUNT] = {
            "img_emo_1", "img_emo_2", "img_emo_3", "img_emo_4"
        };
        AvatarDropSlot *emoSlots[UBIQUE_EMOTION_COUNT];
        for (int i = 0; i < UBIQUE_EMOTION_COUNT; i++) {
            const char *k = emoKeys[i];
            emoSlots[i] = new AvatarDropSlot(emoLabels[i], [this, k](const QString &p) { applyString(k, p); }, emCard);
            emTiles->addWidget(emoSlots[i]);
        }
        emTiles->addStretch();
        emLay->addLayout(emTiles);

        auto *emSeg = new QFrame(emCard);
        emSeg->setProperty("role", "segTrack");
        auto *emBtnRow = new QHBoxLayout(emSeg);
        emBtnRow->setContentsMargins(3, 3, 3, 3);
        emBtnRow->setSpacing(2);
        const QString emoPillNames[UBIQUE_EMOTION_COUNT + 1] = {
            "Обычная", "1 · Смех", "2 · Злость", "3 · Шок", "4 · AFK"
        };
        for (int i = 0; i <= UBIQUE_EMOTION_COUNT; i++) {
            auto *b = new QPushButton(emoPillNames[i], emSeg);
            b->setProperty("role", "segPill");
            b->setCheckable(true);
            m_emoBtns[i] = b;
            emBtnRow->addWidget(b, 1);
            connect(b, &QPushButton::clicked, this, [this, i]() {
                applyInt("active_emotion", i);
                updateEmotionButtons(i);
            });
        }
        emLay->addWidget(emSeg);
        lay->addWidget(emCard);

        m_loaders.push_back([this, s0 = emoSlots[0], s1 = emoSlots[1], s2 = emoSlots[2], s3 = emoSlots[3]](obs_data_t *s) {
            s0->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_emo_1")));
            s1->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_emo_2")));
            s2->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_emo_3")));
            s3->setImagePath(QString::fromUtf8(obs_data_get_string(s, "img_emo_4")));
            updateEmotionButtons((int)obs_data_get_int(s, "active_emotion"));
        });

        // 2-Column Bento Row: Voice Gate (left) | Position & Motion (right)
        auto *bentoRow = new QHBoxLayout();
        bentoRow->setSpacing(12);

        QVBoxLayout *mLay = nullptr;
        auto *mCard = makeBentoCard(w, "Микрофон и срабатывание", "VOICE GATE", &mLay);
        auto *mGrid = new QGridLayout();
        mGrid->setVerticalSpacing(7);
        mGrid->setHorizontalSpacing(10);
        mGrid->setColumnMinimumWidth(0, 106);
        mGrid->setColumnStretch(1, 1);
        auto *micLbl = new QLabel("Источник", mCard);
        micLbl->setStyleSheet("font-weight: 500;");
        mGrid->addWidget(micLbl, 0, 0);
        auto *micCombo = new QComboBox(mCard);
        micCombo->addItem("(Не выбран)", "");
        obs_enum_sources(enumAudioCb, micCombo);
        styleCombo(micCombo, false);
        mGrid->addWidget(micCombo, 0, 1, 1, 2);

        connect(micCombo, &QComboBox::currentIndexChanged, this, [this, micCombo](int idx) {
            applyString("audio_source", micCombo->itemData(idx).toString());
        });
        m_loaders.push_back([micCombo](obs_data_t *s) {
            QString cur = QString::fromUtf8(obs_data_get_string(s, "audio_source"));
            int idx = micCombo->findData(cur);
            micCombo->blockSignals(true);
            micCombo->setCurrentIndex(idx >= 0 ? idx : 0);
            micCombo->blockSignals(false);
        });

        m_vuMeter = new BentoVuMeter(false, mCard);
        mGrid->addWidget(m_vuMeter, 1, 0, 1, 3);

        addSliderRow(mGrid, 2, "Порог голоса", "audio_threshold", -80, 0, 2, " дБ");
        addSliderRow(mGrid, 3, "Удержание рта", "talk_hold_ms", 0, 600, 1, " мс");
        addSliderRow(mGrid, 4, "Моргание", "blink_interval", 0.5, 10.0, 10, " с");
        addSliderRow(mGrid, 5, "Длит. моргания", "blink_duration", 40, 400, 1, " мс");
        mLay->addLayout(mGrid);
        mLay->addStretch();

        QVBoxLayout *aLay = nullptr;
        auto *aCard = makeBentoCard(w, "Позиция и анимации", "MOTION", &aLay);
        auto *aGrid = new QGridLayout();
        aGrid->setVerticalSpacing(6);
        aGrid->setHorizontalSpacing(10);
        aGrid->setColumnMinimumWidth(0, 106);
        aGrid->setColumnStretch(1, 1);
        int ar = 0;
        addSliderRow(aGrid, ar++, "Масштаб", "avatar_scale", 0.2, 2.5, 100, "x");
        addSliderRow(aGrid, ar++, "Сдвиг X", "avatar_offset_x", -0.5, 0.5, 100, "");
        addSliderRow(aGrid, ar++, "Сдвиг Y", "avatar_offset_y", -0.5, 0.5, 100, "");
        addSliderRow(aGrid, ar++, "Дыхание", "anim_breath", 0.0, 0.12, 200, "");
        addSliderRow(aGrid, ar++, "Прыжок", "anim_bounce", 0.0, 0.25, 200, "");
        addSliderRow(aGrid, ar++, "Покачивание", "anim_sway", 0.0, 10.0, 10, "°");
        addSliderRow(aGrid, ar++, "Порог крика", "scream_threshold_db", -30, 0, 1, " дБ");
        addSliderRow(aGrid, ar++, "Сила тряски", "scream_shake_amp", 0.0, 0.08, 250, "");
        addSliderRow(aGrid, ar++, "Затемнение", "idle_dim_amp", 0.0, 0.8, 100, "");
        aLay->addLayout(aGrid);
        aLay->addStretch();

        bentoRow->addWidget(mCard, 1);
        bentoRow->addWidget(aCard, 1);
        lay->addLayout(bentoRow);

        // PNGTuber Backdrop Card (moved here from Save CFG so everything PNGTuber lives in one tab)
        QVBoxLayout *bgLay = nullptr;
        auto *bgCard = makeBentoCard(w, "Фон для PNGTuber", "BACKDROP", &bgLay);

        auto *bgTopRow = new QHBoxLayout();
        auto *bgLbl0 = new QLabel("Тип фона", bgCard);
        bgLbl0->setStyleSheet("font-weight: 500;");
        bgTopRow->addWidget(bgLbl0);
        auto *bgCombo = new QComboBox(bgCard);
        bgCombo->addItem("Сплошной цвет", BG_COLOR);
        bgCombo->addItem("Картинка", BG_IMAGE);
        bgCombo->addItem("Размытая вебкамера", BG_BLUR_CAM);
        bgCombo->addItem("Прозрачный фон", BG_TRANSPARENT);
        styleCombo(bgCombo, false);
        bgTopRow->addWidget(bgCombo, 1);
        bgLay->addLayout(bgTopRow);

        auto *bgStack = new QStackedWidget(bgCard);

        auto *pColor = new QWidget(bgStack);
        auto *cGrid = new QGridLayout(pColor);
        cGrid->setContentsMargins(0, 8, 0, 0);
        addColorRow(cGrid, 0, "Цвет фона", "bg_color");
        cGrid->setRowStretch(1, 1);
        bgStack->addWidget(pColor);

        auto *pImg = new QWidget(bgStack);
        auto *iLay = new QVBoxLayout(pImg);
        iLay->setContentsMargins(0, 8, 0, 0);
        auto *btnPickBg = new QPushButton("Выбрать файл фона (PNG / JPG)...", pImg);
        btnPickBg->setProperty("role", "preset");
        auto *lblBgPath = new QLabel("(Файл не выбран)", pImg);
        lblBgPath->setProperty("role", "muted");
        lblBgPath->setWordWrap(true);
        iLay->addWidget(btnPickBg);
        iLay->addWidget(lblBgPath);
        iLay->addStretch();
        connect(btnPickBg, &QPushButton::clicked, this, [this, lblBgPath]() {
            QString f = QFileDialog::getOpenFileName(this, "Выбрать фон", "", "Изображения (*.png *.jpg *.jpeg *.webp *.bmp)");
            if (!f.isEmpty()) {
                applyString("bg_image_file", f);
                lblBgPath->setText(f);
            }
        });
        m_loaders.push_back([lblBgPath](obs_data_t *s) {
            QString p = QString::fromUtf8(obs_data_get_string(s, "bg_image_file"));
            lblBgPath->setText(p.isEmpty() ? "(Файл не выбран)" : p);
        });
        bgStack->addWidget(pImg);

        auto *pBlur = new QWidget(bgStack);
        auto *bGrid = new QGridLayout(pBlur);
        bGrid->setContentsMargins(0, 8, 0, 0);
        addSliderRow(bGrid, 0, "Сила размытия", "bg_blur", 1, 50, 1, " px");
        bGrid->setRowStretch(1, 1);
        bgStack->addWidget(pBlur);

        auto *pTrans = new QWidget(bgStack);
        auto *tLay = new QVBoxLayout(pTrans);
        tLay->setContentsMargins(0, 8, 0, 0);
        auto *tLbl = new QLabel("Фон полностью прозрачный — поверх сцены видна только моделька.", pTrans);
        tLbl->setProperty("role", "muted");
        tLbl->setWordWrap(true);
        tLay->addWidget(tLbl);
        tLay->addStretch();
        bgStack->addWidget(pTrans);

        bgLay->addWidget(bgStack);
        lay->addWidget(bgCard);

        connect(bgCombo, &QComboBox::currentIndexChanged, this, [this, bgCombo, bgStack](int idx) {
            int mode = bgCombo->itemData(idx).toInt();
            applyInt("bg_mode", mode);
            bgStack->setCurrentIndex(mode);
        });
        m_loaders.push_back([bgCombo, bgStack](obs_data_t *s) {
            int mode = (int)obs_data_get_int(s, "bg_mode");
            int idx = bgCombo->findData(mode);
            bgCombo->blockSignals(true);
            bgCombo->setCurrentIndex(idx >= 0 ? idx : 0);
            bgCombo->blockSignals(false);
            bgStack->setCurrentIndex(mode >= 0 && mode <= 3 ? mode : 0);
        });

        // ---- UNIVERSAL PROP LAYERS CARD (3 Layers: Behind / In Front + Follow Avatar) ----
        QVBoxLayout *prLay = nullptr;
        auto *propCard = makeBentoCard(w, QString(), QString(), &prLay);

        auto *propHdr = new QHBoxLayout();
        auto *propTitle = new QLabel("Дополнительные слои", propCard);
        propTitle->setProperty("role", "cardTitle");
        auto *propSeg = new QFrame(propCard);
        propSeg->setProperty("role", "segTrack");
        propSeg->setFixedHeight(30);
        auto *propSegLay = new QHBoxLayout(propSeg);
        propSegLay->setContentsMargins(3, 2, 3, 2);
        propSegLay->setSpacing(2);
        auto *propTabGrp = new QButtonGroup(propCard);
        propTabGrp->setExclusive(true);
        for (int i = 0; i < UBIQUE_PROP_COUNT; i++) {
            auto *tb = new QPushButton(QString("Слой %1").arg(i + 1), propSeg);
            tb->setProperty("role", "segPill");
            tb->setCheckable(true);
            tb->setFixedHeight(24);
            if (i == 0) tb->setChecked(true);
            propTabGrp->addButton(tb, i);
            propSegLay->addWidget(tb);
        }
        auto *propSub = new QLabel("3 LAYERS • GPU", propCard);
        propSub->setProperty("role", "cardSub");
        propHdr->addWidget(propTitle, 0, Qt::AlignVCenter);
        propHdr->addSpacing(10);
        propHdr->addWidget(propSeg, 0, Qt::AlignVCenter);
        propHdr->addStretch();
        propHdr->addWidget(propSub, 0, Qt::AlignVCenter);
        prLay->addLayout(propHdr);

        auto curPropIdx = std::make_shared<int>(0);
        auto *propBody = new QHBoxLayout();
        propBody->setSpacing(14);

        auto *propDrop = new AvatarDropSlot("СЛОЙ 1 PNG", [this, curPropIdx](const QString &p) {
            QString k = QString("prop_%1_path").arg(*curPropIdx + 1);
            applyString(k.toUtf8().constData(), p);
        }, propCard);
        propBody->addWidget(propDrop, 0, Qt::AlignTop);

        auto *propCtrl = new QGridLayout();
        propCtrl->setVerticalSpacing(8);
        propCtrl->setHorizontalSpacing(10);
        propCtrl->setColumnMinimumWidth(0, 126);
        propCtrl->setColumnStretch(1, 1);

        auto *propEnLbl = new QLabel("Включить слой", propCard);
        propEnLbl->setStyleSheet("font-weight: 500;");
        auto *propEnSw = new UbiqueSwitch(QString(), propCard);
        propCtrl->addWidget(propEnLbl, 0, 0, 1, 2);
        propCtrl->addWidget(propEnSw, 0, 2, Qt::AlignRight | Qt::AlignVCenter);

        auto *propOrdLbl = new QLabel("Порядок", propCard);
        propOrdLbl->setStyleSheet("font-weight: 500;");
        auto *ordSeg = new QFrame(propCard);
        ordSeg->setProperty("role", "segTrack");
        ordSeg->setFixedHeight(30);
        auto *ordSegLay = new QHBoxLayout(ordSeg);
        ordSegLay->setContentsMargins(3, 2, 3, 2);
        ordSegLay->setSpacing(2);
        auto *ordGrp = new QButtonGroup(propCard);
        ordGrp->setExclusive(true);
        auto *btnBack = new QPushButton("За персонажем", ordSeg);
        btnBack->setProperty("role", "segPill");
        btnBack->setCheckable(true);
        btnBack->setFixedHeight(24);
        auto *btnFront = new QPushButton("Перед персонажем", ordSeg);
        btnFront->setProperty("role", "segPill");
        btnFront->setCheckable(true);
        btnFront->setFixedHeight(24);
        ordGrp->addButton(btnBack, 0);
        ordGrp->addButton(btnFront, 1);
        ordSegLay->addWidget(btnBack, 1);
        ordSegLay->addWidget(btnFront, 1);
        propCtrl->addWidget(propOrdLbl, 1, 0);
        propCtrl->addWidget(ordSeg, 1, 1, 1, 2);

        auto *propFolLbl = new QLabel("Двигаться с аватаром", propCard);
        propFolLbl->setStyleSheet("font-weight: 500;");
        auto *propFolSw = new UbiqueSwitch(QString(), propCard);
        propCtrl->addWidget(propFolLbl, 2, 0, 1, 2);
        propCtrl->addWidget(propFolSw, 2, 2, Qt::AlignRight | Qt::AlignVCenter);

        auto makePropSlider = [&](int row, const QString &lblTxt, int minV, int maxV, double scale, const QString &suf,
                                  const char *fieldSuffix, QLabel **valOut) -> TickSlider * {
            auto *l = new QLabel(lblTxt, propCard);
            l->setStyleSheet("font-weight: 500;");
            auto *v = new QLabel(propCard);
            v->setProperty("role", "valBadge");
            v->setFixedWidth(68);
            v->setAlignment(Qt::AlignCenter);
            auto *sl = new TickSlider(minV, maxV, [this, curPropIdx, scale, v, suf, fieldSuffix](int iv) {
                double rv = (double)iv / scale;
                v->setText(QString::number(rv, 'f', 2) + suf);
                QString k = QString("prop_%1_%2").arg(*curPropIdx + 1).arg(fieldSuffix);
                applyDouble(k.toUtf8().constData(), rv);
            }, propCard);
            propCtrl->addWidget(l, row, 0);
            propCtrl->addWidget(sl, row, 1);
            propCtrl->addWidget(v, row, 2);
            if (valOut) *valOut = v;
            return sl;
        };

        QLabel *propScaleVal = nullptr, *propXVal = nullptr, *propYVal = nullptr;
        auto *propScaleSl = makePropSlider(3, "Масштаб", 10, 250, 100.0, "×", "scale", &propScaleVal);
        auto *propXSl     = makePropSlider(4, "Сдвиг X", -100, 100, 100.0, "", "offset_x", &propXVal);
        auto *propYSl     = makePropSlider(5, "Сдвиг Y", -100, 100, 100.0, "", "offset_y", &propYVal);

        propBody->addLayout(propCtrl, 1);
        prLay->addLayout(propBody);
        lay->addWidget(propCard);

        auto loadPropUiFromSettings = [curPropIdx, propDrop, propEnSw, btnBack, btnFront, propFolSw,
                                       propScaleSl, propScaleVal, propXSl, propXVal, propYSl, propYVal](obs_data_t *s) {
            if (!s) return;
            int idx = *curPropIdx + 1;
            propDrop->setImagePath(QString::fromUtf8(obs_data_get_string(s, QString("prop_%1_path").arg(idx).toUtf8().constData())));

            propEnSw->blockSignals(true);
            propEnSw->setChecked(obs_data_get_bool(s, QString("prop_%1_enable").arg(idx).toUtf8().constData()));
            propEnSw->blockSignals(false);

            bool front = obs_data_get_bool(s, QString("prop_%1_front").arg(idx).toUtf8().constData());
            btnBack->blockSignals(true);  btnBack->setChecked(!front); btnBack->blockSignals(false);
            btnFront->blockSignals(true); btnFront->setChecked(front); btnFront->blockSignals(false);

            propFolSw->blockSignals(true);
            propFolSw->setChecked(obs_data_get_bool(s, QString("prop_%1_follow").arg(idx).toUtf8().constData()));
            propFolSw->blockSignals(false);

            double sc = obs_data_get_double(s, QString("prop_%1_scale").arg(idx).toUtf8().constData());
            double ox = obs_data_get_double(s, QString("prop_%1_offset_x").arg(idx).toUtf8().constData());
            double oy = obs_data_get_double(s, QString("prop_%1_offset_y").arg(idx).toUtf8().constData());
            propScaleSl->setValue((int)std::round(sc * 100.0), false);
            propScaleVal->setText(QString::number(sc, 'f', 2) + "×");
            propXSl->setValue((int)std::round(ox * 100.0), false);
            propXVal->setText(QString::number(ox, 'f', 2));
            propYSl->setValue((int)std::round(oy * 100.0), false);
            propYVal->setText(QString::number(oy, 'f', 2));
        };

        m_loaders.push_back([loadPropUiFromSettings](obs_data_t *s) { loadPropUiFromSettings(s); });

        connect(propTabGrp, &QButtonGroup::idClicked, this, [this, curPropIdx, loadPropUiFromSettings](int id) {
            *curPropIdx = id;
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            auto *f = m_filter.load();
            if (!isFilterAliveLocked(f)) return;
            if (obs_source_t *src = ubique_get_source(f)) {
                if (obs_data_t *s = obs_source_get_settings(src)) {
                    loadPropUiFromSettings(s);
                    obs_data_release(s);
                }
            }
        });
        connect(propEnSw, &QAbstractButton::toggled, this, [this, curPropIdx](bool on) {
            applyBool(QString("prop_%1_enable").arg(*curPropIdx + 1).toUtf8().constData(), on);
        });
        connect(ordGrp, &QButtonGroup::idClicked, this, [this, curPropIdx](int id) {
            applyBool(QString("prop_%1_front").arg(*curPropIdx + 1).toUtf8().constData(), id == 1);
        });
        connect(propFolSw, &QAbstractButton::toggled, this, [this, curPropIdx](bool on) {
            applyBool(QString("prop_%1_follow").arg(*curPropIdx + 1).toUtf8().constData(), on);
        });

        // ---- FLOATING TWITCH SMS CARD (!смс) ----
        QVBoxLayout *smsLay = nullptr;
        auto *smsCard = makeBentoCard(w, QString(), QString(), &smsLay);

        auto *smsHdr = new QHBoxLayout();
        auto *smsTitle = new QLabel("СМС из чата Twitch", smsCard);
        smsTitle->setProperty("role", "cardTitle");
        auto *smsEnSw = new UbiqueSwitch("Включить", smsCard);
        auto *smsSub = new QLabel("CHAT SMS • !смс", smsCard);
        smsSub->setProperty("role", "cardSub");
        smsHdr->addWidget(smsTitle, 0, Qt::AlignVCenter);
        smsHdr->addSpacing(12);
        smsHdr->addWidget(smsEnSw, 0, Qt::AlignVCenter);
        smsHdr->addStretch();
        smsHdr->addWidget(smsSub, 0, Qt::AlignVCenter);
        smsLay->addLayout(smsHdr);

        auto *smsGrid = new QGridLayout();
        smsGrid->setVerticalSpacing(8);
        smsGrid->setHorizontalSpacing(10);
        smsGrid->setColumnMinimumWidth(0, 118);
        smsGrid->setColumnStretch(1, 1);

        auto mkSmsLbl = [&](const QString &t) {
            auto *l = new QLabel(t, smsCard);
            l->setStyleSheet("font-weight: 500;");
            return l;
        };

        auto *smsChanEdit = new QLineEdit(smsCard);
        smsChanEdit->setPlaceholderText("Ник канала Twitch (например, ktotakoyben)");
        smsGrid->addWidget(mkSmsLbl("Канал Twitch"), 0, 0);
        smsGrid->addWidget(smsChanEdit, 0, 1, 1, 2);

        auto *smsModeCombo = new QComboBox(smsCard);
        smsModeCombo->addItem("По команде (!смс)", 0);
        smsModeCombo->addItem("Все сообщения чата", 1);
        smsModeCombo->addItem("Упоминания (@канал)", 2);
        auto *smsCmdEdit = new QLineEdit(smsCard);
        smsCmdEdit->setPlaceholderText("!смс");
        smsCmdEdit->setFixedWidth(104);
        auto *modeCmdRow = new QHBoxLayout();
        modeCmdRow->setSpacing(8);
        modeCmdRow->addWidget(smsModeCombo, 1);
        modeCmdRow->addWidget(smsCmdEdit);
        smsGrid->addWidget(mkSmsLbl("Триггер"), 1, 0);
        smsGrid->addLayout(modeCmdRow, 1, 1, 1, 2);

        auto *smsPosCombo = new QComboBox(smsCard);
        smsPosCombo->addItem("Сверху справа", 0);
        smsPosCombo->addItem("Сверху слева", 1);
        smsPosCombo->addItem("Снизу справа", 2);
        smsPosCombo->addItem("Снизу слева", 3);
        auto *smsStyleCombo = new QComboBox(smsCard);
        smsStyleCombo->addItem("Тёмное стекло", 0);
        smsStyleCombo->addItem("Светлое стекло", 1);
        auto *posStyleRow = new QHBoxLayout();
        posStyleRow->setSpacing(8);
        posStyleRow->addWidget(smsPosCombo, 1);
        posStyleRow->addWidget(smsStyleCombo, 1);
        smsGrid->addWidget(mkSmsLbl("Позиция и стиль"), 2, 0);
        smsGrid->addLayout(posStyleRow, 2, 1, 1, 2);

        addSliderRow(smsGrid, 3, "Длительность", "sms_duration", 3.0, 15.0, 10, " с");
        addSliderRow(smsGrid, 4, "Кулдаун", "sms_cooldown", 0.0, 60.0, 1, " с");
        smsLay->addLayout(smsGrid);

        auto *smsFoot = new QHBoxLayout();
        smsFoot->setSpacing(10);
        auto *smsHint = new QLabel("Зритель пишет «!смс Привет!» — на слое PNGTuber вылетает аккуратное СМС-окно, и персонаж подпрыгивает.", smsCard);
        smsHint->setProperty("role", "muted");
        smsHint->setWordWrap(true);
        auto *btnTestSms = new QPushButton("💬 Тест СМС", smsCard);
        btnTestSms->setProperty("role", "accentCoral");
        btnTestSms->setFixedHeight(34);
        smsFoot->addWidget(smsHint, 1);
        smsFoot->addWidget(btnTestSms);
        smsLay->addLayout(smsFoot);

        lay->addWidget(smsCard);

        connect(smsEnSw, &QAbstractButton::toggled, this, [this](bool on) { applyBool("sms_enable", on); });
        connect(smsChanEdit, &QLineEdit::editingFinished, this, [this, smsChanEdit]() {
            applyString("sms_channel", smsChanEdit->text().trimmed());
        });
        connect(smsCmdEdit, &QLineEdit::editingFinished, this, [this, smsCmdEdit]() {
            QString c = smsCmdEdit->text().trimmed();
            if (c.isEmpty()) c = "!смс";
            applyString("sms_command", c);
        });
        connect(smsModeCombo, &QComboBox::currentIndexChanged, this, [this, smsModeCombo, smsCmdEdit](int idx) {
            int m = smsModeCombo->itemData(idx).toInt();
            smsCmdEdit->setVisible(m == 0);
            applyInt("sms_mode", m);
        });
        connect(smsPosCombo, &QComboBox::currentIndexChanged, this, [this, smsPosCombo](int idx) {
            applyInt("sms_pos", smsPosCombo->itemData(idx).toInt());
        });
        connect(smsStyleCombo, &QComboBox::currentIndexChanged, this, [this, smsStyleCombo](int idx) {
            applyInt("sms_style", smsStyleCombo->itemData(idx).toInt());
        });
        connect(btnTestSms, &QPushButton::clicked, this, [this, smsPosCombo, smsStyleCombo]() {
            bool light = (smsStyleCombo->currentData().toInt() == 1);
            int pos = smsPosCombo->currentData().toInt();
            auto pal = UbiqueTheme::getPalette(m_scheme, !light);
            QImage img = renderSmsBubbleRgba("ktotakoyben", "Привет, чат! Вот так вылетает СМС по команде !смс",
                                             QColor("#38BDF8"), light, pal.accent);
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            auto *f = m_filter.load();
            if (isFilterAliveLocked(f) && !img.isNull()) {
                ubique_set_sms_overlay(f, img.constBits(), (uint32_t)img.width(), (uint32_t)img.height(), 6.0f, pos, 1.0f);
            }
        });

        m_loaders.push_back([smsEnSw, smsChanEdit, smsModeCombo, smsCmdEdit, smsPosCombo, smsStyleCombo](obs_data_t *s) {
            smsEnSw->blockSignals(true);
            smsEnSw->setChecked(obs_data_get_bool(s, "sms_enable"));
            smsEnSw->blockSignals(false);

            QString ch = QString::fromUtf8(obs_data_get_string(s, "sms_channel"));
            if (!smsChanEdit->hasFocus()) smsChanEdit->setText(ch);

            int mode = (int)obs_data_get_int(s, "sms_mode");
            smsModeCombo->blockSignals(true);
            smsModeCombo->setCurrentIndex(std::clamp(smsModeCombo->findData(mode), 0, 2));
            smsModeCombo->blockSignals(false);
            smsCmdEdit->setVisible(mode == 0);

            QString cmd = QString::fromUtf8(obs_data_get_string(s, "sms_command"));
            if (cmd.isEmpty()) cmd = "!смс";
            if (!smsCmdEdit->hasFocus()) smsCmdEdit->setText(cmd);

            int pos = (int)obs_data_get_int(s, "sms_pos");
            smsPosCombo->blockSignals(true);
            smsPosCombo->setCurrentIndex(std::clamp(smsPosCombo->findData(pos), 0, 3));
            smsPosCombo->blockSignals(false);

            int sty = (int)obs_data_get_int(s, "sms_style");
            smsStyleCombo->blockSignals(true);
            smsStyleCombo->setCurrentIndex(std::clamp(smsStyleCombo->findData(sty), 0, 1));
            smsStyleCombo->blockSignals(false);
        });

        lay->addStretch();
        return w;
    }

    // Native 16:9 Live Preview Widget for OBS Scene Packs
    class SceneStylePreview : public QWidget {
    public:
        UbiqueScenes::SceneConfig cfg;
        int previewScene = 0; // 0=Starting, 1=Chatting, 2=BRB, 3=Ending
        QPixmap cachedBg;
        QString cachedBgPath;

        explicit SceneStylePreview(QWidget *parent = nullptr) : QWidget(parent)
        {
            setFixedSize(320, 180);
            setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        }

        void setPreviewData(const UbiqueScenes::SceneConfig &c, int scIdx)
        {
            cfg = c;
            previewScene = std::clamp(scIdx, 0, 3);
            QString bgP;
            if (previewScene == 0) bgP = cfg.bgStarting;
            else if (previewScene == 1) bgP = cfg.bgChatting;
            else if (previewScene == 2) bgP = cfg.bgBrb;
            else bgP = cfg.bgEnding;

            if (bgP != cachedBgPath) {
                cachedBgPath = bgP;
                cachedBg = QPixmap();
                if (!bgP.isEmpty() && QFile::exists(bgP)) {
                    QString ext = QFileInfo(bgP).suffix().toLower();
                    if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp" || ext == "gif") {
                        cachedBg.load(bgP);
                    }
                }
            }
            update();
        }

    protected:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);

            const QRectF r = rect().adjusted(0.5, 0.5, -0.5, -0.5);
            QPainterPath clip;
            clip.addRoundedRect(r, 12.0, 12.0);
            p.setClipPath(clip);

            QColor accent(cfg.accentHex);
            if (!accent.isValid()) accent = QColor("#38BDF8");

            // 1. Style Backdrop
            if (cfg.style == 0) { // NOIR SWISS
                QRadialGradient bg(r.width() * 0.2, r.height() * 0.2, r.width() * 0.85);
                QColor aTint = accent; aTint.setAlpha(48);
                bg.setColorAt(0.0, aTint);
                bg.setColorAt(0.65, QColor(9, 11, 16));
                bg.setColorAt(1.0, QColor(9, 11, 16));
                p.fillRect(r, QColor(9, 11, 16));
                p.fillRect(r, bg);
            } else if (cfg.style == 1) { // CYBER TACTICAL
                QLinearGradient bg(r.topLeft(), r.bottomRight());
                bg.setColorAt(0.0, QColor(7, 10, 14));
                bg.setColorAt(0.55, QColor(13, 18, 25));
                bg.setColorAt(1.0, QColor(7, 9, 13));
                p.fillRect(r, bg);
            } else if (cfg.style == 2) { // COZY LO-FI
                QLinearGradient bg(r.topLeft(), r.bottomRight());
                bg.setColorAt(0.0, QColor(27, 22, 42));
                bg.setColorAt(0.5, QColor(36, 27, 53));
                bg.setColorAt(1.0, QColor(29, 26, 44));
                p.fillRect(r, bg);
                QRadialGradient o1(r.width() * 0.12, r.height() * 0.1, r.width() * 0.55);
                QColor c1 = accent; c1.setAlpha(95);
                o1.setColorAt(0.0, c1); o1.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o1);
                QRadialGradient o2(r.width() * 0.88, r.height() * 0.9, r.width() * 0.5);
                o2.setColorAt(0.0, QColor(251, 191, 36, 65)); o2.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o2);
            } else { // SYNTH NEON
                QRadialGradient bg(r.width() * 0.5, 0.0, r.width() * 0.85);
                QColor c1 = accent; c1.setAlpha(92);
                bg.setColorAt(0.0, c1);
                bg.setColorAt(0.75, QColor(7, 4, 18));
                p.fillRect(r, QColor(7, 4, 18));
                p.fillRect(r, bg);
            }

            // Custom image backdrop if set
            if (!cachedBg.isNull()) {
                QPixmap sc = cachedBg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                int ox = (sc.width() - width()) / 2;
                int oy = (sc.height() - height()) / 2;
                p.drawPixmap(0, 0, sc, ox, oy, width(), height());
                p.fillRect(r, QColor(6, 8, 14, 130));
            } else if (!cachedBgPath.isEmpty()) {
                // Video file chosen
                p.fillRect(r, QColor(12, 16, 26, 175));
            }

            // 2. Style FX (ALWAYS drawn ABOVE custom background with user opacity!)
            p.save();
            p.setOpacity(std::clamp(cfg.fxOpacityPct, 0, 100) / 100.0);
            if (cfg.style == 0) {
                QRadialGradient o1(r.width() * 0.15, r.height() * 0.15, r.width() * 0.55);
                QColor c1 = accent; c1.setAlpha(95);
                o1.setColorAt(0.0, c1); o1.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o1);
                p.setPen(QPen(QColor(255, 255, 255, 16), 1.0));
                for (int x = 18; x < width(); x += 18) p.drawLine(x, 0, x, height());
                for (int y = 18; y < height(); y += 18) p.drawLine(0, y, width(), y);
            } else if (cfg.style == 1) {
                p.setPen(QPen(accent, 1.6));
                const qreal m = 8.0, len = 10.0;
                p.drawLine(QPointF(m, m), QPointF(m + len, m)); p.drawLine(QPointF(m, m), QPointF(m, m + len));
                p.drawLine(QPointF(width() - m, m), QPointF(width() - m - len, m)); p.drawLine(QPointF(width() - m, m), QPointF(width() - m, m + len));
                p.drawLine(QPointF(m, height() - m), QPointF(m + len, height() - m)); p.drawLine(QPointF(m, height() - m), QPointF(m, height() - m - len));
                p.drawLine(QPointF(width() - m, height() - m), QPointF(width() - m - len, height() - m)); p.drawLine(QPointF(width() - m, height() - m), QPointF(width() - m, height() - m - len));
            } else if (cfg.style == 2) {
                QRadialGradient o1(r.width() * 0.12, r.height() * 0.1, r.width() * 0.55);
                QColor c1 = accent; c1.setAlpha(110);
                o1.setColorAt(0.0, c1); o1.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o1);
                QRadialGradient o2(r.width() * 0.88, r.height() * 0.9, r.width() * 0.5);
                o2.setColorAt(0.0, QColor(251, 191, 36, 75)); o2.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o2);
            } else if (cfg.style == 3) {
                QRadialGradient o1(r.width() * 0.5, r.height() * 0.95, r.width() * 0.6);
                QColor c1 = accent; c1.setAlpha(105);
                o1.setColorAt(0.0, c1); o1.setColorAt(1.0, Qt::transparent);
                p.fillRect(r, o1);
                QLinearGradient nf(r.topLeft(), r.bottomRight());
                nf.setColorAt(0.0, accent);
                nf.setColorAt(0.5, QColor("#38BDF8"));
                nf.setColorAt(1.0, QColor("#F472B6"));
                p.setPen(QPen(QBrush(nf), 1.8));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(6.0, 6.0, -6.0, -6.0), 8.0, 8.0);
            }
            // Extra FX overlay preview (Fire / Skulls / Hearts / Snow / Rain / Stars)
            if (cfg.fxEffect == 1) {
                QLinearGradient fg(0, height(), 0, height() - 62);
                fg.setColorAt(0.0, QColor(255, 90, 20, 185));
                fg.setColorAt(0.55, QColor(255, 165, 30, 80));
                fg.setColorAt(1.0, Qt::transparent);
                p.fillRect(QRectF(0, height() - 62, width(), 62), fg);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 220, 110, 200));
                const QPointF sparks[6] = {{42,150},{95,134},{156,146},{212,128},{260,152},{292,138}};
                for (const auto &pt : sparks) p.drawEllipse(pt, 2.4, 2.4);
            } else if (cfg.fxEffect == 2) {
                p.setPen(Qt::NoPen);
                const QPointF sks[4] = {{46,66},{274,52},{248,136},{86,142}};
                for (const auto &pt : sks) {
                    p.setBrush(QColor(248, 250, 252, 130));
                    p.drawEllipse(pt, 7.5, 7.0);
                    p.setBrush(QColor(9, 11, 16, 185));
                    p.drawEllipse(pt + QPointF(-2.6, -0.5), 1.9, 1.9);
                    p.drawEllipse(pt + QPointF(2.6, -0.5), 1.8, 1.8);
                }
            } else if (cfg.fxEffect == 3) {
                p.setPen(Qt::NoPen);
                p.setBrush(accent);
                const QPointF hts[5] = {{38,76},{276,60},{250,132},{96,146},{196,36}};
                for (const auto &pt : hts) {
                    QPainterPath hp;
                    hp.moveTo(pt.x(), pt.y() + 4.5);
                    hp.cubicTo(pt.x() - 7, pt.y() - 1, pt.x() - 4, pt.y() - 7, pt.x(), pt.y() - 2.5);
                    hp.cubicTo(pt.x() + 4, pt.y() - 7, pt.x() + 7, pt.y() - 1, pt.x(), pt.y() + 4.5);
                    p.drawPath(hp);
                }
            } else if (cfg.fxEffect == 4 || cfg.fxEffect == 6) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 190));
                const QPointF pts[8] = {{34,42},{88,128},{142,30},{198,144},{246,48},{286,118},{62,92},{222,86}};
                qreal rad = (cfg.fxEffect == 4) ? 2.8 : 1.5;
                for (const auto &pt : pts) p.drawEllipse(pt, rad, rad);
            } else if (cfg.fxEffect == 5) {
                p.setPen(QPen(accent, 1.4));
                const qreal xs[6] = {36, 92, 148, 206, 254, 294};
                for (int k = 0; k < 6; k++) {
                    qreal y0 = 26.0 + (k % 3) * 34.0;
                    p.drawLine(QPointF(xs[k], y0), QPointF(xs[k], y0 + 26.0));
                }
            }
            p.restore();

            // Resolve preview font (5 bundled offline Cyrillic fonts)
            QString fam = "Inter";
            if (cfg.fontPreset == 1) fam = "Unbounded";
            else if (cfg.fontPreset == 2) fam = "Russo One";
            else if (cfg.fontPreset == 3) fam = "Balsamiq Sans";
            else if (cfg.fontPreset == 4) fam = "Dela Gothic One";

            QString nick = cfg.nick.trimmed().isEmpty() ? "UBIQUE" : cfg.nick.trimmed();

            // 3. Top Badge
            QString badge = (previewScene == 0) ? "СКОРО В ЭФИРЕ"
                          : (previewScene == 1) ? "ОБЩЕНИЕ"
                          : (previewScene == 2) ? "ПЕРЕРЫВ" : "ЭФИР ЗАВЕРШЁН";
            QRectF pillR(14.0, 12.0, 96.0, 17.0);
            p.setPen(QPen(QColor(255, 255, 255, 42), 1.0));
            p.setBrush(QColor(10, 14, 22, 150));
            p.drawRoundedRect(pillR, cfg.style == 1 ? 2.5 : 8.5, cfg.style == 1 ? 2.5 : 8.5);
            p.setPen(Qt::NoPen);
            p.setBrush(accent);
            p.drawEllipse(QPointF(23.0, 20.5), 2.8, 2.8);
            QFont fPill(fam, 6, QFont::Bold);
            p.setFont(fPill);
            p.setPen(QColor(241, 245, 249, 225));
            p.drawText(pillR.adjusted(14, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, badge);

            // 4. Center Content
            if (previewScene == 1) {
                // Just Chatting: clean cam area (no double border!) + right chat card
                QRectF camArea(16.0, 38.0, 192.0, 108.0);
                p.setPen(QPen(QColor(255, 255, 255, 36), 1.0, Qt::DashLine));
                p.setBrush(QColor(255, 255, 255, 12));
                p.drawRoundedRect(camArea, 8.0, 8.0);
                QFont fHint(fam, 7, QFont::DemiBold);
                p.setFont(fHint);
                p.setPen(QColor(226, 232, 240, 180));
                p.drawText(camArea, Qt::AlignCenter, "Твоя камера / PNGTuber\n(рамка берётся из UBIQUE CAM)");

                QRectF chatR(218.0, 38.0, 88.0, 114.0);
                p.setPen(QPen(QColor(255, 255, 255, 34), 1.0));
                p.setBrush(QColor(10, 14, 22, 165));
                p.drawRoundedRect(chatR, cfg.style == 1 ? 3.0 : 8.0, cfg.style == 1 ? 3.0 : 8.0);
                p.setPen(accent);
                p.setFont(QFont(fam, 6, QFont::Bold));
                p.drawText(chatR.adjusted(7, 6, -6, 0), Qt::AlignTop | Qt::AlignLeft, "ЧАТ СТРИМА");
                p.setPen(QColor(226, 232, 240, 205));
                p.setFont(QFont(fam, 6));
                p.drawText(chatR.adjusted(7, 22, -6, -6), Qt::AlignTop | Qt::TextWordWrap,
                           "Alex: Привет!\nMila: Топ звук\nKira: Красиво!");
            } else {
                const bool centered = (cfg.style == 2 || cfg.style == 3);
                const int align = centered ? Qt::AlignHCenter : Qt::AlignLeft;
                QRectF box = centered ? QRectF(20.0, 44.0, width() - 40.0, 102.0)
                                      : QRectF(18.0, 44.0, width() - 36.0, 102.0);
                p.setFont(QFont(fam, 7, QFont::Bold));
                p.setPen(accent);
                p.drawText(box, align | Qt::AlignTop, nick.toUpper());

                QString tStart = cfg.titleStarting.trimmed().isEmpty() ? "Скоро старт" : cfg.titleStarting.trimmed();
                QString tBrb   = cfg.titleBrb.trimmed().isEmpty() ? "Скоро вернусь" : cfg.titleBrb.trimmed();
                QString tEnd   = cfg.titleEnding.trimmed().isEmpty() ? "Спасибо за стрим!" : cfg.titleEnding.trimmed();
                QString title = (previewScene == 0) ? tStart
                              : (previewScene == 2) ? tBrb : tEnd;
                if (cfg.style == 1 || cfg.fontPreset == 1 || cfg.fontPreset == 3) title = title.toUpper();
                int titlePt = (title.size() > 22) ? 11 : (title.size() > 14 ? 13 : 15);
                QFont tf(fam, titlePt, (cfg.fontPreset == 2) ? QFont::Bold : QFont::Black);
                if (cfg.fontPreset == 1) tf.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
                p.setFont(tf);
                p.setPen(Qt::white);
                QRectF titleRect = box.adjusted(0, 14, 0, -48);
                p.drawText(titleRect, align | Qt::AlignTop | Qt::TextWordWrap, title);

                QString sub = (previewScene == 0) ? cfg.subtitle
                            : (previewScene == 2) ? cfg.subtitleBrb : cfg.subtitleEnding;
                int subPt = (sub.size() > 42) ? 6 : 7;
                p.setFont(QFont(fam, subPt));
                p.setPen(QColor(226, 232, 240, 210));
                QRectF subRect = box.adjusted(0, 44, 0, -14);
                p.drawText(subRect, align | Qt::AlignTop | Qt::TextWordWrap, sub);

                if (previewScene == 0 && cfg.timerMinutes > 0) {
                    QString tm = QString("%1:00").arg(cfg.timerMinutes, 2, 10, QChar('0'));
                    QRectF tR = centered ? QRectF((width() - 96.0) / 2.0, 106.0, 96.0, 26.0)
                                         : QRectF(18.0, 106.0, 96.0, 26.0);
                    p.setPen(QPen(QColor(255, 255, 255, 45), 1.0));
                    p.setBrush(QColor(10, 14, 22, 165));
                    p.drawRoundedRect(tR, cfg.style == 2 ? 13.0 : (cfg.style == 1 ? 3.0 : 8.0),
                                      cfg.style == 2 ? 13.0 : (cfg.style == 1 ? 3.0 : 8.0));
                    p.setFont(QFont(fam, 11, QFont::Bold));
                    p.setPen(Qt::white);
                    p.drawText(centered ? tR : tR.adjusted(10, 0, -4, 0),
                               centered ? Qt::AlignCenter : (Qt::AlignVCenter | Qt::AlignLeft), tm);
                }
            }

            // 5. Bottom Socials bar
            if (cfg.showSocials) {
                QRectF sR(14.0, height() - 22.0, 110.0, 13.0);
                p.setPen(QPen(QColor(255, 255, 255, 36), 1.0));
                p.setBrush(QColor(10, 14, 22, 140));
                p.drawRoundedRect(sR, 6.0, 6.0);
                p.setFont(QFont(fam, 5, QFont::Bold));
                p.setPen(QColor(226, 232, 240, 200));
                p.drawText(sR.adjusted(6, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, "TW / TG / YT · СОЦСЕТИ");
            }

            // Outer frame
            p.setClipping(false);
            p.setPen(QPen(QColor(255, 255, 255, 36), 1.0));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(r, 12.0, 12.0);
        }
    };

    // PAGE 5: AUTOMATED OBS SCENE STUDIO (Apple HIG Studio Inspector + Live Preview)
    QWidget *buildScenesPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        auto cfgState = std::make_shared<UbiqueScenes::SceneConfig>(UbiqueScenes::loadConfig());
        auto previewIdx = std::make_shared<int>(0);

        // --- CARD 1: STUDIO PREVIEW (LEFT) + CONTEXTUAL SCENE INSPECTOR (RIGHT) ---
        QVBoxLayout *sLay = nullptr;
        auto *styleCard = makeBentoCard(w, QString(), QString(), &sLay);

        auto *prevSplit = new QHBoxLayout();
        prevSplit->setSpacing(16);

        // LEFT COLUMN: Segmented Control (Старт | Общение | Перерыв | Конец) + Live 16:9 Preview + 4 Theme Swatches
        auto *prevCol = new QVBoxLayout();
        prevCol->setSpacing(10);

        auto *segTrack = new QFrame(styleCard);
        segTrack->setProperty("role", "segTrack");
        auto *segLay = new QHBoxLayout(segTrack);
        segLay->setContentsMargins(3, 3, 3, 3);
        segLay->setSpacing(2);
        auto *prevGrp = new QButtonGroup(styleCard);
        prevGrp->setExclusive(true);
        const char *pNames[4] = {"Старт", "Общение", "Перерыв", "Конец"};
        for (int i = 0; i < 4; i++) {
            auto *pb = new QPushButton(pNames[i], segTrack);
            pb->setProperty("role", "segPill");
            pb->setCheckable(true);
            pb->setFixedHeight(28);
            if (i == 0) pb->setChecked(true);
            prevGrp->addButton(pb, i);
            segLay->addWidget(pb, 1);
        }
        prevCol->addWidget(segTrack);

        auto *previewWidget = new SceneStylePreview(styleCard);
        previewWidget->setMinimumSize(368, 207);
        previewWidget->setMaximumSize(410, 230);
        auto refreshPreview = [previewWidget, cfgState, previewIdx]() {
            previewWidget->setPreviewData(*cfgState, *previewIdx);
        };
        prevCol->addWidget(previewWidget);

        // 4 Compact Visual Theme Swatches below Preview
        auto *styleRow = new QHBoxLayout();
        styleRow->setSpacing(7);
        auto *styleGrp = new QButtonGroup(styleCard);
        styleGrp->setExclusive(true);

        struct StyleMeta { const char *name; const char *defHex; QColor d1; QColor d2; };
        const StyleMeta metas[4] = {
            {"Noir Swiss",     "#38BDF8", QColor("#0F172A"), QColor("#F8FAFC")},
            {"Cyber Tactical", "#22D3EE", QColor("#06B6D4"), QColor("#0F2933")},
            {"Cozy Lo-Fi",     "#F472B6", QColor("#F59E0B"), QColor("#FDE68A")},
            {"Synth Neon",     "#9146FF", QColor("#A855F7"), QColor("#EC4899")}
        };

        auto *colorWell = new UbiqueColorWell(QColor(cfgState->accentHex), false, styleCard);
        colorWell->setFixedHeight(32);

        for (int i = 0; i < 4; i++) {
            auto *sw = new SceneThemeSwatch(metas[i].name, metas[i].d1, metas[i].d2, styleCard);
            if (cfgState->style == i) sw->setChecked(true);
            styleGrp->addButton(sw, i);
            styleRow->addWidget(sw, 1);
        }
        connect(styleGrp, &QButtonGroup::idClicked, this, [cfgState, metas, colorWell, refreshPreview](int id) {
            cfgState->style = id;
            cfgState->accentHex = metas[id].defHex;
            colorWell->setColor(QColor(cfgState->accentHex));
            refreshPreview();
        });
        prevCol->addLayout(styleRow);
        prevCol->addStretch();
        prevSplit->addLayout(prevCol, 11);

        // RIGHT COLUMN: Contextual Scene Inspector
        auto *inspCol = new QVBoxLayout();
        inspCol->setSpacing(10);

        auto *inspHdr = new QHBoxLayout();
        auto *inspTitle = new QLabel("Старт", styleCard);
        inspTitle->setProperty("role", "cardTitle");
        auto *inspSub = new QLabel("LIVE PREVIEW", styleCard);
        inspSub->setProperty("role", "cardSub");
        inspHdr->addWidget(inspTitle);
        inspHdr->addStretch();
        inspHdr->addWidget(inspSub);
        inspCol->addLayout(inspHdr);

        auto *ctrlGrid = new QGridLayout();
        ctrlGrid->setHorizontalSpacing(10);
        ctrlGrid->setVerticalSpacing(9);
        ctrlGrid->setColumnStretch(1, 1);

        auto mkLbl = [&](const QString &t) {
            auto *l = new QLabel(t, styleCard);
            l->setProperty("role", "muted");
            l->setFixedWidth(74);
            return l;
        };

        // Contextual Title & Subtitle inputs bound to currently selected preview scene
        auto *edSceneTitleLbl = mkLbl("Заголовок");
        auto *edSceneTitle = new QLineEdit(cfgState->titleStarting, styleCard);
        edSceneTitle->setPlaceholderText("Скоро старт");
        ctrlGrid->addWidget(edSceneTitleLbl, 0, 0);
        ctrlGrid->addWidget(edSceneTitle, 0, 1);

        auto *edSceneSubLbl = mkLbl("Подзаголовок");
        edSceneSubLbl->setFixedWidth(84);
        auto *edSceneSub = new QLineEdit(cfgState->subtitle, styleCard);
        edSceneSub->setPlaceholderText("Заваривай чай — скоро начинаем стрим");
        ctrlGrid->addWidget(edSceneSubLbl, 1, 0);
        ctrlGrid->addWidget(edSceneSub, 1, 1);

        // Timer (shown only for relevant scenes: Старт / Перерыв)
        auto *tmLbl = mkLbl("Таймер");
        auto *tmCombo = new QComboBox(styleCard);
        tmCombo->addItem("Выкл (без таймера)", 0);
        tmCombo->addItem("3 минуты", 3);
        tmCombo->addItem("5 минут", 5);
        tmCombo->addItem("10 минут", 10);
        int tmIdx = tmCombo->findData(cfgState->timerMinutes);
        tmCombo->setCurrentIndex(tmIdx >= 0 ? tmIdx : 2);
        ctrlGrid->addWidget(tmLbl, 2, 0);
        ctrlGrid->addWidget(tmCombo, 2, 1);

        // Accent Color Well + "Из темы"
        auto *colBox = new QHBoxLayout();
        colBox->setSpacing(6);
        auto *btnFromTheme = new QPushButton("Из темы", styleCard);
        btnFromTheme->setProperty("role", "preset");
        btnFromTheme->setFixedHeight(32);
        colBox->addWidget(colorWell, 1);
        colBox->addWidget(btnFromTheme);
        ctrlGrid->addWidget(mkLbl("Акцент"), 3, 0);
        ctrlGrid->addLayout(colBox, 3, 1);

        // 5 Curated offline bundled Cyrillic fonts (zero system font quirks)
        auto *fontPresetCombo = new QComboBox(styleCard);
        fontPresetCombo->addItems({
            "Inter (Современный)",
            "Unbounded (Футуристичный)",
            "Russo One (Киберспорт)",
            "Balsamiq Sans (Мультяшный)",
            "Dela Gothic One (Брутализм)"
        });
        fontPresetCombo->setCurrentIndex(std::clamp(cfgState->fontPreset, 0, 4));
        fontPresetCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        fontPresetCombo->setMinimumContentsLength(10);
        ctrlGrid->addWidget(mkLbl("Шрифт"), 4, 0);
        ctrlGrid->addWidget(fontPresetCombo, 4, 1);

        auto *winFontLbl = mkLbl("Семейство");
        auto *winFontCombo = new QComboBox(styleCard);
        winFontLbl->setVisible(false);
        winFontCombo->setVisible(false);

        // Effects intensity — signature TickSlider!
        cfgState->fxEffect = 0;
        auto *fxValLbl = new QLabel(QString("%1%").arg(cfgState->fxOpacityPct), styleCard);
        fxValLbl->setProperty("role", "valBadge");
        fxValLbl->setFixedWidth(54);
        fxValLbl->setAlignment(Qt::AlignCenter);
        auto *fxSlider = new TickSlider(0, 100, [cfgState, fxValLbl, refreshPreview](int v) {
            cfgState->fxOpacityPct = v;
            fxValLbl->setText(QString("%1%").arg(v));
            refreshPreview();
        }, styleCard);
        fxSlider->setValue(cfgState->fxOpacityPct, false);

        auto *fxRow = new QHBoxLayout();
        fxRow->setSpacing(8);
        fxRow->addWidget(fxSlider, 1);
        fxRow->addWidget(fxValLbl);
        ctrlGrid->addWidget(mkLbl("Эффекты"), 6, 0);
        ctrlGrid->addLayout(fxRow, 6, 1);

        // Live background animations toggle
        auto *animLbl = new QLabel("Живые анимации фона", styleCard);
        animLbl->setStyleSheet("font-weight: 500;");
        auto *chkAnim = new UbiqueSwitch(QString(), styleCard);
        chkAnim->setChecked(cfgState->animateBg);
        auto *animRow = new QHBoxLayout();
        animRow->addWidget(animLbl);
        animRow->addStretch();
        animRow->addWidget(chkAnim);
        ctrlGrid->addLayout(animRow, 7, 0, 1, 2);

        inspCol->addLayout(ctrlGrid);
        inspCol->addStretch();
        prevSplit->addLayout(inspCol, 9);
        sLay->addLayout(prevSplit);

        // Wire contextual inspector switching when changing active preview scene tab
        auto syncSceneInspector = [previewIdx, cfgState, inspTitle, edSceneTitleLbl, edSceneTitle, edSceneSubLbl, edSceneSub, tmLbl, tmCombo]() {
            int idx = *previewIdx;
            const char *titles[4] = {"Старт", "Общение", "Перерыв", "Конец"};
            inspTitle->setText(titles[std::clamp(idx, 0, 3)]);

            edSceneTitle->blockSignals(true);
            edSceneSub->blockSignals(true);
            if (idx == 0) {
                edSceneTitleLbl->setText("Заголовок");
                edSceneTitle->setPlaceholderText("Скоро старт");
                edSceneTitle->setText(cfgState->titleStarting);
                edSceneSub->setPlaceholderText("Заваривай чай — скоро начинаем стрим");
                edSceneSub->setText(cfgState->subtitle);
            } else if (idx == 1) {
                edSceneTitleLbl->setText("Подпись");
                edSceneTitle->setPlaceholderText("Общение со зрителями");
                edSceneTitle->setText(cfgState->subtitle);
            } else if (idx == 2) {
                edSceneTitleLbl->setText("Заголовок");
                edSceneTitle->setPlaceholderText("Скоро вернусь");
                edSceneTitle->setText(cfgState->titleBrb);
                edSceneSub->setPlaceholderText("Отошёл на пару минут — не переключайся!");
                edSceneSub->setText(cfgState->subtitleBrb);
            } else {
                edSceneTitleLbl->setText("Заголовок");
                edSceneTitle->setPlaceholderText("Спасибо за стрим!");
                edSceneTitle->setText(cfgState->titleEnding);
                edSceneSub->setPlaceholderText("Увидимся на следующем эфире · Подписывайся на соцсети");
                edSceneSub->setText(cfgState->subtitleEnding);
            }
            edSceneTitle->blockSignals(false);
            edSceneSub->blockSignals(false);

            bool hasSub = (idx == 0 || idx == 2 || idx == 3);
            edSceneSubLbl->setVisible(hasSub);
            edSceneSub->setVisible(hasSub);

            bool hasTimer = (idx == 0 || idx == 2);
            tmLbl->setVisible(hasTimer);
            tmCombo->setVisible(hasTimer);
        };

        connect(prevGrp, &QButtonGroup::idClicked, this, [previewIdx, syncSceneInspector, refreshPreview](int id) {
            *previewIdx = id;
            syncSceneInspector();
            refreshPreview();
        });
        connect(edSceneTitle, &QLineEdit::textChanged, this, [previewIdx, cfgState, refreshPreview](const QString &t) {
            int idx = *previewIdx;
            if (idx == 0) cfgState->titleStarting = t.trimmed();
            else if (idx == 1) cfgState->subtitle = t.trimmed();
            else if (idx == 2) cfgState->titleBrb = t.trimmed();
            else cfgState->titleEnding = t.trimmed();
            refreshPreview();
        });
        connect(edSceneSub, &QLineEdit::textChanged, this, [previewIdx, cfgState, refreshPreview](const QString &t) {
            int idx = *previewIdx;
            if (idx == 0) cfgState->subtitle = t.trimmed();
            else if (idx == 2) cfgState->subtitleBrb = t.trimmed();
            else if (idx == 3) cfgState->subtitleEnding = t.trimmed();
            refreshPreview();
        });
        connect(colorWell, &QPushButton::clicked, this, [this, cfgState, colorWell, refreshPreview]() {
            pickColorLive(QColor(cfgState->accentHex), "Выбор акцентного цвета сцен", false,
                          [cfgState, colorWell, refreshPreview](const QColor &c) {
                              cfgState->accentHex = c.name().toUpper();
                              colorWell->setColor(c);
                              refreshPreview();
                          });
        });
        connect(btnFromTheme, &QPushButton::clicked, this, [this, cfgState, colorWell, refreshPreview]() {
            auto pal = UbiqueTheme::getPalette(m_scheme, m_darkTheme);
            cfgState->accentHex = pal.accent.name().toUpper();
            colorWell->setColor(pal.accent);
            refreshPreview();
        });
        connect(fontPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [cfgState, refreshPreview](int idx) {
                    cfgState->fontPreset = std::clamp(idx, 0, 4);
                    refreshPreview();
                });
        connect(winFontCombo, &QComboBox::currentTextChanged, this, [cfgState, refreshPreview](const QString &fam) {
            cfgState->customFont = fam;
            refreshPreview();
        });
        connect(tmCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [cfgState, tmCombo, refreshPreview](int) {
            cfgState->timerMinutes = tmCombo->currentData().toInt();
            refreshPreview();
        });
        connect(chkAnim, &QAbstractButton::toggled, this, [cfgState, refreshPreview](bool on) {
            cfgState->animateBg = on;
            refreshPreview();
        });

        lay->addWidget(styleCard);

        // --- ROW 2: TWO INDEPENDENT GLOBAL CARDS (Бренд и соцсети | Виджет чата) ---
        auto *midRow = new QHBoxLayout();
        midRow->setSpacing(12);

        auto addRow = [](QGridLayout *g, int r, const QString &lbl, QLineEdit *edit, QWidget *parent) {
            auto *l = new QLabel(lbl, parent);
            l->setProperty("role", "muted");
            l->setFixedWidth(78);
            edit->setMinimumWidth(0);
            edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            g->addWidget(l, r, 0, Qt::AlignVCenter);
            g->addWidget(edit, r, 1);
        };

        // Card 2A: Brand & Socials (with Show toggle right in header!)
        QVBoxLayout *tLay = nullptr;
        auto *txtCard = makeBentoCard(w, QString(), QString(), &tLay);
        auto *brandHdrWrap = new QWidget(txtCard);
        brandHdrWrap->setFixedHeight(32);
        auto *brandHdr = new QHBoxLayout(brandHdrWrap);
        brandHdr->setContentsMargins(0, 0, 0, 0);
        auto *brandTitle = new QLabel("Бренд и соцсети", brandHdrWrap);
        brandTitle->setProperty("role", "cardTitle");
        auto *chkSoc = new UbiqueSwitch("Показывать", brandHdrWrap);
        chkSoc->setChecked(cfgState->showSocials);
        auto *brandSub = new QLabel("IDENTITY", brandHdrWrap);
        brandSub->setProperty("role", "cardSub");
        brandHdr->addWidget(brandTitle, 0, Qt::AlignVCenter);
        brandHdr->addSpacing(10);
        brandHdr->addWidget(chkSoc, 0, Qt::AlignVCenter);
        brandHdr->addStretch();
        brandHdr->addWidget(brandSub, 0, Qt::AlignVCenter);
        tLay->addWidget(brandHdrWrap);

        auto *tGrid = new QGridLayout();
        tGrid->setHorizontalSpacing(8);
        tGrid->setVerticalSpacing(7);
        tGrid->setColumnStretch(1, 1);

        auto *edNick = new QLineEdit(cfgState->nick, txtCard);
        edNick->setPlaceholderText("Ник / название канала");
        auto *edSocTw = new QLineEdit(cfgState->socialTwitch, txtCard);
        edSocTw->setPlaceholderText("twitch.tv/yourname");
        auto *edSocTg = new QLineEdit(cfgState->socialTg, txtCard);
        edSocTg->setPlaceholderText("t.me/yourchannel");
        auto *edSocYt = new QLineEdit(cfgState->socialYt, txtCard);
        edSocYt->setPlaceholderText("youtube.com/@yourname");
        auto *edSocDc = new QLineEdit(cfgState->socialDiscord, txtCard);
        edSocDc->setPlaceholderText("discord.gg/invite");

        connect(edNick, &QLineEdit::textChanged, this, [cfgState, refreshPreview](const QString &t) {
            cfgState->nick = t.trimmed();
            refreshPreview();
        });
        connect(chkSoc, &QAbstractButton::toggled, this, [cfgState, refreshPreview](bool on) {
            cfgState->showSocials = on;
            refreshPreview();
        });

        addRow(tGrid, 0, "Никнейм", edNick, txtCard);
        addRow(tGrid, 1, "Twitch", edSocTw, txtCard);
        addRow(tGrid, 2, "Telegram", edSocTg, txtCard);
        addRow(tGrid, 3, "YouTube", edSocYt, txtCard);
        addRow(tGrid, 4, "Discord", edSocDc, txtCard);
        tLay->addLayout(tGrid);
        tLay->addStretch();

        // Card 2B: Chat Widget (Segmented Control Twitch | Свой URL + single clean input)
        QVBoxLayout *lLay = nullptr;
        auto *linkCard = makeBentoCard(w, QString(), QString(), &lLay);

        auto *chatHdrWrap = new QWidget(linkCard);
        chatHdrWrap->setFixedHeight(32);
        auto *chatHdr = new QHBoxLayout(chatHdrWrap);
        chatHdr->setContentsMargins(0, 0, 0, 0);
        auto *chatTitle = new QLabel("Виджет чата", chatHdrWrap);
        chatTitle->setProperty("role", "cardTitle");
        auto *chatSeg = new QFrame(chatHdrWrap);
        chatSeg->setProperty("role", "segTrack");
        chatSeg->setFixedHeight(30);
        auto *chatSegLay = new QHBoxLayout(chatSeg);
        chatSegLay->setContentsMargins(3, 2, 3, 2);
        chatSegLay->setSpacing(2);
        auto *chatSrcGrp = new QButtonGroup(linkCard);
        chatSrcGrp->setExclusive(true);
        auto *btnChatTw  = new QPushButton("Twitch", chatSeg);
        btnChatTw->setProperty("role", "segPill");
        btnChatTw->setCheckable(true);
        btnChatTw->setFixedHeight(24);
        auto *btnChatUrl = new QPushButton("Свой URL", chatSeg);
        btnChatUrl->setProperty("role", "segPill");
        btnChatUrl->setCheckable(true);
        btnChatUrl->setFixedHeight(24);
        chatSrcGrp->addButton(btnChatTw, 0);
        chatSrcGrp->addButton(btnChatUrl, 1);
        chatSegLay->addWidget(btnChatTw);
        chatSegLay->addWidget(btnChatUrl);

        bool useCustomUrlInit = !cfgState->customChatUrl.trimmed().isEmpty();
        (useCustomUrlInit ? btnChatUrl : btnChatTw)->setChecked(true);

        chatHdr->addWidget(chatTitle, 0, Qt::AlignVCenter);
        chatHdr->addStretch();
        chatHdr->addWidget(chatSeg, 0, Qt::AlignVCenter);
        lLay->addWidget(chatHdrWrap);

        auto *chatInputRow = new QHBoxLayout();
        chatInputRow->setSpacing(8);
        auto *chatFieldLbl = new QLabel(useCustomUrlInit ? "URL" : "Канал", linkCard);
        chatFieldLbl->setProperty("role", "muted");
        chatFieldLbl->setFixedWidth(56);
        auto *edTwitchCh = new QLineEdit(cfgState->twitchChannel, linkCard);
        edTwitchCh->setPlaceholderText("Ник канала Twitch (например, ktotakoyben)");
        auto *edChatUrl = new QLineEdit(cfgState->customChatUrl, linkCard);
        edChatUrl->setPlaceholderText("https://... (ссылка на виджет чата)");
        edTwitchCh->setVisible(!useCustomUrlInit);
        edChatUrl->setVisible(useCustomUrlInit);
        chatInputRow->addWidget(chatFieldLbl);
        chatInputRow->addWidget(edTwitchCh, 1);
        chatInputRow->addWidget(edChatUrl, 1);
        lLay->addLayout(chatInputRow);

        connect(chatSrcGrp, &QButtonGroup::idClicked, this, [chatFieldLbl, edTwitchCh, edChatUrl](int id) {
            bool isUrl = (id == 1);
            chatFieldLbl->setText(isUrl ? "URL" : "Канал");
            edTwitchCh->setVisible(!isUrl);
            edChatUrl->setVisible(isUrl);
        });

        auto *chatHint = new QLabel(
            "Чат автоматически отображается в сцене «Общение». "
            "Независим от чата в оверлее HUD — можно указать свой канал.", linkCard);
        chatHint->setProperty("role", "muted");
        chatHint->setWordWrap(true);
        lLay->addWidget(chatHint);
        lLay->addStretch();

        midRow->addWidget(txtCard, 1);
        midRow->addWidget(linkCard, 1);
        lay->addLayout(midRow);

        // --- CARD 3: SCENES, INLINE BACKDROPS & OBS BUILDER ---
        QVBoxLayout *bLay = nullptr;
        auto *buildCard = makeBentoCard(w, "Сцены, фоны и сборка в OBS", "AUTO BUILDER", &bLay);

        auto *scBgGrid = new QGridLayout();
        scBgGrid->setHorizontalSpacing(8);
        scBgGrid->setVerticalSpacing(7);
        scBgGrid->setColumnStretch(1, 1);

        auto *chkStart = new UbiqueSwitch("Скоро старт", buildCard);   chkStart->setChecked(cfgState->scStarting);
        auto *chkChat  = new UbiqueSwitch("Общение", buildCard);       chkChat->setChecked(cfgState->scChatting);
        auto *chkBrb   = new UbiqueSwitch("Перерыв (BRB)", buildCard); chkBrb->setChecked(cfgState->scBrb);
        auto *chkEnd   = new UbiqueSwitch("Конец стрима", buildCard);  chkEnd->setChecked(cfgState->scEnding);

        auto addSceneBgRow = [this, buildCard, scBgGrid, refreshPreview](int row, UbiqueSwitch *chk, QString *targetPath) {
            chk->setFixedWidth(164);
            auto *valLbl = new QLabel(buildCard);
            valLbl->setProperty("role", "muted");
            auto updateVal = [valLbl, targetPath]() {
                if (targetPath->trimmed().isEmpty()) {
                    valLbl->setText("Фон стиля (по умолчанию)");
                } else {
                    valLbl->setText(QFileInfo(*targetPath).fileName());
                }
            };
            updateVal();

            auto *btnPick = new QPushButton("Свой фон...", buildCard);
            btnPick->setProperty("role", "preset");
            btnPick->setFixedHeight(28);
            auto *btnClr = new QPushButton("Сброс", buildCard);
            btnClr->setProperty("role", "preset");
            btnClr->setFixedHeight(28);
            btnClr->setToolTip("Сбросить на фон выбранного стиля");

            connect(btnPick, &QPushButton::clicked, this, [this, targetPath, updateVal, refreshPreview]() {
                QString fn = QFileDialog::getOpenFileName(
                    this, "Выбрать фон сцены (PNG, JPG, GIF, MP4, WEBM)", QString(),
                    "Медиа (*.png *.jpg *.jpeg *.webp *.gif *.mp4 *.webm *.mov);;Все файлы (*.*)");
                if (!fn.isEmpty()) {
                    *targetPath = fn;
                    updateVal();
                    refreshPreview();
                }
            });
            connect(btnClr, &QPushButton::clicked, this, [targetPath, updateVal, refreshPreview]() {
                targetPath->clear();
                updateVal();
                refreshPreview();
            });

            scBgGrid->addWidget(chk, row, 0);
            scBgGrid->addWidget(valLbl, row, 1);
            scBgGrid->addWidget(btnPick, row, 2);
            scBgGrid->addWidget(btnClr, row, 3);
        };

        addSceneBgRow(0, chkStart, &cfgState->bgStarting);
        addSceneBgRow(1, chkChat,  &cfgState->bgChatting);
        addSceneBgRow(2, chkBrb,   &cfgState->bgBrb);
        addSceneBgRow(3, chkEnd,   &cfgState->bgEnding);
        bLay->addLayout(scBgGrid);

        auto *extraScRow = new QHBoxLayout();
        extraScRow->setSpacing(18);
        auto *chkGame  = new UbiqueSwitch("Игра", buildCard);          chkGame->setChecked(cfgState->scGame);
        auto *chkDesk  = new UbiqueSwitch("Экран / Реакт", buildCard); chkDesk->setChecked(cfgState->scDesktop);
        auto *chkZoom  = new UbiqueSwitch("Крупный план", buildCard);  chkZoom->setChecked(cfgState->scZoom);
        extraScRow->addWidget(chkGame);
        extraScRow->addWidget(chkDesk);
        extraScRow->addWidget(chkZoom);
        extraScRow->addStretch();
        bLay->addLayout(extraScRow);

        auto *hwRow = new QHBoxLayout();
        hwRow->setSpacing(8);

        auto *camCombo = new QComboBox(buildCard);
        camCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        camCombo->setMinimumContentsLength(10);
        auto *micCombo = new QComboBox(buildCard);
        micCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        micCombo->setMinimumContentsLength(10);

        auto populateHw = [camCombo, micCombo, cfgState]() {
            QString curKind = cfgState->camKind;
            QString curVal  = cfgState->camValue;
            if (camCombo->count() > 0) {
                QStringList parts = camCombo->currentData().toString().split('|');
                if (parts.size() >= 1) curKind = parts[0];
                if (parts.size() >= 2) curVal = parts.mid(1).join('|');
            }
            QString curMic = micCombo->count() > 0 ? micCombo->currentData().toString() : cfgState->micSourceName;

            camCombo->clear();
            auto opts = UbiqueScenes::listCameraOptions();
            int matchIdx = -1;
            for (int i = 0; i < opts.size(); i++) {
                QString packed = opts[i].kind + "|" + opts[i].value;
                camCombo->addItem(opts[i].label, packed);
                if (matchIdx < 0 && opts[i].kind == curKind &&
                    (opts[i].value == curVal || curVal.isEmpty())) {
                    matchIdx = i;
                }
            }
            if (matchIdx < 0) matchIdx = 0;
            if (camCombo->count() > 0) camCombo->setCurrentIndex(matchIdx);

            micCombo->clear();
            micCombo->addItem("Не трогать микрофон", "");
            for (const QString &a : UbiqueScenes::listAudioSources()) micCombo->addItem(a, a);
            int mi = micCombo->findData(curMic);
            micCombo->setCurrentIndex(mi >= 0 ? mi : 0);
        };
        populateHw();

        auto *cornerCombo = new QComboBox(buildCard);
        cornerCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        cornerCombo->setMinimumContentsLength(10);
        cornerCombo->addItems({"Камера: снизу слева", "Камера: снизу справа", "Камера: сверху слева", "Камера: сверху справа"});
        cornerCombo->setCurrentIndex(cfgState->camCorner);

        auto *btnRefHw = new QPushButton("↻", buildCard);
        btnRefHw->setProperty("role", "preset");
        btnRefHw->setFixedWidth(32);
        btnRefHw->setToolTip("Обновить список камер и микрофонов OBS");
        connect(btnRefHw, &QPushButton::clicked, this, populateHw);

        hwRow->addWidget(camCombo, 1);
        hwRow->addWidget(micCombo, 1);
        hwRow->addWidget(cornerCombo, 1);
        hwRow->addWidget(btnRefHw);
        bLay->addLayout(hwRow);

        auto *chkNewCol = new UbiqueSwitch("Создать в новой коллекции «UBIQUE Studio» (старая останется целой)", buildCard);
        chkNewCol->setChecked(cfgState->createNewCollection);
        bLay->addWidget(chkNewCol);

        auto *actRow = new QHBoxLayout();
        actRow->setSpacing(10);
        auto *btnBuild = new QPushButton("✨ Собрать сцены в OBS", buildCard);
        btnBuild->setProperty("role", "accentCoral");
        btnBuild->setFixedHeight(38);
        btnBuild->setToolTip("Создаст отмеченные сцены и источники в OBS Studio");
        auto *btnRefresh = new QPushButton("↻ Обновить оформление", buildCard);
        btnRefresh->setProperty("role", "primaryDark");
        btnRefresh->setFixedHeight(38);
        btnRefresh->setToolTip("Обновит цвета, шрифт, эффекты, тексты и фоны на уже созданных заставках");
        actRow->addWidget(btnBuild, 1);
        actRow->addWidget(btnRefresh, 1);
        bLay->addLayout(actRow);

        auto *statusLbl = new QLabel("Выбери сцену и тему выше, настрой параметры и нажми «Собрать сцены в OBS».", buildCard);
        statusLbl->setProperty("role", "muted");
        statusLbl->setWordWrap(true);
        bLay->addWidget(statusLbl);

        auto gatherConfig = [=]() -> UbiqueScenes::SceneConfig {
            UbiqueScenes::SceneConfig latest = UbiqueScenes::loadConfig();
            UbiqueScenes::SceneConfig c = *cfgState;
            // Preserve live-saved React Bento settings so they are never overwritten by stale cfgState
            c.reactBgHex = latest.reactBgHex;
            c.reactPanelBgHex = latest.reactPanelBgHex;
            c.reactAccentHex = latest.reactAccentHex;
            c.reactFont = latest.reactFont;
            c.bgReact = latest.bgReact;
            c.reactBgOpacityPct = latest.reactBgOpacityPct;
            c.reactPattern = latest.reactPattern;
            c.reactPatternSpeed = latest.reactPatternSpeed;
            c.reactPatternOpacityPct = latest.reactPatternOpacityPct;
            c.reactCamBgColorHex = latest.reactCamBgColorHex;
            c.reactCamBgImage = latest.reactCamBgImage;
            c.reactCamBgZoom = latest.reactCamBgZoom;
            c.reactCamBgPosX = latest.reactCamBgPosX;
            c.reactCamBgPosY = latest.reactCamBgPosY;
            for (int i = 0; i < 3; ++i) c.reactAds[i] = latest.reactAds[i];
            c.reactShowSocials = latest.reactShowSocials;
            c.nick = edNick->text().trimmed();
            c.twitchChannel = edTwitchCh->text().trimmed();
            c.customChatUrl = (chatSrcGrp->checkedId() == 1) ? edChatUrl->text().trimmed() : QString();
            c.socialTwitch = edSocTw->text().trimmed();
            c.socialTg = edSocTg->text().trimmed();
            c.socialYt = edSocYt->text().trimmed();
            c.socialDiscord = edSocDc->text().trimmed();
            c.timerMinutes = tmCombo->currentData().toInt();
            c.fxEffect = 0;
            c.fxOpacityPct = fxSlider->value();
            c.animateBg = chkAnim->isChecked();
            c.showSocials = chkSoc->isChecked();
            c.camCorner = cornerCombo->currentIndex();
            QStringList camParts = camCombo->currentData().toString().split('|');
            c.camKind = camParts.size() >= 1 ? camParts[0] : "none";
            c.camValue = camParts.size() >= 2 ? camParts.mid(1).join('|') : QString();
            c.micSourceName = micCombo->currentData().toString();
            c.scStarting = chkStart->isChecked();
            c.scChatting = chkChat->isChecked();
            c.scGame = chkGame->isChecked();
            c.scDesktop = chkDesk->isChecked();
            c.scBrb = chkBrb->isChecked();
            c.scEnding = chkEnd->isChecked();
            c.scZoom = chkZoom->isChecked();
            c.createNewCollection = chkNewCol->isChecked();
            *cfgState = c;
            return c;
        };

        QPointer<QLabel> safeStatus(statusLbl);
        connect(btnBuild, &QPushButton::clicked, this, [gatherConfig, safeStatus]() {
            UbiqueScenes::SceneConfig cfg = gatherConfig();
            if (cfg.createNewCollection) {
                QTimer::singleShot(0, qApp, [cfg, safeStatus]() {
                    QString msg;
                    bool ok = UbiqueScenes::createObsScenes(cfg, msg);
                    if (safeStatus) safeStatus->setText((ok ? "✅ " : "⚠ ") + msg);
                });
            } else {
                QString msg;
                bool ok = UbiqueScenes::createObsScenes(cfg, msg);
                if (safeStatus) safeStatus->setText((ok ? "✅ " : "⚠ ") + msg);
            }
        });
        connect(btnRefresh, &QPushButton::clicked, this, [gatherConfig, safeStatus]() {
            QString msg;
            bool ok = UbiqueScenes::refreshExistingOverlays(gatherConfig(), msg);
            if (safeStatus) safeStatus->setText((ok ? "✅ " : "⚠ ") + msg);
        });

        syncSceneInspector();
        refreshPreview();

        // --- SCREEN / REACT 16:9 BENTO SCENE CUSTOMIZATION CARD ---
        QVBoxLayout *rLay = nullptr;
        auto *reactCard = makeBentoCard(w, "Сцена «Экран / Реакт» (16:9 + Чат + Вебка)", "16:9 BENTO", &rLay);
        auto reactCfg = std::make_shared<UbiqueScenes::SceneConfig>(UbiqueScenes::loadConfig());

        auto *reactDesc = new QLabel(
            "Обновлённый шаблон сцены «Экран»: окно захвата экрана/игры ровно 16:9 слева, живой Twitch-чат справа сверху, "
            "вебка в скруглённой рамке справа снизу + свой фон и анимированный паттерн.",
            reactCard);
        reactDesc->setProperty("role", "muted");
        reactDesc->setWordWrap(true);
        rLay->addWidget(reactDesc);

        auto *rGrid = new QGridLayout();
        rGrid->setVerticalSpacing(8);
        rGrid->setHorizontalSpacing(10);
        rGrid->setColumnMinimumWidth(0, 126);
        rGrid->setColumnStretch(1, 1);

        // Colors: Scene BG + Border/Accent
        auto *rColLbl = new QLabel("Фон сцены", reactCard);
        rColLbl->setStyleSheet("font-weight: 500;");
        auto *rColRow = new QHBoxLayout();
        rColRow->setSpacing(8);
        auto *rBgWell = new UbiqueColorWell(QColor(reactCfg->reactBgHex), false, reactCard);
        rBgWell->setFixedHeight(32);
        rBgWell->setToolTip("Основной цвет подложки/фона сцены Экран/Реакт");
        auto *rAccLbl = new QLabel("Цвет рамок", reactCard);
        rAccLbl->setProperty("role", "muted");
        auto *rAccWell = new UbiqueColorWell(QColor(reactCfg->reactAccentHex), false, reactCard);
        rAccWell->setFixedHeight(32);
        rAccWell->setToolTip("Цвет рамок окон, паттерна и акцентов");
        rColRow->addWidget(rBgWell, 1);
        rColRow->addWidget(rAccLbl);
        rColRow->addWidget(rAccWell, 1);
        rGrid->addWidget(rColLbl, 0, 0);
        rGrid->addLayout(rColRow, 0, 1, 1, 2);

        // Panel backdrop color (top bar, bottom bar, chat) + Font selector grouped right under Scene Colors!
        auto *rExtraGrid = new QGridLayout();
        rExtraGrid->setVerticalSpacing(8);
        rExtraGrid->setHorizontalSpacing(10);
        rExtraGrid->setColumnMinimumWidth(0, 126);
        rExtraGrid->setColumnStretch(1, 1);

        auto *rPanelBgLbl = new QLabel("Подложка панелей", reactCard);
        rPanelBgLbl->setStyleSheet("font-weight: 500;");
        auto *rPanelBgWell = new UbiqueColorWell(QColor(reactCfg->reactPanelBgHex), false, reactCard);
        rPanelBgWell->setFixedHeight(32);
        rPanelBgWell->setToolTip("Цвет подложки верхней шапки, нижней панели и чата");
        rExtraGrid->addWidget(rPanelBgLbl, 0, 0);
        rExtraGrid->addWidget(rPanelBgWell, 0, 1);

        auto *rFontLbl = new QLabel("Шрифт панелей", reactCard);
        rFontLbl->setStyleSheet("font-weight: 500;");
        auto *rFontCombo = new QComboBox(reactCard);
        rFontCombo->addItem("Inter (Современный)", "");
        rFontCombo->addItem("Unbounded (Футуристичный)", "UbiqueUnbounded");
        rFontCombo->addItem("Russo One (Киберспорт)", "UbiqueRussoOne");
        rFontCombo->addItem("Balsamiq Sans (Мультяшный)", "UbiqueBalsamiq");
        rFontCombo->addItem("Dela Gothic One (Брутализм)", "UbiqueDelaGothic");
        int rFi = rFontCombo->findData(reactCfg->reactFont);
        rFontCombo->setCurrentIndex(rFi >= 0 ? rFi : 0);
        rExtraGrid->addWidget(rFontLbl, 1, 0);
        rExtraGrid->addWidget(rFontCombo, 1, 1);
        rLay->addLayout(rExtraGrid);

        // Custom Background Image + Opacity
        auto *rImgLbl = new QLabel("Свой фон", reactCard);
        rImgLbl->setStyleSheet("font-weight: 500;");
        auto *rImgRow = new QHBoxLayout();
        rImgRow->setSpacing(6);
        auto *rImgBtn = new QPushButton(
            reactCfg->bgReact.isEmpty() ? "🖼 Выбрать картинку..." : ("🖼 " + QFileInfo(reactCfg->bgReact).fileName()),
            reactCard);
        rImgBtn->setProperty("role", "preset");
        rImgBtn->setFixedHeight(32);
        auto *rImgClr = new QPushButton("✕", reactCard);
        rImgClr->setProperty("role", "preset");
        rImgClr->setFixedSize(32, 32);
        rImgClr->setVisible(!reactCfg->bgReact.isEmpty());
        rImgRow->addWidget(rImgBtn, 1);
        rImgRow->addWidget(rImgClr);
        rGrid->addWidget(rImgLbl, 1, 0);
        rGrid->addLayout(rImgRow, 1, 1, 1, 2);

        auto saveReactPatch = [](std::function<void(UbiqueScenes::SceneConfig &)> fn) {
            auto cur = UbiqueScenes::loadConfig();
            fn(cur);
            UbiqueScenes::saveConfig(cur);
        };

        auto *rBgOpLbl = new QLabel("Прозрачн. фона", reactCard);
        rBgOpLbl->setStyleSheet("font-weight: 500;");
        auto *rBgOpVal = new QLabel(QString("%1%").arg(reactCfg->reactBgOpacityPct), reactCard);
        rBgOpVal->setProperty("role", "valBadge");
        rBgOpVal->setFixedWidth(64);
        rBgOpVal->setAlignment(Qt::AlignCenter);
        auto *rBgOpSl = new TickSlider(0, 100, [reactCfg, rBgOpVal, saveReactPatch](int v) {
            reactCfg->reactBgOpacityPct = v;
            rBgOpVal->setText(QString("%1%").arg(v));
            saveReactPatch([v](UbiqueScenes::SceneConfig &c) { c.reactBgOpacityPct = v; });
        }, reactCard);
        rBgOpSl->setValue(reactCfg->reactBgOpacityPct, false);
        rGrid->addWidget(rBgOpLbl, 2, 0);
        rGrid->addWidget(rBgOpSl, 2, 1);
        rGrid->addWidget(rBgOpVal, 2, 2);

        // Animated pattern preset + speed + opacity
        auto *rPatLbl = new QLabel("Паттерн фона", reactCard);
        rPatLbl->setStyleSheet("font-weight: 500;");
        auto *rPatCombo = new QComboBox(reactCard);
        rPatCombo->addItem("Выключен", 0);
        rPatCombo->addItem("🎮 Геймпады (плавный дрейф)", 1);
        rPatCombo->addItem("◎ Кружки и кольца", 2);
        rPatCombo->addItem("✦ Плюсики и ромбы (Swiss)", 3);
        rPatCombo->addItem("✨ Звёздочки и искры", 4);
        rPatCombo->addItem("🐟 Пиксельные рыбки", 5);
        rPatCombo->setCurrentIndex(qBound(0, reactCfg->reactPattern, 5));
        rGrid->addWidget(rPatLbl, 3, 0);
        rGrid->addWidget(rPatCombo, 3, 1, 1, 2);

        auto *rSpdLbl = new QLabel("Скорость паттерна", reactCard);
        rSpdLbl->setStyleSheet("font-weight: 500;");
        auto *rSpdVal = new QLabel(QString::number(reactCfg->reactPatternSpeed, 'f', 1) + "×", reactCard);
        rSpdVal->setProperty("role", "valBadge");
        rSpdVal->setFixedWidth(64);
        rSpdVal->setAlignment(Qt::AlignCenter);
        auto *rSpdSl = new TickSlider(20, 300, [reactCfg, rSpdVal, saveReactPatch](int v) {
            reactCfg->reactPatternSpeed = (double)v / 100.0;
            rSpdVal->setText(QString::number(reactCfg->reactPatternSpeed, 'f', 1) + "×");
            saveReactPatch([s = reactCfg->reactPatternSpeed](UbiqueScenes::SceneConfig &c) { c.reactPatternSpeed = s; });
        }, reactCard);
        rSpdSl->setValue((int)std::round(reactCfg->reactPatternSpeed * 100.0), false);
        rGrid->addWidget(rSpdLbl, 4, 0);
        rGrid->addWidget(rSpdSl, 4, 1);
        rGrid->addWidget(rSpdVal, 4, 2);

        auto *rPopLbl = new QLabel("Яркость паттерна", reactCard);
        rPopLbl->setStyleSheet("font-weight: 500;");
        auto *rPopVal = new QLabel(QString("%1%").arg(reactCfg->reactPatternOpacityPct), reactCard);
        rPopVal->setProperty("role", "valBadge");
        rPopVal->setFixedWidth(64);
        rPopVal->setAlignment(Qt::AlignCenter);
        auto *rPopSl = new TickSlider(0, 60, [reactCfg, rPopVal, saveReactPatch](int v) {
            reactCfg->reactPatternOpacityPct = v;
            rPopVal->setText(QString("%1%").arg(v));
            saveReactPatch([v](UbiqueScenes::SceneConfig &c) { c.reactPatternOpacityPct = v; });
        }, reactCard);
        rPopSl->setValue(reactCfg->reactPatternOpacityPct, false);
        rGrid->addWidget(rPopLbl, 5, 0);
        rGrid->addWidget(rPopSl, 5, 1);
        rGrid->addWidget(rPopVal, 5, 2);

        // Webcam background (color or custom image + zoom & pan)
        auto *rCamBgLbl = new QLabel("Фон вебки", reactCard);
        rCamBgLbl->setStyleSheet("font-weight: 500;");
        auto *rCamBgRow = new QHBoxLayout();
        rCamBgRow->setSpacing(6);
        auto *rCamBgWell = new UbiqueColorWell(QColor(reactCfg->reactCamBgColorHex), false, reactCard);
        rCamBgWell->setFixedHeight(32);
        rCamBgWell->setToolTip("Цвет фона за вебкой");
        auto *rCamBgImgBtn = new QPushButton(
            reactCfg->reactCamBgImage.isEmpty() ? "🖼 Картинка..." : ("🖼 " + QFileInfo(reactCfg->reactCamBgImage).fileName()),
            reactCard);
        rCamBgImgBtn->setProperty("role", "preset");
        rCamBgImgBtn->setFixedHeight(32);
        auto *rCamBgClrBtn = new QPushButton("✕", reactCard);
        rCamBgClrBtn->setProperty("role", "preset");
        rCamBgClrBtn->setFixedSize(32, 32);
        rCamBgClrBtn->setToolTip("Убрать картинку (использовать цвет)");
        rCamBgClrBtn->setVisible(!reactCfg->reactCamBgImage.isEmpty());
        rCamBgRow->addWidget(rCamBgWell, 1);
        rCamBgRow->addWidget(rCamBgImgBtn, 1);
        rCamBgRow->addWidget(rCamBgClrBtn);
        rGrid->addWidget(rCamBgLbl, 6, 0);
        rGrid->addLayout(rCamBgRow, 6, 1, 1, 2);

        auto *rCamZoomLbl = new QLabel("Масштаб веб-фона", reactCard);
        rCamZoomLbl->setStyleSheet("font-weight: 500;");
        auto *rCamZoomVal = new QLabel(QString::number(reactCfg->reactCamBgZoom, 'f', 2) + "×", reactCard);
        rCamZoomVal->setProperty("role", "valBadge");
        rCamZoomVal->setFixedWidth(64);
        rCamZoomVal->setAlignment(Qt::AlignCenter);
        auto *rCamZoomSl = new TickSlider(100, 300, [reactCfg, rCamZoomVal, saveReactPatch](int v) {
            reactCfg->reactCamBgZoom = (double)v / 100.0;
            rCamZoomVal->setText(QString::number(reactCfg->reactCamBgZoom, 'f', 2) + "×");
            saveReactPatch([z = reactCfg->reactCamBgZoom](UbiqueScenes::SceneConfig &c) { c.reactCamBgZoom = z; });
        }, reactCard);
        rCamZoomSl->setValue((int)std::round(reactCfg->reactCamBgZoom * 100.0), false);
        rGrid->addWidget(rCamZoomLbl, 7, 0);
        rGrid->addWidget(rCamZoomSl, 7, 1);
        rGrid->addWidget(rCamZoomVal, 7, 2);

        auto *rCamPosXLbl = new QLabel("Сдвиг веб-фона X", reactCard);
        rCamPosXLbl->setStyleSheet("font-weight: 500;");
        auto *rCamPosXVal = new QLabel(QString("%1%").arg(reactCfg->reactCamBgPosX), reactCard);
        rCamPosXVal->setProperty("role", "valBadge");
        rCamPosXVal->setFixedWidth(64);
        rCamPosXVal->setAlignment(Qt::AlignCenter);
        auto *rCamPosXSl = new TickSlider(-100, 100, [reactCfg, rCamPosXVal, saveReactPatch](int v) {
            reactCfg->reactCamBgPosX = v;
            rCamPosXVal->setText(QString("%1%").arg(v));
            saveReactPatch([v](UbiqueScenes::SceneConfig &c) { c.reactCamBgPosX = v; });
        }, reactCard);
        rCamPosXSl->setValue(reactCfg->reactCamBgPosX, false);
        rGrid->addWidget(rCamPosXLbl, 8, 0);
        rGrid->addWidget(rCamPosXSl, 8, 1);
        rGrid->addWidget(rCamPosXVal, 8, 2);

        auto *rCamPosYLbl = new QLabel("Сдвиг веб-фона Y", reactCard);
        rCamPosYLbl->setStyleSheet("font-weight: 500;");
        auto *rCamPosYVal = new QLabel(QString("%1%").arg(reactCfg->reactCamBgPosY), reactCard);
        rCamPosYVal->setProperty("role", "valBadge");
        rCamPosYVal->setFixedWidth(64);
        rCamPosYVal->setAlignment(Qt::AlignCenter);
        auto *rCamPosYSl = new TickSlider(-100, 100, [reactCfg, rCamPosYVal, saveReactPatch](int v) {
            reactCfg->reactCamBgPosY = v;
            rCamPosYVal->setText(QString("%1%").arg(v));
            saveReactPatch([v](UbiqueScenes::SceneConfig &c) { c.reactCamBgPosY = v; });
        }, reactCard);
        rCamPosYSl->setValue(reactCfg->reactCamBgPosY, false);
        rGrid->addWidget(rCamPosYLbl, 9, 0);
        rGrid->addWidget(rCamPosYSl, 9, 1);
        rGrid->addWidget(rCamPosYVal, 9, 2);

        // Bottom Bar: 3 Ad/Banner Slots -> sleek popup editor dialog with live 3-column preview
        auto *rAdsLbl = new QLabel("Рекламные баннеры", reactCard);
        rAdsLbl->setStyleSheet("font-weight: 500;");
        auto *rAdsRow = new QHBoxLayout();
        rAdsRow->setSpacing(8);
        auto countLoadedAds = [reactCfg]() {
            int n = 0;
            for (int i = 0; i < 3; ++i) {
                if (!reactCfg->reactAds[i].path.isEmpty() && QFileInfo::exists(reactCfg->reactAds[i].path)) n++;
            }
            return n;
        };
        auto *rAdsBadge = new QLabel(QString("Активно: %1 / 3").arg(countLoadedAds()), reactCard);
        rAdsBadge->setProperty("role", "valBadge");
        rAdsBadge->setFixedWidth(104);
        rAdsBadge->setAlignment(Qt::AlignCenter);
        auto *rAdsOpenBtn = new QPushButton("🎬 Настроить баннеры (3 слота)...", reactCard);
        rAdsOpenBtn->setProperty("role", "preset");
        rAdsOpenBtn->setFixedHeight(34);
        rAdsOpenBtn->setToolTip("Открыть окно настройки 3 рекламных баннеров: авто-рамка под пропорции (4:3, 1:1, 16:9), масштаб, сдвиг и скругление");
        rAdsRow->addWidget(rAdsOpenBtn, 1);
        rAdsRow->addWidget(rAdsBadge);
        rGrid->addWidget(rAdsLbl, 10, 0);
        rGrid->addLayout(rAdsRow, 10, 1, 1, 2);
        rLay->addLayout(rGrid);

        connect(rAdsOpenBtn, &QPushButton::clicked, this, [this, reactCfg, rAdsBadge, countLoadedAds, saveReactPatch]() {
            *reactCfg = UbiqueScenes::loadConfig();
            QDialog dlg(this);
            dlg.setWindowTitle("Рекламные баннеры — Сцена «Экран / Реакт»");
            dlg.setMinimumSize(640, 520);
            dlg.setStyleSheet(this->styleSheet());

            auto *dl = new QVBoxLayout(&dlg);
            dl->setContentsMargins(18, 16, 18, 16);
            dl->setSpacing(12);

            auto *hdr = new QLabel(
                "Каждый слот всегда занимает ровно 1/3 нижней панели (даже если загружен только 1 баннер). "
                "В режиме «Авто-рамка» рамка подстраивается под пропорции баннера (4:3, 1:1, 16:9) и ничего не обрезает.",
                &dlg);
            hdr->setProperty("role", "muted");
            hdr->setWordWrap(true);
            dl->addWidget(hdr);

            // Live 3-slot visual preview bar
            class AdBarPreview : public QWidget {
            public:
                std::shared_ptr<UbiqueScenes::SceneConfig> cfg;
                int activeIdx = 0;
                QPixmap thumbs[3];
                QString thumbPaths[3];
                explicit AdBarPreview(std::shared_ptr<UbiqueScenes::SceneConfig> c, QWidget *p)
                    : QWidget(p), cfg(std::move(c)) {
                    setFixedHeight(134);
                }
                void reloadThumbs() {
                    for (int i = 0; i < 3; ++i) {
                        const QString &fp = cfg->reactAds[i].path;
                        if (thumbPaths[i] != fp) {
                            thumbPaths[i] = fp;
                            thumbs[i] = QPixmap();
                            if (!fp.isEmpty() && QFileInfo::exists(fp)) {
                                QString ext = QFileInfo(fp).suffix().toLower();
                                if (ext != "mp4" && ext != "webm") {
                                    thumbs[i].load(fp);
                                }
                            }
                        }
                    }
                    update();
                }
            protected:
                void paintEvent(QPaintEvent *) override {
                    QPainter p(this);
                    p.setRenderHint(QPainter::Antialiasing, true);
                    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
                    QRectF outer = rect().adjusted(1, 1, -1, -1);
                    QColor acc(cfg->reactAccentHex);
                    if (!acc.isValid()) acc = QColor("#38BDF8");
                    p.setPen(QPen(QColor(acc.red(), acc.green(), acc.blue(), 110), 1.5));
                    p.setBrush(QColor(15, 19, 30, 235));
                    p.drawRoundedRect(outer, 12, 12);

                    qreal pad = 10.0, gap = 10.0;
                    qreal leftX = outer.left() + pad;
                    if (cfg->reactShowSocials) {
                        QRectF socR(leftX, outer.top() + pad, 74, outer.height() - pad * 2);
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor(255, 255, 255, 10));
                        p.drawRoundedRect(socR, 8, 8);
                        p.setPen(QColor(148, 163, 184));
                        QFont f = p.font(); f.setPixelSize(10); f.setBold(true); p.setFont(f);
                        p.drawText(socR, Qt::AlignCenter, "СОЦСЕТИ\n(слева)");
                        leftX += 74 + gap;
                    }

                    qreal availW = outer.right() - pad - leftX;
                    qreal cellW = (availW - gap * 2) / 3.0;
                    qreal cellH = outer.height() - pad * 2;

                    for (int i = 0; i < 3; ++i) {
                        QRectF cell(leftX + i * (cellW + gap), outer.top() + pad, cellW, cellH);
                        // Subtle slot outline (highlighted for active slot)
                        bool isAct = (i == activeIdx);
                        p.setPen(QPen(isAct ? acc : QColor(255, 255, 255, 28), isAct ? 1.5 : 1.0,
                                      isAct ? Qt::SolidLine : Qt::DashLine));
                        p.setBrush(isAct ? QColor(acc.red(), acc.green(), acc.blue(), 18) : Qt::NoBrush);
                        p.drawRoundedRect(cell, 8, 8);

                        const auto &ad = cfg->reactAds[i];
                        bool hasFile = !ad.path.isEmpty() && QFileInfo::exists(ad.path);
                        if (!hasFile) {
                            p.setPen(QColor(100, 116, 139));
                            QFont f = p.font(); f.setPixelSize(10); f.setBold(false); p.setFont(f);
                            p.drawText(cell, Qt::AlignCenter, QString("Слот %1\n(пусто)").arg(i + 1));
                            continue;
                        }

                        const QPixmap &pm = thumbs[i];
                        qreal sc = std::clamp(ad.scalePct, 50, 200) / 100.0;
                        qreal rad = std::clamp(ad.radiusPx, 0, 28) * 0.65;
                        QRectF cardR = cell.adjusted(3, 3, -3, -3);

                        if (ad.fitMode == 0 && !pm.isNull()) {
                            qreal effSc = std::min(1.0, sc);
                            QSizeF fitted = QSizeF(pm.size()).scaled(cardR.width() * effSc, cardR.height() * effSc, Qt::KeepAspectRatio);
                            qreal cx = cardR.center().x() + (sc <= 1.0 ? ad.posX * 0.22 : 0.0);
                            qreal cy = cardR.center().y() + (sc <= 1.0 ? ad.posY * 0.14 : 0.0);
                            cardR = QRectF(cx - fitted.width() * 0.5, cy - fitted.height() * 0.5, fitted.width(), fitted.height());
                        }

                        p.save();
                        QPainterPath clipPath;
                        clipPath.addRoundedRect(cardR, rad, rad);
                        p.setClipPath(clipPath);
                        if (ad.showFrame) {
                            p.fillRect(cardR, QColor(255, 255, 255, 12));
                        }
                        if (!pm.isNull()) {
                            if (ad.fitMode == 0) {
                                QRectF imgR = cardR;
                                if (sc > 1.0) {
                                    qreal nw = cardR.width() * sc, nh = cardR.height() * sc;
                                    qreal ox = (ad.posX * 0.35 / 100.0) * cardR.width();
                                    qreal oy = (ad.posY * 0.35 / 100.0) * cardR.height();
                                    imgR = QRectF(cardR.center().x() - nw * 0.5 + ox, cardR.center().y() - nh * 0.5 + oy, nw, nh);
                                }
                                p.drawPixmap(imgR.toRect(), pm);
                            } else {
                                QSizeF cov = QSizeF(pm.size()).scaled(cardR.size() * sc, Qt::KeepAspectRatioByExpanding);
                                qreal fx = 0.5 - (ad.posX / 200.0);
                                qreal fy = 0.5 - (ad.posY / 200.0);
                                qreal ix = cardR.left() - (cov.width() - cardR.width()) * fx;
                                qreal iy = cardR.top() - (cov.height() - cardR.height()) * fy;
                                p.drawPixmap(QRectF(ix, iy, cov.width(), cov.height()).toRect(), pm);
                            }
                        } else {
                            p.fillRect(cardR, QColor(30, 41, 59));
                            p.setPen(acc);
                            QFont f = p.font(); f.setPixelSize(11); f.setBold(true); p.setFont(f);
                            p.drawText(cardR, Qt::AlignCenter, "🎬 ВИДЕО\n" + QFileInfo(ad.path).fileName());
                        }
                        p.restore();

                        if (ad.showFrame) {
                            p.setPen(QPen(QColor(acc.red(), acc.green(), acc.blue(), 140), 1.2));
                            p.setBrush(Qt::NoBrush);
                            p.drawRoundedRect(cardR, rad, rad);
                        }
                    }
                }
            };

            auto *preview = new AdBarPreview(reactCfg, &dlg);
            preview->reloadThumbs();
            dl->addWidget(preview);

            // 3 Segmented Slot Tabs
            auto *tabRow = new QHBoxLayout();
            tabRow->setSpacing(8);
            QPushButton *tabBtns[3];
            const char *tabNames[3] = { "Слот 1 (Слева)", "Слот 2 (Центр)", "Слот 3 (Справа)" };
            auto curSlot = std::make_shared<int>(0);
            for (int i = 0; i < 3; ++i) {
                tabBtns[i] = new QPushButton(&dlg);
                tabBtns[i]->setCheckable(true);
                tabBtns[i]->setFixedHeight(34);
                tabBtns[i]->setProperty("role", "preset");
                tabRow->addWidget(tabBtns[i], 1);
            }
            dl->addLayout(tabRow);

            // Slot controls grid
            auto *g = new QGridLayout();
            g->setVerticalSpacing(10);
            g->setHorizontalSpacing(10);
            g->setColumnMinimumWidth(0, 140);
            g->setColumnStretch(1, 1);

            auto *fileLbl = new QLabel("Медиафайл", &dlg);
            fileLbl->setStyleSheet("font-weight: 500;");
            auto *fileRow = new QHBoxLayout();
            fileRow->setSpacing(6);
            auto *fileBtn = new QPushButton(&dlg);
            fileBtn->setProperty("role", "preset");
            fileBtn->setFixedHeight(32);
            auto *fileClr = new QPushButton("✕ Убрать", &dlg);
            fileClr->setProperty("role", "preset");
            fileClr->setFixedHeight(32);
            fileRow->addWidget(fileBtn, 1);
            fileRow->addWidget(fileClr);
            g->addWidget(fileLbl, 0, 0);
            g->addLayout(fileRow, 0, 1, 1, 2);

            auto *fitLbl = new QLabel("Режим рамки", &dlg);
            fitLbl->setStyleSheet("font-weight: 500;");
            auto *fitCombo = new QComboBox(&dlg);
            fitCombo->addItem("Авто-рамка под пропорции (4:3, 1:1, 16:9 — без обрезки)", 0);
            fitCombo->addItem("Заполнить всю треть (с кропом по краям)", 1);
            g->addWidget(fitLbl, 1, 0);
            g->addWidget(fitCombo, 1, 1, 1, 2);

            auto updatingUi = std::make_shared<bool>(false);
            auto commitCur = [reactCfg, preview, rAdsBadge, countLoadedAds, saveReactPatch, curSlot]() {
                int idx = *curSlot;
                auto slotCopy = reactCfg->reactAds[idx];
                saveReactPatch([idx, slotCopy](UbiqueScenes::SceneConfig &sc) {
                    sc.reactAds[idx] = slotCopy;
                });
                preview->reloadThumbs();
                rAdsBadge->setText(QString("Активно: %1 / 3").arg(countLoadedAds()));
            };

            auto makeAdSlider = [&](int row, const char *title, int minV, int maxV, const QString &suffix,
                                    std::function<void(int)> onVal) {
                auto *lbl = new QLabel(title, &dlg);
                lbl->setStyleSheet("font-weight: 500;");
                auto *val = new QLabel(&dlg);
                val->setProperty("role", "valBadge");
                val->setFixedWidth(64);
                val->setAlignment(Qt::AlignCenter);
                auto *sl = new TickSlider(minV, maxV, [updatingUi, val, suffix, onVal](int v) {
                    val->setText(QString("%1%2").arg(v).arg(suffix));
                    if (*updatingUi) return;
                    onVal(v);
                }, &dlg);
                g->addWidget(lbl, row, 0);
                g->addWidget(sl, row, 1);
                g->addWidget(val, row, 2);
                return std::make_pair(sl, val);
            };

            auto [scSl, scVal] = makeAdSlider(2, "Масштаб", 50, 200, "%", [reactCfg, curSlot, commitCur](int v) {
                reactCfg->reactAds[*curSlot].scalePct = v;
                commitCur();
            });
            auto [pxSl, pxVal] = makeAdSlider(3, "Сдвиг X", -100, 100, "%", [reactCfg, curSlot, commitCur](int v) {
                reactCfg->reactAds[*curSlot].posX = v;
                commitCur();
            });
            auto [pySl, pyVal] = makeAdSlider(4, "Сдвиг Y", -100, 100, "%", [reactCfg, curSlot, commitCur](int v) {
                reactCfg->reactAds[*curSlot].posY = v;
                commitCur();
            });
            auto [radSl, radVal] = makeAdSlider(5, "Скругление рамки", 0, 28, " px", [reactCfg, curSlot, commitCur](int v) {
                reactCfg->reactAds[*curSlot].radiusPx = v;
                commitCur();
            });
            dl->addLayout(g);

            auto *frameRow = new QHBoxLayout();
            auto *frameSw = new UbiqueSwitch("Показывать рамку и подложку вокруг баннера", &dlg);
            auto *resetBtn = new QPushButton("↺ Сбросить настройки слота", &dlg);
            resetBtn->setProperty("role", "preset");
            resetBtn->setFixedHeight(32);
            frameRow->addWidget(frameSw, 1);
            frameRow->addWidget(resetBtn);
            dl->addLayout(frameRow);

            auto refreshTabTitles = [&]() {
                for (int i = 0; i < 3; ++i) {
                    bool has = !reactCfg->reactAds[i].path.isEmpty() && QFileInfo::exists(reactCfg->reactAds[i].path);
                    tabBtns[i]->setText(QString("%1 %2").arg(has ? "●" : "○").arg(tabNames[i]));
                    tabBtns[i]->setChecked(i == *curSlot);
                }
            };

            auto syncSlotToUi = [&]() {
                *updatingUi = true;
                int idx = *curSlot;
                const auto &ad = reactCfg->reactAds[idx];
                bool has = !ad.path.isEmpty() && QFileInfo::exists(ad.path);
                fileBtn->setText(has ? ("🎬 " + QFileInfo(ad.path).fileName()) : "🖼 Выбрать картинку / GIF / видео...");
                fileClr->setVisible(has);
                fitCombo->setCurrentIndex(qBound(0, ad.fitMode, 1));
                scSl->setValue(ad.scalePct, false);
                scVal->setText(QString("%1%").arg(ad.scalePct));
                pxSl->setValue(ad.posX, false);
                pxVal->setText(QString("%1%").arg(ad.posX));
                pySl->setValue(ad.posY, false);
                pyVal->setText(QString("%1%").arg(ad.posY));
                radSl->setValue(ad.radiusPx, false);
                radVal->setText(QString("%1 px").arg(ad.radiusPx));
                frameSw->setChecked(ad.showFrame);
                preview->activeIdx = idx;
                refreshTabTitles();
                preview->reloadThumbs();
                *updatingUi = false;
            };

            for (int i = 0; i < 3; ++i) {
                connect(tabBtns[i], &QPushButton::clicked, &dlg, [i, curSlot, &syncSlotToUi]() {
                    *curSlot = i;
                    syncSlotToUi();
                });
            }
            connect(fileBtn, &QPushButton::clicked, &dlg, [&dlg, reactCfg, curSlot, commitCur, &syncSlotToUi]() {
                QString fp = QFileDialog::getOpenFileName(
                    &dlg, QString("Медиа для рекламного слота %1").arg(*curSlot + 1), QString(),
                    "Медиа (*.png *.jpg *.jpeg *.webp *.gif *.mp4 *.webm)");
                if (!fp.isEmpty()) {
                    reactCfg->reactAds[*curSlot].path = fp;
                    commitCur();
                    syncSlotToUi();
                }
            });
            connect(fileClr, &QPushButton::clicked, &dlg, [reactCfg, curSlot, commitCur, &syncSlotToUi]() {
                reactCfg->reactAds[*curSlot].path.clear();
                commitCur();
                syncSlotToUi();
            });
            connect(fitCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg,
                    [updatingUi, reactCfg, curSlot, commitCur](int idx) {
                        if (*updatingUi) return;
                        reactCfg->reactAds[*curSlot].fitMode = qBound(0, idx, 1);
                        commitCur();
                    });
            connect(frameSw, &QAbstractButton::toggled, &dlg, [updatingUi, reactCfg, curSlot, commitCur](bool on) {
                if (*updatingUi) return;
                reactCfg->reactAds[*curSlot].showFrame = on;
                commitCur();
            });
            connect(resetBtn, &QPushButton::clicked, &dlg, [reactCfg, curSlot, commitCur, &syncSlotToUi]() {
                auto &ad = reactCfg->reactAds[*curSlot];
                ad.fitMode = 0;
                ad.scalePct = 100;
                ad.posX = 0;
                ad.posY = 0;
                ad.radiusPx = 12;
                ad.showFrame = true;
                commitCur();
                syncSlotToUi();
            });

            dl->addStretch();
            auto *doneRow = new QHBoxLayout();
            auto *liveHint = new QLabel("Изменения применяются в OBS в реальном времени", &dlg);
            liveHint->setProperty("role", "muted");
            auto *closeBtn = new QPushButton("Готово", &dlg);
            closeBtn->setProperty("role", "primaryDark");
            closeBtn->setFixedSize(110, 34);
            connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
            doneRow->addWidget(liveHint, 1);
            doneRow->addWidget(closeBtn);
            dl->addLayout(doneRow);

            syncSlotToUi();
            dlg.exec();
        });

        connect(rPanelBgWell, &QPushButton::clicked, this, [reactCfg, rPanelBgWell, saveReactPatch]() {
            pickColorLive(QColor(reactCfg->reactPanelBgHex), "Подложка панелей (Экран/Реакт)", false,
                          [reactCfg, rPanelBgWell, saveReactPatch](const QColor &c) {
                              reactCfg->reactPanelBgHex = c.name().toUpper();
                              rPanelBgWell->setColor(c);
                              saveReactPatch([h = reactCfg->reactPanelBgHex](UbiqueScenes::SceneConfig &sc) { sc.reactPanelBgHex = h; });
                          });
        });
        connect(rFontCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [reactCfg, rFontCombo, saveReactPatch](int idx) {
                    reactCfg->reactFont = rFontCombo->itemData(idx).toString();
                    saveReactPatch([f = reactCfg->reactFont](UbiqueScenes::SceneConfig &sc) { sc.reactFont = f; });
                });

        auto *rSocSw = new UbiqueSwitch("Показывать соцсети в столбик слева (в нижней панели)", reactCard);
        rSocSw->setChecked(reactCfg->reactShowSocials);
        rLay->addWidget(rSocSw);

        connect(rSocSw, &QAbstractButton::toggled, this, [reactCfg, saveReactPatch](bool on) {
            reactCfg->reactShowSocials = on;
            saveReactPatch([on](UbiqueScenes::SceneConfig &sc) { sc.reactShowSocials = on; });
        });
        connect(rCamBgWell, &QPushButton::clicked, this, [this, reactCfg, rCamBgWell, saveReactPatch]() {
            pickColorLive(QColor(reactCfg->reactCamBgColorHex), "Цвет фона за вебкой", false,
                          [reactCfg, rCamBgWell, saveReactPatch](const QColor &c) {
                              reactCfg->reactCamBgColorHex = c.name().toUpper();
                              rCamBgWell->setColor(c);
                              saveReactPatch([h = reactCfg->reactCamBgColorHex](UbiqueScenes::SceneConfig &sc) { sc.reactCamBgColorHex = h; });
                          });
        });
        connect(rCamBgImgBtn, &QPushButton::clicked, this, [this, reactCfg, rCamBgImgBtn, rCamBgClrBtn, saveReactPatch]() {
            QString fp = QFileDialog::getOpenFileName(this, "Картинка фона за вебкой", QString(),
                                                      "Изображения (*.png *.jpg *.jpeg *.webp)");
            if (!fp.isEmpty()) {
                reactCfg->reactCamBgImage = fp;
                rCamBgImgBtn->setText("🖼 " + QFileInfo(fp).fileName());
                rCamBgClrBtn->setVisible(true);
                saveReactPatch([fp](UbiqueScenes::SceneConfig &sc) { sc.reactCamBgImage = fp; });
            }
        });
        connect(rCamBgClrBtn, &QPushButton::clicked, this, [reactCfg, rCamBgImgBtn, rCamBgClrBtn, saveReactPatch]() {
            reactCfg->reactCamBgImage.clear();
            rCamBgImgBtn->setText("🖼 Картинка...");
            rCamBgClrBtn->setVisible(false);
            saveReactPatch([](UbiqueScenes::SceneConfig &sc) { sc.reactCamBgImage.clear(); });
        });

        connect(rBgWell, &QPushButton::clicked, this, [this, reactCfg, rBgWell, saveReactPatch]() {
            pickColorLive(QColor(reactCfg->reactBgHex), "Фон сцены Экран/Реакт", false,
                          [reactCfg, rBgWell, saveReactPatch](const QColor &c) {
                              reactCfg->reactBgHex = c.name().toUpper();
                              rBgWell->setColor(c);
                              saveReactPatch([h = reactCfg->reactBgHex](UbiqueScenes::SceneConfig &sc) { sc.reactBgHex = h; });
                          });
        });
        connect(rAccWell, &QPushButton::clicked, this, [this, reactCfg, rAccWell, saveReactPatch]() {
            pickColorLive(QColor(reactCfg->reactAccentHex), "Цвет рамок сцены Экран/Реакт", false,
                          [reactCfg, rAccWell, saveReactPatch](const QColor &c) {
                              reactCfg->reactAccentHex = c.name().toUpper();
                              rAccWell->setColor(c);
                              saveReactPatch([h = reactCfg->reactAccentHex](UbiqueScenes::SceneConfig &sc) { sc.reactAccentHex = h; });
                          });
        });
        connect(rImgBtn, &QPushButton::clicked, this, [this, reactCfg, rImgBtn, rImgClr, saveReactPatch]() {
            QString fp = QFileDialog::getOpenFileName(this, "Фон сцены Экран/Реакт", QString(),
                                                      "Изображения (*.png *.jpg *.jpeg *.webp)");
            if (!fp.isEmpty()) {
                reactCfg->bgReact = fp;
                rImgBtn->setText("🖼 " + QFileInfo(fp).fileName());
                rImgClr->setVisible(true);
                saveReactPatch([fp](UbiqueScenes::SceneConfig &sc) { sc.bgReact = fp; });
            }
        });
        connect(rImgClr, &QPushButton::clicked, this, [reactCfg, rImgBtn, rImgClr, saveReactPatch]() {
            reactCfg->bgReact.clear();
            rImgBtn->setText("🖼 Выбрать картинку...");
            rImgClr->setVisible(false);
            saveReactPatch([](UbiqueScenes::SceneConfig &sc) { sc.bgReact.clear(); });
        });
        connect(rPatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [reactCfg, saveReactPatch](int idx) {
            reactCfg->reactPattern = qBound(0, idx, 5);
            saveReactPatch([p = reactCfg->reactPattern](UbiqueScenes::SceneConfig &sc) { sc.reactPattern = p; });
        });

        lay->addWidget(reactCard);
        lay->addWidget(buildCard);

        // --- GPU SCENE TRANSITIONS CARD (Loading Stinger / Whip Blur / Logo Rays) ---
        QVBoxLayout *trLay = nullptr;
        auto *trCard = makeBentoCard(w, "Переходы между сценами (GPU)", "60 FPS SHADERS", &trLay);

        auto loadTrCfg = []() {
            ubique_transition_cfg_t c{};
            ubique_transition_get_config(&c);
            QSettings s("UbiqueStudio", "UbiqueCam");
            s.beginGroup("Transition");
            c.mode          = std::clamp(s.value("mode", 0).toInt(), 0, 2);
            c.sub_style     = std::clamp(s.value("sub_style", 0).toInt(), 0, 3);
            c.bar_style     = std::clamp(s.value("bar_style", 0).toInt(), 0, 2);
            c.duration_ms   = std::clamp(s.value("duration_ms", 900).toInt(), 300, 2500);
            c.bg_rgb        = s.value("bg_rgb", 0x0D1017u).toUInt() & 0xFFFFFFu;
            c.accent_rgb    = s.value("accent_rgb", 0x38BDF8u).toUInt() & 0xFFFFFFu;
            c.blur_strength = (float)std::clamp(s.value("blur_strength", 1.0).toDouble(), 0.2, 2.0);
            c.rgb_split     = (float)std::clamp(s.value("rgb_split", 0.45).toDouble(), 0.0, 1.0);
            c.ray_count     = std::clamp(s.value("ray_count", 14).toInt(), 8, 24);
            c.ray_spin      = (float)std::clamp(s.value("ray_spin", 0.8).toDouble(), -2.0, 2.0);
            c.logo_scale    = (float)std::clamp(s.value("logo_scale", 1.0).toDouble(), 0.4, 1.6);
            QByteArray lp = s.value("logo_path", "").toString().toUtf8();
            QByteArray bp = s.value("bg_path", "").toString().toUtf8();
            strncpy(c.logo_path, lp.constData(), sizeof(c.logo_path) - 1);
            c.logo_path[sizeof(c.logo_path) - 1] = '\0';
            strncpy(c.bg_path, bp.constData(), sizeof(c.bg_path) - 1);
            c.bg_path[sizeof(c.bg_path) - 1] = '\0';
            s.endGroup();
            ubique_transition_set_config(&c);
            return c;
        };

        auto trCfg = std::make_shared<ubique_transition_cfg_t>(loadTrCfg());
        auto saveTrCfg = [trCfg]() {
            QSettings s("UbiqueStudio", "UbiqueCam");
            s.beginGroup("Transition");
            s.setValue("mode", trCfg->mode);
            s.setValue("sub_style", trCfg->sub_style);
            s.setValue("bar_style", trCfg->bar_style);
            s.setValue("duration_ms", trCfg->duration_ms);
            s.setValue("bg_rgb", (uint)trCfg->bg_rgb);
            s.setValue("accent_rgb", (uint)trCfg->accent_rgb);
            s.setValue("blur_strength", (double)trCfg->blur_strength);
            s.setValue("rgb_split", (double)trCfg->rgb_split);
            s.setValue("ray_count", trCfg->ray_count);
            s.setValue("ray_spin", (double)trCfg->ray_spin);
            s.setValue("logo_scale", (double)trCfg->logo_scale);
            s.setValue("logo_path", QString::fromUtf8(trCfg->logo_path));
            s.setValue("bg_path", QString::fromUtf8(trCfg->bg_path));
            s.endGroup();
            ubique_transition_set_config(trCfg.get());
            if (obs_source_t *cur = obs_frontend_get_current_transition()) {
                const char *id = obs_source_get_id(cur);
                if (id && strcmp(id, UBIQUE_TRANSITION_ID) == 0) {
                    obs_frontend_set_transition_duration(trCfg->duration_ms);
                }
                obs_source_release(cur);
            }
        };

        auto *trDesc = new QLabel(
            "Нативные GPU-переходы без тяжёлых видеофайлов: «Загрузка сцены» со шкалой прогресса, "
            "«Whip Blur» (кино-смаз) и «Лучи логотипа» с вылетом твоего лого.",
            trCard);
        trDesc->setProperty("role", "muted");
        trDesc->setWordWrap(true);
        trLay->addWidget(trDesc);

        // Mode segmented buttons
        auto *trModeRow = new QHBoxLayout();
        trModeRow->setSpacing(8);
        QPushButton *trModeBtns[3];
        const char *trModeNames[3] = { "⏳ Загрузка сцены", "💨 Whip Blur", "✨ Лучи логотипа" };
        for (int i = 0; i < 3; ++i) {
            trModeBtns[i] = new QPushButton(trModeNames[i], trCard);
            trModeBtns[i]->setCheckable(true);
            trModeBtns[i]->setFixedHeight(34);
            trModeBtns[i]->setProperty("role", "preset");
            trModeBtns[i]->setChecked(trCfg->mode == i);
            trModeRow->addWidget(trModeBtns[i], 1);
        }
        trLay->addLayout(trModeRow);

        // Common: Duration slider
        auto *trDurGrid = new QGridLayout();
        trDurGrid->setVerticalSpacing(8);
        trDurGrid->setHorizontalSpacing(10);
        trDurGrid->setColumnMinimumWidth(0, 126);
        trDurGrid->setColumnStretch(1, 1);
        auto *trDurLbl = new QLabel("Длительность", trCard);
        trDurLbl->setStyleSheet("font-weight: 500;");
        auto *trDurVal = new QLabel(QString("%1 мс").arg(trCfg->duration_ms), trCard);
        trDurVal->setProperty("role", "valBadge");
        trDurVal->setFixedWidth(74);
        trDurVal->setAlignment(Qt::AlignCenter);
        auto *trDurSl = new TickSlider(300, 2500, [trCfg, trDurVal, saveTrCfg](int v) {
            trCfg->duration_ms = v;
            trDurVal->setText(QString("%1 мс").arg(v));
            saveTrCfg();
        }, trCard);
        trDurSl->setValue(trCfg->duration_ms, false);
        trDurGrid->addWidget(trDurLbl, 0, 0);
        trDurGrid->addWidget(trDurSl, 0, 1);
        trDurGrid->addWidget(trDurVal, 0, 2);
        trLay->addLayout(trDurGrid);

        // --- Panel 0: Loading Stinger controls ---
        auto *trLoadBox = new QWidget(trCard);
        auto *tlG = new QGridLayout(trLoadBox);
        tlG->setContentsMargins(0, 0, 0, 0);
        tlG->setVerticalSpacing(8);
        tlG->setHorizontalSpacing(10);
        tlG->setColumnMinimumWidth(0, 126);
        tlG->setColumnStretch(1, 1);

        auto *tlBgLbl = new QLabel("Стиль фона", trLoadBox);
        tlBgLbl->setStyleSheet("font-weight: 500;");
        auto *tlBgCombo = new QComboBox(trLoadBox);
        tlBgCombo->addItem("Noir Dark (тёмный глянец)", 0);
        tlBgCombo->addItem("Cyber Grid (сетка + сканлайны)", 1);
        tlBgCombo->addItem("Neon Gradient (перелив)", 2);
        tlBgCombo->addItem("Своя картинка фона", 3);
        tlBgCombo->setCurrentIndex(qBound(0, trCfg->sub_style, 3));
        tlG->addWidget(tlBgLbl, 0, 0);
        tlG->addWidget(tlBgCombo, 0, 1, 1, 2);

        auto *tlBarLbl = new QLabel("Стиль шкалы", trLoadBox);
        tlBarLbl->setStyleSheet("font-weight: 500;");
        auto *tlBarCombo = new QComboBox(trLoadBox);
        tlBarCombo->addItem("Гладкая капсула + свечение", 0);
        tlBarCombo->addItem("Сегментные блоки (16 делений)", 1);
        tlBarCombo->addItem("Кибер-штриховка (анимированная)", 2);
        tlBarCombo->setCurrentIndex(qBound(0, trCfg->bar_style, 2));
        tlG->addWidget(tlBarLbl, 1, 0);
        tlG->addWidget(tlBarCombo, 1, 1, 1, 2);

        auto *tlImgLbl = new QLabel("Картинка фона", trLoadBox);
        tlImgLbl->setStyleSheet("font-weight: 500;");
        auto *tlImgRow = new QHBoxLayout();
        tlImgRow->setSpacing(6);
        QString curTrBg = QString::fromUtf8(trCfg->bg_path);
        auto *tlImgBtn = new QPushButton(curTrBg.isEmpty() ? "🖼 Выбрать фон..." : ("🖼 " + QFileInfo(curTrBg).fileName()), trLoadBox);
        tlImgBtn->setProperty("role", "preset");
        tlImgBtn->setFixedHeight(32);
        auto *tlImgClr = new QPushButton("✕", trLoadBox);
        tlImgClr->setProperty("role", "preset");
        tlImgClr->setFixedSize(32, 32);
        tlImgClr->setVisible(!curTrBg.isEmpty());
        tlImgRow->addWidget(tlImgBtn, 1);
        tlImgRow->addWidget(tlImgClr);
        tlG->addWidget(tlImgLbl, 2, 0);
        tlG->addLayout(tlImgRow, 2, 1, 1, 2);
        trLay->addWidget(trLoadBox);

        // --- Panel 1: Whip Blur controls ---
        auto *trWhipBox = new QWidget(trCard);
        auto *twG = new QGridLayout(trWhipBox);
        twG->setContentsMargins(0, 0, 0, 0);
        twG->setVerticalSpacing(8);
        twG->setHorizontalSpacing(10);
        twG->setColumnMinimumWidth(0, 126);
        twG->setColumnStretch(1, 1);

        auto *twDirLbl = new QLabel("Направление", trWhipBox);
        twDirLbl->setStyleSheet("font-weight: 500;");
        auto *twDirCombo = new QComboBox(trWhipBox);
        twDirCombo->addItem("⬅ Влево", 0);
        twDirCombo->addItem("➡ Вправо", 1);
        twDirCombo->addItem("⬆ Вверх", 2);
        twDirCombo->addItem("⬇ Вниз", 3);
        twDirCombo->setCurrentIndex(qBound(0, trCfg->sub_style, 3));
        twG->addWidget(twDirLbl, 0, 0);
        twG->addWidget(twDirCombo, 0, 1, 1, 2);

        auto *twBlurLbl = new QLabel("Сила смаза", trWhipBox);
        twBlurLbl->setStyleSheet("font-weight: 500;");
        auto *twBlurVal = new QLabel(QString::number(trCfg->blur_strength, 'f', 1) + "×", trWhipBox);
        twBlurVal->setProperty("role", "valBadge");
        twBlurVal->setFixedWidth(74);
        twBlurVal->setAlignment(Qt::AlignCenter);
        auto *twBlurSl = new TickSlider(20, 200, [trCfg, twBlurVal, saveTrCfg](int v) {
            trCfg->blur_strength = (float)v / 100.0f;
            twBlurVal->setText(QString::number(trCfg->blur_strength, 'f', 1) + "×");
            saveTrCfg();
        }, trWhipBox);
        twBlurSl->setValue((int)std::round(trCfg->blur_strength * 100.0f), false);
        twG->addWidget(twBlurLbl, 1, 0);
        twG->addWidget(twBlurSl, 1, 1);
        twG->addWidget(twBlurVal, 1, 2);

        auto *twRgbLbl = new QLabel("RGB-сдвиг", trWhipBox);
        twRgbLbl->setStyleSheet("font-weight: 500;");
        auto *twRgbVal = new QLabel(QString("%1%").arg((int)std::round(trCfg->rgb_split * 100.0f)), trWhipBox);
        twRgbVal->setProperty("role", "valBadge");
        twRgbVal->setFixedWidth(74);
        twRgbVal->setAlignment(Qt::AlignCenter);
        auto *twRgbSl = new TickSlider(0, 100, [trCfg, twRgbVal, saveTrCfg](int v) {
            trCfg->rgb_split = (float)v / 100.0f;
            twRgbVal->setText(QString("%1%").arg(v));
            saveTrCfg();
        }, trWhipBox);
        twRgbSl->setValue((int)std::round(trCfg->rgb_split * 100.0f), false);
        twG->addWidget(twRgbLbl, 2, 0);
        twG->addWidget(twRgbSl, 2, 1);
        twG->addWidget(twRgbVal, 2, 2);
        trLay->addWidget(trWhipBox);

        // --- Panel 2: Logo Rays controls ---
        auto *trRaysBox = new QWidget(trCard);
        auto *tyG = new QGridLayout(trRaysBox);
        tyG->setContentsMargins(0, 0, 0, 0);
        tyG->setVerticalSpacing(8);
        tyG->setHorizontalSpacing(10);
        tyG->setColumnMinimumWidth(0, 126);
        tyG->setColumnStretch(1, 1);

        auto *tyCntLbl = new QLabel("Кол-во лучей", trRaysBox);
        tyCntLbl->setStyleSheet("font-weight: 500;");
        auto *tyCntVal = new QLabel(QString::number(trCfg->ray_count), trRaysBox);
        tyCntVal->setProperty("role", "valBadge");
        tyCntVal->setFixedWidth(74);
        tyCntVal->setAlignment(Qt::AlignCenter);
        auto *tyCntSl = new TickSlider(8, 24, [trCfg, tyCntVal, saveTrCfg](int v) {
            trCfg->ray_count = v;
            tyCntVal->setText(QString::number(v));
            saveTrCfg();
        }, trRaysBox);
        tyCntSl->setValue(trCfg->ray_count, false);
        tyG->addWidget(tyCntLbl, 0, 0);
        tyG->addWidget(tyCntSl, 0, 1);
        tyG->addWidget(tyCntVal, 0, 2);

        auto *tySpnLbl = new QLabel("Вращение лучей", trRaysBox);
        tySpnLbl->setStyleSheet("font-weight: 500;");
        auto *tySpnVal = new QLabel(QString::number(trCfg->ray_spin, 'f', 1), trRaysBox);
        tySpnVal->setProperty("role", "valBadge");
        tySpnVal->setFixedWidth(74);
        tySpnVal->setAlignment(Qt::AlignCenter);
        auto *tySpnSl = new TickSlider(-20, 20, [trCfg, tySpnVal, saveTrCfg](int v) {
            trCfg->ray_spin = (float)v / 10.0f;
            tySpnVal->setText(QString::number(trCfg->ray_spin, 'f', 1));
            saveTrCfg();
        }, trRaysBox);
        tySpnSl->setValue((int)std::round(trCfg->ray_spin * 10.0f), false);
        tyG->addWidget(tySpnLbl, 1, 0);
        tyG->addWidget(tySpnSl, 1, 1);
        tyG->addWidget(tySpnVal, 1, 2);
        trLay->addWidget(trRaysBox);

        // --- Shared Colors & Logo (for Loading Stinger & Logo Rays) ---
        auto *trSharedBox = new QWidget(trCard);
        auto *tsG = new QGridLayout(trSharedBox);
        tsG->setContentsMargins(0, 0, 0, 0);
        tsG->setVerticalSpacing(8);
        tsG->setHorizontalSpacing(10);
        tsG->setColumnMinimumWidth(0, 126);
        tsG->setColumnStretch(1, 1);

        auto *tsColLbl = new QLabel("Цвета перехода", trSharedBox);
        tsColLbl->setStyleSheet("font-weight: 500;");
        auto *tsColRow = new QHBoxLayout();
        tsColRow->setSpacing(8);
        QColor trBgCol((trCfg->bg_rgb >> 16) & 0xFF, (trCfg->bg_rgb >> 8) & 0xFF, trCfg->bg_rgb & 0xFF);
        QColor trAcCol((trCfg->accent_rgb >> 16) & 0xFF, (trCfg->accent_rgb >> 8) & 0xFF, trCfg->accent_rgb & 0xFF);
        auto *tsBgWell = new UbiqueColorWell(trBgCol, false, trSharedBox);
        tsBgWell->setFixedHeight(32);
        tsBgWell->setToolTip("Основной цвет фона стингера / лучей");
        auto *tsAcLbl = new QLabel("Акцент / Лучи", trSharedBox);
        tsAcLbl->setProperty("role", "muted");
        auto *tsAcWell = new UbiqueColorWell(trAcCol, false, trSharedBox);
        tsAcWell->setFixedHeight(32);
        tsAcWell->setToolTip("Цвет загрузочной шкалы, лучей и свечения");
        tsColRow->addWidget(tsBgWell, 1);
        tsColRow->addWidget(tsAcLbl);
        tsColRow->addWidget(tsAcWell, 1);
        tsG->addWidget(tsColLbl, 0, 0);
        tsG->addLayout(tsColRow, 0, 1, 1, 2);

        auto *tsLogoLbl = new QLabel("Логотип (PNG)", trSharedBox);
        tsLogoLbl->setStyleSheet("font-weight: 500;");
        auto *tsLogoRow = new QHBoxLayout();
        tsLogoRow->setSpacing(6);
        QString curTrLogo = QString::fromUtf8(trCfg->logo_path);
        auto *tsLogoBtn = new QPushButton(curTrLogo.isEmpty() ? "🖼 Выбрать логотип PNG..." : ("🖼 " + QFileInfo(curTrLogo).fileName()), trSharedBox);
        tsLogoBtn->setProperty("role", "preset");
        tsLogoBtn->setFixedHeight(32);
        auto *tsLogoClr = new QPushButton("✕", trSharedBox);
        tsLogoClr->setProperty("role", "preset");
        tsLogoClr->setFixedSize(32, 32);
        tsLogoClr->setVisible(!curTrLogo.isEmpty());
        tsLogoRow->addWidget(tsLogoBtn, 1);
        tsLogoRow->addWidget(tsLogoClr);
        tsG->addWidget(tsLogoLbl, 1, 0);
        tsG->addLayout(tsLogoRow, 1, 1, 1, 2);

        auto *tsScLbl = new QLabel("Размер логотипа", trSharedBox);
        tsScLbl->setStyleSheet("font-weight: 500;");
        auto *tsScVal = new QLabel(QString("%1%").arg((int)std::round(trCfg->logo_scale * 100.0f)), trSharedBox);
        tsScVal->setProperty("role", "valBadge");
        tsScVal->setFixedWidth(74);
        tsScVal->setAlignment(Qt::AlignCenter);
        auto *tsScSl = new TickSlider(40, 160, [trCfg, tsScVal, saveTrCfg](int v) {
            trCfg->logo_scale = (float)v / 100.0f;
            tsScVal->setText(QString("%1%").arg(v));
            saveTrCfg();
        }, trSharedBox);
        tsScSl->setValue((int)std::round(trCfg->logo_scale * 100.0f), false);
        tsG->addWidget(tsScLbl, 2, 0);
        tsG->addWidget(tsScSl, 2, 1);
        tsG->addWidget(tsScVal, 2, 2);
        trLay->addWidget(trSharedBox);

        // Activate in OBS button + status
        auto *trActRow = new QHBoxLayout();
        trActRow->setSpacing(10);
        auto *trApplyBtn = new QPushButton("✨ Активировать «UBIQUE Transition» в OBS", trCard);
        trApplyBtn->setProperty("role", "accentCoral");
        trApplyBtn->setFixedHeight(36);
        auto *trStatusLbl = new QLabel("Добавь «UBIQUE Transition» в панели «Переходы сцен» OBS (кнопка +) или нажми кнопку слева.", trCard);
        trStatusLbl->setProperty("role", "muted");
        trStatusLbl->setWordWrap(true);
        trActRow->addWidget(trApplyBtn);
        trActRow->addWidget(trStatusLbl, 1);
        trLay->addLayout(trActRow);

        auto syncTrModePanels = [trCfg, trLoadBox, trWhipBox, trRaysBox, trSharedBox, trModeBtns]() {
            int m = trCfg->mode;
            for (int i = 0; i < 3; ++i) trModeBtns[i]->setChecked(i == m);
            trLoadBox->setVisible(m == 0);
            trWhipBox->setVisible(m == 1);
            trRaysBox->setVisible(m == 2);
            trSharedBox->setVisible(m != 1);
        };
        syncTrModePanels();

        for (int i = 0; i < 3; ++i) {
            connect(trModeBtns[i], &QPushButton::clicked, this, [i, trCfg, saveTrCfg, syncTrModePanels]() {
                trCfg->mode = i;
                saveTrCfg();
                syncTrModePanels();
            });
        }
        connect(tlBgCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [trCfg, saveTrCfg](int idx) {
            trCfg->sub_style = qBound(0, idx, 3);
            saveTrCfg();
        });
        connect(tlBarCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [trCfg, saveTrCfg](int idx) {
            trCfg->bar_style = qBound(0, idx, 2);
            saveTrCfg();
        });
        connect(twDirCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [trCfg, saveTrCfg](int idx) {
            trCfg->sub_style = qBound(0, idx, 3);
            saveTrCfg();
        });
        connect(tlImgBtn, &QPushButton::clicked, this, [this, trCfg, tlImgBtn, tlImgClr, tlBgCombo, saveTrCfg]() {
            QString fp = QFileDialog::getOpenFileName(this, "Фон стингера загрузки", QString(),
                                                      "Изображения (*.png *.jpg *.jpeg *.webp)");
            if (!fp.isEmpty()) {
                QByteArray u = fp.toUtf8();
                strncpy(trCfg->bg_path, u.constData(), sizeof(trCfg->bg_path) - 1);
                trCfg->bg_path[sizeof(trCfg->bg_path) - 1] = '\0';
                tlImgBtn->setText("🖼 " + QFileInfo(fp).fileName());
                tlImgClr->setVisible(true);
                trCfg->sub_style = 3;
                tlBgCombo->setCurrentIndex(3);
                saveTrCfg();
            }
        });
        connect(tlImgClr, &QPushButton::clicked, this, [trCfg, tlImgBtn, tlImgClr, saveTrCfg]() {
            trCfg->bg_path[0] = '\0';
            tlImgBtn->setText("🖼 Выбрать фон...");
            tlImgClr->setVisible(false);
            saveTrCfg();
        });
        connect(tsBgWell, &QPushButton::clicked, this, [this, trCfg, tsBgWell, saveTrCfg]() {
            QColor cur((trCfg->bg_rgb >> 16) & 0xFF, (trCfg->bg_rgb >> 8) & 0xFF, trCfg->bg_rgb & 0xFF);
            pickColorLive(cur, "Основной цвет перехода", false, [trCfg, tsBgWell, saveTrCfg](const QColor &c) {
                trCfg->bg_rgb = ((uint32_t)c.red() << 16) | ((uint32_t)c.green() << 8) | (uint32_t)c.blue();
                tsBgWell->setColor(c);
                saveTrCfg();
            });
        });
        connect(tsAcWell, &QPushButton::clicked, this, [this, trCfg, tsAcWell, saveTrCfg]() {
            QColor cur((trCfg->accent_rgb >> 16) & 0xFF, (trCfg->accent_rgb >> 8) & 0xFF, trCfg->accent_rgb & 0xFF);
            pickColorLive(cur, "Акцентный цвет перехода / лучей", false, [trCfg, tsAcWell, saveTrCfg](const QColor &c) {
                trCfg->accent_rgb = ((uint32_t)c.red() << 16) | ((uint32_t)c.green() << 8) | (uint32_t)c.blue();
                tsAcWell->setColor(c);
                saveTrCfg();
            });
        });
        connect(tsLogoBtn, &QPushButton::clicked, this, [this, trCfg, tsLogoBtn, tsLogoClr, saveTrCfg]() {
            QString fp = QFileDialog::getOpenFileName(this, "Логотип канала для перехода (PNG)", QString(),
                                                      "Изображения (*.png *.webp *.jpg *.jpeg)");
            if (!fp.isEmpty()) {
                QByteArray u = fp.toUtf8();
                strncpy(trCfg->logo_path, u.constData(), sizeof(trCfg->logo_path) - 1);
                trCfg->logo_path[sizeof(trCfg->logo_path) - 1] = '\0';
                tsLogoBtn->setText("🖼 " + QFileInfo(fp).fileName());
                tsLogoClr->setVisible(true);
                saveTrCfg();
            }
        });
        connect(tsLogoClr, &QPushButton::clicked, this, [trCfg, tsLogoBtn, tsLogoClr, saveTrCfg]() {
            trCfg->logo_path[0] = '\0';
            tsLogoBtn->setText("🖼 Выбрать логотип PNG...");
            tsLogoClr->setVisible(false);
            saveTrCfg();
        });
        connect(trApplyBtn, &QPushButton::clicked, this, [trCfg, trStatusLbl, saveTrCfg]() {
            saveTrCfg();
            struct obs_frontend_source_list trs = {};
            obs_frontend_get_transitions(&trs);
            obs_source_t *found = nullptr;
            for (size_t i = 0; i < trs.sources.num; ++i) {
                obs_source_t *s = trs.sources.array[i];
                const char *id = obs_source_get_id(s);
                if (id && strcmp(id, UBIQUE_TRANSITION_ID) == 0) {
                    found = s;
                    break;
                }
            }
            if (found) {
                obs_frontend_set_current_transition(found);
                obs_frontend_set_transition_duration(trCfg->duration_ms);
                trStatusLbl->setText(QString("✅ Активен «UBIQUE Transition» (%1 мс) — переключи сцену, чтобы проверить!").arg(trCfg->duration_ms));
            } else {
                trStatusLbl->setText("ℹ В панели «Переходы сцен» OBS нажми «+» → выбери «UBIQUE Transition», затем снова нажми эту кнопку.");
            }
            obs_frontend_source_list_free(&trs);
        });

        m_transitionsCard = trCard;

        lay->addStretch();
        return w;
    }

    // PAGE 6: MINI-GAMES & RETENTION WIDGETS (ESCAPE RINGS & CHAT RACE !шар)
    QWidget *buildGamesPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        auto toyCfg = std::make_shared<UbiqueScenes::ToyboxConfig>(UbiqueScenes::loadToyboxConfig());
        auto lastUserEditMs = std::make_shared<qint64>(0);

        // --- CARD 1: GAME SETTINGS (GAME SELECTOR, PATTERN/DVD TEXT, COLORS, SPEED, RINGS, VOLUME, ASMR, TEXT) ---
        QVBoxLayout *gLay = nullptr;
        auto *gameCard = makeBentoCard(w, QString(), QString(), &gLay);

        auto *gameHdr = new QHBoxLayout();
        auto *gameTitle = new QLabel("Залипалка", gameCard);
        gameTitle->setProperty("role", "cardTitle");
        auto *gameTypeSeg = new QFrame(gameCard);
        gameTypeSeg->setProperty("role", "segTrack");
        gameTypeSeg->setFixedHeight(30);
        auto *gameTypeLay = new QHBoxLayout(gameTypeSeg);
        gameTypeLay->setContentsMargins(3, 2, 3, 2);
        gameTypeLay->setSpacing(2);
        auto *gameTypeGrp = new QButtonGroup(gameCard);
        gameTypeGrp->setExclusive(true);
        auto *btnGameRings = new QPushButton("Побег из колец", gameTypeSeg);
        btnGameRings->setProperty("role", "segPill");
        btnGameRings->setCheckable(true);
        btnGameRings->setFixedHeight(24);
        auto *btnGameDvd = new QPushButton("DVD в угол", gameTypeSeg);
        btnGameDvd->setProperty("role", "segPill");
        btnGameDvd->setCheckable(true);
        btnGameDvd->setFixedHeight(24);
        gameTypeGrp->addButton(btnGameRings, 0);
        gameTypeGrp->addButton(btnGameDvd, 1);
        gameTypeLay->addWidget(btnGameRings);
        gameTypeLay->addWidget(btnGameDvd);
        (toyCfg->gameType == 1 ? btnGameDvd : btnGameRings)->setChecked(true);
        auto *gameSub = new QLabel("RETENTION • 60 FPS", gameCard);
        gameSub->setProperty("role", "cardSub");
        gameHdr->addWidget(gameTitle, 0, Qt::AlignVCenter);
        gameHdr->addSpacing(10);
        gameHdr->addWidget(gameTypeSeg, 0, Qt::AlignVCenter);
        gameHdr->addStretch();
        gameHdr->addWidget(gameSub, 0, Qt::AlignVCenter);
        gLay->addLayout(gameHdr);

        auto *gGrid = new QGridLayout();
        gGrid->setVerticalSpacing(8);
        gGrid->setHorizontalSpacing(10);
        gGrid->setColumnMinimumWidth(0, 118);
        gGrid->setColumnStretch(1, 1);

        // DVD custom logo text (visible when gameType == 1)
        auto *dvdTxtLbl = new QLabel("Текст логотипа", gameCard);
        dvdTxtLbl->setStyleSheet("font-weight: 500;");
        auto *dvdTxtEdit = new QLineEdit(toyCfg->dvdText, gameCard);
        dvdTxtEdit->setPlaceholderText("DVD, UBIQUE или твой ник...");
        dvdTxtEdit->setMaxLength(10);
        gGrid->addWidget(dvdTxtLbl, 0, 0);
        gGrid->addWidget(dvdTxtEdit, 0, 1, 1, 2);

        // Pattern selector (visible when gameType == 0)
        auto *patLbl = new QLabel("Паттерн", gameCard);
        patLbl->setStyleSheet("font-weight: 500;");
        auto *patCombo = new QComboBox(gameCard);
        patCombo->addItem("Спираль (Классика)", 0);
        patCombo->addItem("Вихрь (встречное вращение)", 1);
        patCombo->addItem("Маятник (качание)", 2);
        patCombo->addItem("Двойной выход (2 щели)", 3);
        patCombo->addItem("Пульсация (дыхание колец)", 4);
        patCombo->addItem("Случайный каждый раунд", 5);
        patCombo->setCurrentIndex(qBound(0, toyCfg->pattern, 5));
        gGrid->addWidget(patLbl, 1, 0);
        gGrid->addWidget(patCombo, 1, 1, 1, 2);

        // Ball Color picker (visible when gameType == 0)
        auto *ballColLbl = new QLabel("Цвет шарика", gameCard);
        ballColLbl->setStyleSheet("font-weight: 500;");
        auto *ballColWell = new UbiqueColorWell(QColor(toyCfg->ballColorHex), false, gameCard);
        ballColWell->setFixedHeight(32);
        gGrid->addWidget(ballColLbl, 2, 0);
        gGrid->addWidget(ballColWell, 2, 1, 1, 2);

        // Ring Gradient / DVD Palette pickers
        auto *ringGradLbl = new QLabel("Градиент колец", gameCard);
        ringGradLbl->setStyleSheet("font-weight: 500;");
        auto *ringGradBox = new QHBoxLayout();
        ringGradBox->setSpacing(8);
        auto *ringCol1Well = new UbiqueColorWell(QColor(toyCfg->ringColor1Hex), false, gameCard);
        ringCol1Well->setFixedHeight(32);
        ringCol1Well->setToolTip("Внутренние кольца / Основной цвет");
        auto *ringArrow = new QLabel("→", gameCard);
        ringArrow->setProperty("role", "muted");
        ringArrow->setAlignment(Qt::AlignCenter);
        ringArrow->setFixedWidth(16);
        auto *ringCol2Well = new UbiqueColorWell(QColor(toyCfg->ringColor2Hex), false, gameCard);
        ringCol2Well->setFixedHeight(32);
        ringCol2Well->setToolTip("Внешние кольца / Второй цвет");
        ringGradBox->addWidget(ringCol1Well, 1);
        ringGradBox->addWidget(ringArrow);
        ringGradBox->addWidget(ringCol2Well, 1);
        gGrid->addWidget(ringGradLbl, 3, 0);
        gGrid->addLayout(ringGradBox, 3, 1, 1, 2);

        // Speed TickSlider (0.4x .. 2.5x)
        auto *spdLbl = new QLabel("Скорость", gameCard);
        spdLbl->setStyleSheet("font-weight: 500;");
        auto *spdVal = new QLabel(QString::number(toyCfg->ballSpeed, 'f', 2) + "×", gameCard);
        spdVal->setProperty("role", "valBadge");
        spdVal->setFixedWidth(64);
        spdVal->setAlignment(Qt::AlignCenter);
        auto *spdSl = new TickSlider(40, 250, [toyCfg, spdVal](int v) {
            toyCfg->ballSpeed = (double)v / 100.0;
            spdVal->setText(QString::number(toyCfg->ballSpeed, 'f', 2) + "×");
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        }, gameCard);
        spdSl->setValue((int)std::round(toyCfg->ballSpeed * 100.0), false);
        gGrid->addWidget(spdLbl, 4, 0);
        gGrid->addWidget(spdSl, 4, 1);
        gGrid->addWidget(spdVal, 4, 2);

        // Rings & Volume TickSliders
        auto addGameIntSlider = [&](QGridLayout *gr, int row, const QString &lbl, int minV, int maxV, int initV,
                                    const QString &suf, std::function<void(int)> onVal,
                                    QLabel **valOut = nullptr, QLabel **lblOut = nullptr) -> TickSlider * {
            auto *l = new QLabel(lbl, gameCard);
            l->setStyleSheet("font-weight: 500;");
            auto *v = new QLabel(QString::number(initV) + suf, gameCard);
            v->setProperty("role", "valBadge");
            v->setFixedWidth(64);
            v->setAlignment(Qt::AlignCenter);
            auto *sl = new TickSlider(minV, maxV, [v, suf, onVal](int nv) {
                v->setText(QString::number(nv) + suf);
                onVal(nv);
            }, gameCard);
            sl->setValue(initV, false);
            gr->addWidget(l, row, 0);
            gr->addWidget(sl, row, 1);
            gr->addWidget(v, row, 2);
            if (valOut) *valOut = v;
            if (lblOut) *lblOut = l;
            return sl;
        };

        QLabel *ringsValLbl = nullptr;
        QLabel *ringsRowLbl = nullptr;
        auto *ringsSl = addGameIntSlider(gGrid, 5, "Колец", 10, 36, toyCfg->ringCount, "", [toyCfg](int v) {
            toyCfg->ringCount = v;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        }, &ringsValLbl, &ringsRowLbl);
        addGameIntSlider(gGrid, 6, "Громкость звука", 0, 100, toyCfg->soundVolumePct, "%", [toyCfg](int v) {
            toyCfg->soundVolumePct = v;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        gLay->addLayout(gGrid);

        auto syncGameTypeUi = [dvdTxtLbl, dvdTxtEdit, patLbl, patCombo, ballColLbl, ballColWell,
                               ringGradLbl, ringsRowLbl, ringsSl, ringsValLbl](int gt) {
            bool isDvd = (gt == 1);
            dvdTxtLbl->setVisible(isDvd);
            dvdTxtEdit->setVisible(isDvd);
            patLbl->setVisible(!isDvd);
            patCombo->setVisible(!isDvd);
            ballColLbl->setVisible(!isDvd);
            ballColWell->setVisible(!isDvd);
            if (ringsRowLbl) ringsRowLbl->setVisible(!isDvd);
            if (ringsSl) ringsSl->setVisible(!isDvd);
            if (ringsValLbl) ringsValLbl->setVisible(!isDvd);
            ringGradLbl->setText(isDvd ? "Цвета DVD" : "Градиент колец");
        };
        syncGameTypeUi(toyCfg->gameType);

        // DVD 16:9 Presets row (visible when gameType == 1)
        auto *dvdPresetsWrap = new QWidget(gameCard);
        auto *dvdPrRow = new QHBoxLayout(dvdPresetsWrap);
        dvdPrRow->setContentsMargins(0, 2, 0, 2);
        dvdPrRow->setSpacing(6);
        auto *dvdPrLbl = new QLabel("Пресеты DVD", dvdPresetsWrap);
        dvdPrLbl->setProperty("role", "muted");
        dvdPrLbl->setFixedWidth(118);
        dvdPrRow->addWidget(dvdPrLbl);
        auto *btnDvdFull   = new QPushButton("🖥 Весь экран (16:9)", dvdPresetsWrap);
        auto *btnDvdCorner = new QPushButton("🪟 Угловой 16:9", dvdPresetsWrap);
        auto *btnDvdNeon   = new QPushButton("⚡ Быстрый неон", dvdPresetsWrap);
        auto *btnDvdChill  = new QPushButton("🌙 Чилл", dvdPresetsWrap);
        for (auto *b : {btnDvdFull, btnDvdCorner, btnDvdNeon, btnDvdChill}) {
            b->setProperty("role", "preset");
            b->setFixedHeight(28);
            dvdPrRow->addWidget(b, 1);
        }
        gLay->addWidget(dvdPresetsWrap);

        // Switches (Creamy Keyboard ASMR, Monitor Local, Backdrop Card, Show/Hide ALL Text)
        auto *swGrid = new QGridLayout();
        swGrid->setVerticalSpacing(8);
        swGrid->setHorizontalSpacing(16);
        auto *toySndSw = new UbiqueSwitch("Кремовый ASMR (звук клавиш)", gameCard);
        toySndSw->setChecked(toyCfg->soundEnabled);
        auto *toyMonSw = new UbiqueSwitch("Слышать у себя в наушниках", gameCard);
        toyMonSw->setChecked(toyCfg->monitorLocal);
        toyMonSw->setToolTip("Выкл — шарик слышно ТОЛЬКО на стриме (скрыто от стримера). Вкл — слышно и на стриме, и в наушниках.");
        auto *toyBgSw = new UbiqueSwitch("Подложка под виджет", gameCard);
        toyBgSw->setChecked(toyCfg->showBgCard);
        auto *toyTextSw = new UbiqueSwitch("Показывать текст", gameCard);
        toyTextSw->setChecked(toyCfg->showText);
        swGrid->addWidget(toySndSw, 0, 0);
        swGrid->addWidget(toyMonSw, 0, 1);
        swGrid->addWidget(toyBgSw,  1, 0);
        swGrid->addWidget(toyTextSw, 1, 1);
        gLay->addLayout(swGrid);

        // Custom Backdrop Settings Grid (visible when showBgCard is ON)
        auto *bgCfgWrap = new QWidget(gameCard);
        auto *bgGrid = new QGridLayout(bgCfgWrap);
        bgGrid->setContentsMargins(0, 4, 0, 2);
        bgGrid->setVerticalSpacing(7);
        bgGrid->setHorizontalSpacing(10);
        bgGrid->setColumnMinimumWidth(0, 118);
        bgGrid->setColumnStretch(1, 1);

        auto *bgColLbl = new QLabel("Цвет подложки", bgCfgWrap);
        bgColLbl->setStyleSheet("font-weight: 500;");
        auto *bgColWell = new UbiqueColorWell(QColor(toyCfg->bgCardColorHex), false, bgCfgWrap);
        bgColWell->setFixedHeight(30);
        bgGrid->addWidget(bgColLbl, 0, 0);
        bgGrid->addWidget(bgColWell, 0, 1, 1, 2);

        addGameIntSlider(bgGrid, 1, "Непрозрачность", 10, 100, toyCfg->bgCardOpacityPct, "%", [toyCfg](int v) {
            toyCfg->bgCardOpacityPct = v;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        addGameIntSlider(bgGrid, 2, "Отступ подложки", 0, 36, toyCfg->bgCardPaddingPx, " px", [toyCfg](int v) {
            toyCfg->bgCardPaddingPx = v;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        addGameIntSlider(bgGrid, 3, "Скругление углов", 0, 60, toyCfg->bgCardRadiusPx, " px", [toyCfg](int v) {
            toyCfg->bgCardRadiusPx = v;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        bgCfgWrap->setVisible(toyCfg->showBgCard);
        gLay->addWidget(bgCfgWrap);

        // --- UNIFIED SECTION DIVIDER: OBS SCENE PLACEMENT & LIVE SYNC INSIDE SAME CARD ---
        auto *toyDiv = new QFrame(gameCard);
        toyDiv->setFixedHeight(1);
        toyDiv->setStyleSheet("background-color: rgba(148, 163, 184, 0.22); margin: 4px 0;");
        gLay->addWidget(toyDiv);

        auto *placeSubHdr = new QHBoxLayout();
        auto *placeSubTitle = new QLabel("Расположение на сцене OBS", gameCard);
        placeSubTitle->setStyleSheet("font-weight: 700; font-size: 12px;");
        auto *placeSubTag = new QLabel("LIVE SYNC", gameCard);
        placeSubTag->setProperty("role", "cardSub");
        placeSubHdr->addWidget(placeSubTitle);
        placeSubHdr->addStretch();
        placeSubHdr->addWidget(placeSubTag);
        gLay->addLayout(placeSubHdr);

        QVBoxLayout *pLay = gLay;
        QFrame *placeCard = gameCard;

        auto *toyScRow = new QHBoxLayout();
        toyScRow->setSpacing(8);
        auto *toyScLbl = new QLabel("Сцена OBS", placeCard);
        toyScLbl->setProperty("role", "muted");
        toyScLbl->setFixedWidth(118);
        auto *toyScCombo = new QComboBox(placeCard);
        toyScCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        toyScCombo->setMinimumContentsLength(12);
        auto populateToyScenes = [toyScCombo, toyCfg]() {
            QString cur = toyScCombo->count() > 0 ? toyScCombo->currentText() : toyCfg->targetScene;
            toyScCombo->clear();
            QStringList scs = UbiqueScenes::listObsScenes();
            for (const QString &sn : scs) toyScCombo->addItem(sn);
            int idx = toyScCombo->findText(cur);
            if (idx >= 0) toyScCombo->setCurrentIndex(idx);
            else if (toyScCombo->count() > 0) toyScCombo->setCurrentIndex(0);
        };
        populateToyScenes();
        auto *btnToyRefSc = new QPushButton("↻", placeCard);
        btnToyRefSc->setProperty("role", "preset");
        btnToyRefSc->setFixedWidth(32);
        btnToyRefSc->setToolTip("Обновить список сцен OBS");
        connect(btnToyRefSc, &QPushButton::clicked, this, populateToyScenes);
        toyScRow->addWidget(toyScLbl);
        toyScRow->addWidget(toyScCombo, 1);
        toyScRow->addWidget(btnToyRefSc);
        pLay->addLayout(toyScRow);

        auto *toyPosRow = new QHBoxLayout();
        toyPosRow->setSpacing(8);
        auto *toyPosLbl = new QLabel("Быстрая позиция", placeCard);
        toyPosLbl->setProperty("role", "muted");
        toyPosLbl->setFixedWidth(118);
        toyPosRow->addWidget(toyPosLbl);
        auto *toyPosBtns = new QHBoxLayout();
        toyPosBtns->setSpacing(6);
        struct ToyPresetPos { const char *lbl; int x; int y; };
        const ToyPresetPos toyPosPresets[5] = {
            {"↖ Лево-Верх",  3,  4},
            {"↗ Право-Верх", 97, 4},
            {"↙ Лево-Низ",   3,  96},
            {"↘ Право-Низ",  97, 96},
            {"⌖ Центр",      50, 50}
        };

        auto *pGrid = new QGridLayout();
        pGrid->setVerticalSpacing(7);
        pGrid->setHorizontalSpacing(10);
        pGrid->setColumnMinimumWidth(0, 118);
        pGrid->setColumnStretch(1, 1);

        auto *toyStatusLbl = new QLabel(
            "Если подвинешь или растянешь «[UBIQUE] Залипалка» мышкой прямо в OBS — ползунки ниже обновятся автоматически.",
            placeCard);
        toyStatusLbl->setProperty("role", "muted");
        toyStatusLbl->setWordWrap(true);

        auto applyToyToScene = [toyCfg, toyScCombo, toyStatusLbl, lastUserEditMs]() {
            *lastUserEditMs = QDateTime::currentMSecsSinceEpoch();
            toyCfg->targetScene = toyScCombo->currentText();
            QString msg;
            bool ok = UbiqueScenes::addOrUpdateToyboxInScene(*toyCfg, msg);
            toyStatusLbl->setText((ok ? "✅ " : "⚠ ") + msg);
        };

        QLabel *toySzVal = nullptr, *toyXVal = nullptr, *toyYVal = nullptr;
        auto *toySzSl = addGameIntSlider(pGrid, 0, "Размер", 14, 100, toyCfg->sizePct, "%", [toyCfg, applyToyToScene](int v) {
            toyCfg->sizePct = v;
            applyToyToScene();
        }, &toySzVal);
        auto *toyXSl = addGameIntSlider(pGrid, 1, "Позиция X", 0, 100, toyCfg->posXPct, "%", [toyCfg, applyToyToScene](int v) {
            toyCfg->posXPct = v;
            applyToyToScene();
        }, &toyXVal);
        auto *toyYSl = addGameIntSlider(pGrid, 2, "Позиция Y", 0, 100, toyCfg->posYPct, "%", [toyCfg, applyToyToScene](int v) {
            toyCfg->posYPct = v;
            applyToyToScene();
        }, &toyYVal);

        for (int i = 0; i < 5; i++) {
            auto *pb = new QPushButton(toyPosPresets[i].lbl, placeCard);
            pb->setProperty("role", "preset");
            toyPosBtns->addWidget(pb, 1);
            int px = toyPosPresets[i].x;
            int py = toyPosPresets[i].y;
            connect(pb, &QPushButton::clicked, this, [toyCfg, toyXSl, toyYSl, toyXVal, toyYVal, px, py, applyToyToScene]() {
                toyCfg->posXPct = px;
                toyCfg->posYPct = py;
                toyXSl->setValue(px, false);
                toyYSl->setValue(py, false);
                if (toyXVal) toyXVal->setText(QString("%1%").arg(px));
                if (toyYVal) toyYVal->setText(QString("%1%").arg(py));
                applyToyToScene();
            });
        }
        toyPosRow->addLayout(toyPosBtns, 1);
        pLay->addLayout(toyPosRow);
        pLay->addLayout(pGrid);

        auto *toyActRow = new QHBoxLayout();
        toyActRow->setSpacing(10);
        auto *btnToyAdd = new QPushButton("✨ Добавить / Обновить на сцене", placeCard);
        btnToyAdd->setProperty("role", "accentCoral");
        btnToyAdd->setFixedHeight(36);
        auto *btnToyRem = new QPushButton("Убрать со сцены", placeCard);
        btnToyRem->setProperty("role", "preset");
        btnToyRem->setFixedHeight(36);
        toyActRow->addWidget(btnToyAdd, 2);
        toyActRow->addWidget(btnToyRem, 1);
        pLay->addLayout(toyActRow);
        pLay->addWidget(toyStatusLbl);

        lay->addWidget(gameCard);

        dvdPresetsWrap->setVisible(toyCfg->gameType == 1);

        auto applyDvdPreset = [toyCfg, spdSl, spdVal, toySzSl, toySzVal, toyXSl, toyXVal, toyYSl, toyYVal,
                               toyBgSw, bgCfgWrap, ringCol1Well, ringCol2Well, applyToyToScene](
                               int sz, int px, int py, bool bgOn, double spd, const QString &c1, const QString &c2) {
            toyCfg->gameType = 1;
            toyCfg->sizePct = sz;
            toyCfg->posXPct = px;
            toyCfg->posYPct = py;
            toyCfg->showBgCard = bgOn;
            toyCfg->ballSpeed = spd;
            if (!c1.isEmpty()) { toyCfg->ringColor1Hex = c1; ringCol1Well->setColor(QColor(c1)); }
            if (!c2.isEmpty()) { toyCfg->ringColor2Hex = c2; ringCol2Well->setColor(QColor(c2)); }
            toySzSl->setValue(sz, false); if (toySzVal) toySzVal->setText(QString("%1%").arg(sz));
            toyXSl->setValue(px, false);  if (toyXVal)  toyXVal->setText(QString("%1%").arg(px));
            toyYSl->setValue(py, false);  if (toyYVal)  toyYVal->setText(QString("%1%").arg(py));
            spdSl->setValue((int)std::round(spd * 100.0), false);
            spdVal->setText(QString::number(spd, 'f', 2) + "×");
            toyBgSw->setChecked(bgOn);
            bgCfgWrap->setVisible(bgOn);
            applyToyToScene();
        };

        connect(btnDvdFull, &QPushButton::clicked, this, [applyDvdPreset]() {
            applyDvdPreset(100, 50, 50, false, 1.0, "", "");
        });
        connect(btnDvdCorner, &QPushButton::clicked, this, [applyDvdPreset]() {
            applyDvdPreset(32, 97, 96, true, 1.0, "", "");
        });
        connect(btnDvdNeon, &QPushButton::clicked, this, [applyDvdPreset]() {
            applyDvdPreset(100, 50, 50, false, 1.7, "#F43F5E", "#22D3EE");
        });
        connect(btnDvdChill, &QPushButton::clicked, this, [applyDvdPreset]() {
            applyDvdPreset(100, 50, 50, false, 0.75, "#A78BFA", "#38BDF8");
        });
        connect(bgColWell, &QPushButton::clicked, this, [this, toyCfg, bgColWell]() {
            pickColorLive(QColor(toyCfg->bgCardColorHex), "Цвет подложки залипалки", false,
                          [toyCfg, bgColWell](const QColor &c) {
                              toyCfg->bgCardColorHex = c.name().toUpper();
                              bgColWell->setColor(c);
                              UbiqueScenes::saveToyboxConfig(*toyCfg);
                          });
        });

        // Live sync FROM OBS scene -> UI sliders when user drags/resizes source with mouse
        m_syncToyboxFromObs = [toyCfg, toyScCombo, toySzSl, toySzVal, toyXSl, toyXVal, toyYSl, toyYVal, lastUserEditMs]() {
            if (QDateTime::currentMSecsSinceEpoch() - *lastUserEditMs < 450) return;
            int sz = 0, px = 0, py = 0;
            if (UbiqueScenes::readToyboxTransformFromScene(toyScCombo->currentText(), sz, px, py)) {
                bool changed = (sz != toyCfg->sizePct || px != toyCfg->posXPct || py != toyCfg->posYPct);
                if (changed) {
                    toyCfg->sizePct = sz;
                    toyCfg->posXPct = px;
                    toyCfg->posYPct = py;
                    toySzSl->setValue(sz, false);
                    toyXSl->setValue(px, false);
                    toyYSl->setValue(py, false);
                    if (toySzVal) toySzVal->setText(QString("%1%").arg(sz));
                    if (toyXVal)  toyXVal->setText(QString("%1%").arg(px));
                    if (toyYVal)  toyYVal->setText(QString("%1%").arg(py));
                    UbiqueScenes::saveToyboxConfig(*toyCfg);
                }
            }
        };

        connect(gameTypeGrp, &QButtonGroup::idClicked, this, [toyCfg, syncGameTypeUi, dvdPresetsWrap, applyToyToScene](int id) {
            toyCfg->gameType = id;
            syncGameTypeUi(id);
            dvdPresetsWrap->setVisible(id == 1);
            // Preserve user's position, size, backdrop and all custom settings when switching games
            UbiqueScenes::saveToyboxConfig(*toyCfg);
            applyToyToScene();
        });
        connect(dvdTxtEdit, &QLineEdit::textChanged, this, [toyCfg](const QString &t) {
            toyCfg->dvdText = t.trimmed().isEmpty() ? "DVD" : t.trimmed();
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(patCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [toyCfg](int idx) {
            toyCfg->pattern = qBound(0, idx, 5);
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(ballColWell, &QPushButton::clicked, this, [this, toyCfg, ballColWell]() {
            pickColorLive(QColor(toyCfg->ballColorHex), "Выбор цвета шарика", false,
                          [toyCfg, ballColWell](const QColor &chosen) {
                              toyCfg->ballColorHex = chosen.name().toUpper();
                              ballColWell->setColor(chosen);
                              UbiqueScenes::saveToyboxConfig(*toyCfg);
                          });
        });
        connect(ringCol1Well, &QPushButton::clicked, this, [this, toyCfg, ringCol1Well]() {
            pickColorLive(QColor(toyCfg->ringColor1Hex), "Цвет внутренних колец", false,
                          [toyCfg, ringCol1Well](const QColor &chosen) {
                              toyCfg->ringColor1Hex = chosen.name().toUpper();
                              ringCol1Well->setColor(chosen);
                              UbiqueScenes::saveToyboxConfig(*toyCfg);
                          });
        });
        connect(ringCol2Well, &QPushButton::clicked, this, [this, toyCfg, ringCol2Well]() {
            pickColorLive(QColor(toyCfg->ringColor2Hex), "Цвет внешних колец", false,
                          [toyCfg, ringCol2Well](const QColor &chosen) {
                              toyCfg->ringColor2Hex = chosen.name().toUpper();
                              ringCol2Well->setColor(chosen);
                              UbiqueScenes::saveToyboxConfig(*toyCfg);
                          });
        });
        connect(toySndSw, &QAbstractButton::toggled, this, [toyCfg](bool on) {
            toyCfg->soundEnabled = on;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(toyMonSw, &QAbstractButton::toggled, this, [toyCfg](bool on) {
            toyCfg->monitorLocal = on;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(toyBgSw, &QAbstractButton::toggled, this, [toyCfg, bgCfgWrap](bool on) {
            toyCfg->showBgCard = on;
            bgCfgWrap->setVisible(on);
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(toyTextSw, &QAbstractButton::toggled, this, [toyCfg](bool on) {
            toyCfg->showText = on;
            UbiqueScenes::saveToyboxConfig(*toyCfg);
        });
        connect(btnToyAdd, &QPushButton::clicked, this, [applyToyToScene]() { applyToyToScene(); });
        connect(btnToyRem, &QPushButton::clicked, this, [toyScCombo, toyStatusLbl]() {
            QString msg;
            bool ok = UbiqueScenes::removeToyboxFromScene(toyScCombo->currentText(), msg);
            toyStatusLbl->setText((ok ? "✅ " : "⚠ ") + msg);
        });

        // --- CARD 3: PIXEL-ART FISHING SCENE ---
        QVBoxLayout *fLay = nullptr;
        auto *fishCard = makeBentoCard(w, "Сцена: Рыбалка", "CHAT GAME • 16-BIT", &fLay);
        auto fishCfg = std::make_shared<UbiqueFishing::FishingConfig>(UbiqueFishing::loadConfig());

        auto *fishDesc = new QLabel(
            "Отдельная 1920×1080 пиксель-арт сцена: слева окно рыбалки с 19 кастомными PNG-уловами и мемами, "
            "справа сверху Twitch-чат, справа внизу — твоя вебкамера. Команда !рыбалка работает ТОЛЬКО пока активна эта сцена!",
            fishCard);
        fishDesc->setProperty("role", "muted");
        fishDesc->setWordWrap(true);
        fLay->addWidget(fishDesc);

        auto *fGrid = new QGridLayout();
        fGrid->setVerticalSpacing(8);
        fGrid->setHorizontalSpacing(10);
        fGrid->setColumnMinimumWidth(0, 118);
        fGrid->setColumnStretch(1, 1);

        auto *fScLbl = new QLabel("Имя сцены OBS", fishCard);
        fScLbl->setStyleSheet("font-weight: 500;");
        auto *fScEdit = new QLineEdit(fishCfg->sceneName, fishCard);
        fScEdit->setPlaceholderText("[UBIQUE] Рыбалка");
        fGrid->addWidget(fScLbl, 0, 0);
        fGrid->addWidget(fScEdit, 0, 1, 1, 2);

        auto *fChLbl = new QLabel("Канал Twitch", fishCard);
        fChLbl->setStyleSheet("font-weight: 500;");
        auto *fChEdit = new QLineEdit(fishCfg->twitchChannel, fishCard);
        fChEdit->setPlaceholderText("Авто (из HUD / Сцен) или впиши ник канала");
        fGrid->addWidget(fChLbl, 1, 0);
        fGrid->addWidget(fChEdit, 1, 1, 1, 2);

        auto *fCamLbl = new QLabel("Вебка (право-низ)", fishCard);
        fCamLbl->setStyleSheet("font-weight: 500;");
        auto *fCamCombo = new QComboBox(fishCard);
        fCamCombo->addItem("Авто (найти существующую камеру)", "");
        const auto fishCams = UbiqueScenes::listCameraOptions();
        int fCamIdx = 0;
        for (const auto &opt : fishCams) {
            if (opt.kind == "existing" && !opt.value.isEmpty()) {
                fCamCombo->addItem(opt.label, opt.value);
                if (opt.value == fishCfg->camSourceName) fCamIdx = fCamCombo->count() - 1;
            }
        }
        fCamCombo->setCurrentIndex(fCamIdx);
        fGrid->addWidget(fCamLbl, 2, 0);
        fGrid->addWidget(fCamCombo, 2, 1, 1, 2);

        // Webcam background (color or custom image behind webcam)
        auto *fCamBgLbl = new QLabel("Фон вебки", fishCard);
        fCamBgLbl->setStyleSheet("font-weight: 500;");
        auto *fCamBgRow = new QHBoxLayout();
        fCamBgRow->setSpacing(6);
        auto *fCamBgWell = new UbiqueColorWell(QColor(fishCfg->camBgColorHex), false, fishCard);
        fCamBgWell->setFixedHeight(32);
        fCamBgWell->setToolTip("Цвет фона за вебкой");
        auto *fCamBgImgBtn = new QPushButton(
            fishCfg->camBgImagePath.isEmpty() ? "🖼 Картинка..." : ("🖼 " + QFileInfo(fishCfg->camBgImagePath).fileName()),
            fishCard);
        fCamBgImgBtn->setProperty("role", "preset");
        fCamBgImgBtn->setFixedHeight(32);
        auto *fCamBgClrBtn = new QPushButton("✕", fishCard);
        fCamBgClrBtn->setProperty("role", "preset");
        fCamBgClrBtn->setFixedSize(32, 32);
        fCamBgClrBtn->setToolTip("Убрать картинку (использовать цвет)");
        fCamBgClrBtn->setVisible(!fishCfg->camBgImagePath.isEmpty());
        fCamBgRow->addWidget(fCamBgWell, 1);
        fCamBgRow->addWidget(fCamBgImgBtn, 1);
        fCamBgRow->addWidget(fCamBgClrBtn);
        fGrid->addWidget(fCamBgLbl, 3, 0);
        fGrid->addLayout(fCamBgRow, 3, 1, 1, 2);

        // Webcam background image Zoom & Pan (live crop inside rounded frame)
        auto *fCamZoomLbl = new QLabel("Масштаб веб-фона", fishCard);
        fCamZoomLbl->setStyleSheet("font-weight: 500;");
        auto *fCamZoomVal = new QLabel(QString::number(fishCfg->camBgZoom, 'f', 2) + "×", fishCard);
        fCamZoomVal->setProperty("role", "valBadge");
        fCamZoomVal->setFixedWidth(64);
        fCamZoomVal->setAlignment(Qt::AlignCenter);
        auto *fCamZoomSl = new TickSlider(100, 300, [fishCfg, fCamZoomVal](int v) {
            fishCfg->camBgZoom = (double)v / 100.0;
            fCamZoomVal->setText(QString::number(fishCfg->camBgZoom, 'f', 2) + "×");
            UbiqueFishing::saveConfig(*fishCfg);
        }, fishCard);
        fCamZoomSl->setValue((int)std::round(fishCfg->camBgZoom * 100.0), false);
        fGrid->addWidget(fCamZoomLbl, 4, 0);
        fGrid->addWidget(fCamZoomSl, 4, 1);
        fGrid->addWidget(fCamZoomVal, 4, 2);

        addGameIntSlider(fGrid, 5, "Сдвиг веб-фона X", -100, 100, fishCfg->camBgPosX, "%", [fishCfg](int v) {
            fishCfg->camBgPosX = v;
            UbiqueFishing::saveConfig(*fishCfg);
        });
        addGameIntSlider(fGrid, 6, "Сдвиг веб-фона Y", -100, 100, fishCfg->camBgPosY, "%", [fishCfg](int v) {
            fishCfg->camBgPosY = v;
            UbiqueFishing::saveConfig(*fishCfg);
        });

        // Scene outer background & border/accent color pickers
        auto *fThemeLbl = new QLabel("Фон сцены", fishCard);
        fThemeLbl->setStyleSheet("font-weight: 500;");
        auto *fThemeRow = new QHBoxLayout();
        fThemeRow->setSpacing(8);
        auto *fBgWell = new UbiqueColorWell(QColor(fishCfg->sceneBgHex), false, fishCard);
        fBgWell->setFixedHeight(32);
        fBgWell->setToolTip("Основной цвет подложки/фона сцены");
        auto *fAccLbl = new QLabel("Цвет рамок", fishCard);
        fAccLbl->setProperty("role", "muted");
        auto *fAccWell = new UbiqueColorWell(QColor(fishCfg->accentHex), false, fishCard);
        fAccWell->setFixedHeight(32);
        fAccWell->setToolTip("Цвет рамок окон, заголовков и акцентов");
        fThemeRow->addWidget(fBgWell, 1);
        fThemeRow->addWidget(fAccLbl);
        fThemeRow->addWidget(fAccWell, 1);
        fGrid->addWidget(fThemeLbl, 7, 0);
        fGrid->addLayout(fThemeRow, 7, 1, 1, 2);

        // Panel backdrop color & Font selector grouped right under Scene Colors!
        auto *fPanelBgLbl = new QLabel("Подложка панелей", fishCard);
        fPanelBgLbl->setStyleSheet("font-weight: 500;");
        auto *fPanelBgWell = new UbiqueColorWell(QColor(fishCfg->panelBgHex), false, fishCard);
        fPanelBgWell->setFixedHeight(32);
        fPanelBgWell->setToolTip("Цвет подложки верхней шапки, нижней панели топа и чата");
        fGrid->addWidget(fPanelBgLbl, 8, 0);
        fGrid->addWidget(fPanelBgWell, 8, 1, 1, 2);

        auto *fFontLbl = new QLabel("Шрифт панелей", fishCard);
        fFontLbl->setStyleSheet("font-weight: 500;");
        auto *fFontCombo = new QComboBox(fishCard);
        fFontCombo->addItem("Inter (Современный)", "");
        fFontCombo->addItem("Unbounded (Футуристичный)", "UbiqueUnbounded");
        fFontCombo->addItem("Russo One (Киберспорт)", "UbiqueRussoOne");
        fFontCombo->addItem("Balsamiq Sans (Мультяшный)", "UbiqueBalsamiq");
        fFontCombo->addItem("Dela Gothic One (Брутализм)", "UbiqueDelaGothic");
        int fFi = fFontCombo->findData(fishCfg->fontFamily);
        fFontCombo->setCurrentIndex(fFi >= 0 ? fFi : 0);
        fGrid->addWidget(fFontLbl, 9, 0);
        fGrid->addWidget(fFontCombo, 9, 1, 1, 2);

        // Animated fish pattern speed (0.2x .. 3.0x) & opacity (0% .. 60%)
        auto *fPatSpdLbl = new QLabel("Скорость фона", fishCard);
        fPatSpdLbl->setStyleSheet("font-weight: 500;");
        auto *fPatSpdVal = new QLabel(QString::number(fishCfg->bgPatternSpeed, 'f', 1) + "×", fishCard);
        fPatSpdVal->setProperty("role", "valBadge");
        fPatSpdVal->setFixedWidth(64);
        fPatSpdVal->setAlignment(Qt::AlignCenter);
        auto *fPatSpdSl = new TickSlider(20, 300, [fishCfg, fPatSpdVal](int v) {
            fishCfg->bgPatternSpeed = (double)v / 100.0;
            fPatSpdVal->setText(QString::number(fishCfg->bgPatternSpeed, 'f', 1) + "×");
            UbiqueFishing::saveConfig(*fishCfg);
        }, fishCard);
        fPatSpdSl->setValue((int)std::round(fishCfg->bgPatternSpeed * 100.0), false);
        fGrid->addWidget(fPatSpdLbl, 10, 0);
        fGrid->addWidget(fPatSpdSl, 10, 1);
        fGrid->addWidget(fPatSpdVal, 10, 2);

        addGameIntSlider(fGrid, 11, "Прозрачность фона", 0, 60, fishCfg->bgPatternOpacityPct, "%", [fishCfg](int v) {
            fishCfg->bgPatternOpacityPct = v;
            UbiqueFishing::saveConfig(*fishCfg);
        });
        addGameIntSlider(fGrid, 12, "Кулдаун", 5, 180, fishCfg->cooldownSec, " с", [fishCfg](int v) {
            fishCfg->cooldownSec = v;
            UbiqueFishing::saveConfig(*fishCfg);
        });
        addGameIntSlider(fGrid, 13, "Громкость звуков", 0, 100, fishCfg->soundVolumePct, "%", [fishCfg](int v) {
            fishCfg->soundVolumePct = v;
            UbiqueFishing::saveConfig(*fishCfg);
        });

        connect(fPanelBgWell, &QPushButton::clicked, this, [fishCfg, fPanelBgWell]() {
            pickColorLive(QColor(fishCfg->panelBgHex), "Подложка панелей (Рыбалка)", false,
                          [fishCfg, fPanelBgWell](const QColor &c) {
                              fishCfg->panelBgHex = c.name().toUpper();
                              fPanelBgWell->setColor(c);
                              UbiqueFishing::saveConfig(*fishCfg);
                          });
        });
        connect(fFontCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [fishCfg, fFontCombo](int idx) {
                    fishCfg->fontFamily = fFontCombo->itemData(idx).toString();
                    UbiqueFishing::saveConfig(*fishCfg);
                });

        fLay->addLayout(fGrid);

        auto *fSwGrid = new QGridLayout();
        fSwGrid->setVerticalSpacing(8);
        fSwGrid->setHorizontalSpacing(16);
        auto *fSndSw = new UbiqueSwitch("Звуки рыбалки (всплеск, клёв)", fishCard);
        fSndSw->setChecked(fishCfg->soundEnabled);
        auto *fMonSw = new UbiqueSwitch("Слышать в своих наушниках", fishCard);
        fMonSw->setChecked(fishCfg->monitorLocal);
        auto *fPatSw = new UbiqueSwitch("Анимированный фон (рыбки)", fishCard);
        fPatSw->setChecked(fishCfg->bgPatternEnabled);
        fSwGrid->addWidget(fSndSw, 0, 0);
        fSwGrid->addWidget(fMonSw, 0, 1);
        fSwGrid->addWidget(fPatSw, 1, 0, 1, 2);
        fLay->addLayout(fSwGrid);

        connect(fPatSw, &QAbstractButton::toggled, this, [fishCfg](bool on) {
            fishCfg->bgPatternEnabled = on;
            UbiqueFishing::saveConfig(*fishCfg);
        });

        auto *fActRow = new QHBoxLayout();
        fActRow->setSpacing(8);
        auto *btnFishCreate = new QPushButton("🎣 Создать / Обновить сцену", fishCard);
        btnFishCreate->setProperty("role", "accentCoral");
        btnFishCreate->setFixedHeight(36);
        auto *btnFishLoot = new QPushButton("🐟 Редактор уловов", fishCard);
        btnFishLoot->setProperty("role", "preset");
        btnFishLoot->setFixedHeight(36);
        auto *btnFishTest = new QPushButton("🎯 Тест", fishCard);
        btnFishTest->setProperty("role", "preset");
        btnFishTest->setFixedHeight(36);
        auto *btnFishReset = new QPushButton("🗑 Сброс топа рыбаков", fishCard);
        btnFishReset->setProperty("role", "dangerGhost");
        btnFishReset->setFixedHeight(32);
        fActRow->addWidget(btnFishCreate, 2);
        fActRow->addWidget(btnFishLoot, 1);
        fActRow->addWidget(btnFishTest, 1);
        fLay->addLayout(fActRow);
        auto *fResetRow = new QHBoxLayout();
        fResetRow->addStretch();
        fResetRow->addWidget(btnFishReset);
        fLay->addLayout(fResetRow);

        auto *fishStatusLbl = new QLabel(
            "Подсказка: канал Twitch берётся автоматически из вкладки «Сцены» или «UBIQUE HUD».",
            fishCard);
        fishStatusLbl->setProperty("role", "muted");
        fishStatusLbl->setWordWrap(true);
        fLay->addWidget(fishStatusLbl);

        connect(fScEdit, &QLineEdit::textChanged, this, [fishCfg](const QString &t) {
            fishCfg->sceneName = t.trimmed().isEmpty() ? "[UBIQUE] Рыбалка" : t.trimmed();
            UbiqueFishing::saveConfig(*fishCfg);
        });
        connect(fChEdit, &QLineEdit::textChanged, this, [fishCfg](const QString &t) {
            fishCfg->twitchChannel = t.trimmed();
            UbiqueFishing::saveConfig(*fishCfg);
        });
        connect(fCamCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [fishCfg, fCamCombo](int idx) {
            fishCfg->camSourceName = fCamCombo->itemData(idx).toString();
            UbiqueFishing::saveConfig(*fishCfg);
        });
        connect(fCamBgWell, &QPushButton::clicked, this, [this, fishCfg, fCamBgWell]() {
            pickColorLive(QColor(fishCfg->camBgColorHex), "Цвет фона за вебкой", false,
                          [fishCfg, fCamBgWell](const QColor &chosen) {
                              fishCfg->camBgColorHex = chosen.name().toUpper();
                              fCamBgWell->setColor(chosen);
                              UbiqueFishing::saveConfig(*fishCfg);
                          });
        });
        connect(fCamBgImgBtn, &QPushButton::clicked, this, [this, fishCfg, fCamBgImgBtn, fCamBgClrBtn, fishStatusLbl]() {
            QString fp = QFileDialog::getOpenFileName(this, "Выбери картинку фона для вебки", QString(),
                                                      "Изображения (*.png *.jpg *.jpeg *.webp)");
            if (!fp.isEmpty()) {
                fishCfg->camBgImagePath = fp;
                fCamBgImgBtn->setText("🖼 " + QFileInfo(fp).fileName());
                fCamBgClrBtn->setVisible(true);
                QString msg;
                UbiqueFishing::createOrUpdateFishingScene(*fishCfg, msg);
                fishStatusLbl->setText("✅ Фон вебки обновлён!");
            }
        });
        connect(fCamBgClrBtn, &QPushButton::clicked, this, [fishCfg, fCamBgImgBtn, fCamBgClrBtn, fishStatusLbl]() {
            fishCfg->camBgImagePath.clear();
            fCamBgImgBtn->setText("🖼 Картинка...");
            fCamBgClrBtn->setVisible(false);
            QString msg;
            UbiqueFishing::createOrUpdateFishingScene(*fishCfg, msg);
            fishStatusLbl->setText("✅ Используется цветной фон вебки!");
        });
        connect(fBgWell, &QPushButton::clicked, this, [this, fishCfg, fBgWell]() {
            pickColorLive(QColor(fishCfg->sceneBgHex), "Фон рамки сцены Рыбалка", false,
                          [fishCfg, fBgWell](const QColor &chosen) {
                              fishCfg->sceneBgHex = chosen.name().toUpper();
                              fBgWell->setColor(chosen);
                              UbiqueFishing::saveConfig(*fishCfg);
                          });
        });
        connect(fAccWell, &QPushButton::clicked, this, [this, fishCfg, fAccWell]() {
            pickColorLive(QColor(fishCfg->accentHex), "Акцентный цвет сцены Рыбалка", false,
                          [fishCfg, fAccWell](const QColor &chosen) {
                              fishCfg->accentHex = chosen.name().toUpper();
                              fAccWell->setColor(chosen);
                              UbiqueFishing::saveConfig(*fishCfg);
                          });
        });
        connect(fSndSw, &QAbstractButton::toggled, this, [fishCfg](bool on) {
            fishCfg->soundEnabled = on;
            UbiqueFishing::saveConfig(*fishCfg);
        });
        connect(fMonSw, &QAbstractButton::toggled, this, [fishCfg](bool on) {
            fishCfg->monitorLocal = on;
            UbiqueFishing::saveConfig(*fishCfg);
        });
        connect(btnFishCreate, &QPushButton::clicked, this, [fishCfg, fishStatusLbl]() {
            QString msg;
            bool ok = UbiqueFishing::createOrUpdateFishingScene(*fishCfg, msg);
            fishStatusLbl->setText((ok ? "✅ " : "⚠ ") + msg);
        });
        connect(btnFishTest, &QPushButton::clicked, this, [fishStatusLbl]() {
            UbiqueFishing::triggerTestCast();
            fishStatusLbl->setText("🎣 Тестовый заброс отправлен! (Открой сцену Рыбалка в OBS, чтобы увидеть анимацию)");
        });
        connect(btnFishReset, &QPushButton::clicked, this, [this, fishStatusLbl]() {
            auto ans = QMessageBox::question(
                this, "Сброс рейтинга рыбаков",
                "Уверены, что хотите сбросить Топ-3 рыбаков и ленту последних уловов?",
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (ans == QMessageBox::Yes) {
                UbiqueFishing::resetLeaderboard();
                fishStatusLbl->setText("🗑 Рейтинг рыбаков и последние уловы сброшены!");
            }
        });
        connect(btnFishLoot, &QPushButton::clicked, this, [this, fishStatusLbl]() {
            auto *dlg = new QDialog(this);
            dlg->setWindowTitle("🐟 Редактор уловов Рыбалки");
            dlg->resize(760, 520);
            dlg->setStyleSheet(this->styleSheet());

            auto items = std::make_shared<QList<UbiqueFishing::LootItem>>(UbiqueFishing::loadLootItems());
            auto *root = new QVBoxLayout(dlg);
            root->setContentsMargins(14, 14, 14, 14);
            root->setSpacing(10);

            auto *body = new QHBoxLayout();
            body->setSpacing(12);

            // Left column: Sort selector + List of all catches + Add/Delete buttons
            auto *leftCol = new QVBoxLayout();
            leftCol->setSpacing(8);
            auto *sortCombo = new QComboBox(dlg);
            sortCombo->addItem("⇅ Рарность: Легенда → Мусор", 0);
            sortCombo->addItem("⇅ Рарность: Мусор → Легенда", 1);
            sortCombo->addItem("⇅ По алфавиту (А–Я)", 2);
            leftCol->addWidget(sortCombo);
            auto *listW = new QListWidget(dlg);
            listW->setIconSize(QSize(34, 34));
            listW->setMinimumWidth(290);
            leftCol->addWidget(listW, 1);

            auto *leftBtns = new QHBoxLayout();
            leftBtns->setSpacing(6);
            auto *btnAdd = new QPushButton("+ Добавить улов", dlg);
            btnAdd->setProperty("role", "accentCoral");
            btnAdd->setFixedHeight(32);
            auto *btnDel = new QPushButton("Удалить", dlg);
            btnDel->setProperty("role", "preset");
            btnDel->setFixedHeight(32);
            leftBtns->addWidget(btnAdd, 2);
            leftBtns->addWidget(btnDel, 1);
            leftCol->addLayout(leftBtns);
            body->addLayout(leftCol, 1);

            // Right column: Editor form for selected catch
            QVBoxLayout *edLay = nullptr;
            auto *edCard = makeBentoCard(dlg, "Параметры улова", "LOOT EDITOR", &edLay);
            auto *edForm = new QGridLayout();
            edForm->setVerticalSpacing(8);
            edForm->setHorizontalSpacing(10);

            auto *chkEn = new UbiqueSwitch("Активен (выпадает на рыбалке)", edCard);
            edForm->addWidget(chkEn, 0, 0, 1, 2);

            auto *edName = new QLineEdit(edCard);
            edName->setPlaceholderText("Название (например: Кот Петя)");
            edForm->addWidget(new QLabel("Название", edCard), 1, 0);
            edForm->addWidget(edName, 1, 1);

            auto *edJoke = new QLineEdit(edCard);
            edJoke->setPlaceholderText("Подпись / мем-шутка");
            edForm->addWidget(new QLabel("Подпись", edCard), 2, 0);
            edForm->addWidget(edJoke, 2, 1);

            auto *edRar = new QComboBox(edCard);
            edRar->addItem("Мусор / Мем (Серый)", "trash");
            edRar->addItem("Обычная (Голубой)", "common");
            edRar->addItem("Редкая / Высокая (Фиолетовый)", "rare");
            edRar->addItem("Эпик / Очень высокая (Оранжевый)", "epic");
            edRar->addItem("ЛЕГЕНДАРНАЯ (Золотой)", "legendary");
            edForm->addWidget(new QLabel("Редкость", edCard), 3, 0);
            edForm->addWidget(edRar, 3, 1);

            auto *edWeight = new QDoubleSpinBox(edCard);
            edWeight->setRange(0.2, 100.0);
            edWeight->setSingleStep(0.5);
            edWeight->setDecimals(1);
            edWeight->setToolTip("Относительный шанс выпадения (чем больше число — тем чаще падает)");
            edForm->addWidget(new QLabel("Шанс (вес)", edCard), 4, 0);
            edForm->addWidget(edWeight, 4, 1);

            auto *kgRow = new QHBoxLayout();
            kgRow->setSpacing(6);
            auto *edMinKg = new QDoubleSpinBox(edCard);
            edMinKg->setRange(0.01, 9999.0);
            edMinKg->setDecimals(2);
            edMinKg->setSuffix(" кг");
            auto *edMaxKg = new QDoubleSpinBox(edCard);
            edMaxKg->setRange(0.01, 9999.0);
            edMaxKg->setDecimals(2);
            edMaxKg->setSuffix(" кг");
            kgRow->addWidget(edMinKg, 1);
            kgRow->addWidget(new QLabel("—", edCard));
            kgRow->addWidget(edMaxKg, 1);
            edForm->addWidget(new QLabel("Вес (от — до)", edCard), 5, 0);
            edForm->addLayout(kgRow, 5, 1);

            auto *imgRow = new QHBoxLayout();
            imgRow->setSpacing(8);
            auto *imgPrev = new QLabel(edCard);
            imgPrev->setFixedSize(72, 72);
            imgPrev->setAlignment(Qt::AlignCenter);
            imgPrev->setStyleSheet("background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.14); border-radius: 10px;");
            auto *imgBtnsCol = new QVBoxLayout();
            imgBtnsCol->setSpacing(6);
            auto *btnPickImg = new QPushButton("🖼 Выбрать PNG / JPG...", edCard);
            btnPickImg->setProperty("role", "preset");
            btnPickImg->setFixedHeight(32);
            auto *btnEditSprite = new QPushButton("✏ Редактор спрайта (ластик / кисть)", edCard);
            btnEditSprite->setProperty("role", "accentCoral");
            btnEditSprite->setFixedHeight(32);
            imgBtnsCol->addWidget(btnPickImg);
            imgBtnsCol->addWidget(btnEditSprite);
            imgRow->addWidget(imgPrev);
            imgRow->addLayout(imgBtnsCol, 1);
            edForm->addWidget(new QLabel("Картинка", edCard), 6, 0);
            edForm->addLayout(imgRow, 6, 1);

            edLay->addLayout(edForm);
            edLay->addStretch();
            body->addWidget(edCard, 1);
            root->addLayout(body, 1);

            // Bottom action bar: Reset (with confirmation!) + Save & Apply
            auto *foot = new QHBoxLayout();
            foot->setSpacing(10);
            auto *btnResetDef = new QPushButton("↺ Сбросить к стандартным", dlg);
            btnResetDef->setProperty("role", "preset");
            btnResetDef->setFixedHeight(34);
            auto *btnSave = new QPushButton("✅ Сохранить и применить", dlg);
            btnSave->setProperty("role", "accentCoral");
            btnSave->setFixedHeight(34);
            foot->addWidget(btnResetDef);
            foot->addStretch();
            foot->addWidget(btnSave);
            root->addLayout(foot);

            auto syncing = std::make_shared<bool>(false);

            auto rarityLabel = [](const QString &r) -> QString {
                if (r == "trash") return "Мусор";
                if (r == "rare") return "Редкая";
                if (r == "epic") return "Эпик";
                if (r == "legendary") return "ЛЕГЕНДА";
                return "Обычная";
            };

            auto refreshRow = [listW, items, rarityLabel](int row) {
                if (row < 0 || row >= items->size()) return;
                const auto &it = items->at(row);
                auto *wi = listW->item(row);
                if (!wi) return;
                QString prefix = it.enabled ? "" : "[ВЫКЛ] ";
                wi->setText(QString("%1%2\n%3 • шанс %4").arg(prefix, it.name, rarityLabel(it.rarity)).arg(it.weight, 0, 'f', 1));
                QString ip = UbiqueFishing::resolveLootImagePath(it);
                if (!ip.isEmpty()) {
                    QPixmap px(ip);
                    if (!px.isNull()) wi->setIcon(QIcon(px.scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                }
            };

            auto rarityRank = [](const QString &r) -> int {
                if (r == "legendary") return 4;
                if (r == "epic")      return 3;
                if (r == "rare")      return 2;
                if (r == "common")    return 1;
                return 0;
            };

            auto sortItems = [items, sortCombo, rarityRank]() {
                int mode = sortCombo->currentData().toInt();
                std::stable_sort(items->begin(), items->end(),
                    [mode, rarityRank](const UbiqueFishing::LootItem &a, const UbiqueFishing::LootItem &b) {
                        if (mode == 0) {
                            int ra = rarityRank(a.rarity), rb = rarityRank(b.rarity);
                            if (ra != rb) return ra > rb;
                            return a.name.toLower() < b.name.toLower();
                        } else if (mode == 1) {
                            int ra = rarityRank(a.rarity), rb = rarityRank(b.rarity);
                            if (ra != rb) return ra < rb;
                            return a.name.toLower() < b.name.toLower();
                        }
                        return a.name.toLower() < b.name.toLower();
                    });
            };

            auto populateList = [listW, items, refreshRow, sortItems]() {
                QString prevId;
                int cur = listW->currentRow();
                if (cur >= 0 && cur < items->size()) prevId = items->at(cur).id;
                sortItems();
                listW->clear();
                int restoreRow = 0;
                for (int i = 0; i < items->size(); ++i) {
                    listW->addItem(new QListWidgetItem());
                    refreshRow(i);
                    if (!prevId.isEmpty() && items->at(i).id == prevId) restoreRow = i;
                }
                if (listW->count() > 0) listW->setCurrentRow(restoreRow);
            };

            connect(sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), dlg, [populateList](int) {
                populateList();
            });

            auto loadSelected = [items, syncing, chkEn, edName, edJoke, edRar, edWeight, edMinKg, edMaxKg, imgPrev](int row) {
                if (row < 0 || row >= items->size()) return;
                *syncing = true;
                const auto &it = items->at(row);
                chkEn->setChecked(it.enabled);
                edName->setText(it.name);
                edJoke->setText(it.joke);
                int rIdx = edRar->findData(it.rarity);
                edRar->setCurrentIndex(rIdx >= 0 ? rIdx : 1);
                edWeight->setValue(it.weight);
                edMinKg->setValue(it.minKg);
                edMaxKg->setValue(it.maxKg);
                QString ip = UbiqueFishing::resolveLootImagePath(it);
                QPixmap px(ip);
                if (!px.isNull()) imgPrev->setPixmap(px.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                else imgPrev->setText("Нет");
                *syncing = false;
            };

            auto commitField = [listW, items, syncing, chkEn, edName, edJoke, edRar, edWeight, edMinKg, edMaxKg, refreshRow]() {
                if (*syncing) return;
                int row = listW->currentRow();
                if (row < 0 || row >= items->size()) return;
                auto &it = (*items)[row];
                it.enabled = chkEn->isChecked();
                it.name    = edName->text().trimmed().isEmpty() ? "Без названия" : edName->text().trimmed();
                it.joke    = edJoke->text().trimmed();
                it.rarity  = edRar->currentData().toString();
                it.weight  = edWeight->value();
                it.minKg   = edMinKg->value();
                it.maxKg   = std::max(it.minKg, edMaxKg->value());
                refreshRow(row);
            };

            connect(listW, &QListWidget::currentRowChanged, dlg, loadSelected);
            connect(chkEn, &QAbstractButton::toggled, dlg, [commitField](bool) { commitField(); });
            connect(edName, &QLineEdit::textEdited, dlg, [commitField](const QString &) { commitField(); });
            connect(edJoke, &QLineEdit::textEdited, dlg, [commitField](const QString &) { commitField(); });
            connect(edRar, QOverload<int>::of(&QComboBox::currentIndexChanged), dlg, [commitField](int) { commitField(); });
            connect(edWeight, QOverload<double>::of(&QDoubleSpinBox::valueChanged), dlg, [commitField](double) { commitField(); });
            connect(edMinKg, QOverload<double>::of(&QDoubleSpinBox::valueChanged), dlg, [commitField](double) { commitField(); });
            connect(edMaxKg, QOverload<double>::of(&QDoubleSpinBox::valueChanged), dlg, [commitField](double) { commitField(); });

            connect(btnPickImg, &QPushButton::clicked, dlg, [dlg, listW, items, imgPrev, refreshRow]() {
                int row = listW->currentRow();
                if (row < 0 || row >= items->size()) return;
                QString fp = QFileDialog::getOpenFileName(dlg, "Выбрать картинку улова", QString(),
                                                          "Изображения (*.png *.jpg *.jpeg *.webp *.gif)");
                if (fp.isEmpty()) return;
                QString imported = UbiqueFishing::importCustomLootImage(fp);
                if (!imported.isEmpty()) {
                    (*items)[row].imageFile = imported;
                    (*items)[row].isCustomImage = true;
                    QPixmap px(UbiqueFishing::resolveLootImagePath((*items)[row]));
                    if (!px.isNull()) imgPrev->setPixmap(px.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    refreshRow(row);
                }
            });

            connect(btnEditSprite, &QPushButton::clicked, dlg, [dlg, listW, items, imgPrev, refreshRow]() {
                int row = listW->currentRow();
                if (row < 0 || row >= items->size()) return;
                QString curPath = UbiqueFishing::resolveLootImagePath((*items)[row]);
                QImage srcImg(curPath);

                auto *spDlg = new QDialog(dlg);
                spDlg->setWindowTitle("✏ Редактор спрайта — " + (*items)[row].name);
                spDlg->setStyleSheet(dlg->styleSheet());
                auto *spRoot = new QVBoxLayout(spDlg);
                spRoot->setContentsMargins(14, 14, 14, 14);
                spRoot->setSpacing(10);

                // Tool bar: Eraser, Magic Wand, Brush, Picker, Pixel Text
                auto *tRow = new QHBoxLayout();
                tRow->setSpacing(6);
                auto *tGrp = new QButtonGroup(spDlg);
                tGrp->setExclusive(true);
                struct ToolBtnDef { const char *lbl; PixelSpriteCanvas::Tool tool; };
                const ToolBtnDef defs[5] = {
                    {"🧹 Ластик",     PixelSpriteCanvas::TOOL_ERASER},
                    {"🪄 Убрать фон", PixelSpriteCanvas::TOOL_WAND},
                    {"🖌 Кисть",      PixelSpriteCanvas::TOOL_BRUSH},
                    {"💉 Пипетка",    PixelSpriteCanvas::TOOL_PICKER},
                    {"🔤 Текст",      PixelSpriteCanvas::TOOL_TEXT}
                };
                auto *canvasW = new PixelSpriteCanvas(srcImg, spDlg);
                for (int i = 0; i < 5; ++i) {
                    auto *b = new QPushButton(defs[i].lbl, spDlg);
                    b->setProperty("role", "modePill");
                    b->setCheckable(true);
                    b->setFixedHeight(30);
                    if (i == 0) b->setChecked(true);
                    tGrp->addButton(b, (int)defs[i].tool);
                    tRow->addWidget(b, 1);
                }
                spRoot->addLayout(tRow);

                // Options bar: Size, Color, Pixel Text input, Undo
                auto *oRow = new QHBoxLayout();
                oRow->setSpacing(8);
                auto *szCombo = new QComboBox(spDlg);
                szCombo->addItem("1 px", 1);
                szCombo->addItem("3 px", 3);
                szCombo->addItem("5 px", 5);
                szCombo->addItem("9 px", 9);
                szCombo->addItem("14 px", 14);
                szCombo->setCurrentIndex(2);
                auto *colWell = new UbiqueColorWell(QColor("#FFFFFF"), false, spDlg);
                colWell->setFixedSize(56, 30);
                auto *btnZoomOut = new QPushButton("−", spDlg);
                btnZoomOut->setProperty("role", "preset");
                btnZoomOut->setFixedSize(28, 30);
                auto *zoomLbl = new QLabel("3×", spDlg);
                zoomLbl->setProperty("role", "valBadge");
                zoomLbl->setFixedWidth(40);
                zoomLbl->setAlignment(Qt::AlignCenter);
                auto *btnZoomIn = new QPushButton("+", spDlg);
                btnZoomIn->setProperty("role", "preset");
                btnZoomIn->setFixedSize(28, 30);
                auto *btnUndo = new QPushButton("↩ Отменить (Ctrl+Z)", spDlg);
                btnUndo->setProperty("role", "preset");
                btnUndo->setFixedHeight(30);
                oRow->addWidget(new QLabel("Кисть:", spDlg));
                oRow->addWidget(szCombo);
                oRow->addWidget(new QLabel("Цвет:", spDlg));
                oRow->addWidget(colWell);
                oRow->addStretch();
                oRow->addWidget(btnZoomOut);
                oRow->addWidget(zoomLbl);
                oRow->addWidget(btnZoomIn);
                oRow->addWidget(btnUndo);
                spRoot->addLayout(oRow);

                // Dedicated full-width Pixel Text toolbar (shown when TOOL_TEXT is active)
                auto *txtBar = new QWidget(spDlg);
                auto *txtBarLay = new QVBoxLayout(txtBar);
                txtBarLay->setContentsMargins(0, 0, 0, 0);
                txtBarLay->setSpacing(6);
                auto *txtRow1 = new QHBoxLayout();
                txtRow1->setSpacing(8);
                auto *txtEdit = new QLineEdit("TOP", txtBar);
                txtEdit->setPlaceholderText("Введи пиксельную надпись...");
                txtEdit->setMaxLength(20);
                txtEdit->setFixedHeight(32);
                auto *txtSzCombo = new QComboBox(txtBar);
                txtSzCombo->addItem("12 px", 12);
                txtSzCombo->addItem("16 px", 16);
                txtSzCombo->addItem("20 px", 20);
                txtSzCombo->addItem("26 px", 26);
                txtSzCombo->addItem("32 px", 32);
                txtSzCombo->setCurrentIndex(1);
                txtRow1->addWidget(new QLabel("Текст:", txtBar));
                txtRow1->addWidget(txtEdit, 1);
                txtRow1->addWidget(new QLabel("Шрифт:", txtBar));
                txtRow1->addWidget(txtSzCombo);
                txtBarLay->addLayout(txtRow1);

                auto *txtRow2 = new QHBoxLayout();
                txtRow2->setSpacing(6);
                auto *btnTxtTop = new QPushButton("⬆ По центру сверху", txtBar);
                auto *btnTxtMid = new QPushButton("⌖ По центру", txtBar);
                auto *btnTxtBot = new QPushButton("⬇ По центру снизу", txtBar);
                for (auto *b : {btnTxtTop, btnTxtMid, btnTxtBot}) {
                    b->setProperty("role", "preset");
                    b->setFixedHeight(30);
                    txtRow2->addWidget(b, 1);
                }
                txtBarLay->addLayout(txtRow2);
                txtBar->setVisible(false);
                spRoot->addWidget(txtBar);

                auto *undoSc = new QShortcut(QKeySequence::Undo, spDlg);
                connect(undoSc, &QShortcut::activated, spDlg, [canvasW]() { canvasW->undo(); });
                connect(txtSzCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), spDlg, [canvasW, txtSzCombo](int idx) {
                    canvasW->setTextSize(txtSzCombo->itemData(idx).toInt());
                });
                connect(btnTxtTop, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->stampTextCentered(0); });
                connect(btnTxtMid, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->stampTextCentered(1); });
                connect(btnTxtBot, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->stampTextCentered(2); });

                auto *spScroll = new QScrollArea(spDlg);
                spScroll->setMinimumSize(320, 240);
                spScroll->setAlignment(Qt::AlignCenter);
                spScroll->setWidget(canvasW);
                spScroll->setStyleSheet("QScrollArea { background: #141720; border: 1px solid rgba(255,255,255,0.12); border-radius: 10px; }");
                spRoot->addWidget(spScroll, 0, Qt::AlignHCenter);

                auto *spHint = new QLabel(
                    "ЛКМ — рисовать/стирать  •  Колёсико или «− / +» — масштаб (до 10× с пиксельной сеткой)  •  ПКМ + тянуть — двигать холст.",
                    spDlg);
                spHint->setProperty("role", "muted");
                spHint->setWordWrap(true);
                spRoot->addWidget(spHint);

                auto *spFoot = new QHBoxLayout();
                auto *btnCancelSp = new QPushButton("Отмена", spDlg);
                btnCancelSp->setProperty("role", "preset");
                btnCancelSp->setFixedHeight(34);
                auto *btnSaveSp = new QPushButton("💾 Сохранить спрайт", spDlg);
                btnSaveSp->setProperty("role", "accentCoral");
                btnSaveSp->setFixedHeight(34);
                spFoot->addStretch();
                spFoot->addWidget(btnCancelSp);
                spFoot->addWidget(btnSaveSp);
                spRoot->addLayout(spFoot);

                canvasW->setOnZoomChanged([zoomLbl](int z) { zoomLbl->setText(QString("%1×").arg(z)); });
                connect(btnZoomOut, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->setZoom(canvasW->zoom() - 1); });
                connect(btnZoomIn, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->setZoom(canvasW->zoom() + 1); });

                connect(tGrp, &QButtonGroup::idClicked, spDlg, [canvasW, txtBar](int id) {
                    auto t = static_cast<PixelSpriteCanvas::Tool>(id);
                    canvasW->setTool(t);
                    txtBar->setVisible(t == PixelSpriteCanvas::TOOL_TEXT);
                });
                connect(szCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), spDlg, [canvasW, szCombo](int idx) {
                    int sz = szCombo->itemData(idx).toInt();
                    canvasW->setBrushSize(sz);
                });
                connect(colWell, &QPushButton::clicked, spDlg, [canvasW, colWell]() {
                    UbiqueCamDialog::pickColorLive(colWell->color(), "Цвет кисти / текста", false,
                                                   [canvasW, colWell](const QColor &c) {
                                                       colWell->setColor(c);
                                                       canvasW->setBrushColor(c);
                                                   });
                });
                canvasW->setOnColorPicked([colWell](const QColor &c) { colWell->setColor(c); });
                connect(txtEdit, &QLineEdit::textChanged, spDlg, [canvasW](const QString &t) { canvasW->setStampText(t); });
                connect(btnUndo, &QPushButton::clicked, spDlg, [canvasW]() { canvasW->undo(); });
                connect(btnCancelSp, &QPushButton::clicked, spDlg, &QDialog::reject);
                connect(btnSaveSp, &QPushButton::clicked, spDlg, [spDlg, canvasW, items, row, imgPrev, refreshRow]() {
                    QByteArray pngBytes;
                    QBuffer buf(&pngBytes);
                    buf.open(QIODevice::WriteOnly);
                    canvasW->image().save(&buf, "PNG");
                    buf.close();
                    QString saved = UbiqueFishing::saveCustomLootPng(pngBytes);
                    if (!saved.isEmpty()) {
                        (*items)[row].imageFile = saved;
                        (*items)[row].isCustomImage = true;
                        QPixmap px = QPixmap::fromImage(canvasW->image());
                        imgPrev->setPixmap(px.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                        refreshRow(row);
                    }
                    spDlg->accept();
                });

                spDlg->exec();
                spDlg->deleteLater();
            });

            connect(btnAdd, &QPushButton::clicked, dlg, [listW, items, refreshRow]() {
                UbiqueFishing::LootItem ni;
                ni.id            = "custom_" + QUuid::createUuid().toString(QUuid::Id128).left(8);
                ni.name          = "Новый улов";
                ni.rarity        = "rare";
                ni.weight        = 6.0;
                ni.minKg         = 1.0;
                ni.maxKg         = 5.0;
                ni.joke          = "Эксклюзивный улов чата!";
                ni.imageFile     = "carp.png";
                ni.isCustomImage = false;
                ni.enabled       = true;
                items->append(ni);
                listW->addItem(new QListWidgetItem());
                int idx = items->size() - 1;
                refreshRow(idx);
                listW->setCurrentRow(idx);
            });

            connect(btnDel, &QPushButton::clicked, dlg, [dlg, listW, items, populateList]() {
                int row = listW->currentRow();
                if (row < 0 || row >= items->size()) return;
                if (items->size() <= 1) {
                    QMessageBox::information(dlg, "Удаление", "В списке должен остаться хотя бы один улов.");
                    return;
                }
                items->removeAt(row);
                populateList();
                if (row < listW->count()) listW->setCurrentRow(row);
            });

            connect(btnResetDef, &QPushButton::clicked, dlg, [dlg, items, populateList]() {
                auto ans = QMessageBox::question(
                    dlg, "Сброс списка уловов",
                    "Уверены, что хотите сбросить весь список уловов к стандартным 19? Все ваши изменения и добавленные уловы будут удалены.",
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                if (ans == QMessageBox::Yes) {
                    UbiqueFishing::resetLootItems();
                    *items = UbiqueFishing::defaultLootItems();
                    populateList();
                }
            });

            connect(btnSave, &QPushButton::clicked, dlg, [dlg, items, fishStatusLbl]() {
                UbiqueFishing::saveLootItems(*items);
                fishStatusLbl->setText(QString("✅ Список уловов сохранён (%1 шт.) и применён к сцене!").arg(items->size()));
                dlg->accept();
            });

            populateList();
            dlg->exec();
            dlg->deleteLater();
        });

        lay->addWidget(fishCard);

        lay->addStretch();
        return w;
    }

    // PAGE 6: CONFIGS (3 EXPRESSIVE PROFILE CARDS + WI-FI REMOTE TIP)
    QWidget *buildBgAndSlotsPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        // Unified single card: Header + 3 Quick Profile Slots inside one frame
        QVBoxLayout *hdrLay = nullptr;
        auto *hdrCard = makeBentoCard(w, "Профили настроек (Конфиги)", "3 QUICK PROFILES", &hdrLay);
        auto *slHint = new QLabel(
            "Сохраняй до 3 полных конфигураций (форма камеры, зум, рамка, свечение, спектр и PNGTuber) "
            "и переключай их в 1 клик.",
            hdrCard);
        slHint->setProperty("role", "muted");
        slHint->setWordWrap(true);
        hdrLay->addWidget(slHint);
        hdrLay->addSpacing(4);

        // 3 Side-by-Side Profile Tiles inside the unified card
        auto *cardsRow = new QHBoxLayout();
        cardsRow->setSpacing(10);

        for (int i = 1; i <= 3; i++) {
            QString slotKey = QString("user_slot_%1").arg(i);
            auto *card = new QFrame(hdrCard);
            card->setObjectName("cfgTile");
            card->setStyleSheet("#cfgTile { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.08); border-radius: 12px; }");
            auto *cLay = new QVBoxLayout(card);
            cLay->setContentsMargins(14, 12, 14, 12);
            cLay->setSpacing(6);

            auto *topR = new QHBoxLayout();
            auto *titleLbl = new QLabel(QString("Конфиг %1").arg(i), card);
            titleLbl->setProperty("role", "cardTitle");
            auto *stateBadge = new QLabel("Пуст", card);
            stateBadge->setProperty("role", "valBadge");
            topR->addWidget(titleLbl);
            topR->addStretch();
            topR->addWidget(stateBadge);
            cLay->addLayout(topR);

            auto *metaLbl = new QLabel("Слот свободен.\nНастрой камеру и нажми «Сохранить».", card);
            metaLbl->setProperty("role", "muted");
            metaLbl->setWordWrap(true);
            metaLbl->setMinimumHeight(56);
            cLay->addWidget(metaLbl);

            auto *dateLbl = new QLabel("—", card);
            dateLbl->setProperty("role", "cardSub");
            cLay->addWidget(dateLbl);

            cLay->addSpacing(6);

            auto *btnLoad = new QPushButton("Загрузить", card);
            btnLoad->setProperty("role", "primaryDark");
            btnLoad->setFixedHeight(34);
            auto *btnSave = new QPushButton("Сохранить", card);
            btnSave->setProperty("role", "preset");
            btnSave->setFixedHeight(32);

            cLay->addWidget(btnLoad);
            cLay->addWidget(btnSave);

            auto refreshCard = [stateBadge, metaLbl, dateLbl, btnLoad, slotKey](obs_data_t *s) {
                QString json = s ? QString::fromUtf8(obs_data_get_string(s, slotKey.toUtf8().constData())) : QString();
                QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
                if (json.isEmpty() || !doc.isObject()) {
                    stateBadge->setText("Пуст");
                    metaLbl->setText("Слот свободен.\nНастрой камеру и нажми «Сохранить».");
                    dateLbl->setText("НЕ СОХРАНЁН");
                    btnLoad->setEnabled(false);
                    return;
                }
                QJsonObject obj = doc.object();
                stateBadge->setText("Готов");
                btnLoad->setEnabled(true);

                int mode = (int)obj.value("mode").toInteger(0);
                int rad  = (int)std::round(obj.value("corner_radius").toDouble(32.0));
                int bw   = (int)std::round(obj.value("border_width").toDouble(0.0));
                int spec = (int)obj.value("spec_layer").toInteger(0);
                QString modeStr = (mode == MODE_PNGTUBER) ? "PNGTuber" : "Камера";
                QString specStr = (spec > 0) ? "Спектр ВКЛ" : "Без спектра";
                metaLbl->setText(QString("Режим: %1\nСкругление: %2 px  •  Рамка: %3 px\n%4")
                                     .arg(modeStr).arg(rad).arg(bw).arg(specStr));
                QString ts = obj.value("_saved_at").toString();
                dateLbl->setText(ts.isEmpty() ? "СОХРАНЁН" : QString("ОБНОВЛЁН %1").arg(ts));
            };

            m_loaders.push_back([refreshCard](obs_data_t *s) { refreshCard(s); });

            connect(btnSave, &QPushButton::clicked, this, [this, slotKey, i, btnSave, refreshCard]() {
                bool hasExisting = false;
                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    auto *f = m_filter.load();
                    if (isFilterAliveLocked(f)) {
                        if (obs_source_t *src = ubique_get_source(f)) {
                            if (obs_data_t *s = obs_source_get_settings(src)) {
                                const char *cur = obs_data_get_string(s, slotKey.toUtf8().constData());
                                hasExisting = (cur && cur[0] != '\0');
                                obs_data_release(s);
                            }
                        }
                    }
                }
                if (hasExisting) {
                    auto ans = QMessageBox::question(
                        this, "Перезаписать конфиг?",
                        QString("Конфиг %1 уже заполнен. Перезаписать его текущими настройками?").arg(i),
                        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                    if (ans != QMessageBox::Yes) return;
                }

                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    auto *f = m_filter.load();
                    if (!isFilterAliveLocked(f)) return;
                    obs_source_t *src = ubique_get_source(f);
                    if (!src) return;
                    obs_data_t *s = obs_source_get_settings(src);
                    if (!s) return;
                    QJsonObject obj;
                    for (const char *k : PRESET_DOUBLE_KEYS) obj[k] = obs_data_get_double(s, k);
                    for (const char *k : PRESET_INT_KEYS) obj[k] = (qint64)obs_data_get_int(s, k);
                    for (const char *k : PRESET_BOOL_KEYS) obj[k] = obs_data_get_bool(s, k);
                    obj["_saved_at"] = QDateTime::currentDateTime().toString("dd.MM HH:mm");
                    QByteArray json = QJsonDocument(obj).toJson(QJsonDocument::Compact);
                    obs_data_set_string(s, slotKey.toUtf8().constData(), json.constData());
                    refreshCard(s);
                    obs_data_release(s);
                }
                btnSave->setText("Сохранено ✓");
                QTimer::singleShot(1200, btnSave, [btnSave]() { btnSave->setText("Сохранить"); });
            });

            connect(btnLoad, &QPushButton::clicked, this, [this, slotKey, btnLoad]() {
                applyBatch([slotKey](obs_data_t *s) {
                    QString json = QString::fromUtf8(obs_data_get_string(s, slotKey.toUtf8().constData()));
                    if (json.isEmpty()) return;
                    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
                    if (!doc.isObject()) return;
                    QJsonObject obj = doc.object();
                    for (const char *k : PRESET_DOUBLE_KEYS) {
                        if (obj.contains(k)) obs_data_set_double(s, k, obj[k].toDouble());
                    }
                    for (const char *k : PRESET_INT_KEYS) {
                        if (obj.contains(k)) obs_data_set_int(s, k, (long long)obj[k].toInteger());
                    }
                    for (const char *k : PRESET_BOOL_KEYS) {
                        if (obj.contains(k)) obs_data_set_bool(s, k, obj[k].toBool());
                    }
                }, true);
                btnLoad->setText("Применено ✓");
                QTimer::singleShot(1100, btnLoad, [btnLoad]() { btnLoad->setText("Загрузить"); });
            });

            cardsRow->addWidget(card, 1);
        }
        hdrLay->addLayout(cardsRow);
        lay->addWidget(hdrCard);

        lay->addStretch();
        return w;
    }

    // PAGE 6: SYSTEM (Appearance & Themes + UBIQUE HUD + Hardware Webcam Saver + Full Backup)
    QWidget *buildHwCameraSaverPage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        UbiqueHud::HudConfig initHud = UbiqueHud::getConfig();

        // ---- APPEARANCE & COLOR SCHEMES CARD (moved here from top bar!) ----
        QVBoxLayout *thLay = nullptr;
        auto *thCard = makeBentoCard(w, "Оформление и цветовая схема", "APPEARANCE", &thLay);

        auto *modeRow = new QHBoxLayout();
        modeRow->setSpacing(8);
        auto *modeLbl = new QLabel("Тема интерфейса:", thCard);
        modeLbl->setStyleSheet("font-weight: 600;");
        modeRow->addWidget(modeLbl);

        auto *themeModeGroup = new QButtonGroup(thCard);
        themeModeGroup->setExclusive(true);
        auto *btnDark = new QPushButton("☾ Тёмная", thCard);
        auto *btnLight = new QPushButton("☀ Светлая", thCard);
        btnDark->setProperty("role", "modePill");
        btnLight->setProperty("role", "modePill");
        btnDark->setCheckable(true);
        btnLight->setCheckable(true);
        btnDark->setChecked(m_darkTheme);
        btnLight->setChecked(!m_darkTheme);
        themeModeGroup->addButton(btnDark, 1);
        themeModeGroup->addButton(btnLight, 0);
        modeRow->addWidget(btnDark, 1);
        modeRow->addWidget(btnLight, 1);
        thLay->addLayout(modeRow);

        connect(btnDark, &QPushButton::clicked, this, [this]() { applyTheme(true, m_scheme); });
        connect(btnLight, &QPushButton::clicked, this, [this]() { applyTheme(false, m_scheme); });

        auto *schRow = new QHBoxLayout();
        schRow->setSpacing(6);
        auto *schLbl = new QLabel("Палитра:", thCard);
        schLbl->setStyleSheet("font-weight: 600;");
        schRow->addWidget(schLbl);

        auto *schemeGroup = new QButtonGroup(thCard);
        schemeGroup->setExclusive(true);
        const QString shortSchemeNames[UbiqueTheme::SCHEME_COUNT] = {
            "● Nodal", "● Cyan", "● Twitch", "● Tactical", "● Analog"
        };
        for (int i = 0; i < UbiqueTheme::SCHEME_COUNT; i++) {
            auto *sb = new QPushButton(shortSchemeNames[i], thCard);
            sb->setProperty("role", "modePill");
            sb->setCheckable(true);
            sb->setChecked(m_scheme == i);
            sb->setToolTip(UbiqueTheme::schemeName(i));
            schemeGroup->addButton(sb, i);
            schRow->addWidget(sb, 1);
            connect(sb, &QPushButton::clicked, this, [this, i]() { applyTheme(m_darkTheme, i); });
        }
        thLay->addLayout(schRow);

        auto *hudAlwaysDarkChk = new UbiqueSwitch("Держать HUD всегда тёмным (рекомендуется поверх игр)", thCard);
        hudAlwaysDarkChk->setChecked(initHud.alwaysDark);
        connect(hudAlwaysDarkChk, &QAbstractButton::toggled, this, [this](bool on) {
            auto c = UbiqueHud::getConfig();
            c.alwaysDark = on;
            c.darkTheme = m_darkTheme;
            c.colorScheme = m_scheme;
            UbiqueHud::applyConfig(c);
        });
        thLay->addWidget(hudAlwaysDarkChk);

        lay->addWidget(thCard);

        // ---- CONFIG SLOTS (moved into System tab) ----
        QWidget *slotsSub = buildBgAndSlotsPage();
        if (auto *sl = slotsSub->layout()) {
            sl->setContentsMargins(0, 0, 0, 0);
            if (sl->count() > 0 && sl->itemAt(sl->count() - 1)->spacerItem()) {
                delete sl->takeAt(sl->count() - 1);
            }
        }
        lay->addWidget(slotsSub);

        // ---- KEYBOARD TYPING ASMR ON STREAM CARD ----
        QVBoxLayout *ktLay = nullptr;
        auto *ktCard = makeBentoCard(w, "Тайпинг клавиатуры на стриме", "LIVE ASMR", &ktLay);
        auto ktCfg = std::make_shared<UbiqueKeyTyper::Config>(UbiqueKeyTyper::getConfig());

        auto *ktDesc = new QLabel(
            "Когда ты нажимаешь клавиши на клавиатуре, зрители на стриме слышат живой звук выбранного свитча. "
            "Источник «UBIQUE Клавиатура» автоматически добавляется в Микшер аудио OBS на всех сценах.",
            ktCard);
        ktDesc->setProperty("role", "muted");
        ktDesc->setWordWrap(true);
        ktLay->addWidget(ktDesc);

        auto *ktTopRow = new QHBoxLayout();
        ktTopRow->setSpacing(12);
        auto *ktEnableSw = new UbiqueSwitch("Включить тайпинг на стриме", ktCard);
        ktEnableSw->setChecked(ktCfg->enabled);
        auto *ktTestBtn = new QPushButton("🔊 Тест клавиши", ktCard);
        ktTestBtn->setProperty("role", "preset");
        ktTestBtn->setFixedHeight(32);
        ktTopRow->addWidget(ktEnableSw, 1);
        ktTopRow->addWidget(ktTestBtn);
        ktLay->addLayout(ktTopRow);

        auto *ktGrid = new QGridLayout();
        ktGrid->setVerticalSpacing(8);
        ktGrid->setHorizontalSpacing(10);
        ktGrid->setColumnMinimumWidth(0, 118);
        ktGrid->setColumnStretch(1, 1);

        auto *ktPresetLbl = new QLabel("Пресет свитчей", ktCard);
        ktPresetLbl->setStyleSheet("font-weight: 500;");
        auto *ktPresetCombo = new QComboBox(ktCard);
        const auto ktPresets = UbiqueKeyTyper::listPresets();
        int ktPresetIdx = 0;
        for (int i = 0; i < ktPresets.size(); ++i) {
            ktPresetCombo->addItem(
                QString("%1 — %2").arg(ktPresets[i].name, ktPresets[i].subtitle),
                ktPresets[i].id);
            if (ktPresets[i].id == ktCfg->presetId) ktPresetIdx = i;
        }
        ktPresetCombo->setCurrentIndex(ktPresetIdx);
        ktGrid->addWidget(ktPresetLbl, 0, 0);
        ktGrid->addWidget(ktPresetCombo, 0, 1, 1, 2);

        auto *ktVolLbl = new QLabel("Громкость клавиш", ktCard);
        ktVolLbl->setStyleSheet("font-weight: 500;");
        auto *ktVolVal = new QLabel(QString("%1%").arg(ktCfg->volumePct), ktCard);
        ktVolVal->setProperty("role", "valBadge");
        ktVolVal->setFixedWidth(64);
        ktVolVal->setAlignment(Qt::AlignCenter);
        auto *ktVolSl = new TickSlider(0, 100, [ktCfg, ktVolVal](int v) {
            ktCfg->volumePct = v;
            ktVolVal->setText(QString("%1%").arg(v));
            UbiqueKeyTyper::applyConfig(*ktCfg);
        }, ktCard);
        ktVolSl->setValue(ktCfg->volumePct, false);
        ktGrid->addWidget(ktVolLbl, 1, 0);
        ktGrid->addWidget(ktVolSl, 1, 1);
        ktGrid->addWidget(ktVolVal, 1, 2);
        ktLay->addLayout(ktGrid);

        auto *ktOptRow = new QHBoxLayout();
        ktOptRow->setSpacing(16);
        auto *ktPitchSw = new UbiqueSwitch("Лёгкая вариация тона", ktCard);
        ktPitchSw->setChecked(ktCfg->randomPitch);
        auto *ktMonSw = new UbiqueSwitch("Слышать в своих наушниках (Мониторинг)", ktCard);
        ktMonSw->setChecked(ktCfg->monitorLocal);
        ktOptRow->addWidget(ktPitchSw, 1);
        ktOptRow->addWidget(ktMonSw, 1);
        ktLay->addLayout(ktOptRow);

        connect(ktEnableSw, &QAbstractButton::toggled, this, [ktCfg](bool on) {
            ktCfg->enabled = on;
            UbiqueKeyTyper::applyConfig(*ktCfg);
        });
        connect(ktPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [ktCfg, ktPresetCombo](int idx) {
            QString pid = ktPresetCombo->itemData(idx).toString();
            if (!pid.isEmpty()) {
                ktCfg->presetId = pid;
                UbiqueKeyTyper::applyConfig(*ktCfg);
            }
        });
        connect(ktPitchSw, &QAbstractButton::toggled, this, [ktCfg](bool on) {
            ktCfg->randomPitch = on;
            UbiqueKeyTyper::applyConfig(*ktCfg);
        });
        connect(ktMonSw, &QAbstractButton::toggled, this, [ktCfg](bool on) {
            ktCfg->monitorLocal = on;
            UbiqueKeyTyper::applyConfig(*ktCfg);
        });
        connect(ktTestBtn, &QPushButton::clicked, this, [ktCfg, ktEnableSw]() {
            if (!ktCfg->enabled) {
                ktCfg->enabled = true;
                ktEnableSw->setChecked(true);
                UbiqueKeyTyper::applyConfig(*ktCfg);
            }
            UbiqueKeyTyper::triggerTestKey();
        });

        m_miscKtCard = ktCard;

        // ---- UBIQUE HUD (INVISIBLE OVERLAY) CARD ----
        QVBoxLayout *hudLay = nullptr;
        auto *hudCard = makeBentoCard(w, "UBIQUE HUD (Чат поверх игры)", "INVISIBLE HUD", &hudLay);
        auto *hudDesc = new QLabel(
            "Прозрачный парящий чат Twitch поверх игр без рамок (GHOSTLINE) для стримеров с 1 монитором. "
            "Невидим для зрителей в OBS и пропускает клики сквозь себя.", hudCard);
        hudDesc->setProperty("role", "muted");
        hudDesc->setWordWrap(true);
        hudLay->addWidget(hudDesc);

        auto *hudChkGrid = new QGridLayout();
        hudChkGrid->setVerticalSpacing(8);
        hudChkGrid->setHorizontalSpacing(18);
        m_hudVisibleChk = new UbiqueSwitch("Показать HUD поверх игр", hudCard);
        m_hudVisibleChk->setChecked(initHud.visible);
        auto *hudHideChk = new UbiqueSwitch("Скрыть от захвата OBS", hudCard);
        hudHideChk->setChecked(initHud.hideFromCapture);
        m_hudLockChk = new UbiqueSwitch("Закрепить (сквозной клик)", hudCard);
        m_hudLockChk->setChecked(initHud.clickThrough);
        auto *hudChatChk = new UbiqueSwitch("Показывать чат Twitch", hudCard);
        hudChatChk->setChecked(initHud.showChat);
        auto *hudFadeChk = new UbiqueSwitch("Авто-затухание чата (18 с)", hudCard);
        hudFadeChk->setChecked(initHud.autoFadeChat);
        auto *hudStatusChk = new UbiqueSwitch("Верхняя полоса статуса", hudCard);
        hudStatusChk->setChecked(initHud.showStatusBar);
        auto *hudDaChk = new UbiqueSwitch("Показывать донаты над чатом", hudCard);
        hudDaChk->setChecked(initHud.showDonations);
        auto *hudDaPinChk = new UbiqueSwitch("Закрепить последний донат", hudCard);
        hudDaPinChk->setChecked(initHud.pinLastDonation);

        hudChkGrid->addWidget(m_hudVisibleChk, 0, 0);
        hudChkGrid->addWidget(hudChatChk,      0, 1);
        hudChkGrid->addWidget(m_hudLockChk,    1, 0);
        hudChkGrid->addWidget(hudFadeChk,      1, 1);
        hudChkGrid->addWidget(hudHideChk,      2, 0);
        hudChkGrid->addWidget(hudStatusChk,    2, 1);
        hudChkGrid->addWidget(hudDaChk,        3, 0);
        hudChkGrid->addWidget(hudDaPinChk,     3, 1);
        hudLay->addLayout(hudChkGrid);

        // Twitch channel row (aligned to exact 130px label column!)
        auto *twRow = new QHBoxLayout();
        twRow->setSpacing(10);
        auto *twLbl = new QLabel("Канал Twitch:", hudCard);
        twLbl->setStyleSheet("font-weight: 600;");
        twLbl->setFixedWidth(130);
        auto *twEdit = new QLineEdit(hudCard);
        twEdit->setPlaceholderText("Ник на Twitch (например, ktotakoyben)");
        twEdit->setText(initHud.twitchChannel);
        auto *twApplyBtn = new QPushButton("Применить", hudCard);
        twApplyBtn->setProperty("role", "accentCoral");
        twRow->addWidget(twLbl);
        twRow->addWidget(twEdit, 1);
        twRow->addWidget(twApplyBtn);
        hudLay->addLayout(twRow);

        // DonationAlerts widget link / secret token row (masked for stream safety!)
        auto *daRow = new QHBoxLayout();
        daRow->setSpacing(10);
        auto *daLbl = new QLabel("DonationAlerts:", hudCard);
        daLbl->setStyleSheet("font-weight: 600;");
        daLbl->setFixedWidth(130);
        auto *daEdit = new QLineEdit(hudCard);
        daEdit->setEchoMode(QLineEdit::PasswordEchoOnEdit);
        daEdit->setPlaceholderText("Ссылка на виджет «Оповещения» или секретный токен");
        daEdit->setText(initHud.daToken);
        auto *daApplyBtn = new QPushButton("Применить", hudCard);
        daApplyBtn->setProperty("role", "accentCoral");
        auto *daTestBtn = new QPushButton("💛 Тест", hudCard);
        daTestBtn->setProperty("role", "preset");
        daTestBtn->setToolTip("Показать тестовую плашку доната над чатом в HUD");
        daRow->addWidget(daLbl);
        daRow->addWidget(daEdit, 1);
        daRow->addWidget(daApplyBtn);
        daRow->addWidget(daTestBtn);
        hudLay->addLayout(daRow);

        // Opacity & Chat font size sliders
        auto *hudSlGrid = new QGridLayout();
        hudSlGrid->setVerticalSpacing(6);
        hudSlGrid->setHorizontalSpacing(10);
        hudSlGrid->setColumnMinimumWidth(0, 130);
        hudSlGrid->setColumnStretch(1, 1);

        auto *opLbl = new QLabel("Прозрачность HUD", hudCard);
        opLbl->setStyleSheet("font-weight: 500;");
        auto *opVal = new QLabel(QString("%1%").arg(initHud.opacityPct), hudCard);
        opVal->setProperty("role", "valBadge");
        opVal->setFixedWidth(64);
        opVal->setAlignment(Qt::AlignCenter);
        auto *opSl = new TickSlider(15, 100, [opVal](int v) {
            opVal->setText(QString("%1%").arg(v));
            auto c = UbiqueHud::getConfig();
            c.opacityPct = v;
            UbiqueHud::applyConfig(c);
        }, hudCard);
        opSl->setValue(initHud.opacityPct, false);
        hudSlGrid->addWidget(opLbl, 0, 0);
        hudSlGrid->addWidget(opSl, 0, 1);
        hudSlGrid->addWidget(opVal, 0, 2);

        auto *fsLbl = new QLabel("Шрифт чата", hudCard);
        fsLbl->setStyleSheet("font-weight: 500;");
        auto *fsVal = new QLabel(QString("%1 px").arg(initHud.chatFontSize), hudCard);
        fsVal->setProperty("role", "valBadge");
        fsVal->setFixedWidth(64);
        fsVal->setAlignment(Qt::AlignCenter);
        auto *fsSl = new TickSlider(11, 18, [fsVal](int v) {
            fsVal->setText(QString("%1 px").arg(v));
            auto c = UbiqueHud::getConfig();
            c.chatFontSize = v;
            UbiqueHud::applyConfig(c);
        }, hudCard);
        fsSl->setValue(initHud.chatFontSize, false);
        hudSlGrid->addWidget(fsLbl, 1, 0);
        hudSlGrid->addWidget(fsSl, 1, 1);
        hudSlGrid->addWidget(fsVal, 1, 2);
        hudLay->addLayout(hudSlGrid);

        // Corner snap presets (aligned to exact 130px label column matching sliders above!)
        auto *snapRow = new QHBoxLayout();
        snapRow->setSpacing(10);
        auto *snapLbl = new QLabel("Позиция:", hudCard);
        snapLbl->setStyleSheet("font-weight: 500;");
        snapLbl->setFixedWidth(130);
        snapRow->addWidget(snapLbl);
        auto *snapBtns = new QHBoxLayout();
        snapBtns->setSpacing(6);
        const QString snapNames[4] = {"↖ Лево-Верх", "↗ Право-Верх", "↙ Лево-Низ", "↘ Право-Низ"};
        for (int i = 0; i < 4; i++) {
            auto *sb = new QPushButton(snapNames[i], hudCard);
            sb->setProperty("role", "preset");
            snapBtns->addWidget(sb, 1);
            connect(sb, &QPushButton::clicked, this, [i]() { UbiqueHud::snapToCorner(i); });
        }
        snapRow->addLayout(snapBtns, 1);
        hudLay->addLayout(snapRow);

        auto *hudHint = new QLabel(
            "Совет: чтобы перетащить HUD мышкой в любое место, сними «Закрепить» (или нажми хоткей). "
            "Для отображения поверх игр используй режим «Окно без рамки» (Borderless Fullscreen).", hudCard);
        hudHint->setProperty("role", "muted");
        hudHint->setWordWrap(true);
        hudLay->addWidget(hudHint);

        auto applyHudFlags = [this, hudHideChk, hudChatChk, hudFadeChk, hudStatusChk, hudDaChk, hudDaPinChk]() {
            auto c = UbiqueHud::getConfig();
            c.visible = m_hudVisibleChk->isChecked();
            c.hideFromCapture = hudHideChk->isChecked();
            c.clickThrough = m_hudLockChk->isChecked();
            c.showChat = hudChatChk->isChecked();
            c.autoFadeChat = hudFadeChk->isChecked();
            c.showStatusBar = hudStatusChk->isChecked();
            c.showDonations = hudDaChk->isChecked();
            c.pinLastDonation = hudDaPinChk->isChecked();
            c.darkTheme = m_darkTheme;
            c.colorScheme = m_scheme;
            UbiqueHud::applyConfig(c);
        };
        connect(m_hudVisibleChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudHideChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(m_hudLockChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudChatChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudFadeChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudStatusChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudDaChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });
        connect(hudDaPinChk, &QAbstractButton::toggled, this, [applyHudFlags](bool) { applyHudFlags(); });

        auto applyDaToken = [daEdit, daApplyBtn]() {
            auto c = UbiqueHud::getConfig();
            c.daToken = daEdit->text().trimmed();
            UbiqueHud::applyConfig(c);
            daApplyBtn->setText("Сохранено ✓");
            QTimer::singleShot(1200, daApplyBtn, [daApplyBtn]() { daApplyBtn->setText("Применить"); });
        };
        connect(daApplyBtn, &QPushButton::clicked, this, applyDaToken);
        connect(daEdit, &QLineEdit::returnPressed, this, applyDaToken);
        connect(daTestBtn, &QPushButton::clicked, this, []() { UbiqueHud::triggerTestDonation(); });

        auto applyTwitchChan = [twEdit, twApplyBtn]() {
            auto c = UbiqueHud::getConfig();
            c.twitchChannel = twEdit->text().trimmed();
            UbiqueHud::applyConfig(c);
            twApplyBtn->setText("Сохранено ✓");
            QTimer::singleShot(1200, twApplyBtn, [twApplyBtn]() { twApplyBtn->setText("Применить"); });
        };
        connect(twApplyBtn, &QPushButton::clicked, this, applyTwitchChan);
        connect(twEdit, &QLineEdit::returnPressed, this, applyTwitchChan);

        m_hudOnlyCard = hudCard;

        // ---- WI-FI MOBILE REMOTE (STREAM DECK) CARD ----
        QVBoxLayout *remLay = nullptr;
        auto *remCard = makeBentoCard(w, "Веб-пульт (Телефон / Wi-Fi)", "REMOTE DECK", &remLay);
        auto *remDesc = new QLabel(
            "Управляй сценами OBS, громкостью микшера, мьютом микрофона, эфиром и настройками PNGTuber "
            "прямо с телефона по домашнему Wi-Fi — без программ и паролей.", remCard);
        remDesc->setProperty("role", "muted");
        remDesc->setWordWrap(true);
        remLay->addWidget(remDesc);

        UbiqueRemote::Config initRem = UbiqueRemote::getConfig();

        auto *remBody = new QHBoxLayout();
        remBody->setSpacing(14);

        auto *remLeft = new QVBoxLayout();
        remLeft->setSpacing(8);

        auto *remEnChk = new UbiqueSwitch("Включить веб-пульт в домашней Wi-Fi сети", remCard);
        remEnChk->setChecked(initRem.enabled);
        remLeft->addWidget(remEnChk);

        auto *portRow = new QHBoxLayout();
        portRow->setSpacing(8);
        auto *portLbl = new QLabel("Порт:", remCard);
        portLbl->setStyleSheet("font-weight: 600;");
        auto *portEdit = new QLineEdit(QString::number(initRem.port), remCard);
        portEdit->setFixedWidth(76);
        auto *portApply = new QPushButton("Применить", remCard);
        portApply->setProperty("role", "preset");
        portRow->addWidget(portLbl);
        portRow->addWidget(portEdit);
        portRow->addWidget(portApply);
        portRow->addStretch();
        remLeft->addLayout(portRow);

        auto *urlRow = new QHBoxLayout();
        urlRow->setSpacing(8);
        auto *urlEdit = new QLineEdit(UbiqueRemote::getAccessUrl(), remCard);
        urlEdit->setReadOnly(true);
        auto *copyBtn = new QPushButton("Копировать", remCard);
        copyBtn->setProperty("role", "accentCoral");
        urlRow->addWidget(urlEdit, 1);
        urlRow->addWidget(copyBtn);
        remLeft->addLayout(urlRow);

        auto *remHint = new QLabel(
            "Наведи камеру телефона на QR-код (ПК и телефон должны быть в одном Wi-Fi). "
            "При первом запуске разреши OBS в брандмауэре Windows для частной сети.", remCard);
        remHint->setProperty("role", "muted");
        remHint->setWordWrap(true);
        remLeft->addWidget(remHint);
        remLeft->addStretch();

        // Native QPainter QR Code widget
        class QrCodeWidget : public QWidget {
        public:
            explicit QrCodeWidget(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(124, 124); }
            void setUrl(const QString &url) { m_mat = UbiqueRemote::encodeQrMatrix(url); update(); }
        protected:
            void paintEvent(QPaintEvent *) override {
                QPainter p(this);
                p.setRenderHint(QPainter::Antialiasing, true);
                QPainterPath bg;
                bg.addRoundedRect(rect().adjusted(1, 1, -1, -1), 10, 10);
                p.fillPath(bg, QColor("#FFFFFF"));
                p.setPen(QPen(QColor(15, 23, 42, 30), 1.0));
                p.drawPath(bg);
                if (m_mat.empty()) return;
                int n = (int)m_mat.size();
                int pad = 10;
                qreal cell = (qreal)(width() - pad * 2) / (qreal)n;
                p.setPen(Qt::NoPen);
                p.setBrush(QColor("#0F172A"));
                for (int r = 0; r < n; r++) {
                    for (int c = 0; c < n; c++) {
                        if (m_mat[r][c]) {
                            p.drawRect(QRectF(pad + c * cell, pad + r * cell, cell + 0.35, cell + 0.35));
                        }
                    }
                }
            }
        private:
            std::vector<std::vector<bool>> m_mat;
        };

        auto *qrWidget = new QrCodeWidget(remCard);
        qrWidget->setUrl(UbiqueRemote::getAccessUrl());

        remBody->addLayout(remLeft, 1);
        remBody->addWidget(qrWidget, 0, Qt::AlignTop);
        remLay->addLayout(remBody);

        auto applyRemCfg = [remEnChk, portEdit, urlEdit, qrWidget]() {
            UbiqueRemote::Config c = UbiqueRemote::getConfig();
            c.enabled = remEnChk->isChecked();
            bool ok = false;
            int p = portEdit->text().trimmed().toInt(&ok);
            if (ok && p >= 1024 && p <= 65535) c.port = p;
            UbiqueRemote::applyConfig(c);
            QString u = UbiqueRemote::getAccessUrl();
            urlEdit->setText(u);
            qrWidget->setUrl(u);
        };
        connect(remEnChk, &QAbstractButton::toggled, this, [applyRemCfg](bool) { applyRemCfg(); });
        connect(portApply, &QPushButton::clicked, this, [applyRemCfg]() { applyRemCfg(); });
        connect(portEdit, &QLineEdit::returnPressed, this, [applyRemCfg]() { applyRemCfg(); });
        connect(copyBtn, &QPushButton::clicked, this, [urlEdit, copyBtn]() {
            if (auto *cb = QGuiApplication::clipboard()) cb->setText(urlEdit->text());
            copyBtn->setText("Скопировано ✓");
            QTimer::singleShot(1200, copyBtn, [copyBtn]() { copyBtn->setText("Копировать"); });
        });

        m_miscRemCard = remCard;

        QVBoxLayout *cLay = nullptr;
        auto *card = makeBentoCard(w, "Аппаратные настройки камеры", "DIRECTSHOW", &cLay);

        auto *desc = new QLabel(
            "Сохраняет экспозицию, фокус, баланс белого, яркость, контраст, резкость и Gain "
            "вместе с флагами Авто/Ручной. Защищает от сброса настроек на Logitech и других USB-вебках.", card);
        desc->setProperty("role", "muted");
        desc->setWordWrap(true);
        cLay->addWidget(desc);

        auto *devRow = new QHBoxLayout();
        auto *camCombo = new QComboBox(card);
        styleCombo(camCombo, false);
        auto *btnRefresh = new QPushButton("Обновить", card);
        btnRefresh->setProperty("role", "preset");
        auto *camLbl = new QLabel("Камера:", card);
        camLbl->setStyleSheet("font-weight: 500;");
        devRow->addWidget(camLbl);
        devRow->addWidget(camCombo, 1);
        devRow->addWidget(btnRefresh);
        cLay->addLayout(devRow);

        auto *statusLbl = new QLabel("Готово к работе", card);
        statusLbl->setStyleSheet("color: #EC5B2A; font-family: 'Cascadia Mono', Consolas, monospace; font-size: 11px; font-weight: 600;");

        auto populateCams = [camCombo]() {
            QString prev = camCombo->currentData().toString();
            camCombo->blockSignals(true);
            camCombo->clear();
            QList<UbiqueDShow::CameraInfo> cams = UbiqueDShow::listCameras();
            if (cams.isEmpty()) {
                camCombo->addItem("(Камеры не найдены)", "");
            } else {
                for (const auto &c : cams) camCombo->addItem(c.displayName, c.devicePath);
            }
            int idx = camCombo->findData(prev);
            if (idx >= 0) camCombo->setCurrentIndex(idx);
            camCombo->blockSignals(false);
        };
        populateCams();

        connect(btnRefresh, &QPushButton::clicked, this, [populateCams, statusLbl]() {
            populateCams();
            statusLbl->setText("Список камер обновлён");
        });

        connect(camCombo, &QComboBox::currentIndexChanged, this, [this, camCombo](int idx) {
            if (idx >= 0) applyString("hw_cam_device", camCombo->itemData(idx).toString());
        });

        m_loaders.push_back([camCombo](obs_data_t *s) {
            QString saved = QString::fromUtf8(obs_data_get_string(s, "hw_cam_device"));
            int idx = camCombo->findData(saved);
            if (idx < 0 && !saved.isEmpty()) idx = camCombo->findText(saved);
            if (idx >= 0) {
                camCombo->blockSignals(true);
                camCombo->setCurrentIndex(idx);
                camCombo->blockSignals(false);
            }
        });

        auto *slotsGrid = new QGridLayout();
        slotsGrid->setSpacing(8);
        const QString slotTitles[2] = {"Слот 1 · День", "Слот 2 · Вечер / Лампа"};

        for (int i = 1; i <= 2; i++) {
            auto *lbl = new QLabel(slotTitles[i - 1], card);
            lbl->setStyleSheet("font-weight: 700; font-size: 13px;");
            auto *btnSave = new QPushButton("Сохранить текущие", card);
            auto *btnApply = new QPushButton("Применить", card);
            btnSave->setProperty("role", "preset");
            btnApply->setProperty("role", "accentCoral");

            slotsGrid->addWidget(lbl, i - 1, 0);
            slotsGrid->addWidget(btnSave, i - 1, 1);
            slotsGrid->addWidget(btnApply, i - 1, 2);

            connect(btnSave, &QPushButton::clicked, this, [this, camCombo, i, statusLbl]() {
                QString dev = camCombo->currentData().toString();
                statusLbl->setText("Чтение параметров камеры...");
                QPointer<UbiqueCamDialog> selfPtr(this);
                QPointer<QLabel> lblPtr(statusLbl);

                if (g_shuttingDown.load()) return;
                g_bgThreads.fetch_add(1);
                std::thread([selfPtr, lblPtr, dev, i]() {
                    QString err;
                    QString json = UbiqueDShow::captureCameraSettingsJson(dev, &err);
                    if (!g_shuttingDown.load() && qApp) {
                        QMetaObject::invokeMethod(qApp, [selfPtr, lblPtr, json, err, i]() {
                            if (g_shuttingDown.load() || !selfPtr) return;
                            if (json.isEmpty()) {
                                if (lblPtr) lblPtr->setText("Ошибка: " + err);
                            } else {
                                QString key = QString("hw_slot_%1").arg(i);
                                selfPtr->applyString(key.toUtf8().constData(), json);
                                if (lblPtr) lblPtr->setText(QString("✓ Настройки камеры сохранены в Слот %1").arg(i));
                            }
                        }, Qt::QueuedConnection);
                    }
                    g_bgThreads.fetch_sub(1);
                }).detach();
            });

            connect(btnApply, &QPushButton::clicked, this, [this, i, statusLbl]() {
                statusLbl->setText("Применение параметров...");
                QPointer<QLabel> lblPtr(statusLbl);
                applyHwCameraSlotAsync(m_filter.load(), i, [lblPtr, i](bool ok, const QString &err) {
                    if (!lblPtr) return;
                    if (ok) lblPtr->setText(QString("✓ Применён аппаратный Слот %1").arg(i));
                    else lblPtr->setText("Ошибка: " + err);
                });
            });
        }
        cLay->addLayout(slotsGrid);
        cLay->addWidget(statusLbl);
        lay->addWidget(card);

        QVBoxLayout *autoLay = nullptr;
        auto *autoCard = makeBentoCard(w, "Авто-восстановление при запуске OBS", "STARTUP", &autoLay);
        auto *autoGrid = new QGridLayout();
        autoGrid->setVerticalSpacing(8);
        addCheckRow(autoGrid, 0, "Автоматически применять пресет камеры при запуске OBS", "hw_auto_apply");
        addComboRow(autoGrid, 1, "Слот при запуске", "hw_auto_slot", {
            {"Слот 1: День", 1},
            {"Слот 2: Вечер / Лампа", 2}
        });
        autoLay->addLayout(autoGrid);

        auto *tip = new QLabel(
            "Настрой камеру один раз в OBS (Свойства веб-камеры → Настроить видео), "
            "нажми «Сохранить текущие». Теперь при сбросе достаточно нажать «Применить» здесь или в док-панели.", autoCard);
        tip->setProperty("role", "muted");
        tip->setWordWrap(true);
        autoLay->addWidget(tip);

        lay->addWidget(autoCard);

        // Full OBS Setup Backup / Restore Card (moved to System tab!)
        QVBoxLayout *bkLay = nullptr;
        auto *bkCard = makeBentoCard(w, "Полный бэкап сетапа OBS (1 файл)", "FULL BACKUP", &bkLay);
        auto *bkDesc = new QLabel(
            "Упаковывает текущую коллекцию сцен OBS целиком (все сцены, источники, фильтры, UBIQUE CAM и VOICE) "
            "вместе со всеми локальными картинками, модельками PNGTuber и фонами в один .zip архив.", bkCard);
        bkDesc->setProperty("role", "muted");
        bkDesc->setWordWrap(true);
        bkDesc->setMinimumHeight(40);
        bkLay->addWidget(bkDesc);

        auto *bkBtns = new QHBoxLayout();
        bkBtns->setSpacing(10);
        auto *btnExp = new QPushButton("⬇ Экспорт всего сетапа (.zip)", bkCard);
        btnExp->setProperty("role", "primaryDark");
        btnExp->setMinimumHeight(36);
        auto *btnImp = new QPushButton("⬆ Импорт сетапа (.zip)", bkCard);
        btnImp->setProperty("role", "accentCoral");
        btnImp->setMinimumHeight(36);
        bkBtns->addWidget(btnExp, 1);
        bkBtns->addWidget(btnImp, 1);
        bkLay->addLayout(bkBtns);

        auto *bkStatus = new QLabel("Готово к экспорту или переносу на другой ПК", bkCard);
        bkStatus->setProperty("role", "muted");
        bkStatus->setWordWrap(true);
        bkStatus->setMinimumHeight(20);
        bkLay->addWidget(bkStatus);

        connect(btnExp, &QPushButton::clicked, this, [this, bkStatus]() {
            QString zipPath = QFileDialog::getSaveFileName(
                this, "Сохранить полный бэкап OBS", "UBIQUE_OBS_Setup.zip", "ZIP архив (*.zip)");
            if (zipPath.isEmpty()) return;
            bkStatus->setStyleSheet("color: #EC5B2A; font-weight: 700; font-size: 12px;");
            bkStatus->setText("Упаковка сцен и ресурсов...");
            qApp->processEvents();
            QString summary, err;
            if (UbiqueBackup::exportFullSetupZip(zipPath, &summary, &err)) {
                bkStatus->setStyleSheet("color: #16A34A; font-weight: 700; font-size: 12px;");
                bkStatus->setText("✓ " + summary);
            } else {
                bkStatus->setStyleSheet("color: #DC2626; font-weight: 700; font-size: 12px;");
                bkStatus->setText("Ошибка: " + err);
            }
        });

        connect(btnImp, &QPushButton::clicked, this, [this, bkStatus]() {
            QString zipPath = QFileDialog::getOpenFileName(
                this, "Выбрать архив бэкапа OBS", "", "ZIP архив (*.zip)");
            if (zipPath.isEmpty()) return;
            bkStatus->setStyleSheet("color: #EC5B2A; font-weight: 700; font-size: 12px;");
            bkStatus->setText("Распаковка и восстановление путей...");
            qApp->processEvents();
            QString impName, summary, err;
            if (UbiqueBackup::importFullSetupZip(zipPath, &impName, &summary, &err)) {
                bkStatus->setStyleSheet("color: #16A34A; font-weight: 700; font-size: 12px;");
                bkStatus->setText("✓ " + summary);
            } else {
                bkStatus->setStyleSheet("color: #DC2626; font-weight: 700; font-size: 12px;");
                bkStatus->setText("Ошибка: " + err);
            }
        });

        lay->addWidget(bkCard);

        // About / Author Credit Card (ktotakoyben + Original UBIQUE Brand Mark)
        QVBoxLayout *abLay = nullptr;
        auto *abCard = makeBentoCard(w, "О плагине", "CREDITS", &abLay);
        auto *abRow = new QHBoxLayout();
        abRow->setSpacing(12);
        auto *abLogo = new UbiqueLogoWidget(44, m_darkTheme, abCard);
        auto *abTxt = new QLabel(
            QString("<b>UBIQUE Studio v%1</b> — создано <b>ktotakoyben</b><br>"
                    "<span style='color:#64748B;'>github.com/ktotakoyben/UBIQUE-CAM</span>")
                .arg(UBIQUE_CAM_VERSION), abCard);
        abTxt->setTextFormat(Qt::RichText);
        abTxt->setWordWrap(true);
        abRow->addWidget(abLogo, 0, Qt::AlignVCenter);
        abRow->addWidget(abTxt, 1, Qt::AlignVCenter);
        abLay->addLayout(abRow);
        lay->addWidget(abCard);

        lay->addStretch();
        return w;
    }

    // PAGE 7: UBIQUE VOICE (1-Click Broadcast Mic Enhancer + Auto-Calibrate)
    void applyVoiceBatch(const std::function<void(obs_data_t *)> &fn, bool reloadUi = false)
    {
        obs_source_t *ref = nullptr;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (!g_voices.empty()) {
                obs_source_t *src = ubique_voice_get_source(g_voices.front());
                if (src) ref = obs_source_get_ref(src);
            }
        }
        if (!ref) return;
        if (obs_data_t *s = obs_source_get_settings(ref)) {
            fn(s);
            obs_source_update(ref, s);
            obs_data_release(s);
        }
        obs_source_release(ref);
        if (reloadUi) loadVoiceSettings();
    }

    void addVoiceSliderRow(QGridLayout *grid, int row, const QString &label,
                           const char *key, double minV, double maxV, double scale,
                           const QString &suffix)
    {
        auto *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: 500;");
        auto *valLbl = new QLabel(this);
        valLbl->setProperty("role", "valBadge");
        valLbl->setFixedWidth(72);
        valLbl->setAlignment(Qt::AlignCenter);

        auto *sl = new TickSlider(
            (int)std::round(minV * scale),
            (int)std::round(maxV * scale),
            [this, key, scale, valLbl, suffix](int v) {
                double realV = (double)v / scale;
                valLbl->setText(QString::number(realV, 'f', scale >= 10.0 ? 1 : 0) + suffix);
                applyVoiceBatch([key, realV](obs_data_t *s) { obs_data_set_double(s, key, realV); });
            },
            this);

        grid->addWidget(lbl, row, 0);
        grid->addWidget(sl, row, 1);
        grid->addWidget(valLbl, row, 2);

        m_voiceLoaders.push_back([sl, valLbl, key, scale, suffix](obs_data_t *s) {
            double realV = obs_data_get_double(s, key);
            sl->setValue((int)std::round(realV * scale), false);
            valLbl->setText(QString::number(realV, 'f', scale >= 10.0 ? 1 : 0) + suffix);
        });
    }

    QWidget *buildVoicePage()
    {
        auto *w = new QWidget(this);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(2, 2, 10, 8);
        lay->setSpacing(12);

        // Always-visible Microphone selector & Clean Start card
        QVBoxLayout *micSelLay = nullptr;
        auto *micSelCard = makeBentoCard(w, "Микрофон для обработки UBIQUE VOICE", "CLEAN START", &micSelLay);
        auto *micPickRow = new QHBoxLayout();
        micPickRow->setSpacing(8);
        auto *micPickCombo = new QComboBox(micSelCard);
        auto populateMicPick = [micPickCombo]() {
            micPickCombo->clear();
            const QStringList mics = UbiqueScenes::listAudioSources();
            for (const QString &m : mics) {
                bool hasV = false;
                if (obs_source_t *s = obs_get_source_by_name(m.toUtf8().constData())) {
                    if (obs_source_t *f = obs_source_get_filter_by_name(s, "UBIQUE VOICE")) {
                        hasV = true;
                        obs_source_release(f);
                    }
                    obs_source_release(s);
                }
                micPickCombo->addItem((hasV ? "✓ " : "● ") + m, QString("existing:%1").arg(m));
            }
            micPickCombo->addItem("🎙 Создать микрофон (По умолчанию) в текущей сцене", "create_default:");
        };
        populateMicPick();
        auto *btnRefMic = new QPushButton("↻", micSelCard);
        btnRefMic->setProperty("role", "preset");
        btnRefMic->setFixedWidth(32);
        btnRefMic->setToolTip("Обновить список микрофонов");
        connect(btnRefMic, &QPushButton::clicked, this, populateMicPick);
        auto *btnAttachMic = new QPushButton("✨ Подключить", micSelCard);
        btnAttachMic->setProperty("role", "accentCoral");
        btnAttachMic->setFixedHeight(32);
        auto *micSelStatus = new QLabel(micSelCard);
        micSelStatus->setProperty("role", "muted");
        micSelStatus->setVisible(false);

        connect(btnAttachMic, &QPushButton::clicked, this, [this, micPickCombo, micSelStatus, populateMicPick]() {
            QString raw = micPickCombo->currentData().toString();
            int sep = raw.indexOf(':');
            QString kind = sep >= 0 ? raw.left(sep) : "";
            QString val  = sep >= 0 ? raw.mid(sep + 1) : "";

            obs_source_t *micSrc = nullptr;
            if (kind == "existing" && !val.isEmpty()) {
                micSrc = obs_get_source_by_name(val.toUtf8().constData());
            } else if (kind == "create_default") {
                obs_source_t *curScSrc = obs_frontend_get_current_scene();
                obs_scene_t *curSc = curScSrc ? obs_scene_from_source(curScSrc) : nullptr;
                if (curSc) {
                    const char *mn = "[UBIQUE] Микрофон";
                    micSrc = obs_get_source_by_name(mn);
                    if (!micSrc) {
                        obs_data_t *ms = obs_data_create();
                        obs_data_set_string(ms, "device_id", "default");
                        micSrc = obs_source_create("wasapi_input_capture", mn, ms, nullptr);
                        obs_data_release(ms);
                    }
                    if (micSrc && !obs_scene_find_source(curSc, mn)) {
                        obs_scene_add(curSc, micSrc);
                    }
                }
                if (curScSrc) obs_source_release(curScSrc);
            }
            if (!micSrc) {
                micSelStatus->setText("⚠ Не удалось подключить микрофон.");
                micSelStatus->setVisible(true);
                return;
            }
            obs_source_t *ex = obs_source_get_filter_by_name(micSrc, "UBIQUE VOICE");
            if (!ex) {
                obs_source_t *flt = obs_source_create("ubique_voice_filter", "UBIQUE VOICE", nullptr, nullptr);
                if (flt) {
                    obs_source_filter_add(micSrc, flt);
                    obs_source_release(flt);
                }
            } else {
                obs_source_release(ex);
            }
            QString attachedMic = QString::fromUtf8(obs_source_get_name(micSrc));
            obs_source_release(micSrc);
            loadVoiceSettings();
            populateMicPick();
            micSelStatus->setText("✅ Подключено: " + attachedMic);
            micSelStatus->setVisible(true);
        });
        micPickRow->addWidget(micPickCombo, 1);
        micPickRow->addWidget(btnRefMic);
        micPickRow->addWidget(btnAttachMic);
        micSelLay->addLayout(micPickRow);
        micSelLay->addWidget(micSelStatus);
        lay->addWidget(micSelCard);

        // Minimal hint shown only when no voice filter is attached yet
        auto *voiceHint = new QLabel(
            "Выбери микрофон выше и нажми «✨ Подключить» — здесь сразу откроются пресеты, Pro EQ и автонастройка голоса.", w);
        voiceHint->setProperty("role", "muted");
        voiceHint->setWordWrap(true);
        m_voiceMissingCard = voiceHint;
        lay->addWidget(m_voiceMissingCard);

        // Main active Voice controls container
        m_voiceActiveWrap = new QWidget(w);
        auto *vLay = new QVBoxLayout(m_voiceActiveWrap);
        vLay->setContentsMargins(0, 0, 0, 0);
        vLay->setSpacing(12);

        // Top Card: Mode Switch (Simple / Pro Studio) + A/B + Listen + RNNoise + Health Traffic Light + Meters
        QVBoxLayout *topLay = nullptr;
        auto *topCard = makeBentoCard(m_voiceActiveWrap, "Студийная обработка голоса", "LIVE DSP • 0ms", &topLay);

        auto *modeRow = new QHBoxLayout();
        modeRow->setSpacing(8);
        auto *vModeSeg = new QFrame(topCard);
        vModeSeg->setProperty("role", "segTrack");
        auto *vModeSegLay = new QHBoxLayout(vModeSeg);
        vModeSegLay->setContentsMargins(3, 3, 3, 3);
        vModeSegLay->setSpacing(2);
        m_voiceModeSimpleBtn = new QPushButton("Простой", vModeSeg);
        m_voiceModeProBtn = new QPushButton("Pro Studio", vModeSeg);
        m_voiceModeSimpleBtn->setProperty("role", "segPill");
        m_voiceModeProBtn->setProperty("role", "segPill");
        m_voiceModeSimpleBtn->setCheckable(true);
        m_voiceModeProBtn->setCheckable(true);
        m_voiceModeSimpleBtn->setChecked(true);
        vModeSegLay->addWidget(m_voiceModeSimpleBtn);
        vModeSegLay->addWidget(m_voiceModeProBtn);

        m_voiceHealthBadge = new QLabel("○ Тишина", topCard);
        m_voiceHealthBadge->setStyleSheet(
            "background-color: rgba(148,163,184,0.22); color: #64748B; border-radius: 8px; "
            "padding: 3px 10px; font-size: 10px; font-weight: 800;");

        modeRow->addWidget(vModeSeg);
        modeRow->addStretch();
        modeRow->addWidget(m_voiceHealthBadge);
        topLay->addLayout(modeRow);

        auto *actionRow = new QHBoxLayout();
        actionRow->setSpacing(6);
        m_voiceBypassBtn = new QPushButton("● ВКЛ (A/B)", topCard);
        m_voiceBypassBtn->setProperty("role", "modePill");
        m_voiceBypassBtn->setCheckable(true);

        m_voiceMonitorBtn = new QPushButton("🎧 Послушать себя", topCard);
        m_voiceMonitorBtn->setProperty("role", "modePill");
        m_voiceMonitorBtn->setCheckable(true);
        m_voiceMonitorBtn->setToolTip("Включает мониторинг микрофона в наушники (авто-выключится при закрытии окна)");

        m_rnnoiseBtn = new QPushButton("AI Шумодав (RNNoise)", topCard);
        m_rnnoiseBtn->setProperty("role", "modePill");
        m_rnnoiseBtn->setCheckable(true);
        m_rnnoiseBtn->setToolTip("Подключает встроенный нейросетевой шумодав OBS RNNoise перед UBIQUE VOICE");

        m_voiceCalibBtn = new QPushButton("✦ Умная настройка", topCard);
        m_voiceCalibBtn->setProperty("role", "accentCoral");
        m_voiceCalibBtn->setFixedHeight(32);
        m_voiceCalibBtn->setToolTip("За 4 сек измеряет шум комнаты, громкость, динамику и 48-полосный спектр микрофона, подстраивая EQ, гейт, компрессию и RNNoise");

        m_voiceGrLbl = nullptr;

        actionRow->addWidget(m_voiceBypassBtn, 1);
        actionRow->addWidget(m_voiceMonitorBtn, 1);
        actionRow->addWidget(m_rnnoiseBtn, 1);
        actionRow->addWidget(m_voiceCalibBtn, 1);
        topLay->addLayout(actionRow);

        auto *metersGrid = new QGridLayout();
        metersGrid->setVerticalSpacing(4);
        metersGrid->setHorizontalSpacing(10);
        metersGrid->setColumnMinimumWidth(0, 74);
        metersGrid->setColumnStretch(1, 1);
        auto *inL = new QLabel("До (Вход)", topCard);
        inL->setProperty("role", "muted");
        auto *outL = new QLabel("После", topCard);
        outL->setStyleSheet("font-size: 11px; font-weight: 700;");
        m_voiceInVu = new BentoVuMeter(m_darkTheme, topCard);
        m_voiceOutVu = new BentoVuMeter(m_darkTheme, topCard);
        metersGrid->addWidget(inL, 0, 0);
        metersGrid->addWidget(m_voiceInVu, 0, 1);
        metersGrid->addWidget(outL, 1, 0);
        metersGrid->addWidget(m_voiceOutVu, 1, 1);
        topLay->addLayout(metersGrid);

        // Quick Voice FX bar (hotkeys supported!)
        auto *fxRow = new QHBoxLayout();
        fxRow->setSpacing(6);
        auto *fxLbl = new QLabel("Быстрые FX:", topCard);
        fxLbl->setProperty("role", "muted");
        fxRow->addWidget(fxLbl);
        const QString fxNames[4] = {"Выкл", "Рация (Lo-Fi)", "Эхо / Зал", "Мегафон"};
        for (int i = 0; i < 4; i++) {
            auto *fb = new QPushButton(fxNames[i], topCard);
            fb->setProperty("role", "modePill");
            fb->setCheckable(true);
            m_voiceFxBtns[i] = fb;
            fxRow->addWidget(fb);
            connect(fb, &QPushButton::clicked, this, [this, i]() {
                applyVoiceBatch([i](obs_data_t *s) { obs_data_set_int(s, "voice_fx", i); });
            });
        }
        fxRow->addStretch();
        topLay->addLayout(fxRow);

        m_voiceCalibStatus = new QLabel("Нажми «✦ Умная настройка», чтобы плагин за 4 с проанализировал шум, громкость и тембр микрофона.", topCard);
        m_voiceCalibStatus->setProperty("role", "muted");
        m_voiceCalibStatus->setWordWrap(true);
        topLay->addWidget(m_voiceCalibStatus);
        vLay->addWidget(topCard);

        connect(m_voiceBypassBtn, &QPushButton::clicked, this, [this]() {
            bool en = m_voiceBypassBtn->isChecked();
            applyVoiceBatch([en](obs_data_t *s) { obs_data_set_bool(s, "voice_enabled", en); });
        });

        connect(m_voiceMonitorBtn, &QPushButton::clicked, this, [this]() {
            obs_source_t *parent = getVoiceParentSourceRef();
            if (!parent) {
                m_voiceMonitorBtn->setChecked(false);
                return;
            }
            if (!m_micMonitorActive) {
                m_origMonitorType = obs_source_get_monitoring_type(parent);
                obs_source_set_monitoring_type(parent, OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT);
                m_micMonitorActive = true;
                m_voiceMonitorBtn->setChecked(true);
                m_voiceMonitorBtn->setText("🎧 Прослушка ВКЛ");
            } else {
                stopMicMonitorIfActive();
            }
            obs_source_release(parent);
        });

        connect(m_rnnoiseBtn, &QPushButton::clicked, this, [this]() {
            bool want = m_rnnoiseBtn->isChecked();
            setObsRnnoiseEnabled(want);
            bool actual = isObsRnnoiseEnabled();
            m_rnnoiseBtn->setChecked(actual);
        });

        connect(m_voiceCalibBtn, &QPushButton::clicked, this, [this]() {
            if (m_calibPhase != 0) return;
            m_calibPhase = 1;
            m_calibTicks = 0;
            m_calibNoiseSum = 0.0f;
            m_calibNoiseN = 0;
            m_calibSpeechMax = -100.0f;
            m_calibSpeechSum = 0.0f;
            m_calibSpeechN = 0;
            std::memset(m_calibRtaSum, 0, sizeof(m_calibRtaSum));
            m_calibRtaN = 0;
            m_voiceCalibBtn->setEnabled(false);
            m_voiceCalibStatus->setStyleSheet("color: #EC5B2A; font-weight: 700; font-size: 11px;");
            m_voiceCalibStatus->setText("Шаг 1/2: ПОМОЛЧИ 2 секунды — измеряю шум комнаты...");
        });

        // Stacked Simple Mode vs Pro Studio Mode (dynamic height so Simple Mode has zero empty void!)
        m_voiceModeStack = new QStackedWidget(m_voiceActiveWrap);
        m_voiceModeStack->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);

        // --- SUBPAGE 0: SIMPLE MODE (5 Presets + 3 Macro Sliders) ---
        auto *simpleW = new QWidget(m_voiceModeStack);
        auto *simpleLay = new QHBoxLayout(simpleW);
        simpleLay->setContentsMargins(0, 0, 0, 0);
        simpleLay->setSpacing(12);
        simpleLay->setAlignment(Qt::AlignTop);

        QVBoxLayout *prLay = nullptr;
        auto *prCard = makeBentoCard(simpleW, "Пресеты в 1 клик", "BROADCAST EQ", &prLay);
        struct VoicePresetDef { QString title; double clean, tone, punch; };
        const VoicePresetDef vPresets[5] = {
            {"Подкаст / Радио  •  тёплый бархатный голос",    45.0, 72.0, 60.0},
            {"Стрим / Игры  •  чётко поверх игр + анти-клик", 60.0, 68.0, 68.0},
            {"Воздух (Air)  •  кристальный верх (Fresh Air)", 35.0, 80.0, 45.0},
            {"Тихий / Ночной  •  вытягивает тихую речь",      40.0, 58.0, 78.0},
            {"Рация (Lo-Fi)  •  эффект рации для рофлов",     50.0, 85.0, 75.0}
        };
        for (int i = 0; i < 5; i++) {
            auto *btn = new QPushButton(vPresets[i].title, prCard);
            btn->setProperty("role", "modePill");
            btn->setCheckable(true);
            btn->setStyleSheet("text-align: left; padding: 7px 12px;");
            m_voicePresetBtns[i] = btn;
            prLay->addWidget(btn);
            const auto def = vPresets[i];
            connect(btn, &QPushButton::clicked, this, [this, i, def]() {
                applyVoiceBatch([i, def](obs_data_t *s) {
                    obs_data_set_bool(s, "voice_enabled", true);
                    obs_data_set_bool(s, "voice_pro_mode", false);
                    obs_data_set_int(s, "voice_preset", i);
                    obs_data_set_double(s, "voice_clean", def.clean);
                    obs_data_set_double(s, "voice_tone", def.tone);
                    obs_data_set_double(s, "voice_punch", def.punch);
                }, true);
            });
        }
        prLay->addStretch();

        QVBoxLayout *slLay = nullptr;
        auto *slCard = makeBentoCard(simpleW, "Основные настройки", "SIMPLE TUNE", &slLay);
        auto *sGrid = new QGridLayout();
        sGrid->setVerticalSpacing(8);
        sGrid->setHorizontalSpacing(10);
        sGrid->setColumnMinimumWidth(0, 118);
        sGrid->setColumnStretch(1, 1);
        int sr = 0;
        addVoiceSliderRow(sGrid, sr++, "Шумодав", "voice_clean", 0, 100, 1, "%");
        addVoiceSliderRow(sGrid, sr++, "Голос / Воздух", "voice_tone", 0, 100, 1, "%");
        addVoiceSliderRow(sGrid, sr++, "Плотность", "voice_punch", 0, 100, 1, "%");
        addVoiceSliderRow(sGrid, sr++, "Громкость", "voice_gain_db", -12, 18, 2, " дБ");
        addVoiceSliderRow(sGrid, sr++, "Фон комнаты", "voice_noise_floor", -70, -25, 1, " дБ");
        slLay->addLayout(sGrid);

        auto *vHint = new QLabel(
            "Цепочка: AI RNNoise → HPF 85 Гц → Экспандер → 4-полосный EQ + Air → Де-эссер → Компрессор → Лимитер -1 дБ.",
            slCard);
        vHint->setProperty("role", "muted");
        vHint->setWordWrap(true);
        slLay->addWidget(vHint);
        slLay->addStretch();

        simpleLay->addWidget(prCard, 1);
        simpleLay->addWidget(slCard, 1);
        m_voiceModeStack->addWidget(simpleW);

        // --- SUBPAGE 1: PRO STUDIO (FabFilter Pro-Q3 Interactive EQ + Pro Dynamics) ---
        auto *proW = new QWidget(m_voiceModeStack);
        auto *proLay = new QVBoxLayout(proW);
        proLay->setContentsMargins(0, 0, 0, 0);
        proLay->setSpacing(12);

        QVBoxLayout *eqLay = nullptr;
        auto *eqCard = makeBentoCard(proW, "Параметрический эквалайзер (Pro-Q Style)", "6 BANDS • LIVE RTA", &eqLay);
        m_proEq = new ProEqWidget([this](int idx, const ubique_eq_band_cfg &b) {
            applyVoiceBatch([idx, b](obs_data_t *s) {
                obs_data_set_bool(s, "voice_pro_mode", true);
                char k[32];
                snprintf(k, sizeof(k), "eq_%d_en", idx);   obs_data_set_bool(s, k, b.enabled);
                snprintf(k, sizeof(k), "eq_%d_freq", idx); obs_data_set_double(s, k, b.freq);
                snprintf(k, sizeof(k), "eq_%d_gain", idx); obs_data_set_double(s, k, b.gain_db);
                snprintf(k, sizeof(k), "eq_%d_q", idx);    obs_data_set_double(s, k, b.q);
            });
        }, eqCard);
        eqLay->addWidget(m_proEq);

        auto *eqFoot = new QHBoxLayout();
        auto *eqHelp = new QLabel("Тяни точки мышкой (Частота / дБ)  •  Колёсико = Q  •  ПКМ = Вкл/Выкл  •  2× клик = Сброс", eqCard);
        eqHelp->setProperty("role", "muted");
        auto *btnResetEq = new QPushButton("Сбросить EQ", eqCard);
        btnResetEq->setProperty("role", "dangerGhost");
        connect(btnResetEq, &QPushButton::clicked, this, [this]() {
            const double defF[6] = {85.0, 130.0, 340.0, 1200.0, 3400.0, 10500.0};
            const double defG[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
            const double defQ[6] = {0.71, 0.71, 1.4, 1.2, 1.1, 0.71};
            applyVoiceBatch([defF, defG, defQ](obs_data_t *s) {
                obs_data_set_bool(s, "voice_pro_mode", true);
                for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
                    char k[32];
                    snprintf(k, sizeof(k), "eq_%d_en", i);   obs_data_set_bool(s, k, true);
                    snprintf(k, sizeof(k), "eq_%d_freq", i); obs_data_set_double(s, k, defF[i]);
                    snprintf(k, sizeof(k), "eq_%d_gain", i); obs_data_set_double(s, k, defG[i]);
                    snprintf(k, sizeof(k), "eq_%d_q", i);    obs_data_set_double(s, k, defQ[i]);
                }
            }, true);
        });
        eqFoot->addWidget(eqHelp);
        eqFoot->addStretch();
        eqFoot->addWidget(btnResetEq);
        eqLay->addLayout(eqFoot);
        proLay->addWidget(eqCard);

        // 2-Column Pro Dynamics Bento Row
        auto *dynRow = new QHBoxLayout();
        dynRow->setSpacing(12);

        QVBoxLayout *compLay = nullptr;
        auto *compCard = makeBentoCard(proW, "Компрессор и Лимитер", "DYNAMICS", &compLay);
        auto *cGrid = new QGridLayout();
        cGrid->setVerticalSpacing(6);
        cGrid->setHorizontalSpacing(10);
        cGrid->setColumnMinimumWidth(0, 110);
        cGrid->setColumnStretch(1, 1);
        int cr = 0;
        addVoiceSliderRow(cGrid, cr++, "Порог (Thresh)", "pro_comp_thresh", -40, 0, 1, " дБ");
        addVoiceSliderRow(cGrid, cr++, "Сжатие (Ratio)", "pro_comp_ratio", 1.0, 10.0, 10, ":1");
        addVoiceSliderRow(cGrid, cr++, "Атака", "pro_comp_atk_ms", 1, 60, 1, " мс");
        addVoiceSliderRow(cGrid, cr++, "Релиз", "pro_comp_rel_ms", 20, 400, 1, " мс");
        addVoiceSliderRow(cGrid, cr++, "Makeup Gain", "pro_comp_makeup", 0, 18, 2, " дБ");
        addVoiceSliderRow(cGrid, cr++, "Потолок лим.", "pro_lim_ceil_db", -6.0, 0.0, 10, " дБ");
        compLay->addLayout(cGrid);
        compLay->addStretch();

        QVBoxLayout *gateLay = nullptr;
        auto *gateCard = makeBentoCard(proW, "Экспандер и Де-эссер", "GATE & DE-ESS", &gateLay);
        auto *gGrid = new QGridLayout();
        gGrid->setVerticalSpacing(6);
        gGrid->setHorizontalSpacing(10);
        gGrid->setColumnMinimumWidth(0, 114);
        gGrid->setColumnStretch(1, 1);
        int gr = 0;
        addVoiceSliderRow(gGrid, gr++, "Порог гейта", "pro_gate_thresh", -70, -10, 1, " дБ");
        addVoiceSliderRow(gGrid, gr++, "Глубина (Range)", "pro_gate_range", -60, 0, 1, " дБ");
        addVoiceSliderRow(gGrid, gr++, "Удержание", "pro_gate_hold_ms", 0, 500, 1, " мс");
        addVoiceSliderRow(gGrid, gr++, "Частота Де-эсс.", "pro_deess_freq", 4000, 10000, 1, " Гц");
        addVoiceSliderRow(gGrid, gr++, "Сила Де-эсс.", "pro_deess_amt", 0, 100, 1, "%");
        gateLay->addLayout(gGrid);
        gateLay->addStretch();

        dynRow->addWidget(compCard, 1);
        dynRow->addWidget(gateCard, 1);
        proLay->addLayout(dynRow);
        m_voiceModeStack->addWidget(proW);

        vLay->addWidget(m_voiceModeStack);

        auto setVoiceProMode = [this](bool pro) {
            m_voiceModeSimpleBtn->setChecked(!pro);
            m_voiceModeProBtn->setChecked(pro);
            int idx = pro ? 1 : 0;
            m_voiceModeStack->setCurrentIndex(idx);
            for (int i = 0; i < m_voiceModeStack->count(); i++) {
                QWidget *pg = m_voiceModeStack->widget(i);
                if (!pg) continue;
                pg->setSizePolicy(QSizePolicy::Expanding, i == idx ? QSizePolicy::Preferred : QSizePolicy::Ignored);
                pg->adjustSize();
            }
            m_voiceModeStack->adjustSize();
            applyVoiceBatch([pro](obs_data_t *s) {
                bool wasPro = obs_data_get_bool(s, "voice_pro_mode");
                obs_data_set_bool(s, "voice_pro_mode", pro);
                // When switching Simple -> Pro, inherit current Simple preset curve & dynamics into Pro EQ!
                if (pro && !wasPro) {
                    int pr = (int)obs_data_get_int(s, "voice_preset");
                    double tone = std::clamp(obs_data_get_double(s, "voice_tone") / 100.0, 0.0, 1.0);
                    double punch = std::clamp(obs_data_get_double(s, "voice_punch") / 100.0, 0.0, 1.0);
                    double nf = obs_data_get_double(s, "voice_noise_floor");
                    // Map the 5 simple presets into 6 Pro EQ bands
                    double f[6] = {85.0, 130.0, 340.0, 1200.0, 3400.0, 10500.0};
                    double g[6] = {0.0, 3.0 * tone, -2.5 * tone, 0.5, 2.5 * tone, 2.0 * tone};
                    double q[6] = {0.71, 0.71, 1.4, 1.2, 1.1, 0.71};
                    if (pr == 0) { // Podcast / Radio
                        g[1] = 4.2 * tone; g[2] = -2.8 * tone; g[4] = 2.4 * tone; g[5] = 1.8 * tone;
                    } else if (pr == 1) { // Stream / Games
                        f[0] = 100.0; g[1] = 1.5 * tone; g[2] = -3.2 * tone; g[4] = 3.8 * tone; g[5] = 2.6 * tone;
                    } else if (pr == 2) { // Air
                        g[1] = 1.0 * tone; g[2] = -1.8 * tone; g[4] = 2.8 * tone; g[5] = 5.0 * tone;
                    } else if (pr == 3) { // Quiet / Night
                        g[1] = 2.2 * tone; g[2] = -2.0 * tone; g[3] = 1.8 * tone; g[4] = 3.0 * tone; g[5] = 2.2 * tone;
                    } else if (pr == 4) { // Lo-Fi Radio
                        f[0] = 320.0; g[1] = -9.0; g[2] = -4.0; f[3] = 1500.0; g[3] = 6.5; g[4] = 4.5; g[5] = -10.0;
                    }
                    for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
                        char k[32];
                        snprintf(k, sizeof(k), "eq_%d_en", i);   obs_data_set_bool(s, k, true);
                        snprintf(k, sizeof(k), "eq_%d_freq", i); obs_data_set_double(s, k, f[i]);
                        snprintf(k, sizeof(k), "eq_%d_gain", i); obs_data_set_double(s, k, g[i]);
                        snprintf(k, sizeof(k), "eq_%d_q", i);    obs_data_set_double(s, k, q[i]);
                    }
                    obs_data_set_double(s, "pro_comp_thresh", (pr == 3) ? (-26.0 - punch * 6.0) : (-18.0 - punch * 8.0));
                    obs_data_set_double(s, "pro_comp_ratio", 1.5 + punch * 3.5);
                    obs_data_set_double(s, "pro_comp_makeup", punch * ((pr == 3) ? 8.5 : 5.5));
                    obs_data_set_double(s, "pro_gate_thresh", nf);
                }
            }, true);
        };
        // Default initial policy so Simple Mode doesn't inherit Pro Mode height
        proW->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
        simpleW->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(m_voiceModeSimpleBtn, &QPushButton::clicked, this, [setVoiceProMode]() { setVoiceProMode(false); });
        connect(m_voiceModeProBtn, &QPushButton::clicked, this, [setVoiceProMode]() { setVoiceProMode(true); });

        lay->addWidget(m_voiceActiveWrap);
        lay->addStretch();
        return w;
    }

    void loadVoiceSettings()
    {
        obs_data_t *s = nullptr;
        ubique_eq_band_cfg eqBands[UBIQUE_EQ_BANDS];
        bool hasVoice = false;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (!g_voices.empty()) {
                obs_source_t *src = ubique_voice_get_source(g_voices.front());
                if (src) {
                    s = obs_source_get_settings(src);
                    ubique_voice_get_eq_bands(g_voices.front(), eqBands);
                    hasVoice = (s != nullptr);
                }
            }
        }
        m_hadVoiceFilter = hasVoice;
        if (m_voiceMissingCard) m_voiceMissingCard->setVisible(!hasVoice);
        if (m_voiceActiveWrap) m_voiceActiveWrap->setVisible(hasVoice);
        if (!s) return;

        bool pro = obs_data_get_bool(s, "voice_pro_mode");
        if (m_voiceModeSimpleBtn) m_voiceModeSimpleBtn->setChecked(!pro);
        if (m_voiceModeProBtn) m_voiceModeProBtn->setChecked(pro);
        if (m_voiceModeStack) {
            int idx = pro ? 1 : 0;
            m_voiceModeStack->setCurrentIndex(idx);
            for (int i = 0; i < m_voiceModeStack->count(); i++) {
                QWidget *pg = m_voiceModeStack->widget(i);
                if (!pg) continue;
                pg->setSizePolicy(QSizePolicy::Expanding, i == idx ? QSizePolicy::Preferred : QSizePolicy::Ignored);
                pg->adjustSize();
            }
            m_voiceModeStack->adjustSize();
        }
        if (m_proEq) m_proEq->setBands(eqBands);
        if (m_rnnoiseBtn) m_rnnoiseBtn->setChecked(isObsRnnoiseEnabled());

        for (auto &fn : m_voiceLoaders) fn(s);
        obs_data_release(s);
    }

    void tickVoiceMeters()
    {
        if (m_hudVisibleChk) {
            bool v = UbiqueHud::isVisible();
            if (m_hudVisibleChk->isChecked() != v) {
                m_hudVisibleChk->blockSignals(true);
                m_hudVisibleChk->setChecked(v);
                m_hudVisibleChk->blockSignals(false);
            }
        }
        if (m_hudLockChk) {
            bool l = UbiqueHud::isClickThrough();
            if (m_hudLockChk->isChecked() != l) {
                m_hudLockChk->blockSignals(true);
                m_hudLockChk->setChecked(l);
                m_hudLockChk->blockSignals(false);
            }
        }

        float inDb = -100.0f, inPeakDb = -100.0f, outDb = -100.0f, grDb = 0.0f;
        bool en = false;
        int preset = VOICE_PRESET_PODCAST;
        int fx = VOICE_FX_NONE;
        float rta[UBIQUE_VOICE_RTA_BINS] = {0};
        bool hasVoice = false;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (!g_voices.empty()) {
                hasVoice = true;
                ubique_voice_get_meters(g_voices.front(), &inDb, &inPeakDb, &outDb, &grDb, &en, &preset, &fx);
                if (m_proEq && m_voiceModeStack && m_voiceModeStack->currentIndex() == 1) {
                    ubique_voice_get_rta(g_voices.front(), rta);
                }
            }
        }
        if (hasVoice != m_hadVoiceFilter) {
            loadVoiceSettings();
        }
        if (!hasVoice) return;

        if (m_proEq && m_voiceModeStack && m_voiceModeStack->currentIndex() == 1) {
            m_proEq->setRta(rta);
        }
        if (m_voiceInVu) m_voiceInVu->setValues(inDb, -45.0f, inDb > -45.0f);
        if (m_voiceOutVu) m_voiceOutVu->setValues(outDb, -18.0f, outDb > -18.0f);
        if (m_voiceGrLbl) m_voiceGrLbl->setText(QString("GR: -%1 дБ").arg(grDb, 0, 'f', 1));

        // Input Health Traffic Light
        if (m_voiceHealthBadge) {
            if (inPeakDb > -1.5f) {
                m_voiceHealthBadge->setText("▲ Клиппинг — убавь гейн!");
                m_voiceHealthBadge->setStyleSheet(
                    "background-color: #DC2626; color: #FFFFFF; border-radius: 8px; padding: 3px 10px; font-size: 10px; font-weight: 800;");
            } else if (inPeakDb > -30.0f) {
                m_voiceHealthBadge->setText("● Отличный уровень");
                m_voiceHealthBadge->setStyleSheet(
                    "background-color: #DDF85A; color: #111318; border-radius: 8px; padding: 3px 10px; font-size: 10px; font-weight: 800;");
            } else if (inDb > -52.0f) {
                m_voiceHealthBadge->setText("○ Тихий сигнал");
                m_voiceHealthBadge->setStyleSheet(
                    "background-color: #FEF3C7; color: #92400E; border-radius: 8px; padding: 3px 10px; font-size: 10px; font-weight: 800;");
            } else {
                m_voiceHealthBadge->setText("○ Тишина");
                m_voiceHealthBadge->setStyleSheet(m_darkTheme
                    ? "background-color: #202532; color: #94A3B8; border-radius: 8px; padding: 3px 10px; font-size: 10px; font-weight: 700;"
                    : "background-color: #E2E8F0; color: #475569; border-radius: 8px; padding: 3px 10px; font-size: 10px; font-weight: 700;");
            }
        }

        if (m_voiceBypassBtn) {
            if (m_voiceBypassBtn->isChecked() != en) m_voiceBypassBtn->setChecked(en);
            m_voiceBypassBtn->setText(en ? "● ВКЛ (A/B)" : "○ ВЫКЛ (BYPASS)");
        }
        for (int i = 0; i < 5; i++) {
            if (m_voicePresetBtns[i] && m_voicePresetBtns[i]->isChecked() != (i == preset)) {
                m_voicePresetBtns[i]->setChecked(i == preset);
            }
        }
        for (int i = 0; i < 4; i++) {
            if (m_voiceFxBtns[i] && m_voiceFxBtns[i]->isChecked() != (i == fx)) {
                m_voiceFxBtns[i]->setChecked(i == fx);
            }
        }

        // 4-second Smart Auto-Calibration (Noise Floor + Gain + Dynamics + 48-Band RTA Spectral Timbre!)
        if (m_calibPhase == 1) {
            m_calibTicks++;
            if (inDb > -98.0f) {
                m_calibNoiseSum += inDb;
                m_calibNoiseN++;
            }
            if (m_calibTicks >= 60) {
                m_calibPhase = 2;
                m_calibTicks = 0;
                m_voiceCalibStatus->setText("Шаг 2/2: ГОВОРИ 2 секунды обычным голосом — анализирую тембр и громкость...");
            }
        } else if (m_calibPhase == 2) {
            m_calibTicks++;
            if (inDb > -55.0f) {
                m_calibSpeechSum += inDb;
                m_calibSpeechN++;
                if (inDb > m_calibSpeechMax) m_calibSpeechMax = inDb;

                float rta[UBIQUE_VOICE_RTA_BINS] = {0};
                {
                    std::lock_guard<std::mutex> lock(g_registry_mutex);
                    if (!g_voices.empty()) ubique_voice_get_rta(g_voices.front(), rta);
                }
                for (int b = 0; b < UBIQUE_VOICE_RTA_BINS; b++) m_calibRtaSum[b] += rta[b];
                m_calibRtaN++;
            }
            if (m_calibTicks >= 60) {
                m_calibPhase = 0;
                float floorDb = (m_calibNoiseN > 0) ? (m_calibNoiseSum / (float)m_calibNoiseN) : -56.0f;
                floorDb = std::clamp(floorDb, -68.0f, -32.0f);

                float speechDb = (m_calibSpeechN > 3) ? (m_calibSpeechSum / (float)m_calibSpeechN) : -22.0f;
                float peakDb = (m_calibSpeechMax > -90.0f) ? m_calibSpeechMax : (speechDb + 8.0f);
                float crestDb = std::clamp(peakDb - speechDb, 4.0f, 22.0f);
                float gainTrim = std::clamp(-16.0f - speechDb, -6.0f, 12.0f);

                // Adaptive compression based on dynamic range (crest factor)
                double smartPunch = std::clamp(45.0 + (crestDb - 8.0) * 3.2, 40.0, 82.0);
                double smartCompRatio = std::clamp(2.5 + (crestDb - 8.0) * 0.22, 2.5, 5.5);

                // Analyze 48-band RTA timbre portrait
                double eqLow = 2.0, eqMud = -2.2, eqPres = 2.2, eqAir = 2.2, smartTone = 68.0, deessAmt = 48.0;
                QString timbreNote = "сбалансированный";
                if (m_calibRtaN >= 4) {
                    float inv = 1.0f / (float)m_calibRtaN;
                    float lowE = 0.0f, mudE = 0.0f, presE = 0.0f, sibE = 0.0f;
                    for (int b = 6; b <= 13; b++) lowE += m_calibRtaSum[b] * inv;
                    for (int b = 14; b <= 20; b++) mudE += m_calibRtaSum[b] * inv;
                    for (int b = 28; b <= 36; b++) presE += m_calibRtaSum[b] * inv;
                    for (int b = 37; b <= 43; b++) sibE += m_calibRtaSum[b] * inv;
                    lowE /= 8.0f; mudE /= 7.0f; presE /= 9.0f; sibE /= 7.0f;

                    if (mudE > presE * 1.15f) {
                        // Boomy / dark mic -> carve mud, boost clarity & air
                        eqLow = 0.5; eqMud = -3.8; eqPres = 3.2; eqAir = 3.5; smartTone = 78.0;
                        timbreNote = "глуховатый → добавлена чёткость и воздух";
                    } else if (sibE > lowE * 1.12f) {
                        // Thin / harsh mic -> add warmth, tame sibilants
                        eqLow = 3.5; eqMud = -1.5; eqPres = 1.0; eqAir = 0.5; smartTone = 58.0; deessAmt = 68.0;
                        timbreNote = "резковатый → добавлена теплота и де-эссер";
                    }
                }

                // Auto-enable RNNoise if room noise floor is noticeably loud (> -52 dB)
                bool autoRnnoise = (floorDb > -52.0f);
                if (autoRnnoise) {
                    setObsRnnoiseEnabled(true);
                    if (m_rnnoiseBtn) m_rnnoiseBtn->setChecked(isObsRnnoiseEnabled());
                }

                applyVoiceBatch([=](obs_data_t *s) {
                    obs_data_set_bool(s, "voice_enabled", true);
                    obs_data_set_double(s, "voice_noise_floor", (double)std::round(floorDb));
                    obs_data_set_double(s, "voice_gain_db", (double)std::round(gainTrim * 2.0f) * 0.5);
                    obs_data_set_double(s, "voice_tone", std::round(smartTone));
                    obs_data_set_double(s, "voice_punch", std::round(smartPunch));
                    obs_data_set_double(s, "pro_gate_thresh", (double)std::round(floorDb + 8.0f));
                    obs_data_set_double(s, "pro_comp_ratio", std::round(smartCompRatio * 10.0) / 10.0);
                    obs_data_set_double(s, "pro_deess_amt", deessAmt);
                    obs_data_set_double(s, "eq_1_gain", eqLow);
                    obs_data_set_double(s, "eq_2_gain", eqMud);
                    obs_data_set_double(s, "eq_4_gain", eqPres);
                    obs_data_set_double(s, "eq_5_gain", eqAir);
                }, true);

                m_voiceCalibBtn->setEnabled(true);
                m_voiceCalibStatus->setStyleSheet("color: #16A34A; font-weight: 700; font-size: 11px;");
                m_voiceCalibStatus->setText(
                    QString("✓ Умная настройка: Фон %1 дБ%2  •  Громкость %3%4 дБ  •  Тембр: %5")
                        .arg(std::round(floorDb), 0, 'f', 0)
                        .arg(autoRnnoise ? " (+AI шумодав)" : "")
                        .arg(gainTrim >= 0 ? "+" : "")
                        .arg(gainTrim, 0, 'f', 1)
                        .arg(timbreNote));
            }
        }
    }

    void loadFromSettings()
    {
        obs_data_t *s = nullptr;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            auto *f = m_filter.load();
            if (!isFilterAliveLocked(f)) return;
            obs_source_t *src = ubique_get_source(f);
            if (!src) return;
            s = obs_source_get_settings(src);
        }
        if (!s) return;
        updateModeButtons((int)obs_data_get_int(s, "mode"));
        for (auto &fn : m_loaders) fn(s);
        obs_data_release(s);
    }
};

// ============================================================================
//  DARK SLEEK OBS DOCK PANEL (matches OBS Dark UI + Nodal Coral Accents)
// ============================================================================
class UbiqueDockWidget : public QWidget {
public:
    explicit UbiqueDockWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        setObjectName("UbiqueDockRoot");
        setStyleSheet(NODAL_DARK_DOCK_QSS);

        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(10, 10, 10, 10);
        lay->setSpacing(8);

        auto *hdrRow = new QHBoxLayout();
        hdrRow->setSpacing(8);
        auto *dockLogo = new UbiqueLogoWidget(24, true, this);
        auto *hdr = new QLabel("UBIQUE", this);
        hdr->setStyleSheet("font-size: 13px; font-weight: 800; letter-spacing: 1.8px; color: #F8FAFC;");
        m_liveBadge = new QLabel("Live", this);
        m_liveBadge->setStyleSheet(
            "background-color: #DDF85A; color: #111318; border-radius: 6px; "
            "padding: 2px 8px; font-size: 10px; font-weight: 800;");
        hdrRow->addWidget(dockLogo, 0, Qt::AlignVCenter);
        hdrRow->addWidget(hdr, 0, Qt::AlignVCenter);
        hdrRow->addStretch();
        hdrRow->addWidget(m_liveBadge, 0, Qt::AlignVCenter);
        lay->addLayout(hdrRow);

        m_filterCombo = new QComboBox(this);
        styleCombo(m_filterCombo, true);
        m_filterCombo->setVisible(false);
        lay->addWidget(m_filterCombo);

        auto *modeRow = new QHBoxLayout();
        modeRow->setSpacing(6);
        m_btnCam = new QPushButton("● КАМЕРА", this);
        m_btnPng = new QPushButton("○ PNGTUBER", this);
        m_btnCam->setProperty("role", "modePill");
        m_btnPng->setProperty("role", "modePill");
        m_btnCam->setCheckable(true);
        m_btnPng->setCheckable(true);
        modeRow->addWidget(m_btnCam);
        modeRow->addWidget(m_btnPng);
        lay->addLayout(modeRow);

        m_vu = new BentoVuMeter(true, this);
        lay->addWidget(m_vu);

        // Quick Privacy Blur + Voice A/B + HUD row
        auto *quickRow = new QHBoxLayout();
        quickRow->setSpacing(6);
        m_btnBlur = new QPushButton("🔒 Блюр", this);
        m_btnBlur->setProperty("role", "modePill");
        m_btnBlur->setCheckable(true);
        m_btnVoice = new QPushButton("🎙 Голос", this);
        m_btnVoice->setProperty("role", "modePill");
        m_btnVoice->setCheckable(true);
        m_btnVoice->setVisible(false);
        m_btnHud = new QPushButton("🖥 HUD", this);
        m_btnHud->setProperty("role", "modePill");
        m_btnHud->setCheckable(true);
        m_btnHud->setChecked(UbiqueHud::isVisible());
        quickRow->addWidget(m_btnBlur);
        quickRow->addWidget(m_btnVoice);
        quickRow->addWidget(m_btnHud);
        lay->addLayout(quickRow);

        // Compact PNGTuber Emotions bar (auto-visible in PNGTuber mode)
        m_emoBar = new QWidget(this);
        auto *emoLay = new QHBoxLayout(m_emoBar);
        emoLay->setContentsMargins(0, 0, 0, 0);
        emoLay->setSpacing(4);
        const QString dockEmoLbls[UBIQUE_EMOTION_COUNT + 1] = {"Обыч", "1", "2", "3", "4"};
        for (int i = 0; i <= UBIQUE_EMOTION_COUNT; i++) {
            auto *eb = new QPushButton(dockEmoLbls[i], m_emoBar);
            eb->setProperty("role", "modePill");
            eb->setCheckable(true);
            eb->setStyleSheet("padding: 4px 6px; font-size: 10px;");
            m_dockEmoBtns[i] = eb;
            emoLay->addWidget(eb);
            connect(eb, &QPushButton::clicked, this, [this, i]() { applyEmotionSelected(i); });
        }
        m_emoBar->setVisible(false);
        lay->addWidget(m_emoBar);

        auto *hwRow = new QHBoxLayout();
        hwRow->setSpacing(6);
        auto *btnHw1 = new QPushButton("↺ День", this);
        auto *btnHw2 = new QPushButton("↺ Вечер", this);
        btnHw1->setProperty("role", "preset");
        btnHw2->setProperty("role", "preset");
        hwRow->addWidget(btnHw1);
        hwRow->addWidget(btnHw2);
        lay->addLayout(hwRow);

        auto *btnOpen = new QPushButton("Открыть UBIQUE Studio →", this);
        btnOpen->setProperty("role", "openMain");
        lay->addWidget(btnOpen);

        m_status = new QLabel("Нет активного фильтра", this);
        m_status->setProperty("role", "muted");
        lay->addWidget(m_status);
        lay->addStretch();

        connect(m_btnCam, &QPushButton::clicked, this, [this]() { applyModeSelected(MODE_WEBCAM); });
        connect(m_btnPng, &QPushButton::clicked, this, [this]() { applyModeSelected(MODE_PNGTUBER); });
        connect(btnOpen, &QPushButton::clicked, this, [this]() {
            auto *f = selectedFilter();
            if (f) ubique_ui_open(f);
            else {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                if (!g_voices.empty()) ubique_ui_open_voice(g_voices.front());
            }
        });

        connect(m_btnBlur, &QPushButton::clicked, this, [this]() { toggleBlurSelected(); });
        connect(m_btnVoice, &QPushButton::clicked, this, [this]() { toggleVoiceGlobal(); });
        connect(m_btnHud, &QPushButton::clicked, this, []() { UbiqueHud::toggleVisible(); });
        connect(btnHw1, &QPushButton::clicked, this, [this]() { restoreHwSelected(1); });
        connect(btnHw2, &QPushButton::clicked, this, [this]() { restoreHwSelected(2); });

        auto *hudTimer = new QTimer(this);
        connect(hudTimer, &QTimer::timeout, this, [this]() {
            pollPngSmsNotifications();
            const bool hudOn = UbiqueHud::isVisible();
            const bool remRunning = UbiqueRemote::isRunning();
            if (!remRunning) m_remoteSeeded = false;
            const bool remOn = remRunning && (UbiqueRemote::hasRecentClient(12) || !m_remoteSeeded);
            if (!hudOn && !remOn) return;
            if (remOn) m_remoteSeeded = true;

            UbiqueHud::HudTelemetry t;
            t.isStreaming = obs_frontend_streaming_active();
            t.isRecording = obs_frontend_recording_active();
            bool liveOrRec = (t.isStreaming || t.isRecording);
            if (liveOrRec) {
                if (!m_wasLiveOrRec) {
                    m_liveStart = std::chrono::steady_clock::now();
                    m_wasLiveOrRec = true;
                }
                auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::steady_clock::now() - m_liveStart).count();
                t.streamSeconds = (int)elapsed;
            } else {
                m_wasLiveOrRec = false;
                t.streamSeconds = 0;
            }

            t.fps = obs_get_active_fps();
            if (t.isStreaming) {
                obs_output_t *out = obs_frontend_get_streaming_output();
                if (out) {
                    t.droppedFrames = obs_output_get_frames_dropped(out);
                    obs_output_release(out);
                }
            }
            if (obs_source_t *curScene = obs_frontend_get_current_scene()) {
                t.sceneName = QString::fromUtf8(obs_source_get_name(curScene));
                obs_source_release(curScene);
            }

            QString audioSrcName;
            int activeEmo = 0;
            bool hasVoice = false;
            QJsonObject pngObj;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                auto *f = selectedFilterLocked();
                if (f) {
                    t.micDb = ubique_get_current_db(f);
                    t.isTalking = ubique_is_talking(f);
                    t.camMode = ubique_get_mode(f);
                    t.privacyBlur = ubique_get_privacy_blur(f);
                    activeEmo = ubique_get_active_emotion(f);
                    obs_source_t *fsrc = ubique_get_source(f);
                    if (fsrc) {
                        obs_data_t *s = obs_source_get_settings(fsrc);
                        if (s) {
                            audioSrcName = QString::fromUtf8(obs_data_get_string(s, "audio_source"));
                            if (remOn) {
                                pngObj["audio_threshold"] = obs_data_get_double(s, "audio_threshold");
                                pngObj["avatar_scale"] = obs_data_get_double(s, "avatar_scale");
                                pngObj["anim_breath"] = obs_data_get_double(s, "anim_breath");
                                pngObj["anim_bounce"] = obs_data_get_double(s, "anim_bounce");
                                pngObj["anim_sway"] = obs_data_get_double(s, "anim_sway");
                                pngObj["idle_dim_amp"] = obs_data_get_double(s, "idle_dim_amp");
                            }
                            obs_data_release(s);
                        }
                    }
                }
                if (!g_voices.empty()) {
                    hasVoice = true;
                    bool vEn = false;
                    int vFx = 0;
                    ubique_voice_get_meters(g_voices.front(), nullptr, nullptr, nullptr, nullptr, &vEn, nullptr, &vFx);
                    t.voiceEnabled = vEn;
                    t.voiceFx = vFx;
                    obs_source_t *vSrc = ubique_voice_get_source(g_voices.front());
                    obs_source_t *micParent = vSrc ? obs_filter_get_parent(vSrc) : nullptr;
                    if (micParent) {
                        t.micMuted = obs_source_muted(micParent);
                        if (audioSrcName.isEmpty()) {
                            audioSrcName = QString::fromUtf8(obs_source_get_name(micParent));
                        }
                    }
                }
            }
            if (!t.micMuted && !audioSrcName.isEmpty()) {
                obs_source_t *aSrc = obs_get_source_by_name(audioSrcName.toUtf8().constData());
                if (aSrc) {
                    t.micMuted = obs_source_muted(aSrc);
                    obs_source_release(aSrc);
                }
            }

            if (hudOn) {
                UbiqueHud::pushTelemetry(t);
            }

            if (remOn) {
                QJsonObject st;
                st["streaming"] = t.isStreaming;
                st["recording"] = t.isRecording;
                st["streamSec"] = t.streamSeconds;
                st["fps"] = t.fps;
                st["dropped"] = t.droppedFrames;
                st["currentScene"] = t.sceneName;
                st["primaryMic"] = audioSrcName;
                st["micMuted"] = t.micMuted;
                st["micDb"] = t.micDb;
                st["talking"] = t.isTalking;
                st["hasVoice"] = hasVoice;
                st["voiceEnabled"] = t.voiceEnabled;
                st["voiceFx"] = t.voiceFx;
                st["camMode"] = t.camMode;
                st["privacyBlur"] = t.privacyBlur;
                st["emotion"] = activeEmo;
                st["hudVisible"] = hudOn;
                st["png"] = pngObj;

                // Scenes list
                QJsonArray scArr;
                struct obs_frontend_source_list scList = {};
                obs_frontend_get_scenes(&scList);
                for (size_t i = 0; i < scList.sources.num; i++) {
                    obs_source_t *sc = scList.sources.array[i];
                    if (sc) scArr.append(QString::fromUtf8(obs_source_get_name(sc)));
                }
                obs_frontend_source_list_free(&scList);
                st["scenes"] = scArr;

                // Audio mixer sources
                struct AudioEnumCtx {
                    QJsonArray arr;
                    QString fallbackMic;
                } aCtx;
                obs_enum_sources([](void *param, obs_source_t *src) -> bool {
                    auto *ctx = static_cast<AudioEnumCtx *>(param);
                    if ((obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO) == 0) return true;
                    if (!obs_source_active(src)) return true;
                    QString name = QString::fromUtf8(obs_source_get_name(src));
                    float vol = std::clamp(obs_source_get_volume(src), 0.0f, 1.0f);
                    int pct = (int)std::round(std::sqrt(vol) * 100.0f);
                    QJsonObject ao;
                    ao["name"] = name;
                    ao["pct"] = std::clamp(pct, 0, 100);
                    ao["muted"] = obs_source_muted(src);
                    ctx->arr.append(ao);
                    if (ctx->fallbackMic.isEmpty()) ctx->fallbackMic = name;
                    return true;
                }, &aCtx);
                st["audio"] = aCtx.arr;
                if (audioSrcName.isEmpty() && !aCtx.fallbackMic.isEmpty()) {
                    st["primaryMic"] = aCtx.fallbackMic;
                }

                // Active UbiqueTheme colors
                QSettings prefs("UbiqueStudio", "UbiqueCam");
                bool dark = prefs.value("darkTheme", true).toBool();
                int sch = prefs.value("colorScheme", 0).toInt();
                auto pal = UbiqueTheme::getPalette(sch, dark);
                QJsonObject th;
                th["dark"] = dark;
                th["scheme"] = sch;
                th["accent"] = pal.accent.name();
                th["signal"] = pal.signal.name();
                th["signalFg"] = pal.signalFg.name();
                st["theme"] = th;

                UbiqueRemote::publishStateJson(QJsonDocument(st).toJson(QJsonDocument::Compact));
            }
        });
        hudTimer->start(350);

        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            if (!isVisible()) return;

            syncFilterList();

            float db = -100.0f;
            float thresh = -38.0f;
            bool talking = false;
            int mode = MODE_WEBCAM;
            bool blurOn = false;
            int curEmo = 0;
            bool hasFilter = false;
            bool hasVoice = false;
            bool voiceEn = false;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                auto *f = selectedFilterLocked();
                if (f) {
                    hasFilter = true;
                    db = ubique_get_current_db(f);
                    thresh = ubique_get_threshold_db(f);
                    talking = ubique_is_talking(f);
                    mode = ubique_get_mode(f);
                    blurOn = ubique_get_privacy_blur(f);
                    curEmo = ubique_get_active_emotion(f);
                }
                if (!g_voices.empty()) {
                    hasVoice = true;
                    ubique_voice_get_meters(g_voices.front(), nullptr, nullptr, nullptr, nullptr, &voiceEn, nullptr, nullptr);
                }
            }

            m_btnVoice->setVisible(hasVoice);
            if (hasVoice) {
                if (m_btnVoice->isChecked() != voiceEn) m_btnVoice->setChecked(voiceEn);
                m_btnVoice->setText(voiceEn ? "🎙 Голос ВКЛ" : "🎙 Голос ВЫКЛ");
            }
            if (m_btnHud) {
                bool hudVis = UbiqueHud::isVisible();
                if (m_btnHud->isChecked() != hudVis) m_btnHud->setChecked(hudVis);
            }

            if (!hasFilter) {
                m_status->setText("Добавь фильтр UBIQUE CAM на вебку");
                m_vu->setValues(-100.0f, -38.0f, false);
                m_emoBar->setVisible(false);
                return;
            }

            m_vu->setValues(db, thresh, talking);
            m_liveBadge->setText(talking ? "Speaking" : "Live");
            m_liveBadge->setStyleSheet(talking
                ? "background-color: #EC5B2A; color: #FFFFFF; border-radius: 6px; padding: 1px 7px; font-size: 9px; font-weight: 800;"
                : "background-color: #DDF85A; color: #111318; border-radius: 6px; padding: 1px 7px; font-size: 9px; font-weight: 800;");

            bool isCam = (mode == MODE_WEBCAM);
            if (m_btnCam->isChecked() != isCam) {
                m_btnCam->setChecked(isCam);
                m_btnCam->setText(isCam ? "● КАМЕРА" : "○ КАМЕРА");
            }
            if (m_btnPng->isChecked() != !isCam) {
                m_btnPng->setChecked(!isCam);
                m_btnPng->setText(!isCam ? "● PNGTUBER" : "○ PNGTUBER");
            }
            if (m_btnBlur->isChecked() != blurOn) m_btnBlur->setChecked(blurOn);
            m_emoBar->setVisible(!isCam);
            for (int i = 0; i <= UBIQUE_EMOTION_COUNT; i++) {
                if (m_dockEmoBtns[i] && m_dockEmoBtns[i]->isChecked() != (i == curEmo)) {
                    m_dockEmoBtns[i]->setChecked(i == curEmo);
                }
            }
        });
        timer->start(60);
    }

private:
    QComboBox *m_filterCombo;
    QLabel *m_liveBadge;
    QPushButton *m_btnCam;
    QPushButton *m_btnPng;
    QPushButton *m_btnBlur;
    QPushButton *m_btnVoice;
    QPushButton *m_btnHud;
    QWidget *m_emoBar;
    QPushButton *m_dockEmoBtns[UBIQUE_EMOTION_COUNT + 1] = {nullptr};
    BentoVuMeter *m_vu;
    QLabel *m_status;
    std::vector<struct ubique_cam_data *> m_cachedFilters;
    bool m_wasLiveOrRec = false;
    bool m_remoteSeeded = false;
    std::chrono::steady_clock::time_point m_liveStart;

    void toggleBlurSelected()
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        auto *f = selectedFilterLocked();
        if (!f) return;
        obs_source_t *src = ubique_get_source(f);
        if (!src) return;
        obs_data_t *s = obs_source_get_settings(src);
        if (!s) return;
        bool next = !obs_data_get_bool(s, "privacy_blur_enable");
        obs_data_set_bool(s, "privacy_blur_enable", next);
        obs_source_update(src, s);
        obs_data_release(s);
    }

    void applyEmotionSelected(int emo)
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        auto *f = selectedFilterLocked();
        if (!f) return;
        obs_source_t *src = ubique_get_source(f);
        if (!src) return;
        obs_data_t *s = obs_source_get_settings(src);
        if (!s) return;
        obs_data_set_int(s, "active_emotion", emo);
        obs_source_update(src, s);
        obs_data_release(s);
    }

    void toggleVoiceGlobal()
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (g_voices.empty()) return;
        obs_source_t *src = ubique_voice_get_source(g_voices.front());
        if (!src) return;
        obs_data_t *s = obs_source_get_settings(src);
        if (!s) return;
        bool next = !obs_data_get_bool(s, "voice_enabled");
        obs_data_set_bool(s, "voice_enabled", next);
        obs_source_update(src, s);
        obs_data_release(s);
    }

    void syncFilterList()
    {
        std::vector<struct ubique_cam_data *> current;
        QStringList labels;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (g_filters == m_cachedFilters) return;
            current = g_filters;
            for (auto *f : current) labels.append(getFilterDisplayLabelLocked(f));
        }

        auto *prevSelected = reinterpret_cast<struct ubique_cam_data *>(m_filterCombo->currentData().value<quintptr>());
        m_cachedFilters = current;

        m_filterCombo->blockSignals(true);
        m_filterCombo->clear();
        int restoreIdx = 0;
        for (size_t i = 0; i < current.size(); i++) {
            m_filterCombo->addItem(labels[(int)i], QVariant::fromValue(reinterpret_cast<quintptr>(current[i])));
            if (current[i] == prevSelected) restoreIdx = (int)i;
        }
        if (m_filterCombo->count() > 0) m_filterCombo->setCurrentIndex(restoreIdx);
        m_filterCombo->setVisible(current.size() > 1);
        m_filterCombo->blockSignals(false);
    }

    struct ubique_cam_data *selectedFilterLocked() const
    {
        if (g_filters.empty()) return nullptr;
        auto *chosen = reinterpret_cast<struct ubique_cam_data *>(m_filterCombo->currentData().value<quintptr>());
        if (isFilterAliveLocked(chosen)) return chosen;
        return g_filters.front();
    }

    struct ubique_cam_data *selectedFilter() const
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        return selectedFilterLocked();
    }

    void applyModeSelected(int mode)
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        auto *f = selectedFilterLocked();
        if (!f) return;
        obs_source_t *src = ubique_get_source(f);
        if (!src) return;
        obs_data_t *s = obs_source_get_settings(src);
        if (!s) return;
        obs_data_set_int(s, "mode", mode);
        obs_source_update(src, s);
        obs_data_release(s);
    }

    void restoreHwSelected(int slot)
    {
        auto *f = selectedFilter();
        if (!f) return;
        m_status->setText("Применение настроек камеры...");
        QPointer<QLabel> statusPtr(m_status);
        applyHwCameraSlotAsync(f, slot, [statusPtr, slot](bool ok, const QString &err) {
            if (!statusPtr) return;
            if (ok) statusPtr->setText(QString("✓ Камера: применён Слот %1").arg(slot));
            else statusPtr->setText(err);
        });
    }
};

static bool g_dock_registered = false;
static bool g_frontend_cb_registered = false;

static void handleRemoteAction(const QJsonObject &cmd)
{
    QString type = cmd["type"].toString();
    if (type == "scene") {
        QByteArray nm = cmd["name"].toString().toUtf8();
        if (obs_source_t *sc = obs_get_source_by_name(nm.constData())) {
            obs_frontend_set_current_scene(sc);
            obs_source_release(sc);
        }
    } else if (type == "stream_toggle") {
        if (obs_frontend_streaming_active()) obs_frontend_streaming_stop();
        else obs_frontend_streaming_start();
    } else if (type == "record_toggle") {
        if (obs_frontend_recording_active()) obs_frontend_recording_stop();
        else obs_frontend_recording_start();
    } else if (type == "audio_mute") {
        QByteArray nm = cmd["name"].toString().toUtf8();
        if (obs_source_t *src = obs_get_source_by_name(nm.constData())) {
            obs_source_set_muted(src, cmd["muted"].toBool());
            obs_source_release(src);
        }
    } else if (type == "audio_vol") {
        QByteArray nm = cmd["name"].toString().toUtf8();
        if (obs_source_t *src = obs_get_source_by_name(nm.constData())) {
            float pct = std::clamp((float)cmd["pct"].toDouble(), 0.0f, 100.0f) / 100.0f;
            obs_source_set_volume(src, pct * pct); // perceptual quadratic taper
            obs_source_release(src);
        }
    } else if (type == "hud_toggle") {
        UbiqueHud::toggleVisible();
    } else if (type == "mode") {
        int m = std::clamp(cmd["mode"].toInt(), 0, 1);
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *f : g_filters) {
            obs_source_t *src = ubique_get_source(f);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_int(s, "mode", m);
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "blur_toggle") {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        bool anyOn = false;
        for (auto *f : g_filters) {
            if (ubique_get_privacy_blur(f)) anyOn = true;
        }
        bool next = !anyOn;
        for (auto *f : g_filters) {
            obs_source_t *src = ubique_get_source(f);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_bool(s, "privacy_blur_enable", next);
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "emotion") {
        int emo = std::clamp(cmd["emo"].toInt(), 0, UBIQUE_EMOTION_COUNT);
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *f : g_filters) {
            obs_source_t *src = ubique_get_source(f);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_int(s, "active_emotion", emo);
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "voice_toggle") {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *v : g_voices) {
            obs_source_t *src = ubique_voice_get_source(v);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_bool(s, "voice_enabled", !obs_data_get_bool(s, "voice_enabled"));
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "voice_fx") {
        int fx = std::clamp(cmd["fx"].toInt(), 0, 3);
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *v : g_voices) {
            obs_source_t *src = ubique_voice_get_source(v);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_int(s, "voice_fx", fx);
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "png_param") {
        QString key = cmd["key"].toString();
        static const QStringList kAllowed = {
            "audio_threshold", "avatar_scale", "anim_breath",
            "anim_bounce", "anim_sway", "idle_dim_amp"
        };
        if (!kAllowed.contains(key)) return;
        double val = cmd["value"].toDouble();
        QByteArray kUtf8 = key.toUtf8();
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        for (auto *f : g_filters) {
            obs_source_t *src = ubique_get_source(f);
            if (!src) continue;
            if (obs_data_t *s = obs_source_get_settings(src)) {
                obs_data_set_double(s, kUtf8.constData(), val);
                obs_source_update(src, s);
                obs_data_release(s);
            }
        }
    } else if (type == "load_slot") {
        int slot = std::clamp(cmd["slot"].toInt(), 1, 3);
        QByteArray slotKey = QString("user_slot_%1").arg(slot).toUtf8();
        std::vector<obs_source_t *> refs;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            for (auto *f : g_filters) {
                obs_source_t *src = ubique_get_source(f);
                if (src) {
                    if (obs_source_t *r = obs_source_get_ref(src)) refs.push_back(r);
                }
            }
        }
        for (obs_source_t *src : refs) {
            if (obs_data_t *s = obs_source_get_settings(src)) {
                QString json = QString::fromUtf8(obs_data_get_string(s, slotKey.constData()));
                QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
                if (doc.isObject()) {
                    QJsonObject obj = doc.object();
                    for (const char *k : PRESET_DOUBLE_KEYS) if (obj.contains(k)) obs_data_set_double(s, k, obj[k].toDouble());
                    for (const char *k : PRESET_INT_KEYS)    if (obj.contains(k)) obs_data_set_int(s, k, (long long)obj[k].toInteger());
                    for (const char *k : PRESET_BOOL_KEYS)   if (obj.contains(k)) obs_data_set_bool(s, k, obj[k].toBool());
                    obs_source_update(src, s);
                }
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    }
}

static std::atomic<bool> g_frontendExited{false};

static void onFrontendEvent(enum obs_frontend_event event, void *)
{
    if (event == OBS_FRONTEND_EVENT_SCENE_CHANGED ||
        event == OBS_FRONTEND_EVENT_FINISHED_LOADING ||
        event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED) {
        if (obs_source_t *cur = obs_frontend_get_current_scene()) {
            const char *n = obs_source_get_name(cur);
            UbiqueFishing::setCurrentSceneName(n ? QString::fromUtf8(n) : QString());
            obs_source_release(cur);
        }
    }
    if (event == OBS_FRONTEND_EVENT_EXIT) {
        g_shuttingDown.store(true);
        g_frontendExited.store(true);
        ubique_voice_set_rta_active(false);
        UbiqueRemote::shutdown();
        UbiqueHud::shutdown();
        ubique_keytyper_shutdown();
    }
    if (event == OBS_FRONTEND_EVENT_EXIT ||
        event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP ||
        event == OBS_FRONTEND_EVENT_SCRIPTING_SHUTDOWN) {
        std::vector<std::pair<struct ubique_cam_data *, obs_source_t *>> snapshot;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            for (auto *f : g_filters) {
                obs_source_t *src = ubique_get_source(f);
                if (src) {
                    if (obs_source_t *r = obs_source_get_ref(src)) snapshot.push_back({f, r});
                }
            }
        }
        for (auto &pair : snapshot) {
            ubique_detach_all_audio(pair.first);
            obs_source_release(pair.second);
        }
    }
}

extern "C" void ubique_ui_register_filter(struct ubique_cam_data *filter)
{
    if (!filter) return;
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (!isFilterAliveLocked(filter)) g_filters.push_back(filter);
    }

    if (!qApp) return;

    QMetaObject::invokeMethod(qApp, [filter]() {
        QTimer::singleShot(2500, qApp, [filter]() {
            bool autoApply = false;
            int slot = 1;
            {
                std::lock_guard<std::mutex> lock(g_registry_mutex);
                if (!isFilterAliveLocked(filter)) return;
                obs_source_t *src = ubique_get_source(filter);
                if (!src) return;
                obs_data_t *s = obs_source_get_settings(src);
                if (!s) return;
                autoApply = obs_data_get_bool(s, "hw_auto_apply");
                slot = (int)obs_data_get_int(s, "hw_auto_slot");
                obs_data_release(s);
            }
            if (autoApply) {
                if (slot != 1 && slot != 2) slot = 1;
                applyHwCameraSlotAsync(filter, slot, nullptr, true);
            }
        });
    }, Qt::QueuedConnection);
}

extern "C" void ubique_ui_unregister_filter(struct ubique_cam_data *filter)
{
    if (!filter) return;
    QPointer<UbiqueCamDialog> dlgToClose;
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        g_filters.erase(std::remove(g_filters.begin(), g_filters.end(), filter), g_filters.end());

        auto it = g_dialogs.find(filter);
        if (it != g_dialogs.end()) {
            dlgToClose = it->second;
            if (dlgToClose) dlgToClose->clearFilterAtomic();
            g_dialogs.erase(it);
        }
    }

    if (dlgToClose && qApp) {
        if (QThread::currentThread() == qApp->thread()) {
            dlgToClose->detachAndClose();
        } else {
            QMetaObject::invokeMethod(dlgToClose, [dlgToClose]() {
                if (dlgToClose) dlgToClose->detachAndClose();
            }, Qt::QueuedConnection);
        }
    }
}

extern "C" void ubique_ui_open(struct ubique_cam_data *filter)
{
    if (!filter || !qApp) return;

    auto openOnUiThread = [filter]() {
        QPointer<UbiqueCamDialog> existing;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (!isFilterAliveLocked(filter)) return;
            auto it = g_dialogs.find(filter);
            if (it != g_dialogs.end()) existing = it->second;
        }

        if (existing) {
            existing->show();
            existing->raise();
            existing->activateWindow();
            return;
        }

        QMainWindow *mainWin = static_cast<QMainWindow *>(obs_frontend_get_main_window());
        auto *dlg = new UbiqueCamDialog(filter, mainWin);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(dlg, &QObject::destroyed, [filter]() {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            g_dialogs.erase(filter);
        });
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            g_dialogs[filter] = dlg;
        }
        dlg->show();
    };

    if (QThread::currentThread() == qApp->thread()) {
        openOnUiThread();
    } else {
        QMetaObject::invokeMethod(qApp, openOnUiThread, Qt::QueuedConnection);
    }
}

extern "C" void ubique_ui_register_voice(struct ubique_voice_data *voice)
{
    if (!voice) return;
    std::lock_guard<std::mutex> lock(g_registry_mutex);
    if (!isVoiceAliveLocked(voice)) g_voices.push_back(voice);
}

extern "C" void ubique_ui_unregister_voice(struct ubique_voice_data *voice)
{
    if (!voice) return;
    std::lock_guard<std::mutex> lock(g_registry_mutex);
    g_voices.erase(std::remove(g_voices.begin(), g_voices.end(), voice), g_voices.end());
}

extern "C" void ubique_ui_open_voice(struct ubique_voice_data *voice)
{
    UNUSED_PARAMETER(voice);
    if (!qApp) return;

    auto openVoiceTab = []() {
        struct ubique_cam_data *firstFilter = nullptr;
        QPointer<UbiqueCamDialog> existing;
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (!g_filters.empty()) {
                firstFilter = g_filters.front();
                auto it = g_dialogs.find(firstFilter);
                if (it != g_dialogs.end()) existing = it->second;
            } else {
                existing = g_standalone_voice_dialog;
            }
        }

        if (existing) {
            existing->selectTab(1);
            existing->show();
            existing->raise();
            existing->activateWindow();
            return;
        }

        QMainWindow *mainWin = static_cast<QMainWindow *>(obs_frontend_get_main_window());
        auto *dlg = new UbiqueCamDialog(firstFilter, mainWin, 1);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(dlg, &QObject::destroyed, [firstFilter]() {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (firstFilter) g_dialogs.erase(firstFilter);
            else g_standalone_voice_dialog = nullptr;
        });
        {
            std::lock_guard<std::mutex> lock(g_registry_mutex);
            if (firstFilter) g_dialogs[firstFilter] = dlg;
            else g_standalone_voice_dialog = dlg;
        }
        dlg->show();
    };

    if (QThread::currentThread() == qApp->thread()) {
        openVoiceTab();
    } else {
        QMetaObject::invokeMethod(qApp, openVoiceTab, Qt::QueuedConnection);
    }
}

// ============================================================================
//  GLOBAL OBS FRONTEND HOTKEYS (Filters are private in libobs, so frontend
//  hotkeys are required for them to appear in OBS Settings -> Hotkeys!)
// ============================================================================
struct UbiqueHotkeyEntry {
    const char *idName;
    const char *saveKey;
    const char *localeKey;
    const char *fallbackDesc;
    obs_hotkey_id id;
};

static UbiqueHotkeyEntry g_hotkeys[] = {
    {"ubique_cam_toggle_mode", "hk_ubique_toggle_mode", "HotkeyToggle",      "UBIQUE CAM: Переключить Камера / PNGTuber", OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_privacy_blur","hk_ubique_privacy_blur","HotkeyPrivacyBlur", "UBIQUE CAM: Privacy Blur (Шторка)",         OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_emo_0",       "hk_ubique_emo_0",       "HotkeyEmo0",        "UBIQUE CAM: Эмоция 0 (Обычная)",            OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_emo_1",       "hk_ubique_emo_1",       "HotkeyEmo1",        "UBIQUE CAM: Эмоция 1 (Смех)",               OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_emo_2",       "hk_ubique_emo_2",       "HotkeyEmo2",        "UBIQUE CAM: Эмоция 2 (Злость)",             OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_emo_3",       "hk_ubique_emo_3",       "HotkeyEmo3",        "UBIQUE CAM: Эмоция 3 (Шок)",                OBS_INVALID_HOTKEY_ID},
    {"ubique_cam_emo_4",       "hk_ubique_emo_4",       "HotkeyEmo4",        "UBIQUE CAM: Эмоция 4 (AFK)",                OBS_INVALID_HOTKEY_ID},
    {"ubique_voice_toggle",    "hk_ubique_voice_toggle","HotkeyVoiceToggle", "UBIQUE VOICE: Вкл / Выкл обработку голоса", OBS_INVALID_HOTKEY_ID},
    {"ubique_voice_radio",     "hk_ubique_voice_radio", "HotkeyVoiceRadio",  "UBIQUE VOICE: FX Рация (Lo-Fi)",            OBS_INVALID_HOTKEY_ID},
    {"ubique_voice_hall",      "hk_ubique_voice_hall",  "HotkeyVoiceHall",   "UBIQUE VOICE: FX Эхо / Зал (Reverb)",       OBS_INVALID_HOTKEY_ID},
    {"ubique_voice_mega",      "hk_ubique_voice_mega",  "HotkeyVoiceMega",   "UBIQUE VOICE: FX Мегафон",                  OBS_INVALID_HOTKEY_ID},
    {"ubique_hud_toggle",      "hk_ubique_hud_toggle",  "HotkeyHudToggle",   "UBIQUE HUD: Показать / Скрыть оверлей",     OBS_INVALID_HOTKEY_ID},
    {"ubique_hud_lock",        "hk_ubique_hud_lock",    "HotkeyHudLock",     "UBIQUE HUD: Закрепить / Перемещать HUD",    OBS_INVALID_HOTKEY_ID},
};

static void onGlobalHotkey(void *data, obs_hotkey_id id, obs_hotkey_t *hk, bool pressed)
{
    UNUSED_PARAMETER(id);
    UNUSED_PARAMETER(hk);
    if (!pressed) return;
    int idx = (int)(intptr_t)data;

    if (idx == 11) {
        if (qApp) {
            QMetaObject::invokeMethod(qApp, []() { UbiqueHud::toggleVisible(); }, Qt::QueuedConnection);
        }
        return;
    } else if (idx == 12) {
        if (qApp) {
            QMetaObject::invokeMethod(qApp, []() { UbiqueHud::toggleClickThrough(); }, Qt::QueuedConnection);
        }
        return;
    }

    // Snapshot OBS source refs under g_registry_mutex, then update OUTSIDE the lock to avoid lock-order inversion
    std::vector<obs_source_t *> camRefs;
    std::vector<obs_source_t *> voiceRefs;
    bool anyBlurOn = false;
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (idx >= 0 && idx <= 6) {
            for (auto *f : g_filters) {
                if (idx == 1 && ubique_get_privacy_blur(f)) anyBlurOn = true;
                obs_source_t *s = obs_source_get_ref(ubique_get_source(f));
                if (s) camRefs.push_back(s);
            }
        } else if (idx >= 7 && idx <= 10) {
            for (auto *v : g_voices) {
                obs_source_t *s = obs_source_get_ref(ubique_voice_get_source(v));
                if (s) voiceRefs.push_back(s);
            }
        }
    }

    if (idx == 0) {
        for (auto *src : camRefs) {
            obs_data_t *s = obs_source_get_settings(src);
            if (s) {
                int next = (obs_data_get_int(s, "mode") == MODE_WEBCAM) ? MODE_PNGTUBER : MODE_WEBCAM;
                obs_data_set_int(s, "mode", next);
                obs_source_update(src, s);
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    } else if (idx == 1) {
        bool next = !anyBlurOn;
        for (auto *src : camRefs) {
            obs_data_t *s = obs_source_get_settings(src);
            if (s) {
                obs_data_set_bool(s, "privacy_blur_enable", next);
                obs_source_update(src, s);
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    } else if (idx >= 2 && idx <= 6) {
        int emo = idx - 2;
        for (auto *src : camRefs) {
            obs_data_t *s = obs_source_get_settings(src);
            if (s) {
                int cur = (int)obs_data_get_int(s, "active_emotion");
                int next = (emo == 0) ? 0 : ((cur == emo) ? 0 : emo);
                obs_data_set_int(s, "active_emotion", next);
                obs_source_update(src, s);
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    } else if (idx == 7) {
        for (auto *src : voiceRefs) {
            obs_data_t *s = obs_source_get_settings(src);
            if (s) {
                obs_data_set_bool(s, "voice_enabled", !obs_data_get_bool(s, "voice_enabled"));
                obs_source_update(src, s);
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    } else if (idx >= 8 && idx <= 10) {
        int targetFx = (idx - 7);
        for (auto *src : voiceRefs) {
            obs_data_t *s = obs_source_get_settings(src);
            if (s) {
                int cur = (int)obs_data_get_int(s, "voice_fx");
                obs_data_set_int(s, "voice_fx", (cur == targetFx) ? VOICE_FX_NONE : targetFx);
                obs_source_update(src, s);
                obs_data_release(s);
            }
            obs_source_release(src);
        }
    }
}

static void onFrontendSaveHotkeys(obs_data_t *save_data, bool saving, void *)
{
    for (auto &hk : g_hotkeys) {
        if (hk.id == OBS_INVALID_HOTKEY_ID) continue;
        if (saving) {
            obs_data_array_t *arr = obs_hotkey_save(hk.id);
            obs_data_set_array(save_data, hk.saveKey, arr);
            obs_data_array_release(arr);
        } else {
            obs_data_array_t *arr = obs_data_get_array(save_data, hk.saveKey);
            obs_hotkey_load(hk.id, arr);
            obs_data_array_release(arr);
        }
    }
}

static QPointer<QPushButton> g_topMenuStudioBtn;

static void toggleUbiqueStudioWindow()
{
    if (!qApp || g_shuttingDown.load()) return;

    struct ubique_cam_data *firstFilter = nullptr;
    QPointer<UbiqueCamDialog> existing;
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (!g_filters.empty()) {
            firstFilter = g_filters.front();
            auto it = g_dialogs.find(firstFilter);
            if (it != g_dialogs.end()) existing = it->second;
        }
        if (!existing) existing = g_standalone_voice_dialog;
    }

    if (existing) {
        if (existing->isVisible() && existing->isActiveWindow()) {
            existing->hide();
        } else {
            existing->show();
            existing->raise();
            existing->activateWindow();
        }
        return;
    }

    QMainWindow *mainWin = static_cast<QMainWindow *>(obs_frontend_get_main_window());
    auto *dlg = new UbiqueCamDialog(firstFilter, mainWin, 0);
    dlg->setWindowTitle("UBIQUE Studio");
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(dlg, &QObject::destroyed, [firstFilter]() {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (firstFilter) g_dialogs.erase(firstFilter);
        g_standalone_voice_dialog = nullptr;
    });
    {
        std::lock_guard<std::mutex> lock(g_registry_mutex);
        if (firstFilter) g_dialogs[firstFilter] = dlg;
        g_standalone_voice_dialog = dlg;
    }
    dlg->show();
    dlg->raise();
    dlg->activateWindow();
}

static void onToolsMenuStudioClick(void *)
{
    if (!qApp) return;
    if (QThread::currentThread() == qApp->thread()) {
        toggleUbiqueStudioWindow();
    } else {
        QMetaObject::invokeMethod(qApp, []() { toggleUbiqueStudioWindow(); }, Qt::QueuedConnection);
    }
}

extern "C" void ubique_ui_init_dock(void)
{
    g_shuttingDown.store(false);
    if (!g_frontend_cb_registered) {
        obs_frontend_add_event_callback(onFrontendEvent, nullptr);
        obs_frontend_add_save_callback(onFrontendSaveHotkeys, nullptr);
        obs_frontend_add_tools_menu_item("UBIQUE Studio", onToolsMenuStudioClick, nullptr);
        for (size_t i = 0; i < sizeof(g_hotkeys) / sizeof(g_hotkeys[0]); i++) {
            const char *desc = obs_module_text(g_hotkeys[i].localeKey);
            if (!desc || strcmp(desc, g_hotkeys[i].localeKey) == 0) {
                desc = g_hotkeys[i].fallbackDesc;
            }
            g_hotkeys[i].id = obs_hotkey_register_frontend(
                g_hotkeys[i].idName, desc, onGlobalHotkey, (void *)(intptr_t)i);
        }
        g_frontend_cb_registered = true;
    }

    // Add prominent 1-click "✨ UBIQUE Studio" button in the top OBS menu bar
    if (QMainWindow *mainWin = static_cast<QMainWindow *>(obs_frontend_get_main_window())) {
        if (QMenuBar *mb = mainWin->menuBar()) {
            if (!g_topMenuStudioBtn) {
                auto *btn = new QPushButton("✨ UBIQUE Studio", mb);
                btn->setCursor(Qt::PointingHandCursor);
                btn->setToolTip("Открыть центр управления UBIQUE Studio");
                btn->setStyleSheet(
                    "QPushButton {"
                    "  background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #EC5B2A, stop:1 #F59E0B);"
                    "  color: #FFFFFF; border: none; border-radius: 6px;"
                    "  padding: 3px 12px; margin: 2px 8px 2px 4px;"
                    "  font-weight: 700; font-size: 11px;"
                    "}"
                    "QPushButton:hover {"
                    "  background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #F97316, stop:1 #FBBF24);"
                    "}"
                    "QPushButton:pressed { padding-top: 4px; padding-bottom: 2px; }");
                QObject::connect(btn, &QPushButton::clicked, []() { toggleUbiqueStudioWindow(); });
                mb->setCornerWidget(btn, Qt::TopRightCorner);
                g_topMenuStudioBtn = btn;
            }
        }
    }

    if (g_dock_registered) return;
    // Preload saved GPU transition config so UBIQUE Transition works immediately on OBS launch
    {
        ubique_transition_cfg_t tc{};
        ubique_transition_get_config(&tc);
        QSettings s("UbiqueStudio", "UbiqueCam");
        s.beginGroup("Transition");
        tc.mode          = std::clamp(s.value("mode", 0).toInt(), 0, 2);
        tc.sub_style     = std::clamp(s.value("sub_style", 0).toInt(), 0, 3);
        tc.bar_style     = std::clamp(s.value("bar_style", 0).toInt(), 0, 2);
        tc.duration_ms   = std::clamp(s.value("duration_ms", 900).toInt(), 300, 2500);
        tc.bg_rgb        = s.value("bg_rgb", 0x0D1017u).toUInt() & 0xFFFFFFu;
        tc.accent_rgb    = s.value("accent_rgb", 0x38BDF8u).toUInt() & 0xFFFFFFu;
        tc.blur_strength = (float)std::clamp(s.value("blur_strength", 1.0).toDouble(), 0.2, 2.0);
        tc.rgb_split     = (float)std::clamp(s.value("rgb_split", 0.45).toDouble(), 0.0, 1.0);
        tc.ray_count     = std::clamp(s.value("ray_count", 14).toInt(), 8, 24);
        tc.ray_spin      = (float)std::clamp(s.value("ray_spin", 0.8).toDouble(), -2.0, 2.0);
        tc.logo_scale    = (float)std::clamp(s.value("logo_scale", 1.0).toDouble(), 0.4, 1.6);
        QByteArray lp = s.value("logo_path", "").toString().toUtf8();
        QByteArray bp = s.value("bg_path", "").toString().toUtf8();
        strncpy(tc.logo_path, lp.constData(), sizeof(tc.logo_path) - 1);
        tc.logo_path[sizeof(tc.logo_path) - 1] = '\0';
        strncpy(tc.bg_path, bp.constData(), sizeof(tc.bg_path) - 1);
        tc.bg_path[sizeof(tc.bg_path) - 1] = '\0';
        s.endGroup();
        ubique_transition_set_config(&tc);
    }
    UbiqueHud::init();
    UbiqueRemote::init(handleRemoteAction);
    auto *dock = new UbiqueDockWidget();
    if (obs_frontend_add_dock_by_id("ubique_cam_dock", "UBIQUE CAM", dock)) {
        g_dock_registered = true;
    } else {
        delete dock;
    }
}

extern "C" void ubique_ui_destroy_dock(void)
{
    g_shuttingDown.store(true);
    if (g_topMenuStudioBtn && !g_frontendExited.load()) {
        if (QMainWindow *mainWin = static_cast<QMainWindow *>(obs_frontend_get_main_window())) {
            if (QMenuBar *mb = mainWin->menuBar()) {
                if (mb->cornerWidget(Qt::TopRightCorner) == g_topMenuStudioBtn) {
                    mb->setCornerWidget(nullptr, Qt::TopRightCorner);
                }
            }
        }
        g_topMenuStudioBtn->deleteLater();
        g_topMenuStudioBtn = nullptr;
    }
    ubique_voice_set_rta_active(false);
    UbiqueRemote::shutdown();
    UbiqueHud::shutdown();
    for (int wait = 0; wait < 30 && g_bgThreads.load() > 0; wait++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    if (g_frontend_cb_registered) {
        if (!g_frontendExited.load()) {
            obs_frontend_remove_save_callback(onFrontendSaveHotkeys, nullptr);
            obs_frontend_remove_event_callback(onFrontendEvent, nullptr);
        }
        for (auto &hk : g_hotkeys) {
            if (hk.id != OBS_INVALID_HOTKEY_ID) {
                obs_hotkey_unregister(hk.id);
                hk.id = OBS_INVALID_HOTKEY_ID;
            }
        }
        g_frontend_cb_registered = false;
    }
    if (g_dock_registered) {
        if (!g_frontendExited.load()) {
            obs_frontend_remove_dock("ubique_cam_dock");
        }
        g_dock_registered = false;
    }
}
