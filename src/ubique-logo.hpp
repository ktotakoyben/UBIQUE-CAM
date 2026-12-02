#pragma once
#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QWidget>

// ============================================================================
//  UBIQUE Brand Mark — Variant 01 (Eclipse Left + Optics Gestalt Cranium)
//  100% Original Vector QPainterPath (crisp at any DPI, Light & Dark adaptive)
// ============================================================================
class UbiqueLogoWidget : public QWidget {
public:
    explicit UbiqueLogoWidget(int sizePx = 32, bool dark = true, QWidget *parent = nullptr)
        : QWidget(parent), m_dark(dark)
    {
        setFixedSize(sizePx, sizePx);
        setAttribute(Qt::WA_TranslucentBackground, true);
    }

    void setDarkTheme(bool dark)
    {
        if (m_dark != dark) {
            m_dark = dark;
            update();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal s = (qreal)std::min(width(), height()) / 128.0;
        p.save();
        p.translate((width() - 128.0 * s) * 0.5, (height() - 128.0 * s) * 0.5);
        p.scale(s, s);

        const QColor fg = m_dark ? QColor("#FFFFFF") : QColor("#0B0E14");
        p.setPen(Qt::NoPen);
        p.setBrush(fg);

        // 1. Right-rear crescent shadow + sculpted maxilla underline
        QPainterPath crescent;
        crescent.moveTo(62, 20);
        crescent.cubicTo(91, 18, 112, 39, 111, 66);
        crescent.cubicTo(110, 88, 94, 103, 73, 103);
        crescent.cubicTo(68, 103, 63, 102, 58, 100);
        crescent.cubicTo(54, 103, 48, 104, 42, 103);
        crescent.cubicTo(37, 102, 35, 100, 34, 95);
        crescent.lineTo(34, 89);
        crescent.cubicTo(36, 94, 39, 97, 44, 97);
        crescent.cubicTo(49, 97, 53, 96, 56, 93);
        crescent.cubicTo(60, 88, 61, 81, 66, 78);
        crescent.cubicTo(76, 74, 83, 66, 84, 55);
        crescent.cubicTo(85, 41, 77, 28, 62, 20);
        crescent.closeSubpath();
        p.drawPath(crescent);

        // 2. Far-left cheekbone hook
        QPainterPath cheek;
        cheek.moveTo(21, 76);
        cheek.cubicTo(22, 83, 27, 88, 34, 89);
        cheek.cubicTo(29, 85, 26, 81, 21, 76);
        cheek.closeSubpath();
        p.drawPath(cheek);

        // 3. Left (far) eye socket with optical glint cutout (OddEvenFill)
        QPainterPath leftEye;
        leftEye.setFillRule(Qt::OddEvenFill);
        leftEye.moveTo(33, 56);
        leftEye.cubicTo(39, 55, 44, 60, 44, 68);
        leftEye.cubicTo(44, 75, 39, 80, 33, 79);
        leftEye.cubicTo(27, 78, 24, 72, 25, 65);
        leftEye.cubicTo(25, 59, 28, 56, 33, 56);
        leftEye.closeSubpath();
        leftEye.addEllipse(QPointF(35.0, 64.0), 2.3, 2.3);
        p.drawPath(leftEye);

        // 4. Right (near) eye socket with optical glint cutout (OddEvenFill)
        QPainterPath rightEye;
        rightEye.setFillRule(Qt::OddEvenFill);
        rightEye.moveTo(59, 56);
        rightEye.cubicTo(67, 56, 72, 62, 72, 70);
        rightEye.cubicTo(72, 79, 65, 84, 57, 83);
        rightEye.cubicTo(49, 82, 46, 75, 47, 67);
        rightEye.cubicTo(48, 60, 53, 56, 59, 56);
        rightEye.closeSubpath();
        rightEye.addEllipse(QPointF(58.0, 65.0), 3.0, 3.0);
        p.drawPath(rightEye);

        // 5. Crisp geometric nasal cavity
        QPainterPath nose;
        nose.moveTo(44, 77);
        nose.lineTo(38, 89);
        nose.cubicTo(40, 90, 43, 89, 44.5, 87.5);
        nose.cubicTo(46, 89, 49, 90, 50.5, 88.5);
        nose.closeSubpath();
        p.drawPath(nose);

        p.restore();
    }

private:
    bool m_dark = true;
};
