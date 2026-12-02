#pragma once
#include "ubique-common.h"

#include <QColor>
#include <QFont>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <complex>
#include <functional>

// ============================================================================
//  FabFilter Pro-Q3 Inspired Interactive 6-Band Parametric EQ + Live RTA
// ============================================================================
class ProEqWidget : public QWidget {
public:
    using BandCallback = std::function<void(int bandIdx, const ubique_eq_band_cfg &cfg)>;

    explicit ProEqWidget(BandCallback onBandChanged, QWidget *parent = nullptr)
        : QWidget(parent), m_onChanged(std::move(onBandChanged))
    {
        setMinimumHeight(210);
        setFixedHeight(224);
        setMouseTracking(true);
        setCursor(Qt::CrossCursor);

        std::fill(std::begin(m_rta), std::end(m_rta), 0.0f);
        const int types[UBIQUE_EQ_BANDS] = {
            EQ_BAND_HPF, EQ_BAND_LOWSHELF, EQ_BAND_BELL, EQ_BAND_BELL, EQ_BAND_BELL, EQ_BAND_HIGHSHELF
        };
        const float freqs[UBIQUE_EQ_BANDS] = {85.0f, 130.0f, 340.0f, 1200.0f, 3400.0f, 10500.0f};
        const float gains[UBIQUE_EQ_BANDS] = {0.0f, 2.5f, -2.5f, 0.0f, 2.5f, 2.5f};
        const float qs[UBIQUE_EQ_BANDS] = {0.71f, 0.71f, 1.4f, 1.2f, 1.1f, 0.71f};
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            m_bands[i] = {types[i], i != 3, freqs[i], gains[i], qs[i]};
        }
    }

    void setDarkTheme(bool dark)
    {
        if (m_dark != dark) {
            m_dark = dark;
            update();
        }
    }

    void setBands(const ubique_eq_band_cfg bands[UBIQUE_EQ_BANDS])
    {
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) m_bands[i] = bands[i];
        update();
    }

    void setRta(const float bins[UBIQUE_VOICE_RTA_BINS])
    {
        for (int i = 0; i < UBIQUE_VOICE_RTA_BINS; i++) m_rta[i] = bins[i];
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF box = rect().adjusted(1, 1, -1, -1);
        const double padL = 34.0, padR = 12.0, padT = 14.0, padB = 22.0;
        const QRectF plot(box.left() + padL, box.top() + padT,
                          std::max(40.0, box.width() - padL - padR),
                          std::max(40.0, box.height() - padT - padB));

        // Background card
        p.setPen(QPen(m_dark ? QColor("#2A303E") : QColor("#E2E7F0"), 1.0));
        p.setBrush(m_dark ? QColor("#11131A") : QColor("#F7F9FC"));
        p.drawRoundedRect(box, 14, 14);

        // Logarithmic frequency gridlines
        const double gridFreqs[] = {30, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 18000};
        const char *gridLabels[] = {"30", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "18k"};
        p.setFont(QFont("Cascadia Mono", 7));
        for (int i = 0; i < 10; i++) {
            double x = freqToX(gridFreqs[i], plot);
            p.setPen(QPen(m_dark ? QColor(255, 255, 255, 18) : QColor(17, 19, 24, 18), 1.0));
            p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            p.setPen(m_dark ? QColor("#707A8C") : QColor("#8A93A2"));
            p.drawText(QRectF(x - 18, plot.bottom() + 3, 36, 15), Qt::AlignCenter, gridLabels[i]);
        }

        // dB gridlines (-18 .. +18)
        const double gridDbs[] = {-12, -6, 0, 6, 12};
        for (double db : gridDbs) {
            double y = dbToY(db, plot);
            bool isZero = (std::fabs(db) < 0.01);
            p.setPen(QPen(isZero ? (m_dark ? QColor(255, 255, 255, 55) : QColor(17, 19, 24, 48))
                                 : (m_dark ? QColor(255, 255, 255, 16) : QColor(17, 19, 24, 16)),
                          isZero ? 1.2 : 1.0));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            p.setPen(m_dark ? QColor("#707A8C") : QColor("#8A93A2"));
            QString lbl = (db > 0) ? QString("+%1").arg((int)db) : QString::number((int)db);
            p.drawText(QRectF(box.left() + 3, y - 7, padL - 7, 14), Qt::AlignRight | Qt::AlignVCenter, lbl);
        }

        p.save();
        p.setClipRect(plot);

        // 1. Live RTA background spectrum polygon (Pro-Q3 translucent fill)
        QPainterPath rtaPath;
        rtaPath.moveTo(plot.left(), plot.bottom());
        for (int i = 0; i < UBIQUE_VOICE_RTA_BINS; i++) {
            double t = (double)i / (double)(UBIQUE_VOICE_RTA_BINS - 1);
            double x = plot.left() + t * plot.width();
            double h = std::clamp((double)m_rta[i], 0.0, 1.0) * plot.height() * 0.92;
            rtaPath.lineTo(x, plot.bottom() - h);
        }
        rtaPath.lineTo(plot.right(), plot.bottom());
        rtaPath.closeSubpath();

        QLinearGradient rtaGrad(plot.left(), plot.top(), plot.left(), plot.bottom());
        if (m_dark) {
            rtaGrad.setColorAt(0.0, QColor(125, 145, 178, 95));
            rtaGrad.setColorAt(1.0, QColor(125, 145, 178, 12));
        } else {
            rtaGrad.setColorAt(0.0, QColor(125, 145, 178, 105));
            rtaGrad.setColorAt(1.0, QColor(125, 145, 178, 18));
        }
        p.setPen(QPen(QColor(125, 145, 178, 115), 1.0));
        p.setBrush(rtaGrad);
        p.drawPath(rtaPath);

        // 2. Analytical summed EQ response curve
        const int samples = 180;
        const double zeroY = dbToY(0.0, plot);
        QPainterPath curvePath;
        QPainterPath fillPath;
        fillPath.moveTo(plot.left(), zeroY);

        for (int s = 0; s <= samples; s++) {
            double t = (double)s / (double)samples;
            double freq = 20.0 * std::pow(20000.0 / 20.0, t);
            double totalDb = evalTotalResponseDb(freq);
            double x = plot.left() + t * plot.width();
            double y = dbToY(std::clamp(totalDb, -24.0, 24.0), plot);
            if (s == 0) curvePath.moveTo(x, y);
            else curvePath.lineTo(x, y);
            fillPath.lineTo(x, y);
        }
        fillPath.lineTo(plot.right(), zeroY);
        fillPath.closeSubpath();

        QLinearGradient curveFill(plot.left(), plot.top(), plot.left(), plot.bottom());
        curveFill.setColorAt(0.0, QColor(236, 91, 42, 78));
        curveFill.setColorAt(0.5, QColor(236, 91, 42, 22));
        curveFill.setColorAt(1.0, QColor(236, 91, 42, 65));
        p.setPen(Qt::NoPen);
        p.setBrush(curveFill);
        p.drawPath(fillPath);

        // Glow stroke + crisp Pro-Q3 coral curve
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(236, 91, 42, 65), 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(curvePath);
        p.setPen(QPen(QColor("#EC5B2A"), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(curvePath);

        p.restore();

        // 3. Interactive draggable band nodes (1..6)
        const QColor nodeColors[UBIQUE_EQ_BANDS] = {
            QColor("#60A5FA"), QColor("#F59E0B"), QColor("#EC5B2A"),
            QColor("#A78BFA"), QColor("#34D399"), QColor("#F472B6")
        };

        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            QPointF pt = bandPos(i, plot);
            bool active = (i == m_dragBand || i == m_hoverBand);
            bool en = m_bands[i].enabled;
            QColor nc = en ? nodeColors[i] : (m_dark ? QColor("#4B5563") : QColor("#CBD5E1"));

            if (active && en) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(nc.red(), nc.green(), nc.blue(), 65));
                p.drawEllipse(pt, 14.0, 14.0);
            }

            p.setPen(QPen(m_dark ? QColor("#11131A") : QColor("#FFFFFF"), 2.0));
            p.setBrush(nc);
            p.drawEllipse(pt, active ? 9.5 : 8.0, active ? 9.5 : 8.0);

            p.setPen(QColor("#111318"));
            p.setFont(QFont("Cascadia Mono", 7, QFont::Bold));
            p.drawText(QRectF(pt.x() - 8, pt.y() - 8, 16, 16), Qt::AlignCenter, QString::number(i + 1));
        }

        // 4. Floating Pro-Q3 readout pill for hovered/dragged band
        int idx = (m_dragBand >= 0) ? m_dragBand : m_hoverBand;
        if (idx >= 0 && idx < UBIQUE_EQ_BANDS) {
            const auto &b = m_bands[idx];
            QString fStr = (b.freq >= 1000.0f)
                ? QString("%1 kHz").arg(b.freq / 1000.0f, 0, 'f', 2)
                : QString("%1 Hz").arg((int)std::round(b.freq));
            QString info;
            if (b.type == EQ_BAND_HPF) {
                info = QString("#%1 HPF • %2 • Q %3%4")
                           .arg(idx + 1).arg(fStr).arg(b.q, 0, 'f', 2)
                           .arg(b.enabled ? "" : " (OFF)");
            } else {
                info = QString("#%1 • %2 • %3%4 dB • Q %5%6")
                           .arg(idx + 1).arg(fStr)
                           .arg(b.gain_db >= 0 ? "+" : "").arg(b.gain_db, 0, 'f', 1)
                           .arg(b.q, 0, 'f', 2)
                           .arg(b.enabled ? "" : " (OFF)");
            }
            QRectF pill(plot.right() - 216, plot.top() + 4, 212, 22);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(17, 19, 24, 225));
            p.drawRoundedRect(pill, 8, 8);
            p.setPen(QColor("#FFFFFF"));
            p.setFont(QFont("Cascadia Mono", 8, QFont::Bold));
            p.drawText(pill, Qt::AlignCenter, info);
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        QRectF plot = plotRect();
        int hit = hitTestBand(e->position(), plot);
        if (e->button() == Qt::LeftButton && hit >= 0) {
            m_dragBand = hit;
            m_hoverBand = hit;
            update();
        } else if (e->button() == Qt::RightButton && hit >= 0) {
            m_bands[hit].enabled = !m_bands[hit].enabled;
            if (m_onChanged) m_onChanged(hit, m_bands[hit]);
            update();
        }
    }

    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        if (e->button() != Qt::LeftButton) {
            mousePressEvent(e);
            return;
        }
        QRectF plot = plotRect();
        int hit = hitTestBand(e->position(), plot);
        if (hit >= 0) {
            m_bands[hit].gain_db = 0.0f;
            m_bands[hit].q = (m_bands[hit].type == EQ_BAND_BELL) ? 1.2f : 0.71f;
            m_bands[hit].enabled = true;
            if (m_onChanged) m_onChanged(hit, m_bands[hit]);
            update();
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        QRectF plot = plotRect();
        if (m_dragBand >= 0) {
            auto &b = m_bands[m_dragBand];
            b.enabled = true;
            double fMin = (b.type == EQ_BAND_HPF) ? 20.0 : 30.0;
            double fMax = (b.type == EQ_BAND_HPF) ? 450.0 : 18000.0;
            b.freq = (float)std::clamp(xToFreq(e->position().x(), plot), fMin, fMax);
            if (b.type != EQ_BAND_HPF) {
                b.gain_db = (float)std::clamp(yToDb(e->position().y(), plot), -18.0, 18.0);
            }
            if (m_onChanged) m_onChanged(m_dragBand, b);
            update();
        } else {
            int hit = hitTestBand(e->position(), plot);
            if (hit != m_hoverBand) {
                m_hoverBand = hit;
                setCursor(hit >= 0 ? Qt::OpenHandCursor : Qt::CrossCursor);
                update();
            }
        }
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton && m_dragBand >= 0) {
            m_dragBand = -1;
            update();
        }
    }

    void wheelEvent(QWheelEvent *e) override
    {
        int idx = (m_dragBand >= 0) ? m_dragBand : m_hoverBand;
        if (idx >= 0) {
            auto &b = m_bands[idx];
            float step = (e->angleDelta().y() > 0) ? 0.15f : -0.15f;
            float maxQ = (b.type == EQ_BAND_BELL) ? 6.0f : 2.0f;
            b.q = std::clamp(b.q + step, 0.4f, maxQ);
            if (m_onChanged) m_onChanged(idx, b);
            update();
            e->accept();
        }
    }

private:
    bool m_dark = false;
    int m_hoverBand = -1;
    int m_dragBand = -1;
    ubique_eq_band_cfg m_bands[UBIQUE_EQ_BANDS];
    float m_rta[UBIQUE_VOICE_RTA_BINS];
    BandCallback m_onChanged;

    QRectF plotRect() const
    {
        QRectF box = rect().adjusted(1, 1, -1, -1);
        return QRectF(box.left() + 34.0, box.top() + 14.0,
                      std::max(40.0, box.width() - 46.0),
                      std::max(40.0, box.height() - 36.0));
    }

    static double freqToX(double f, const QRectF &plot)
    {
        double t = std::log(std::clamp(f, 20.0, 20000.0) / 20.0) / std::log(20000.0 / 20.0);
        return plot.left() + t * plot.width();
    }

    static double xToFreq(double x, const QRectF &plot)
    {
        double t = std::clamp((x - plot.left()) / plot.width(), 0.0, 1.0);
        return 20.0 * std::pow(20000.0 / 20.0, t);
    }

    static double dbToY(double db, const QRectF &plot)
    {
        double t = (18.0 - db) / 36.0;
        return plot.top() + t * plot.height();
    }

    static double yToDb(double y, const QRectF &plot)
    {
        double t = std::clamp((y - plot.top()) / plot.height(), 0.0, 1.0);
        return 18.0 - t * 36.0;
    }

    QPointF bandPos(int i, const QRectF &plot) const
    {
        double x = freqToX(m_bands[i].freq, plot);
        double y = (m_bands[i].type == EQ_BAND_HPF) ? dbToY(0.0, plot) : dbToY(m_bands[i].gain_db, plot);
        return QPointF(x, y);
    }

    int hitTestBand(const QPointF &pos, const QRectF &plot) const
    {
        int best = -1;
        double bestDist = 16.0;
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            double d = std::hypot(pos.x() - bandPos(i, plot).x(), pos.y() - bandPos(i, plot).y());
            if (d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
        return best;
    }

    static double biquadMagDb(double b0, double b1, double b2, double a1, double a2, double w)
    {
        std::complex<double> z1 = std::polar(1.0, -w);
        std::complex<double> z2 = std::polar(1.0, -2.0 * w);
        std::complex<double> num = b0 + b1 * z1 + b2 * z2;
        std::complex<double> den = 1.0 + a1 * z1 + a2 * z2;
        double mag = std::abs(num / den);
        return 20.0 * std::log10(std::max(mag, 1e-5));
    }

    double evalTotalResponseDb(double freq) const
    {
        const double sr = 48000.0;
        const double pi = 3.14159265358979323846;
        double w = 2.0 * pi * freq / sr;
        double sumDb = 0.0;

        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            const auto &b = m_bands[i];
            if (!b.enabled) continue;
            double f0 = std::clamp((double)b.freq, 18.0, sr * 0.45);
            double q = std::clamp((double)b.q, 0.35, 6.0);
            double w0 = 2.0 * pi * f0 / sr;
            double cw = std::cos(w0), sw = std::sin(w0);
            double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

            if (b.type == EQ_BAND_HPF) {
                double alpha = sw / (2.0 * q);
                double a0 = 1.0 + alpha;
                b0 = ((1.0 + cw) * 0.5) / a0;
                b1 = (-(1.0 + cw)) / a0;
                b2 = ((1.0 + cw) * 0.5) / a0;
                a1 = (-2.0 * cw) / a0;
                a2 = (1.0 - alpha) / a0;
            } else if (std::fabs(b.gain_db) >= 0.05f) {
                double A = std::pow(10.0, b.gain_db / 40.0);
                double alpha = sw / (2.0 * q);
                if (b.type == EQ_BAND_BELL) {
                    double a0 = 1.0 + alpha / A;
                    b0 = (1.0 + alpha * A) / a0;
                    b1 = (-2.0 * cw) / a0;
                    b2 = (1.0 - alpha * A) / a0;
                    a1 = (-2.0 * cw) / a0;
                    a2 = (1.0 - alpha / A) / a0;
                } else if (b.type == EQ_BAND_LOWSHELF) {
                    double tsa = 2.0 * std::sqrt(A) * alpha;
                    double a0 = (A + 1.0) + (A - 1.0) * cw + tsa;
                    b0 = (A * ((A + 1.0) - (A - 1.0) * cw + tsa)) / a0;
                    b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cw)) / a0;
                    b2 = (A * ((A + 1.0) - (A - 1.0) * cw - tsa)) / a0;
                    a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cw)) / a0;
                    a2 = ((A + 1.0) + (A - 1.0) * cw - tsa) / a0;
                } else {
                    double tsa = 2.0 * std::sqrt(A) * alpha;
                    double a0 = (A + 1.0) - (A - 1.0) * cw + tsa;
                    b0 = (A * ((A + 1.0) + (A - 1.0) * cw + tsa)) / a0;
                    b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cw)) / a0;
                    b2 = (A * ((A + 1.0) + (A - 1.0) * cw - tsa)) / a0;
                    a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cw)) / a0;
                    a2 = ((A + 1.0) - (A - 1.0) * cw - tsa) / a0;
                }
            }
            sumDb += biquadMagDb(b0, b1, b2, a1, a2, w);
        }
        return sumDb;
    }
};
