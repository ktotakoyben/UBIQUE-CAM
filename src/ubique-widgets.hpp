#pragma once
#include <QWidget>
#include <QAbstractButton>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QEnterEvent>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QTimer>
#include <QEvent>
#include <QColor>
#include <QString>
#include <QProxyStyle>
#include <QStyleOption>
#include <algorithm>
#include <cmath>
#include <functional>

// ============================================================================
//  UbiqueSwitch — Apple HIG / macOS Sequoia Toggle Switch (drop-in for QCheckBox)
// ============================================================================
class UbiqueSwitch : public QAbstractButton {
public:
    explicit UbiqueSwitch(const QString &text = QString(), QWidget *parent = nullptr)
        : QAbstractButton(parent)
    {
        setText(text);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(text.isEmpty() ? QSizePolicy::Fixed : QSizePolicy::Preferred, QSizePolicy::Fixed);
        setFixedHeight(26);
        if (text.isEmpty()) {
            setFixedWidth(44);
        }

        m_animTimer = new QTimer(this);
        m_animTimer->setInterval(16);
        connect(m_animTimer, &QTimer::timeout, this, [this]() {
            double target = isChecked() ? 1.0 : 0.0;
            double diff = target - m_pos;
            if (std::abs(diff) < 0.02) {
                m_pos = target;
                m_animTimer->stop();
            } else {
                m_pos += diff * 0.34;
            }
            update();
        });

        connect(this, &QAbstractButton::toggled, this, [this](bool checked) {
            if (!isVisible()) {
                m_pos = checked ? 1.0 : 0.0;
                m_animTimer->stop();
                update();
            } else {
                if (!m_animTimer->isActive()) m_animTimer->start();
            }
        });
    }

    void setDarkTheme(bool dark, const QColor &accent)
    {
        if (m_dark != dark || m_accent != accent) {
            m_dark = dark;
            m_accent = accent;
            update();
        }
    }

    void checkStateSet() override
    {
        QAbstractButton::checkStateSet();
        if (!isVisible() || signalsBlocked()) {
            m_pos = isChecked() ? 1.0 : 0.0;
            if (m_animTimer) m_animTimer->stop();
            update();
        } else if (m_animTimer && !m_animTimer->isActive()) {
            m_animTimer->start();
        }
    }

    void setLabelOnLeft(bool left)
    {
        if (m_labelOnLeft != left) {
            m_labelOnLeft = left;
            update();
        }
    }

    QSize sizeHint() const override
    {
        if (text().isEmpty()) return QSize(44, 26);
        QFontMetrics fm(font());
        int tw = fm.horizontalAdvance(text());
        return QSize(44 + 10 + tw + 4, 26);
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const double trackW = 40.0;
        const double trackH = 22.0;
        const double cy = height() * 0.5;
        const double trackY = cy - trackH * 0.5;

        double trackX = 0.0;
        QRectF textRect;
        if (text().isEmpty()) {
            trackX = (width() - trackW) * 0.5;
        } else if (m_labelOnLeft) {
            trackX = width() - trackW - 2.0;
            textRect = QRectF(0, 0, trackX - 10.0, height());
        } else {
            trackX = 2.0;
            textRect = QRectF(trackX + trackW + 10.0, 0, width() - (trackX + trackW + 10.0), height());
        }

        // Interpolate track color from neutral off -> accent on
        QColor offTrack = m_dark
            ? (m_hovered ? QColor(255, 255, 255, 48) : QColor(255, 255, 255, 34))
            : (m_hovered ? QColor(15, 23, 42, 44) : QColor(15, 23, 42, 30));
        QColor onTrack = m_accent;
        if (!isEnabled()) {
            offTrack.setAlpha(offTrack.alpha() / 2);
            onTrack.setAlpha(120);
        }

        auto mix = [](const QColor &a, const QColor &b, double t) {
            return QColor(
                (int)std::round(a.red()   + (b.red()   - a.red())   * t),
                (int)std::round(a.green() + (b.green() - a.green()) * t),
                (int)std::round(a.blue()  + (b.blue()  - a.blue())  * t),
                (int)std::round(a.alpha() + (b.alpha() - a.alpha()) * t));
        };

        QColor trackCol = mix(offTrack, onTrack, m_pos);
        QRectF trackRect(trackX, trackY, trackW, trackH);
        p.setPen(Qt::NoPen);
        p.setBrush(trackCol);
        p.drawRoundedRect(trackRect, trackH * 0.5, trackH * 0.5);

        // Subtle inner rim when off in light mode for crispness
        if (!m_dark && m_pos < 0.5) {
            p.setPen(QPen(QColor(15, 23, 42, (int)(22 * (1.0 - m_pos * 2.0))), 1.0));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(trackRect.adjusted(0.5, 0.5, -0.5, -0.5), trackH * 0.5, trackH * 0.5);
        }

        // Tactile circular thumb with subtle drop shadow
        const double knobD = 18.0;
        const double pad = 2.0;
        const double knobX = trackX + pad + m_pos * (trackW - knobD - pad * 2.0);
        const double knobY = trackY + pad;

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, m_dark ? 65 : 32));
        p.drawEllipse(QRectF(knobX, knobY + 1.0, knobD, knobD));

        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(QRectF(knobX, knobY, knobD, knobD));

        // Optional label
        if (!text().isEmpty()) {
            QFont f = font();
            f.setPointSizeF(9.5);
            f.setWeight(QFont::Medium);
            p.setFont(f);
            QColor ink = m_dark ? QColor("#F1F5F9") : QColor("#141226");
            if (!isEnabled()) ink.setAlpha(120);
            p.setPen(ink);
            p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text());
        }
    }

    void enterEvent(QEnterEvent *) override { m_hovered = true; update(); }
    void leaveEvent(QEvent *) override { m_hovered = false; update(); }

private:
    double m_pos = 0.0;
    bool m_dark = false;
    bool m_hovered = false;
    bool m_labelOnLeft = false;
    QColor m_accent = QColor("#8B5CF6");
    QTimer *m_animTimer = nullptr;
};

// ============================================================================
//  UbiqueColorWell — Neutral macOS Color Picker Pill (Circular Swatch + #HEX)
// ============================================================================
class UbiqueColorWell : public QPushButton {
public:
    explicit UbiqueColorWell(const QColor &initColor = QColor("#FFFFFF"), bool showAlpha = false, QWidget *parent = nullptr)
        : QPushButton(parent), m_color(initColor), m_showAlpha(showAlpha)
    {
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(32);
        setMinimumWidth(114);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }

    void setColor(const QColor &c)
    {
        if (m_color != c) {
            m_color = c;
            update();
        }
    }

    QColor color() const { return m_color; }

    void setDarkTheme(bool dark, const QColor &accent)
    {
        if (m_dark != dark || m_accent != accent) {
            m_dark = dark;
            m_accent = accent;
            update();
        }
    }

    void setPlaceholderText(const QString &txt)
    {
        m_placeholder = txt;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QRectF r = rect().adjusted(0.5, 0.5, -0.5, -0.5);
        QColor bg = m_dark
            ? (m_hovered ? QColor(255, 255, 255, 28) : QColor(255, 255, 255, 18))
            : (m_hovered ? QColor(15, 23, 42, 22) : QColor(15, 23, 42, 12));

        p.setPen(m_hovered ? QPen(m_accent, 1.2) : Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(r, 10.0, 10.0);

        // Circular swatch on the left (with subtle checkerboard if alpha < 255)
        const double swD = 16.0;
        const double swX = 10.0;
        const double swY = (height() - swD) * 0.5;
        QRectF swRect(swX, swY, swD, swD);

        if (m_color.alpha() < 250) {
            QPainterPath clip;
            clip.addEllipse(swRect);
            p.save();
            p.setClipPath(clip);
            p.fillRect(swRect, QColor("#E2E8F0"));
            p.fillRect(QRectF(swX, swY, swD * 0.5, swD * 0.5), QColor("#94A3B8"));
            p.fillRect(QRectF(swX + swD * 0.5, swY + swD * 0.5, swD * 0.5, swD * 0.5), QColor("#94A3B8"));
            p.restore();
        }

        p.setBrush(m_color);
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 80) : QColor(15, 23, 42, 48), 1.0));
        p.drawEllipse(swRect);

        // Monospace HEX / Alpha text
        QFont f("Cascadia Mono");
        f.setPixelSize(11);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(m_dark ? QColor("#F1F5F9") : QColor("#141226"));

        QString label = m_placeholder;
        if (label.isEmpty()) {
            label = m_color.name(QColor::HexRgb).toUpper();
            if (m_showAlpha && m_color.alpha() < 255) {
                int pct = (int)std::round(m_color.alpha() * 100.0 / 255.0);
                label += QString(" %1%").arg(pct);
            }
        }
        p.drawText(QRectF(swX + swD + 8.0, 0, width() - (swX + swD + 14.0), height()),
                   Qt::AlignVCenter | Qt::AlignLeft, label);
    }

    void enterEvent(QEnterEvent *) override { m_hovered = true; update(); }
    void leaveEvent(QEvent *) override { m_hovered = false; update(); }

private:
    QColor m_color;
    bool m_showAlpha = false;
    bool m_dark = false;
    bool m_hovered = false;
    QColor m_accent = QColor("#8B5CF6");
    QString m_placeholder;
};

// ============================================================================
//  UbiqueShapeTile — Soft Aspect/Shape Preset Tile with Vector Geometry Icon
// ============================================================================
class UbiqueShapeTile : public QPushButton {
public:
    enum IconKind {
        ICON_CIRCLE = 0,
        ICON_SQUARE_1_1,
        ICON_CLASSIC_4_3,
        ICON_PORTRAIT_3_4,
        ICON_WIDE_16_9,
        ICON_SHORTS_9_16,
        ICON_ULTRA_21_9,
        ICON_CAPSULE,
        ICON_CLOSEUP,
        ICON_RESET
    };

    UbiqueShapeTile(IconKind kind, const QString &title, const QString &sub = QString(), QWidget *parent = nullptr)
        : QPushButton(parent), m_kind(kind), m_title(title), m_sub(sub)
    {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(48);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setDarkTheme(bool dark, const QColor &accent)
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

        QRectF r = rect().adjusted(0.8, 0.8, -0.8, -0.8);
        const bool active = isChecked();

        QColor bg;
        QPen borderPen = Qt::NoPen;
        if (active) {
            bg = QColor(m_accent.red(), m_accent.green(), m_accent.blue(), m_dark ? 44 : 26);
            borderPen = QPen(QColor(m_accent.red(), m_accent.green(), m_accent.blue(), m_dark ? 150 : 120), 1.3);
        } else if (m_hovered) {
            bg = m_dark ? QColor(255, 255, 255, 26) : QColor(15, 23, 42, 20);
        } else {
            bg = m_dark ? QColor(255, 255, 255, 14) : QColor(15, 23, 42, 11);
        }

        p.setPen(borderPen);
        p.setBrush(bg);
        p.drawRoundedRect(r, 12.0, 12.0);

        QColor ink = active
            ? (m_dark ? QColor("#FFFFFF") : m_accent.darker(115))
            : (m_dark ? QColor("#E2E8F0") : QColor("#1E293B"));
        QColor subInk = active
            ? (m_dark ? QColor(255, 255, 255, 195) : m_accent)
            : (m_dark ? QColor("#94A3B8") : QColor("#64748B"));

        // Draw crisp vector icon on the left
        const QPointF ic(22.0, height() * 0.5);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink, 1.45, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

        switch (m_kind) {
            case ICON_CIRCLE:
                p.drawEllipse(ic, 8.5, 8.5);
                break;
            case ICON_SQUARE_1_1:
                p.drawRoundedRect(QRectF(ic.x() - 7.5, ic.y() - 7.5, 15.0, 15.0), 2.5, 2.5);
                break;
            case ICON_CLASSIC_4_3:
                p.drawRoundedRect(QRectF(ic.x() - 9.0, ic.y() - 6.8, 18.0, 13.6), 2.2, 2.2);
                break;
            case ICON_PORTRAIT_3_4:
                p.drawRoundedRect(QRectF(ic.x() - 6.0, ic.y() - 8.5, 12.0, 17.0), 2.2, 2.2);
                break;
            case ICON_WIDE_16_9:
                p.drawRoundedRect(QRectF(ic.x() - 10.0, ic.y() - 5.8, 20.0, 11.6), 2.0, 2.0);
                break;
            case ICON_SHORTS_9_16:
                p.drawRoundedRect(QRectF(ic.x() - 5.2, ic.y() - 9.0, 10.4, 18.0), 2.0, 2.0);
                break;
            case ICON_ULTRA_21_9:
                p.drawRoundedRect(QRectF(ic.x() - 10.5, ic.y() - 4.5, 21.0, 9.0), 1.8, 1.8);
                break;
            case ICON_CAPSULE:
                p.drawRoundedRect(QRectF(ic.x() - 9.5, ic.y() - 5.2, 19.0, 10.4), 5.2, 5.2);
                break;
            case ICON_CLOSEUP: {
                p.drawEllipse(ic, 8.5, 8.5);
                p.drawEllipse(QPointF(ic.x(), ic.y() - 2.2), 2.6, 2.6);
                QPainterPath shoulders;
                shoulders.moveTo(ic.x() - 5.0, ic.y() + 5.6);
                shoulders.quadTo(ic.x(), ic.y() + 1.2, ic.x() + 5.0, ic.y() + 5.6);
                p.drawPath(shoulders);
                break;
            }
            case ICON_RESET: {
                QRectF arcR(ic.x() - 6.5, ic.y() - 6.5, 13.0, 13.0);
                p.drawArc(arcR, 50 * 16, -290 * 16);
                // Arrowhead at top
                p.drawLine(QPointF(ic.x() - 2.5, ic.y() - 6.2), QPointF(ic.x() + 2.2, ic.y() - 6.2));
                p.drawLine(QPointF(ic.x() + 2.2, ic.y() - 6.2), QPointF(ic.x() + 0.5, ic.y() - 2.5));
                break;
            }
        }

        // Draw title + optional subtitle
        const double tx = 39.0;
        const double tw = std::max(10.0, width() - tx - 8.0);
        if (m_sub.isEmpty()) {
            QFont f("Inter");
            f.setPixelSize(11);
            f.setWeight(active ? QFont::Bold : QFont::DemiBold);
            p.setFont(f);
            p.setPen(ink);
            p.drawText(QRectF(tx, 0, tw, height()), Qt::AlignVCenter | Qt::AlignLeft, m_title);
        } else {
            QFont f1("Inter");
            f1.setPixelSize(11);
            f1.setWeight(active ? QFont::Bold : QFont::DemiBold);
            p.setFont(f1);
            p.setPen(ink);
            p.drawText(QRectF(tx, 7, tw, 17), Qt::AlignVCenter | Qt::AlignLeft, m_title);

            QFont f2("Cascadia Mono");
            f2.setPixelSize(10);
            f2.setWeight(QFont::Medium);
            p.setFont(f2);
            p.setPen(subInk);
            p.drawText(QRectF(tx, 24, tw, 16), Qt::AlignVCenter | Qt::AlignLeft, m_sub);
        }
    }

    void enterEvent(QEnterEvent *) override { m_hovered = true; update(); }
    void leaveEvent(QEvent *) override { m_hovered = false; update(); }

private:
    IconKind m_kind;
    QString m_title;
    QString m_sub;
    bool m_dark = false;
    bool m_hovered = false;
    QColor m_accent = QColor("#8B5CF6");
};

// ============================================================================
//  SceneThemeSwatch — Compact Theme Card with Dual Palette Dots
// ============================================================================
class SceneThemeSwatch : public QPushButton {
public:
    SceneThemeSwatch(const QString &name, const QColor &dot1, const QColor &dot2, QWidget *parent = nullptr)
        : QPushButton(parent), m_name(name), m_dot1(dot1), m_dot2(dot2)
    {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(50);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setDarkTheme(bool dark, const QColor &accent)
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

        QRectF r = rect().adjusted(0.8, 0.8, -0.8, -0.8);
        const bool active = isChecked();

        QColor bg;
        QPen borderPen = Qt::NoPen;
        if (active) {
            bg = QColor(m_accent.red(), m_accent.green(), m_accent.blue(), m_dark ? 44 : 26);
            borderPen = QPen(QColor(m_accent.red(), m_accent.green(), m_accent.blue(), m_dark ? 155 : 125), 1.3);
        } else if (m_hovered) {
            bg = m_dark ? QColor(255, 255, 255, 24) : QColor(15, 23, 42, 18);
        } else {
            bg = m_dark ? QColor(255, 255, 255, 14) : QColor(15, 23, 42, 10);
        }

        p.setPen(borderPen);
        p.setBrush(bg);
        p.drawRoundedRect(r, 11.0, 11.0);

        // Two crisp palette dots centered near top
        const double cx = width() * 0.5;
        const double dy = 15.0;
        const double dr = 5.5;
        p.setPen(QPen(m_dark ? QColor(255, 255, 255, 70) : QColor(15, 23, 42, 42), 0.9));
        p.setBrush(m_dot1);
        p.drawEllipse(QPointF(cx - 5.2, dy), dr, dr);
        p.setBrush(m_dot2);
        p.drawEllipse(QPointF(cx + 5.2, dy), dr, dr);

        // Theme name below
        QFont f("Inter");
        f.setPixelSize(10);
        f.setWeight(active ? QFont::Bold : QFont::DemiBold);
        p.setFont(f);
        p.setPen(active ? (m_dark ? QColor("#FFFFFF") : m_accent.darker(115))
                        : (m_dark ? QColor("#CBD5E1") : QColor("#334155")));
        p.drawText(QRectF(4, 25, width() - 8, 20), Qt::AlignCenter, m_name);
    }

    void enterEvent(QEnterEvent *) override { m_hovered = true; update(); }
    void leaveEvent(QEvent *) override { m_hovered = false; update(); }

private:
    QString m_name;
    QColor m_dot1;
    QColor m_dot2;
    bool m_dark = false;
    bool m_hovered = false;
    QColor m_accent = QColor("#8B5CF6");
};

// ============================================================================
//  FadeScrollArea — QScrollArea with Soft Bottom Fade-Out when Scrollable
// ============================================================================
class FadeScrollArea : public QScrollArea {
public:
    explicit FadeScrollArea(QWidget *parent = nullptr) : QScrollArea(parent)
    {
        m_fadeOverlay = new FadeOverlay(this);
        m_fadeOverlay->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        m_fadeOverlay->raise();

        connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this]() { updateFadeVisibility(); });
        connect(verticalScrollBar(), &QScrollBar::rangeChanged, this, [this]() { updateFadeVisibility(); });
    }

    void setFadeColor(const QColor &c)
    {
        m_fadeOverlay->setFadeColor(c);
        updateFadeVisibility();
    }

protected:
    void resizeEvent(QResizeEvent *e) override
    {
        QScrollArea::resizeEvent(e);
        if (m_fadeOverlay) {
            const int fh = 26;
            m_fadeOverlay->setGeometry(0, height() - fh, width() - 10, fh);
            m_fadeOverlay->raise();
            updateFadeVisibility();
        }
    }

private:
    class FadeOverlay : public QWidget {
    public:
        explicit FadeOverlay(QWidget *parent = nullptr) : QWidget(parent)
        {
            setAttribute(Qt::WA_NoSystemBackground, true);
        }
        void setFadeColor(const QColor &c) { m_color = c; update(); }
    protected:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            QLinearGradient g(0, 0, 0, height());
            QColor top = m_color; top.setAlpha(0);
            QColor bot = m_color; bot.setAlpha(235);
            g.setColorAt(0.0, top);
            g.setColorAt(1.0, bot);
            p.fillRect(rect(), g);
        }
    private:
        QColor m_color = QColor("#F3F5F9");
    };

    FadeOverlay *m_fadeOverlay = nullptr;

    void updateFadeVisibility()
    {
        if (!m_fadeOverlay) return;
        auto *sb = verticalScrollBar();
        bool showFade = sb && (sb->maximum() > 4) && (sb->value() < sb->maximum() - 4);
        m_fadeOverlay->setVisible(showFade);
    }
};

// ============================================================================
//  UbiqueComboChevronStyle — Draws a Crisp Apple-Style Vector Chevron (⌄)
// ============================================================================
class UbiqueComboChevronStyle : public QProxyStyle {
public:
    explicit UbiqueComboChevronStyle(bool dark = false) : QProxyStyle(), m_dark(dark) {}
    void setDark(bool dark) { m_dark = dark; }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (element == PE_IndicatorArrowDown && option) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            QColor col = m_dark ? QColor("#94A3B8") : QColor("#475569");
            if (!(option->state & QStyle::State_Enabled)) col.setAlpha(100);
            painter->setPen(QPen(col, 1.55, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            QPointF c = option->rect.center();
            QPainterPath chev;
            chev.moveTo(c.x() - 4.0, c.y() - 1.8);
            chev.lineTo(c.x(),       c.y() + 2.2);
            chev.lineTo(c.x() + 4.0, c.y() - 1.8);
            painter->drawPath(chev);
            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

private:
    bool m_dark = false;
};
