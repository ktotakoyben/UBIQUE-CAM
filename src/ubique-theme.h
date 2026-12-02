#pragma once
#include <QColor>
#include <QString>
#include <algorithm>

namespace UbiqueTheme {

enum ColorScheme {
    SCHEME_NODAL    = 0, // Nodal Signature (Obsidian + Coral + Lime)
    SCHEME_CYAN     = 1, // Carbon Cyan (Studio Carbon + Ice Cyan + Mint)
    SCHEME_VIOLET   = 2, // Midnight Twitch (Deep Ink + Neon Iris + Sky)
    SCHEME_TACTICAL = 3, // Tactical Stealth (Matte Slate + Emerald + Amber)
    SCHEME_ANALOG   = 4  // Warm Analog (Espresso Charcoal + Amber + Copper)
};

static constexpr int SCHEME_COUNT = 5;

struct Palette {
    QColor accent;
    QColor accentHover;
    QColor accentFg; // Adaptive high-contrast text color on top of `accent`
    QColor signal;
    QColor signalFg;

    // Dialog atmospheric backdrop
    QColor bg0;
    QColor bg1;
    QColor bg2;
    QColor bgGlow;

    // Surfaces & text
    QColor cardBg;
    QColor navBg;
    QColor border;
    QColor textPrimary;
    QColor textMuted;
    QColor valBadgeBg;
    QColor primaryBg;
    QColor primaryFg;

    // Apple HIG surface hierarchy tokens (surfaces instead of harsh 1px borders)
    QColor controlBg;
    QColor controlHover;
    QColor controlPressed;
    QColor pillActiveBg;
    QColor pillActiveFg;
    QColor liveBg;
    QColor liveFg;
    QColor accentSoft;   // 12-16% accent tint for selected tiles / active states
    QColor accentBorder; // 35-45% accent border for selected tiles
    QColor fadeBottom;   // scroll fade-out color matching backdrop

    // HUD surfaces
    QColor hudBgTop;
    QColor hudBgBot;
    QColor hudBorder;
    QColor hudText;
    QColor hudMuted;
};

inline QString rgbaStr(const QColor &c)
{
    return QString("rgba(%1, %2, %3, %4)")
        .arg(c.red())
        .arg(c.green())
        .arg(c.blue())
        .arg(c.alphaF(), 0, 'f', 3);
}

inline QColor contrastInk(const QColor &bg)
{
    double luma = 0.299 * bg.red() + 0.587 * bg.green() + 0.114 * bg.blue();
    return (luma > 165.0) ? QColor("#0B0E14") : QColor("#FFFFFF");
}

inline QString schemeName(int scheme)
{
    switch (scheme) {
        case SCHEME_CYAN:     return "Carbon Cyan";
        case SCHEME_VIOLET:   return "Midnight Twitch";
        case SCHEME_TACTICAL: return "Tactical Stealth";
        case SCHEME_ANALOG:   return "Warm Analog";
        case SCHEME_NODAL:
        default:              return "Nodal Signature";
    }
}

inline QColor schemeAccent(int scheme)
{
    switch (scheme) {
        case SCHEME_CYAN:     return QColor("#06B6D4");
        case SCHEME_VIOLET:   return QColor("#8B5CF6");
        case SCHEME_TACTICAL: return QColor("#10B981");
        case SCHEME_ANALOG:   return QColor("#F59E0B");
        case SCHEME_NODAL:
        default:              return QColor("#EC5B2A");
    }
}

inline Palette getPalette(int scheme, bool dark)
{
    scheme = std::clamp(scheme, 0, SCHEME_COUNT - 1);
    Palette p{};

    switch (scheme) {
        case SCHEME_CYAN:
            p.accent      = dark ? QColor("#06B6D4") : QColor("#0E7490");
            p.accentHover = dark ? QColor("#0891B2") : QColor("#155E75");
            p.signal      = dark ? QColor("#34D399") : QColor("#059669");
            p.signalFg    = dark ? QColor("#062019") : QColor("#FFFFFF");
            if (dark) {
                p.bg0 = QColor("#0E1826"); p.bg1 = QColor("#0A1019"); p.bg2 = QColor("#080C12");
                p.bgGlow = QColor(6, 182, 212, 34);
                p.cardBg = QColor(20, 27, 39, 238); p.navBg = QColor(17, 23, 34, 218);
                p.border = QColor(148, 163, 184, 28); p.textPrimary = QColor("#F1F5F9"); p.textMuted = QColor("#94A3B8");
                p.valBadgeBg = QColor(255, 255, 255, 16); p.primaryBg = QColor("#F1F5F9"); p.primaryFg = QColor("#0B111C");
                p.hudBgTop = QColor(17, 24, 36, 236); p.hudBgBot = QColor(10, 14, 22, 242);
                p.hudBorder = QColor(148, 163, 184, 38); p.hudText = QColor("#F1F5F9"); p.hudMuted = QColor("#94A3B8");
            } else {
                p.bg0 = QColor("#B4D4E0"); p.bg1 = QColor("#DCEAF0"); p.bg2 = QColor("#F2F7FA");
                p.bgGlow = QColor(14, 116, 144, 48);
                p.cardBg = QColor(255, 255, 255, 236); p.navBg = QColor(15, 23, 42, 13);
                p.border = QColor(255, 255, 255, 230); p.textPrimary = QColor("#0F172A"); p.textMuted = QColor("#475569");
                p.valBadgeBg = QColor(15, 23, 42, 14); p.primaryBg = QColor("#111827"); p.primaryFg = QColor("#FFFFFF");
                p.hudBgTop = QColor(255, 255, 255, 244); p.hudBgBot = QColor(238, 246, 250, 240);
                p.hudBorder = QColor(15, 23, 42, 34); p.hudText = QColor("#0F172A"); p.hudMuted = QColor("#475569");
            }
            break;

        case SCHEME_VIOLET:
            p.accent      = dark ? QColor("#8B5CF6") : QColor("#6D28D9");
            p.accentHover = dark ? QColor("#7C3AED") : QColor("#5B21B6");
            p.signal      = dark ? QColor("#38BDF8") : QColor("#0284C7");
            p.signalFg    = dark ? QColor("#081826") : QColor("#FFFFFF");
            if (dark) {
                p.bg0 = QColor("#1B142E"); p.bg1 = QColor("#120F1F"); p.bg2 = QColor("#0B0914");
                p.bgGlow = QColor(139, 92, 246, 42);
                p.cardBg = QColor(26, 21, 42, 238); p.navBg = QColor(22, 18, 36, 218);
                p.border = QColor(167, 139, 250, 30); p.textPrimary = QColor("#F5F3FF"); p.textMuted = QColor("#A59EC0");
                p.valBadgeBg = QColor(255, 255, 255, 16); p.primaryBg = QColor("#F5F3FF"); p.primaryFg = QColor("#141024");
                p.hudBgTop = QColor(24, 19, 39, 238); p.hudBgBot = QColor(13, 10, 22, 244);
                p.hudBorder = QColor(167, 139, 250, 44); p.hudText = QColor("#F5F3FF"); p.hudMuted = QColor("#A59EC0");
            } else {
                p.bg0 = QColor("#C8BCEB"); p.bg1 = QColor("#E4DFF7"); p.bg2 = QColor("#F4F3FA");
                p.bgGlow = QColor(109, 40, 217, 46);
                p.cardBg = QColor(255, 255, 255, 238); p.navBg = QColor(30, 27, 75, 13);
                p.border = QColor(255, 255, 255, 235); p.textPrimary = QColor("#141226"); p.textMuted = QColor("#5B5478");
                p.valBadgeBg = QColor(30, 27, 75, 14); p.primaryBg = QColor("#18181B"); p.primaryFg = QColor("#FFFFFF");
                p.hudBgTop = QColor(255, 255, 255, 244); p.hudBgBot = QColor(243, 240, 250, 240);
                p.hudBorder = QColor(76, 29, 149, 34); p.hudText = QColor("#1E1B4B"); p.hudMuted = QColor("#5B5478");
            }
            break;

        case SCHEME_TACTICAL:
            p.accent      = dark ? QColor("#10B981") : QColor("#047857");
            p.accentHover = dark ? QColor("#059669") : QColor("#065F46");
            p.signal      = dark ? QColor("#F59E0B") : QColor("#B45309");
            p.signalFg    = dark ? QColor("#1A1205") : QColor("#FFFFFF");
            if (dark) {
                p.bg0 = QColor("#0E1A16"); p.bg1 = QColor("#0B1210"); p.bg2 = QColor("#080C0A");
                p.bgGlow = QColor(16, 185, 129, 34);
                p.cardBg = QColor(18, 27, 23, 238); p.navBg = QColor(15, 23, 20, 218);
                p.border = QColor(167, 243, 208, 26); p.textPrimary = QColor("#ECFDF5"); p.textMuted = QColor("#8CA39A");
                p.valBadgeBg = QColor(255, 255, 255, 16); p.primaryBg = QColor("#ECFDF5"); p.primaryFg = QColor("#0A130F");
                p.hudBgTop = QColor(15, 23, 20, 238); p.hudBgBot = QColor(9, 14, 12, 244);
                p.hudBorder = QColor(167, 243, 208, 36); p.hudText = QColor("#ECFDF5"); p.hudMuted = QColor("#8CA39A");
            } else {
                p.bg0 = QColor("#B2D1C5"); p.bg1 = QColor("#DAEBE4"); p.bg2 = QColor("#F1F7F4");
                p.bgGlow = QColor(4, 120, 87, 44);
                p.cardBg = QColor(255, 255, 255, 238); p.navBg = QColor(6, 78, 59, 13);
                p.border = QColor(255, 255, 255, 235); p.textPrimary = QColor("#0F1F1A"); p.textMuted = QColor("#466057");
                p.valBadgeBg = QColor(6, 78, 59, 14); p.primaryBg = QColor("#0F1F1A"); p.primaryFg = QColor("#FFFFFF");
                p.hudBgTop = QColor(255, 255, 255, 244); p.hudBgBot = QColor(238, 246, 242, 240);
                p.hudBorder = QColor(6, 78, 59, 34); p.hudText = QColor("#0F1F1A"); p.hudMuted = QColor("#466057");
            }
            break;

        case SCHEME_ANALOG:
            p.accent      = dark ? QColor("#F59E0B") : QColor("#B45309");
            p.accentHover = dark ? QColor("#D97706") : QColor("#92400E");
            p.signal      = dark ? QColor("#FB923C") : QColor("#C2410C");
            p.signalFg    = dark ? QColor("#1C1105") : QColor("#FFFFFF");
            if (dark) {
                p.bg0 = QColor("#1F1914"); p.bg1 = QColor("#14110F"); p.bg2 = QColor("#0D0B0A");
                p.bgGlow = QColor(245, 158, 11, 34);
                p.cardBg = QColor(30, 26, 22, 238); p.navBg = QColor(24, 20, 18, 218);
                p.border = QColor(253, 230, 138, 28); p.textPrimary = QColor("#FAF7F2"); p.textMuted = QColor("#A8A095");
                p.valBadgeBg = QColor(255, 255, 255, 16); p.primaryBg = QColor("#FAF7F2"); p.primaryFg = QColor("#1A1613");
                p.hudBgTop = QColor(27, 23, 19, 238); p.hudBgBot = QColor(15, 12, 10, 244);
                p.hudBorder = QColor(253, 230, 138, 38); p.hudText = QColor("#FAF7F2"); p.hudMuted = QColor("#A8A095");
            } else {
                p.bg0 = QColor("#DAC9AE"); p.bg1 = QColor("#EDE4D5"); p.bg2 = QColor("#F8F6F1");
                p.bgGlow = QColor(180, 83, 9, 44);
                p.cardBg = QColor(255, 253, 249, 240); p.navBg = QColor(120, 53, 15, 13);
                p.border = QColor(255, 255, 255, 235); p.textPrimary = QColor("#1C1917"); p.textMuted = QColor("#57534E");
                p.valBadgeBg = QColor(120, 53, 15, 14); p.primaryBg = QColor("#1C1917"); p.primaryFg = QColor("#FFFFFF");
                p.hudBgTop = QColor(255, 253, 249, 244); p.hudBgBot = QColor(245, 240, 231, 240);
                p.hudBorder = QColor(120, 53, 15, 34); p.hudText = QColor("#1C1917"); p.hudMuted = QColor("#57534E");
            }
            break;

        case SCHEME_NODAL:
        default:
            p.accent      = dark ? QColor("#EC5B2A") : QColor("#D4471A");
            p.accentHover = dark ? QColor("#D94E1F") : QColor("#B93B13");
            p.signal      = dark ? QColor("#DDF85A") : QColor("#4D7C0F");
            p.signalFg    = dark ? QColor("#111318") : QColor("#FFFFFF");
            if (dark) {
                p.bg0 = QColor("#171C2A"); p.bg1 = QColor("#11141E"); p.bg2 = QColor("#0C0E15");
                p.bgGlow = QColor(236, 91, 42, 34);
                p.cardBg = QColor(25, 30, 42, 238); p.navBg = QColor(22, 26, 36, 218);
                p.border = QColor(255, 255, 255, 24); p.textPrimary = QColor("#F1F5F9"); p.textMuted = QColor("#94A3B8");
                p.valBadgeBg = QColor(255, 255, 255, 16); p.primaryBg = QColor("#F8FAFC"); p.primaryFg = QColor("#0F172A");
                p.hudBgTop = QColor(22, 27, 39, 236); p.hudBgBot = QColor(12, 15, 22, 242);
                p.hudBorder = QColor(255, 255, 255, 30); p.hudText = QColor("#F1F5F9"); p.hudMuted = QColor("#94A3B8");
            } else {
                p.bg0 = QColor("#C1CBE0"); p.bg1 = QColor("#DEE4F0"); p.bg2 = QColor("#F3F5F9");
                p.bgGlow = QColor(100, 120, 155, 62);
                p.cardBg = QColor(255, 255, 255, 238); p.navBg = QColor(15, 23, 42, 13);
                p.border = QColor(255, 255, 255, 235); p.textPrimary = QColor("#0F172A"); p.textMuted = QColor("#475569");
                p.valBadgeBg = QColor(15, 23, 42, 14); p.primaryBg = QColor("#111827"); p.primaryFg = QColor("#FFFFFF");
                p.hudBgTop = QColor(255, 255, 255, 244); p.hudBgBot = QColor(240, 244, 250, 240);
                p.hudBorder = QColor(15, 23, 42, 32); p.hudText = QColor("#0F172A"); p.hudMuted = QColor("#475569");
            }
            break;
    }

    p.accentFg = contrastInk(p.accent);

    // Unified Apple HIG surface hierarchy tokens derived from dark/light + palette
    if (dark) {
        p.controlBg      = QColor(255, 255, 255, 18); // ~7% white
        p.controlHover   = QColor(255, 255, 255, 28); // ~11% white
        p.controlPressed = QColor(255, 255, 255, 36);
        p.pillActiveBg   = QColor(255, 255, 255, 30);
        p.pillActiveFg   = QColor("#FFFFFF");
        p.accentSoft     = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 46);
        p.accentBorder   = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 135);
        p.liveBg         = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 52);
        p.liveFg         = p.accent.lighter(135);
        p.fadeBottom     = p.bg2;
    } else {
        p.controlBg      = QColor(15, 23, 42, 12);    // ~4.7% ink
        p.controlHover   = QColor(15, 23, 42, 22);    // ~8.6% ink
        p.controlPressed = QColor(15, 23, 42, 32);
        p.pillActiveBg   = QColor(255, 255, 255, 250);
        p.pillActiveFg   = p.accent;
        p.accentSoft     = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 26);
        p.accentBorder   = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 110);
        p.liveBg         = QColor(p.accent.red(), p.accent.green(), p.accent.blue(), 30);
        p.liveFg         = p.accent;
        p.fadeBottom     = p.bg2;
    }

    return p;
}

inline QString applyTokens(QString qss, const Palette &p)
{
    qss.replace("@ACCENT@", p.accent.name());
    qss.replace("@ACCENT_HOVER@", p.accentHover.name());
    qss.replace("@ACCENT_FG@", p.accentFg.name());
    qss.replace("@ACCENT_SOFT@", rgbaStr(p.accentSoft));
    qss.replace("@ACCENT_BORDER@", rgbaStr(p.accentBorder));
    qss.replace("@SIGNAL@", p.signal.name());
    qss.replace("@CARD_BG@", rgbaStr(p.cardBg));
    qss.replace("@CARD_BORDER@", rgbaStr(p.border));
    qss.replace("@NAV_BG@", rgbaStr(p.navBg));
    qss.replace("@PILL_ACTIVE_BG@", rgbaStr(p.pillActiveBg));
    qss.replace("@PILL_ACTIVE_FG@", p.pillActiveFg.name());
    qss.replace("@CONTROL_BG@", rgbaStr(p.controlBg));
    qss.replace("@CONTROL_HOVER@", rgbaStr(p.controlHover));
    qss.replace("@CONTROL_PRESSED@", rgbaStr(p.controlPressed));
    qss.replace("@TEXT_PRIMARY@", p.textPrimary.name());
    qss.replace("@TEXT_MUTED@", p.textMuted.name());
    qss.replace("@VAL_BADGE_BG@", rgbaStr(p.valBadgeBg));
    qss.replace("@PRIMARY_BG@", p.primaryBg.name());
    qss.replace("@PRIMARY_FG@", p.primaryFg.name());
    qss.replace("@LIVE_BG@", rgbaStr(p.liveBg));
    qss.replace("@LIVE_FG@", p.liveFg.name());

    // Backwards-compatible replacements for legacy hardcoded accents (Dock, etc.)
    qss.replace("#EC5B2A", p.accent.name());
    qss.replace("#D94E1F", p.accentHover.name());
    qss.replace("#DDF85A", p.signal.name());
    return qss;
}

} // namespace UbiqueTheme
