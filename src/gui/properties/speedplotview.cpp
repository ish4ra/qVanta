/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
 * Copyright (C) 2021 Prince Gupta <guptaprince8832@gmail.com>
 * Copyright (C) 2015 Anton Lashkov <lenton_91@mail.ru>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "speedplotview.h"

#include <algorithm>
#include <cmath>

#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include "base/bittorrent/session.h"
#include "base/global.h"
#include "base/unicodestrings.h"
#include "base/utils/misc.h"
#include "gui/theme/qvantathemeengine.h"
#include "gui/uithememanager.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    // table of supposed nice steps for grid marks to get nice looking quarters of scale
    const qreal roundingTable[] = {1.2, 1.6, 2, 2.4, 2.8, 3.2, 4, 6, 8};

    struct SplitValue
    {
        qreal arg = 0;
        Utils::Misc::SizeUnit unit {};
        qlonglong sizeInBytes() const
        {
            return Utils::Misc::sizeInBytes(arg, unit);
        }
    };

    SplitValue getRoundedYScale(qreal value)
    {
        using Utils::Misc::SizeUnit;

        if (value == 0.0) return {0, SizeUnit::Byte};
        if (value <= 12.0) return {12, SizeUnit::Byte};

        SizeUnit calculatedUnit = SizeUnit::Byte;
        while (value > 1024)
        {
            value /= 1024;
            calculatedUnit = static_cast<SizeUnit>(static_cast<int>(calculatedUnit) + 1);
        }

        if (value > 100)
        {
            const qreal roundedValue {std::ceil(value / 40) * 40};
            return {roundedValue, calculatedUnit};
        }

        if (value > 10)
        {
            const qreal roundedValue {std::ceil(value / 4) * 4};
            return {roundedValue, calculatedUnit};
        }

        for (const auto &roundedValue : roundingTable)
        {
            if (value <= roundedValue)
                return {roundedValue, calculatedUnit};
        }
        return {10.0, calculatedUnit};
    }

    QString formatLabel(const qreal argValue, const Utils::Misc::SizeUnit unit)
    {
        const int precision = (argValue < 10) ? friendlyUnitPrecision(unit) : 0;
        return QLocale::system().toString(argValue, 'f', precision)
               + QChar::Nbsp + unitString(unit, true);
    }

    QString formatRelativeDuration(const milliseconds duration)
    {
        const qint64 totalSecs = std::max<qint64>(0, duration.count() / 1000);
        if (totalSecs == 0)
            return SpeedPlotView::tr("Now");
        if (totalSecs < 60)
            return u"-%1s"_s.arg(totalSecs);
        if (totalSecs < 3600)
        {
            const qint64 mins = totalSecs / 60;
            const qint64 secs = totalSecs % 60;
            return (secs > 0) ? u"-%1m %2s"_s.arg(mins).arg(secs) : u"-%1m"_s.arg(mins);
        }

        const qint64 hrs = totalSecs / 3600;
        const qint64 mins = (totalSecs % 3600) / 60;
        return (mins > 0) ? u"-%1h %2m"_s.arg(hrs).arg(mins) : u"-%1h"_s.arg(hrs);
    }

    // Builds a monotone-clamped cubic Bezier path (Fritsch-Carlson) so curves remain smooth
    // without ever overshooting below the chart baseline or above the top ceiling.
    QPainterPath buildSmoothCurvePath(const QList<QPointF> &points, const qreal minY, const qreal maxY)
    {
        QPainterPath path;
        if (points.isEmpty())
            return path;

        path.moveTo(points.first());
        const qsizetype count = points.size();
        if (count == 1)
            return path;
        if (count == 2)
        {
            path.lineTo(points.last());
            return path;
        }

        QList<qreal> dx(count - 1);
        QList<qreal> slopes(count - 1);
        for (qsizetype i = 0; i < (count - 1); ++i)
        {
            dx[i] = points[i + 1].x() - points[i].x();
            const qreal dy = points[i + 1].y() - points[i].y();
            slopes[i] = (std::abs(dx[i]) > 1e-6) ? (dy / dx[i]) : 0.0;
        }

        QList<qreal> tangents(count, 0.0);
        tangents[0] = slopes[0];
        tangents[count - 1] = slopes[count - 2];

        for (qsizetype i = 1; i < (count - 1); ++i)
        {
            if ((slopes[i - 1] * slopes[i]) <= 0.0)
            {
                tangents[i] = 0.0;
            }
            else
            {
                const qreal w1 = (2.0 * dx[i]) + dx[i - 1];
                const qreal w2 = dx[i] + (2.0 * dx[i - 1]);
                tangents[i] = (w1 + w2) / ((w1 / slopes[i - 1]) + (w2 / slopes[i]));
            }
        }

        for (qsizetype i = 0; i < (count - 1); ++i)
        {
            const qreal step = dx[i] / 3.0;
            const QPointF p0 = points[i];
            const QPointF p1 = points[i + 1];
            const qreal c1y = std::clamp(p0.y() + (tangents[i] * step), minY, maxY);
            const qreal c2y = std::clamp(p1.y() - (tangents[i + 1] * step), minY, maxY);
            path.cubicTo(QPointF(p0.x() + step, c1y), QPointF(p1.x() - step, c2y), p1);
        }

        return path;
    }

    QPen makeStyledPen(const QColor &color, const qreal width, const Qt::PenStyle style)
    {
        QPen pen(color);
        pen.setWidthF(width);
        pen.setStyle(style);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        return pen;
    }
}

SpeedPlotView::Averager::Averager(const milliseconds duration, const milliseconds resolution)
    : m_resolution {resolution}
    , m_maxDuration {duration}
    , m_sink {static_cast<DataCircularBuffer::size_type>(duration / resolution)}
{
    m_lastSampleTime.start();
}

bool SpeedPlotView::Averager::push(const SampleData &sampleData)
{
    ++m_counter;
    for (int id = UP; id < NB_GRAPHS; ++id)
        m_accumulator[id] += sampleData[id];

    const int64_t refreshMs = BitTorrent::Session::instance()
        ? BitTorrent::Session::instance()->refreshInterval()
        : 1000;
    const milliseconds updateInterval {static_cast<int64_t>(refreshMs * 1.25)};
    const milliseconds maxElapsed {std::max(updateInterval, m_resolution)};
    const milliseconds elapsed {std::min(milliseconds {m_lastSampleTime.elapsed()}, maxElapsed)};
    if (elapsed < m_resolution)
        return false;

    for (int id = UP; id < NB_GRAPHS; ++id)
        m_accumulator[id] /= m_counter;

    pushDirect(elapsed, m_accumulator);

    m_accumulator = {};
    m_counter = 0;
    m_lastSampleTime.restart();
    return true;
}

void SpeedPlotView::Averager::pushDirect(const milliseconds elapsed, const SampleData &sampleData)
{
    m_currentDuration += elapsed;

    if (m_currentDuration > m_maxDuration)
    {
        while (!m_sink.empty()
               && ((m_currentDuration - m_sink.front().duration) >= m_maxDuration))
        {
            m_currentDuration -= m_sink.front().duration;
            m_sink.pop_front();
        }
    }

    if (m_sink.size() == m_sink.capacity())
    {
        m_currentDuration -= m_sink.front().duration;
        m_sink.pop_front();
    }

    m_sink.push_back({elapsed, sampleData});
}

const SpeedPlotView::DataCircularBuffer &SpeedPlotView::Averager::data() const
{
    return m_sink;
}

SpeedPlotView::SpeedPlotView(QWidget *parent)
    : QGraphicsView {parent}
{
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMouseTracking(true);
    if (viewport())
        viewport()->setMouseTracking(true);

    m_properties[UP] = GraphProperties(tr("Total Upload"), QPen());
    m_properties[DOWN] = GraphProperties(tr("Total Download"), QPen());
    m_properties[PAYLOAD_UP] = GraphProperties(tr("Payload Upload"), QPen());
    m_properties[PAYLOAD_DOWN] = GraphProperties(tr("Payload Download"), QPen());
    m_properties[OVERHEAD_UP] = GraphProperties(tr("Overhead Upload"), QPen());
    m_properties[OVERHEAD_DOWN] = GraphProperties(tr("Overhead Download"), QPen());
    m_properties[DHT_UP] = GraphProperties(tr("DHT Upload"), QPen());
    m_properties[DHT_DOWN] = GraphProperties(tr("DHT Download"), QPen());
    m_properties[TRACKER_UP] = GraphProperties(tr("Tracker Upload"), QPen());
    m_properties[TRACKER_DOWN] = GraphProperties(tr("Tracker Download"), QPen());

    applyThemeColors();

    if (const auto *themeManager = UIThemeManager::instance())
        connect(themeManager, &UIThemeManager::themeChanged, this, &SpeedPlotView::applyThemeColors);
}

void SpeedPlotView::applyThemeColors()
{
    QColor downColor(66, 194, 115);
    QColor upColor(59, 155, 255);

    if (const auto *engine = QVantaThemeEngine::instance(); engine && engine->isBuiltInThemeActive())
    {
        const QVantaTheme::Preset &preset = engine->activePreset();
        downColor = preset.statusDownloading;
        upColor = (preset.statusSeeding != preset.statusDownloading) ? preset.statusSeeding : preset.accent;
    }

    const QColor secondaryDown = downColor.lighter(112);
    const QColor secondaryUp = upColor.lighter(112);

    m_properties[UP].pen = makeStyledPen(upColor, 2.0, Qt::SolidLine);
    m_properties[DOWN].pen = makeStyledPen(downColor, 2.0, Qt::SolidLine);

    m_properties[PAYLOAD_UP].pen = makeStyledPen(secondaryUp, 1.5, Qt::DashLine);
    m_properties[PAYLOAD_DOWN].pen = makeStyledPen(secondaryDown, 1.5, Qt::DashLine);

    m_properties[OVERHEAD_UP].pen = makeStyledPen(upColor, 1.35, Qt::DashDotLine);
    m_properties[OVERHEAD_DOWN].pen = makeStyledPen(downColor, 1.35, Qt::DashDotLine);

    m_properties[DHT_UP].pen = makeStyledPen(upColor, 1.25, Qt::DashDotDotLine);
    m_properties[DHT_DOWN].pen = makeStyledPen(downColor, 1.25, Qt::DashDotDotLine);

    m_properties[TRACKER_UP].pen = makeStyledPen(upColor, 1.25, Qt::DotLine);
    m_properties[TRACKER_DOWN].pen = makeStyledPen(downColor, 1.25, Qt::DotLine);

    if (viewport())
        viewport()->update();
}

void SpeedPlotView::setGraphEnable(GraphID id, bool enable)
{
    m_properties[id].enable = enable;
    if (viewport())
        viewport()->update();
}

void SpeedPlotView::pushPoint(const SpeedPlotView::SampleData &point)
{
    for (Averager *averager : {&m_averager5Min, &m_averager30Min
                                , &m_averager6Hour, &m_averager12Hour
                                , &m_averager24Hour})
    {
        if (averager->push(point))
        {
            if ((m_currentAverager == averager) && viewport())
                viewport()->update();
        }
    }
}

void SpeedPlotView::pushSampleDirect(const milliseconds duration, const SampleData &point)
{
    m_currentAverager->pushDirect(duration, point);
    if (viewport())
        viewport()->update();
}

void SpeedPlotView::setPeriod(const TimePeriod period)
{
    switch (period)
    {
    case SpeedPlotView::MIN1:
        m_currentMaxDuration = 1min;
        m_currentAverager = &m_averager5Min;
        break;
    case SpeedPlotView::MIN5:
        m_currentMaxDuration = 5min;
        m_currentAverager = &m_averager5Min;
        break;
    case SpeedPlotView::MIN30:
        m_currentMaxDuration = 30min;
        m_currentAverager = &m_averager30Min;
        break;
    case SpeedPlotView::HOUR3:
        m_currentMaxDuration = 3h;
        m_currentAverager = &m_averager6Hour;
        break;
    case SpeedPlotView::HOUR6:
        m_currentMaxDuration = 6h;
        m_currentAverager = &m_averager6Hour;
        break;
    case SpeedPlotView::HOUR12:
        m_currentMaxDuration = 12h;
        m_currentAverager = &m_averager12Hour;
        break;
    case SpeedPlotView::HOUR24:
        m_currentMaxDuration = 24h;
        m_currentAverager = &m_averager24Hour;
        break;
    }

    if (viewport())
        viewport()->update();
}

const SpeedPlotView::DataCircularBuffer &SpeedPlotView::currentData() const
{
    return m_currentAverager->data();
}

quint64 SpeedPlotView::maxYValue() const
{
    const DataCircularBuffer &queue = currentData();

    quint64 maxYValue = 0;
    for (int id = UP; id < NB_GRAPHS; ++id)
    {
        if (!m_properties[static_cast<GraphID>(id)].enable)
            continue;

        milliseconds duration {0};
        for (int i = static_cast<int>(queue.size()) - 1; i >= 0; --i)
        {
            maxYValue = std::max(maxYValue, queue[i].data[id]);
            duration += queue[i].duration;
            if (duration >= m_currentMaxDuration)
                break;
        }
    }

    return maxYValue;
}

void SpeedPlotView::mouseMoveEvent(QMouseEvent *event)
{
    if (event)
    {
        m_isHovered = true;
        m_hoverPos = event->position();
        if (viewport())
            viewport()->update();
    }
    QGraphicsView::mouseMoveEvent(event);
}

void SpeedPlotView::leaveEvent(QEvent *event)
{
    if (m_isHovered)
    {
        m_isHovered = false;
        if (viewport())
            viewport()->update();
    }
    QGraphicsView::leaveEvent(event);
}

void SpeedPlotView::paintEvent(QPaintEvent *)
{
    QPainter painter(viewport());
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    const QRectF fullRect = viewport()->rect();
    if ((fullRect.width() < 40.0) || (fullRect.height() < 40.0))
        return;

    const auto *engine = QVantaThemeEngine::instance();
    const bool builtInTheme = engine && engine->isBuiltInThemeActive();
    const bool isDark = builtInTheme
        ? engine->activePreset().isDark
        : (palette().color(QPalette::Base).lightness() < 128);

    const QColor bgColor = builtInTheme ? engine->activePreset().card : palette().color(QPalette::Base);
    const QColor surfaceColor = builtInTheme ? engine->activePreset().cardElevated : palette().color(QPalette::Window);
    const QColor borderColor = builtInTheme ? engine->activePreset().border : palette().color(QPalette::Mid);
    const QColor gridBaseColor = builtInTheme ? engine->activePreset().borderSubtle : palette().color(QPalette::Mid);
    const QColor textPrimary = builtInTheme ? engine->activePreset().textPrimary : palette().color(QPalette::Text);
    const QColor textMuted = builtInTheme ? engine->activePreset().textMuted : palette().color(QPalette::PlaceholderText);

    painter.fillRect(fullRect, bgColor);

    QFont axisFont = font();
    axisFont.setPointSizeF(std::max(8.0, axisFont.pointSizeF() - 1.0));
    painter.setFont(axisFont);
    const QFontMetricsF axisFm(axisFont);

    const SplitValue niceScale = getRoundedYScale(maxYValue());
    const QList<QString> speedLabels = {
        formatLabel(niceScale.arg, niceScale.unit),
        formatLabel(0.75 * niceScale.arg, niceScale.unit),
        formatLabel(0.50 * niceScale.arg, niceScale.unit),
        formatLabel(0.25 * niceScale.arg, niceScale.unit),
        formatLabel(0.0, niceScale.unit),
    };

    qreal yAxisWidth = 0.0;
    for (const QString &label : speedLabels)
        yAxisWidth = std::max(yAxisWidth, axisFm.horizontalAdvance(label));

    const qreal topPad = std::max(14.0, axisFm.height() + 4.0);
    const qreal bottomPad = axisFm.height() + 8.0;
    const qreal leftPad = yAxisWidth + 14.0;
    const qreal rightPad = 12.0;

    const QRectF plotRect(
        fullRect.left() + leftPad,
        fullRect.top() + topPad,
        std::max(10.0, fullRect.width() - leftPad - rightPad),
        std::max(10.0, fullRect.height() - topPad - bottomPad));

    // Horizontal grid lines + Y-axis labels
    QColor hGridColor = gridBaseColor;
    hGridColor.setAlpha(isDark ? 150 : 175);
    QPen hGridPen(hGridColor, 1.0, Qt::DashLine);
    hGridPen.setDashPattern({3.0, 4.0});

    QColor baselineColor = borderColor;
    baselineColor.setAlpha(isDark ? 190 : 210);

    for (int idx = 0; idx < speedLabels.size(); ++idx)
    {
        const qreal frac = static_cast<qreal>(idx) * 0.25;
        const qreal y = plotRect.top() + (frac * plotRect.height());

        painter.setPen((idx == 4) ? QPen(baselineColor, 1.0) : hGridPen);
        painter.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));

        painter.setPen(textMuted);
        const QRectF labelRect(fullRect.left() + 4.0, y - (axisFm.height() * 0.5), yAxisWidth + 4.0, axisFm.height());
        painter.drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter, speedLabels[idx]);
    }

    // Vertical time divisions + X-axis labels
    constexpr int TIME_AXIS_DIVISIONS = 6;
    QColor vGridColor = gridBaseColor;
    vGridColor.setAlpha(isDark ? 95 : 115);
    QPen vGridPen(vGridColor, 1.0, Qt::DotLine);

    for (int i = 0; i <= TIME_AXIS_DIVISIONS; ++i)
    {
        const qreal frac = static_cast<qreal>(i) / TIME_AXIS_DIVISIONS;
        const qreal x = plotRect.left() + (frac * plotRect.width());

        if ((i > 0) && (i < TIME_AXIS_DIVISIONS))
        {
            painter.setPen(vGridPen);
            painter.drawLine(QPointF(x, plotRect.top()), QPointF(x, plotRect.bottom()));
        }

        const milliseconds offset(static_cast<qint64>(std::llround((1.0 - frac) * m_currentMaxDuration.count())));
        const QString timeLabel = formatRelativeDuration(offset);
        const qreal tw = axisFm.horizontalAdvance(timeLabel);
        qreal lx = x - (tw * 0.5);
        lx = std::clamp(lx, plotRect.left(), plotRect.right() - tw);
        painter.setPen(textMuted);
        painter.drawText(QRectF(lx, plotRect.bottom() + 3.0, tw + 2.0, axisFm.height()), Qt::AlignCenter, timeLabel);
    }

    // Build floating-point series points (ordered left -> right for monotone spline & hover lookup)
    const DataCircularBuffer &queue = currentData();
    const milliseconds lastDuration {queue.empty() ? 0ms : queue.back().duration};
    const qint64 denomMs = std::max<qint64>(1, (m_currentMaxDuration - lastDuration).count());
    const qreal xTickSize = plotRect.width() / static_cast<qreal>(denomMs);
    const qreal yMultiplier = (niceScale.arg == 0)
        ? 0.0
        : (plotRect.height() / static_cast<qreal>(niceScale.sizeInBytes()));

    struct SeriesGeometry
    {
        GraphID id = UP;
        QList<QPointF> points;
        QList<milliseconds> offsets;
        QList<quint64> rawValues;
    };

    QList<SeriesGeometry> activeSeries;
    if (!queue.empty())
    {
        for (int id = UP; id < NB_GRAPHS; ++id)
        {
            const auto graphId = static_cast<GraphID>(id);
            if (!m_properties[graphId].enable)
                continue;

            SeriesGeometry series;
            series.id = graphId;
            milliseconds duration {0};

            for (int idx = static_cast<int>(queue.size()) - 1; idx >= 0; --idx)
            {
                const qreal x = plotRect.right() - (static_cast<qreal>(duration.count()) * xTickSize);
                const qreal y = std::clamp(
                    plotRect.bottom() - (static_cast<qreal>(queue[idx].data[id]) * yMultiplier),
                    plotRect.top(),
                    plotRect.bottom());

                series.points.append(QPointF(x, y));
                series.offsets.append(duration);
                series.rawValues.append(queue[idx].data[id]);

                duration += queue[idx].duration;
                if (duration >= m_currentMaxDuration)
                    break;
            }

            std::reverse(series.points.begin(), series.points.end());
            std::reverse(series.offsets.begin(), series.offsets.end());
            std::reverse(series.rawValues.begin(), series.rawValues.end());

            if (!series.points.isEmpty())
                activeSeries.append(std::move(series));
        }
    }

    const bool fillPayloadDown = !m_properties[DOWN].enable;
    const bool fillPayloadUp = !m_properties[UP].enable;

    // Render gradient fills + crisp anti-aliased Bezier strokes clipped inside plotRect
    painter.save();
    painter.setClipRect(plotRect.adjusted(0.0, -2.0, 0.0, 1.0));

    for (const SeriesGeometry &series : activeSeries)
    {
        const QPen &pen = m_properties[series.id].pen;
        const QPainterPath curvePath = buildSmoothCurvePath(series.points, plotRect.top(), plotRect.bottom());

        const bool shouldFill = (series.id == DOWN)
            || (series.id == UP)
            || ((series.id == PAYLOAD_DOWN) && fillPayloadDown)
            || ((series.id == PAYLOAD_UP) && fillPayloadUp);

        if (shouldFill && (series.points.size() >= 2))
        {
            QPainterPath areaPath = curvePath;
            areaPath.lineTo(QPointF(series.points.last().x(), plotRect.bottom()));
            areaPath.lineTo(QPointF(series.points.first().x(), plotRect.bottom()));
            areaPath.closeSubpath();

            QColor topGrad = pen.color();
            topGrad.setAlphaF(isDark ? 0.24 : 0.18);
            QColor bottomGrad = pen.color();
            bottomGrad.setAlphaF(0.01);

            QLinearGradient grad(0.0, plotRect.top(), 0.0, plotRect.bottom());
            grad.setColorAt(0.0, topGrad);
            grad.setColorAt(1.0, bottomGrad);

            painter.setPen(Qt::NoPen);
            painter.setBrush(grad);
            painter.drawPath(areaPath);
        }

        painter.setBrush(Qt::NoBrush);
        painter.setPen(pen);
        painter.drawPath(curvePath);
    }
    painter.restore();

    // Live trailing endpoint indicator on primary curves (unclipped for full glow halo)
    for (const SeriesGeometry &series : activeSeries)
    {
        if (((series.id == DOWN) || (series.id == UP)) && !series.points.isEmpty())
        {
            const QColor col = m_properties[series.id].pen.color();
            const QPointF tip = series.points.last();
            QColor halo = col;
            halo.setAlpha(isDark ? 72 : 56);
            painter.setPen(Qt::NoPen);
            painter.setBrush(halo);
            painter.drawEllipse(tip, 5.5, 5.5);
            painter.setBrush(col);
            painter.drawEllipse(tip, 2.8, 2.8);
        }
    }

    // Hover crosshair & floating inspector card
    if (m_isHovered && plotRect.contains(m_hoverPos) && !activeSeries.isEmpty())
    {
        const SeriesGeometry &refSeries = activeSeries.first();
        qsizetype nearestIdx = 0;
        qreal bestDist = std::abs(refSeries.points.first().x() - m_hoverPos.x());
        for (qsizetype idx = 1; idx < refSeries.points.size(); ++idx)
        {
            const qreal dist = std::abs(refSeries.points[idx].x() - m_hoverPos.x());
            if (dist < bestDist)
            {
                bestDist = dist;
                nearestIdx = idx;
            }
        }

        const qreal crossX = refSeries.points[nearestIdx].x();
        QColor crossColor = borderColor;
        crossColor.setAlpha(isDark ? 210 : 190);
        painter.setPen(QPen(crossColor, 1.0, Qt::DashLine));
        painter.drawLine(QPointF(crossX, plotRect.top()), QPointF(crossX, plotRect.bottom()));

        QStringList tooltipLines;
        QList<QColor> tooltipDotColors;
        const QString headerTime = formatRelativeDuration(refSeries.offsets[nearestIdx]);

        for (const SeriesGeometry &series : activeSeries)
        {
            if (nearestIdx >= series.points.size())
                continue;

            const QPointF pt = series.points[nearestIdx];
            const QColor col = m_properties[series.id].pen.color();

            painter.setPen(QPen(bgColor, 1.5));
            painter.setBrush(col);
            painter.drawEllipse(pt, 3.8, 3.8);

            tooltipLines.append(u"%1: %2"_s.arg(
                m_properties[series.id].name,
                Utils::Misc::friendlyUnit(series.rawValues[nearestIdx], true)));
            tooltipDotColors.append(col);
        }

        QFont tipFont = axisFont;
        const QFontMetricsF tipFm(tipFont);
        const qreal lineH = tipFm.height() + 3.0;
        qreal maxLineW = tipFm.horizontalAdvance(headerTime);
        for (const QString &line : tooltipLines)
            maxLineW = std::max(maxLineW, tipFm.horizontalAdvance(line) + 14.0);

        const qreal boxW = maxLineW + 18.0;
        const qreal boxH = ((tooltipLines.size() + 1) * lineH) + 12.0;
        qreal boxX = crossX + 12.0;
        if ((boxX + boxW) > (plotRect.right() - 4.0))
            boxX = std::max(plotRect.left() + 4.0, crossX - boxW - 12.0);
        const qreal boxY = std::clamp(m_hoverPos.y() - (boxH * 0.5), plotRect.top() + 4.0,
            std::max(plotRect.top() + 4.0, plotRect.bottom() - boxH - 4.0));

        const QRectF tipRect(boxX, boxY, boxW, boxH);
        QColor tipBg = surfaceColor;
        tipBg.setAlpha(isDark ? 236 : 244);
        painter.setPen(QPen(borderColor, 1.0));
        painter.setBrush(tipBg);
        painter.drawRoundedRect(tipRect, 8.0, 8.0);

        painter.setFont(tipFont);
        painter.setPen(textMuted);
        painter.drawText(QRectF(tipRect.left() + 9.0, tipRect.top() + 6.0, boxW - 18.0, lineH),
            Qt::AlignLeft | Qt::AlignVCenter, headerTime);

        for (qsizetype row = 0; row < tooltipLines.size(); ++row)
        {
            const qreal y = tipRect.top() + 6.0 + ((row + 1) * lineH);
            painter.setPen(Qt::NoPen);
            painter.setBrush(tooltipDotColors[row]);
            painter.drawEllipse(QPointF(tipRect.left() + 13.0, y + (lineH * 0.5)), 3.2, 3.2);

            painter.setPen(textPrimary);
            painter.drawText(QRectF(tipRect.left() + 22.0, y, boxW - 28.0, lineH),
                Qt::AlignLeft | Qt::AlignVCenter, tooltipLines[row]);
        }
    }

    // Floating rounded legend pill (top-left inside plot area)
    QList<GraphID> enabledIds;
    for (int id = UP; id < NB_GRAPHS; ++id)
    {
        const auto graphId = static_cast<GraphID>(id);
        if (m_properties[graphId].enable)
            enabledIds.append(graphId);
    }

    if (!enabledIds.isEmpty())
    {
        QFont legendFont = axisFont;
        const QFontMetricsF legendFm(legendFont);
        const qreal rowH = legendFm.height() + 4.0;
        qreal legendW = 0.0;

        QStringList legendTexts;
        legendTexts.reserve(enabledIds.size());
        for (const GraphID graphId : enabledIds)
        {
            QString entry = m_properties[graphId].name;
            if (!queue.empty())
                entry += u" · "_s + Utils::Misc::friendlyUnit(queue.back().data[graphId], true);
            legendTexts.append(entry);
            legendW = std::max(legendW, legendFm.horizontalAdvance(entry) + 18.0);
        }

        const QRectF legendRect(
            plotRect.left() + 8.0,
            plotRect.top() + 6.0,
            legendW + 16.0,
            (enabledIds.size() * rowH) + 10.0);

        QColor legendBg = surfaceColor;
        legendBg.setAlpha(isDark ? 215 : 228);
        painter.setPen(QPen(borderColor, 1.0));
        painter.setBrush(legendBg);
        painter.drawRoundedRect(legendRect, 8.0, 8.0);

        painter.setFont(legendFont);
        for (qsizetype row = 0; row < enabledIds.size(); ++row)
        {
            const GraphID graphId = enabledIds[row];
            const qreal rowTop = legendRect.top() + 5.0 + (row * rowH);
            const qreal cy = rowTop + (rowH * 0.5);

            const QPen &seriesPen = m_properties[graphId].pen;
            if (seriesPen.style() == Qt::SolidLine)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(seriesPen.color());
                painter.drawEllipse(QPointF(legendRect.left() + 12.0, cy), 3.4, 3.4);
            }
            else
            {
                painter.setPen(seriesPen);
                painter.drawLine(QPointF(legendRect.left() + 7.0, cy), QPointF(legendRect.left() + 18.0, cy));
            }

            painter.setPen(textPrimary);
            painter.drawText(
                QRectF(legendRect.left() + 23.0, rowTop, legendRect.width() - 28.0, rowH),
                Qt::AlignLeft | Qt::AlignVCenter,
                legendTexts[row]);
        }
    }
}

SpeedPlotView::GraphProperties::GraphProperties()
    : enable(false)
{
}

SpeedPlotView::GraphProperties::GraphProperties(const QString &name, const QPen &pen, bool enable)
    : name(name)
    , pen(pen)
    , enable(enable)
{
}
