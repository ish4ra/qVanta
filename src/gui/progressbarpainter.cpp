/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2020  Prince Gupta <jagannatharjun11@gmail.com>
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
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "progressbarpainter.h"

#include <algorithm>

#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyle>
#include <QStyleOptionProgressBar>
#include <QStyleOptionViewItem>

#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
#include <QProxyStyle>
#endif

#include "base/global.h"
#include "gui/theme/qvantathemeengine.h"
#include "gui/uithememanager.h"

using namespace Qt::Literals::StringLiterals;

ProgressBarPainter::ProgressBarPainter(QObject *parent)
    : QObject(parent)
{
#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
    auto *fusionStyle = new QProxyStyle(u"fusion"_s);
    fusionStyle->setParent(&m_dummyProgressBar);
    m_dummyProgressBar.setStyle(fusionStyle);
#endif

    applyUITheme();
    connect(UIThemeManager::instance(), &UIThemeManager::themeChanged, this, &ProgressBarPainter::applyUITheme);
}

QColor ProgressBarPainter::contrastingTextColor(const QColor &background)
{
    // Relative perceived luminance (Rec. 709) for guaranteed contrast inside filled pills
    const qreal luminance = (0.2126 * background.redF())
        + (0.7152 * background.greenF())
        + (0.0722 * background.blueF());
    return (luminance > 0.56) ? QColor(u"#111413"_s) : QColor(u"#FFFFFF"_s);
}

void ProgressBarPainter::paintThinLine(QPainter *painter, const QRect &rect, const QString &text, const int progress,
    const QColor &trackColor, const QColor &fillColor, const QColor &textColor, const QFont &font)
{
    if (!painter || rect.isEmpty())
        return;

    const int clampedProgress = std::clamp(progress, 0, 100);
    const QRect contentRect = rect.adjusted(10, 0, -10, 0);
    if (contentRect.width() <= 0)
        return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QFont labelFont = font;
    if (labelFont.pointSizeF() > 0.0)
        labelFont.setPointSizeF(std::max(8.5, labelFont.pointSizeF() - 0.5));
    painter->setFont(labelFont);

    const QFontMetrics fm(labelFont);
    constexpr qreal trackHeight = 3.0;

    // Stacked minimalist layout (matches reference UI): percentage centered above a sleek 3px bar
    if ((contentRect.height() >= 24) && (contentRect.width() >= 36))
    {
        const qreal barY = contentRect.bottom() - trackHeight - 3.0;
        const QRect textSlot(contentRect.left(), contentRect.top() + 1, contentRect.width(),
            std::max(1, static_cast<int>(barY - contentRect.top() - 2.0)));
        const QRectF trackRect(contentRect.left(), barY, contentRect.width(), trackHeight);
        const qreal radius = trackHeight / 2.0;

        painter->setPen(textColor);
        painter->drawText(textSlot, Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextSingleLine, text);

        QPainterPath trackPath;
        trackPath.addRoundedRect(trackRect, radius, radius);
        painter->setPen(Qt::NoPen);
        painter->setBrush(trackColor);
        painter->drawPath(trackPath);

        if (clampedProgress > 0)
        {
            const qreal rawFillWidth = trackRect.width() * (clampedProgress / 100.0);
            const qreal fillWidth = std::min(trackRect.width(), std::max(trackHeight, rawFillWidth));
            const QRectF fillRect(trackRect.left(), trackRect.top(), fillWidth, trackHeight);

            painter->save();
            painter->setClipPath(trackPath);
            painter->setBrush(fillColor);
            painter->drawRoundedRect(fillRect, radius, radius);
            painter->restore();
        }

        painter->restore();
        return;
    }

    // Inline fallback for ultra-compact row heights
    const int labelWidth = std::max(fm.horizontalAdvance(u"100.0%"_s), fm.horizontalAdvance(text)) + 4;
    constexpr int gap = 6;
    if (contentRect.width() < (labelWidth + gap + 18))
    {
        painter->setPen(textColor);
        painter->drawText(contentRect, Qt::AlignCenter | Qt::TextSingleLine, text);
        painter->restore();
        return;
    }

    const int barWidth = contentRect.width() - labelWidth - gap;
    const QRect barSlot(contentRect.left(), contentRect.top(), barWidth, contentRect.height());
    const QRect textSlot(barSlot.right() + gap + 1, contentRect.top(), labelWidth, contentRect.height());

    const qreal trackY = barSlot.top() + ((barSlot.height() - trackHeight) / 2.0);
    const QRectF trackRect(barSlot.left(), trackY, barSlot.width(), trackHeight);
    const qreal radius = trackHeight / 2.0;

    QPainterPath trackPath;
    trackPath.addRoundedRect(trackRect, radius, radius);

    painter->setPen(Qt::NoPen);
    painter->setBrush(trackColor);
    painter->drawPath(trackPath);

    if (clampedProgress > 0)
    {
        const qreal rawFillWidth = trackRect.width() * (clampedProgress / 100.0);
        const qreal fillWidth = std::min(trackRect.width(), std::max(trackHeight, rawFillWidth));
        const QRectF fillRect(trackRect.left(), trackRect.top(), fillWidth, trackHeight);

        painter->save();
        painter->setClipPath(trackPath);
        painter->setBrush(fillColor);
        painter->drawRoundedRect(fillRect, radius, radius);
        painter->restore();
    }

    painter->setPen(textColor);
    painter->drawText(textSlot, Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine, text);
    painter->restore();
}

void ProgressBarPainter::paintFilledPill(QPainter *painter, const QRect &rect, const QString &text, const int progress,
    const QColor &trackColor, const QColor &borderColor, const QColor &fillColor,
    const QColor &trackTextColor, const QFont &font)
{
    if (!painter || rect.isEmpty())
        return;

    const int clampedProgress = std::clamp(progress, 0, 100);
    const int pillHeight = std::clamp(rect.height() - 6, 15, 21);
    const qreal pillY = rect.top() + ((rect.height() - pillHeight) / 2.0);
    const qreal pillWidth = std::max<qreal>(12.0, rect.width() - 12.0);
    const QRectF pillRect(rect.left() + 6.0, pillY, pillWidth, pillHeight);
    const qreal radius = pillRect.height() / 2.0;

    QPainterPath pillPath;
    pillPath.addRoundedRect(pillRect, radius, radius);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Track capsule background
    painter->setPen(Qt::NoPen);
    painter->setBrush(trackColor);
    painter->drawPath(pillPath);

    // Filled progress region clipped cleanly inside capsule
    const qreal fillWidth = pillRect.width() * (clampedProgress / 100.0);
    if (clampedProgress > 0)
    {
        const qreal effectiveFillWidth = std::min(pillRect.width(), std::max<qreal>(pillRect.height() * 0.45, fillWidth));
        const QRectF fillRect(pillRect.left(), pillRect.top(), effectiveFillWidth, pillRect.height());

        painter->save();
        painter->setClipPath(pillPath);
        painter->setBrush(fillColor);
        painter->drawRoundedRect(fillRect, radius, radius);
        painter->restore();
    }

    // Crisp hairline capsule border
    if (borderColor.isValid())
    {
        QColor subtleBorder = borderColor;
        subtleBorder.setAlpha(std::min(subtleBorder.alpha(), 155));
        painter->setPen(QPen(subtleBorder, 1.0));
        painter->setBrush(Qt::NoBrush);
        const QRectF insetRect = pillRect.adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal insetRadius = insetRect.height() / 2.0;
        painter->drawRoundedRect(insetRect, insetRadius, insetRadius);
    }

    // Dual-clip adaptive contrast text: crisp legibility across both filled and unfilled halves
    QFont pillFont = font;
    if (pillFont.pointSizeF() > 0.0)
        pillFont.setPointSizeF(std::max(8.0, pillFont.pointSizeF() - 0.5));
    pillFont.setWeight(QFont::Medium);
    painter->setFont(pillFont);

    const QColor onFillText = contrastingTextColor(fillColor);
    const qreal splitX = pillRect.left() + fillWidth;

    if (clampedProgress > 0)
    {
        painter->save();
        painter->setClipRect(QRectF(pillRect.left(), pillRect.top(), fillWidth, pillRect.height()));
        painter->setPen(onFillText);
        painter->drawText(pillRect, Qt::AlignCenter | Qt::TextSingleLine, text);
        painter->restore();
    }

    if (clampedProgress < 100)
    {
        painter->save();
        painter->setClipRect(QRectF(splitX, pillRect.top(), pillRect.right() - splitX, pillRect.height()));
        painter->setPen(trackTextColor);
        painter->drawText(pillRect, Qt::AlignCenter | Qt::TextSingleLine, text);
        painter->restore();
    }

    painter->restore();
}

void ProgressBarPainter::paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    ProgressState state = ProgressState::Normal;
    if (!option.state.testFlag(QStyle::State_Enabled))
        state = ProgressState::Paused;
    else if (progress >= 100)
        state = ProgressState::Completed;

    paint(painter, option, text, progress, color, state);
}

void ProgressBarPainter::paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress,
    const QColor &color, const ProgressState state) const
{
    if (m_style == QVantaTheme::ProgressBarStyle::Classic)
    {
        paintClassic(painter, option, text, progress, color);
        return;
    }

    painter->save();
    const QStyle *itemStyle = option.widget ? option.widget->style() : QApplication::style();
    QStyleOptionViewItem bgOption {option};
    bgOption.state.setFlag(QStyle::State_HasFocus, false);
    if (itemStyle)
        itemStyle->drawPrimitive(QStyle::PE_PanelItemViewItem, &bgOption, painter, option.widget);

    const bool isSelected = option.state.testFlag(QStyle::State_Selected);
    const bool isEnabled = option.state.testFlag(QStyle::State_Enabled);

    const QColor fillColor = resolveFillColor(option, progress, color, state);
    const QColor trackColor = m_trackColor.isValid()
        ? m_trackColor
        : option.palette.color(QPalette::Active, QPalette::Midlight);
    const QColor borderColor = m_borderColor.isValid()
        ? m_borderColor
        : option.palette.color(QPalette::Active, QPalette::Mid);

    QColor textColor;
    if (isSelected)
        textColor = m_selectedTextColor.isValid() ? m_selectedTextColor : option.palette.color(QPalette::Active, QPalette::HighlightedText);
    else if (!isEnabled)
        textColor = m_mutedTextColor.isValid() ? m_mutedTextColor : option.palette.color(QPalette::Disabled, QPalette::Text);
    else
        textColor = m_textColor.isValid() ? m_textColor : option.palette.color(QPalette::Active, QPalette::Text);

    if (m_style == QVantaTheme::ProgressBarStyle::ThinLine)
    {
        paintThinLine(painter, option.rect, text, progress, trackColor, fillColor, textColor, option.font);
    }
    else
    {
        const QColor trackText = (!isEnabled && m_mutedTextColor.isValid())
            ? m_mutedTextColor
            : (m_textColor.isValid() ? m_textColor : option.palette.color(QPalette::Active, QPalette::Text));
        paintFilledPill(painter, option.rect, text, progress, trackColor, borderColor, fillColor, trackText, option.font);
    }

    painter->restore();
}

void ProgressBarPainter::paintClassic(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    QStyleOptionProgressBar styleOption;
    styleOption.initFrom(&m_dummyProgressBar);
    // QStyleOptionProgressBar fields
    styleOption.maximum = 100;
    styleOption.minimum = 0;
    styleOption.progress = progress;
    styleOption.text = text;
    styleOption.textVisible = true;
    // QStyleOption fields
    styleOption.rect = option.rect.adjusted(0, 1, 0, -1);
    // Qt 6 requires QStyle::State_Horizontal to be set for correctly drawing horizontal progress bar
    styleOption.state = option.state | QStyle::State_Horizontal;

    const bool isEnabled = option.state.testFlag(QStyle::State_Enabled);
    styleOption.palette.setCurrentColorGroup(isEnabled ? QPalette::Active : QPalette::Disabled);

    if (color.isValid())
        styleOption.palette.setColor(QPalette::Highlight, color);
    else if (m_chunkColor.isValid())
        styleOption.palette.setColor(QPalette::Highlight, m_chunkColor);

    painter->save();
    const QStyle *style = m_dummyProgressBar.style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, painter, option.widget);
    style->drawControl(QStyle::CE_ProgressBar, &styleOption, painter, &m_dummyProgressBar);
    painter->restore();
}

QColor ProgressBarPainter::resolveFillColor(const QStyleOptionViewItem &option, const int progress, const QColor &color, const ProgressState state) const
{
    if (color.isValid())
        return color;

    switch (state)
    {
    case ProgressState::Error:
        if (m_errorColor.isValid())
            return m_errorColor;
        break;
    case ProgressState::Paused:
        if (m_pausedColor.isValid())
            return m_pausedColor;
        break;
    case ProgressState::Completed:
        if (m_completeColor.isValid())
            return m_completeColor;
        break;
    case ProgressState::Normal:
        if ((progress >= 100) && m_completeColor.isValid())
            return m_completeColor;
        break;
    }

    if (m_chunkColor.isValid())
        return m_chunkColor;

    return option.palette.color(QPalette::Active, QPalette::Highlight);
}

void ProgressBarPainter::applyUITheme()
{
    const auto *engine = QVantaThemeEngine::instance();
    const auto *themeManager = UIThemeManager::instance();

    m_style = engine ? engine->effectiveProgressBarStyle() : QVantaTheme::ProgressBarStyle::Classic;
    m_chunkColor = themeManager ? themeManager->getColor(u"ProgressBar"_s) : QColor();

    if (engine && (engine->isBuiltInThemeActive() || (m_style != QVantaTheme::ProgressBarStyle::Classic)))
    {
        const QVantaTheme::Preset &preset = engine->activePreset();
        m_trackColor = preset.progressTrack;
        if (!m_chunkColor.isValid())
            m_chunkColor = preset.progressFill;
        m_completeColor = preset.progressComplete;
        m_pausedColor = preset.progressPaused;
        m_errorColor = preset.progressError;
        m_borderColor = preset.borderSubtle;
        m_textColor = preset.textPrimary;
        m_selectedTextColor = preset.activeText;
        m_mutedTextColor = preset.textMuted;
    }
    else
    {
        m_trackColor = {};
        m_completeColor = {};
        m_pausedColor = {};
        m_errorColor = {};
        m_borderColor = {};
        m_textColor = {};
        m_selectedTextColor = {};
        m_mutedTextColor = {};
    }
}
