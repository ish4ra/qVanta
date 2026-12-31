/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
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

#include "qvantaemptystateoverlay.h"

#include <algorithm>

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QShowEvent>
#include <QVBoxLayout>

#include "base/global.h"
#include "gui/uithememanager.h"
#include "qvantathemeengine.h"

using namespace Qt::Literals::StringLiterals;

QVantaEmptyStateOverlay::QVantaEmptyStateOverlay(QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(false);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_StyledBackground, false);

    m_outerLayout = new QVBoxLayout(this);
    m_outerLayout->setContentsMargins(24, 20, 24, 20);
    m_outerLayout->addStretch(1);

    auto *centerRow = new QHBoxLayout;
    centerRow->addStretch(1);

    m_card = new QWidget(this);
    m_card->setAcceptDrops(false);
    m_card->setMaximumWidth(480);
    m_card->setMinimumWidth(0);
    m_card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    m_cardLayout = new QVBoxLayout(m_card);
    m_cardLayout->setContentsMargins(28, 24, 28, 22);
    m_cardLayout->setSpacing(10);

    m_iconLabel = new QLabel(m_card);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    m_iconLabel->setFixedSize(56, 56);
    m_iconLabel->setAcceptDrops(false);
    m_cardLayout->addWidget(m_iconLabel, 0, Qt::AlignHCenter);

    m_titleLabel = new QLabel(m_card);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setWordWrap(true);
    m_titleLabel->setAcceptDrops(false);
    QFont titleFont = font();
    titleFont.setPointSizeF(std::max(13.0, titleFont.pointSizeF() + 3.5));
    titleFont.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(titleFont);
    m_cardLayout->addWidget(m_titleLabel);

    m_subtitleLabel = new QLabel(m_card);
    m_subtitleLabel->setAlignment(Qt::AlignCenter);
    m_subtitleLabel->setWordWrap(true);
    m_subtitleLabel->setAcceptDrops(false);
    m_cardLayout->addWidget(m_subtitleLabel);

    auto *actionRow = new QHBoxLayout;
    actionRow->setSpacing(8);
    actionRow->addStretch(1);

    m_btnAddMagnet = new QPushButton(tr("Add Magnet / Link"), m_card);
    m_btnAddMagnet->setProperty("qvantaAccent", true);
    m_btnAddMagnet->setCursor(Qt::PointingHandCursor);
    m_btnAddMagnet->setAcceptDrops(false);
    connect(m_btnAddMagnet, &QPushButton::clicked, this, &QVantaEmptyStateOverlay::addMagnetRequested);
    actionRow->addWidget(m_btnAddMagnet);

    m_btnAddFile = new QPushButton(tr("Open .torrent File"), m_card);
    m_btnAddFile->setCursor(Qt::PointingHandCursor);
    m_btnAddFile->setAcceptDrops(false);
    connect(m_btnAddFile, &QPushButton::clicked, this, &QVantaEmptyStateOverlay::addTorrentFileRequested);
    actionRow->addWidget(m_btnAddFile);

    m_btnThemeGallery = new QPushButton(tr("Themes"), m_card);
    m_btnThemeGallery->setCursor(Qt::PointingHandCursor);
    m_btnThemeGallery->setAcceptDrops(false);
    connect(m_btnThemeGallery, &QPushButton::clicked, this, &QVantaEmptyStateOverlay::openThemeGalleryRequested);
    actionRow->addWidget(m_btnThemeGallery);

    m_btnClearFilters = new QPushButton(tr("Clear Search && Filters"), m_card);
    m_btnClearFilters->setProperty("qvantaAccent", true);
    m_btnClearFilters->setCursor(Qt::PointingHandCursor);
    m_btnClearFilters->setAcceptDrops(false);
    connect(m_btnClearFilters, &QPushButton::clicked, this, &QVantaEmptyStateOverlay::clearFiltersRequested);
    actionRow->addWidget(m_btnClearFilters);

    actionRow->addStretch(1);
    m_cardLayout->addLayout(actionRow);

    m_shortcutHintLabel = new QLabel(m_card);
    m_shortcutHintLabel->setAlignment(Qt::AlignCenter);
    m_shortcutHintLabel->setWordWrap(true);
    m_shortcutHintLabel->setAcceptDrops(false);
#ifdef Q_OS_MACOS
    m_shortcutHintLabel->setText(tr("Tip: Press ⌘K anytime to open the Quick Command Palette"));
#else
    m_shortcutHintLabel->setText(tr("Tip: Press Ctrl+K anytime to open the Quick Command Palette"));
#endif
    QFont hintFont = font();
    hintFont.setPointSizeF(std::max(8.5, hintFont.pointSizeF() - 1.0));
    m_shortcutHintLabel->setFont(hintFont);
    m_cardLayout->addWidget(m_shortcutHintLabel);

    centerRow->addWidget(m_card);
    centerRow->addStretch(1);
    m_outerLayout->addLayout(centerRow);
    m_outerLayout->addStretch(1);

    syncModeVisibility();
    refreshTheme();

    if (const auto *themeManager = UIThemeManager::instance())
        connect(themeManager, &UIThemeManager::themeChanged, this, &QVantaEmptyStateOverlay::refreshTheme);
}

QVantaEmptyStateOverlay::Mode QVantaEmptyStateOverlay::mode() const
{
    return m_mode;
}

void QVantaEmptyStateOverlay::setMode(const Mode mode)
{
    if (m_mode == mode)
        return;

    m_mode = mode;
    syncModeVisibility();
    update();
}

void QVantaEmptyStateOverlay::syncModeVisibility()
{
    const bool isEmptySession = (m_mode == Mode::EmptySession);
    if (isEmptySession)
    {
        m_titleLabel->setText(tr("No Torrents Yet"));
        m_subtitleLabel->setText(tr("Drop .torrent files or magnet links anywhere here to start downloading."));
    }
    else
    {
        m_titleLabel->setText(tr("No Matching Torrents"));
        m_subtitleLabel->setText(tr("No transfers match your active search text or sidebar filter."));
    }

    updateResponsiveLayout();
}

void QVantaEmptyStateOverlay::updateResponsiveLayout()
{
    if (!m_card || !m_outerLayout || !m_cardLayout)
        return;

    const bool isEmptySession = (m_mode == Mode::EmptySession);
    const int availW = width();
    const int availH = height();

    // Before first layout pass (0x0), default to full mode so size hints stay accurate
    const bool hasGeometry = (availW > 0) && (availH > 0);
    if (hasGeometry && ((availH < 68) || (availW < 220)))
    {
        m_card->setVisible(false);
        return;
    }

    m_card->setVisible(true);

    const bool showFull = !hasGeometry || (availH >= 255);
    const bool showCompactTitle = !hasGeometry || (availH >= 148);
    const bool showCompactSubtitle = !hasGeometry || (availH >= 195);
    const bool showSecondaryButton = !hasGeometry || (availW >= 460);

    if (showFull)
    {
        m_outerLayout->setContentsMargins(24, 20, 24, 20);
        m_cardLayout->setContentsMargins(28, 24, 28, 22);
        m_cardLayout->setSpacing(10);
    }
    else if (showCompactTitle)
    {
        m_outerLayout->setContentsMargins(16, 10, 16, 10);
        m_cardLayout->setContentsMargins(20, 14, 20, 12);
        m_cardLayout->setSpacing(6);
    }
    else
    {
        // Ultra-compact pill bar when vertical space is tight (e.g. Properties pane expanded)
        m_outerLayout->setContentsMargins(12, 6, 12, 6);
        m_cardLayout->setContentsMargins(14, 8, 14, 8);
        m_cardLayout->setSpacing(0);
    }

    m_iconLabel->setVisible(showFull);
    m_titleLabel->setVisible(showCompactTitle);
    m_subtitleLabel->setVisible(showFull || showCompactSubtitle);
    m_shortcutHintLabel->setVisible(isEmptySession && showFull);

    m_btnAddMagnet->setVisible(isEmptySession);
    m_btnAddFile->setVisible(isEmptySession && (!hasGeometry || (availW >= 320)));
    m_btnThemeGallery->setVisible(isEmptySession && showSecondaryButton);
    m_btnClearFilters->setVisible(!isEmptySession);
}

void QVantaEmptyStateOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
    update();
}

void QVantaEmptyStateOverlay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateResponsiveLayout();
    update();
}

void QVantaEmptyStateOverlay::refreshTheme()
{
    const auto *engine = QVantaThemeEngine::instance();
    const bool builtIn = engine && engine->isBuiltInThemeActive();
    const QColor textPrimary = builtIn ? engine->activePreset().textPrimary : palette().color(QPalette::Text);
    const QColor textSecondary = builtIn ? engine->activePreset().textSecondary : palette().color(QPalette::PlaceholderText);
    const QColor textMuted = builtIn ? engine->activePreset().textMuted : palette().color(QPalette::PlaceholderText);
    const QColor accentCol = builtIn ? engine->activePreset().accent : palette().color(QPalette::Highlight);
    const QColor badgeBg = builtIn ? engine->activePreset().card : palette().color(QPalette::Base);
    const QColor badgeBorder = builtIn ? engine->activePreset().border : palette().color(QPalette::Mid);

    QPixmap emblem;
    if (const auto *themeManager = UIThemeManager::instance())
    {
        emblem = themeManager->getScaledPixmap(u"qbittorrent"_s, 36);
        m_btnAddMagnet->setIcon(themeManager->getIcon(u"insert-link"_s));
        m_btnAddFile->setIcon(themeManager->getIcon(u"list-add"_s));
        m_btnThemeGallery->setIcon(themeManager->getIcon(u"preferences-desktop"_s));
        m_btnClearFilters->setIcon(themeManager->getIcon(u"edit-clear"_s));
    }

    // Frame the emblem in a crisp HiDPI rounded squircle badge (with vector Horizon fallback)
    const qreal dpr = std::max<qreal>(1.0, devicePixelRatioF());
    const int size = 56;
    QPixmap badge(static_cast<int>(size * dpr), static_cast<int>(size * dpr));
    badge.setDevicePixelRatio(dpr);
    badge.fill(Qt::transparent);

    QPainter bp(&badge);
    bp.setRenderHint(QPainter::Antialiasing, true);
    bp.setRenderHint(QPainter::SmoothPixmapTransform, true);
    bp.setPen(QPen(badgeBorder, 1.0));
    bp.setBrush(badgeBg);
    bp.drawRoundedRect(QRectF(1.0, 1.0, size - 2.0, size - 2.0), 15.0, 15.0);

    if (!emblem.isNull())
    {
        const QSizeF logicalSize = QSizeF(emblem.size()) / emblem.devicePixelRatio();
        const QPointF topLeft((size - logicalSize.width()) / 2.0, (size - logicalSize.height()) / 2.0);
        bp.drawPixmap(topLeft, emblem);
    }
    else
    {
        // Minimal geometric Horizon V-chevron + horizon bar fallback
        bp.setPen(QPen(accentCol, 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        bp.setBrush(Qt::NoBrush);
        QPainterPath chevron;
        chevron.moveTo(18.0, 19.0);
        chevron.lineTo(28.0, 32.0);
        chevron.lineTo(38.0, 19.0);
        bp.drawPath(chevron);
        bp.drawLine(QPointF(17.0, 38.5), QPointF(39.0, 38.5));
    }
    bp.end();
    m_iconLabel->setPixmap(badge);

    m_titleLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textPrimary.name(QColor::HexRgb)));
    m_subtitleLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textSecondary.name(QColor::HexRgb)));
    m_shortcutHintLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textMuted.name(QColor::HexRgb)));
    update();
}

void QVantaEmptyStateOverlay::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    if (!m_card || !m_card->isVisible())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const auto *engine = QVantaThemeEngine::instance();
    const bool builtIn = engine && engine->isBuiltInThemeActive();
    const QColor cardBg = builtIn ? engine->activePreset().cardElevated : palette().color(QPalette::AlternateBase);
    const QColor borderCol = builtIn ? engine->activePreset().border : palette().color(QPalette::Mid);
    const QColor accentCol = builtIn ? engine->activePreset().accent : palette().color(QPalette::Highlight);
    const qreal radius = builtIn ? static_cast<qreal>(engine->activePreset().cardRadius + 4) : 14.0;

    const QRectF cardRect = QRectF(m_card->geometry()).adjusted(0.5, 0.5, -0.5, -0.5);
    if ((cardRect.width() < 10.0) || (cardRect.height() < 10.0))
        return;

    // Subtle Horizon ambient glow centered behind the top emblem (or card center in compact mode)
    const QPointF glowCenter = (m_iconLabel && m_iconLabel->isVisible())
        ? QPointF(cardRect.center().x(), cardRect.top() + 54.0)
        : cardRect.center();
    QRadialGradient glow(glowCenter, 96.0);
    QColor glowStart = accentCol;
    glowStart.setAlpha(builtIn && engine->activePreset().isDark ? 34 : 24);
    QColor glowEnd = accentCol;
    glowEnd.setAlpha(0);
    glow.setColorAt(0.0, glowStart);
    glow.setColorAt(1.0, glowEnd);

    // Card shell
    QColor shellFill = cardBg;
    shellFill.setAlpha(builtIn && engine->activePreset().isDark ? 215 : 235);
    painter.setPen(QPen(borderCol, 1.0));
    painter.setBrush(shellFill);
    painter.drawRoundedRect(cardRect, radius, radius);

    // Paint ambient glow inside card bounds
    painter.save();
    QPainterPath cardClip;
    cardClip.addRoundedRect(cardRect.adjusted(1.0, 1.0, -1.0, -1.0), std::max<qreal>(0.0, radius - 1.0), std::max<qreal>(0.0, radius - 1.0));
    painter.setClipPath(cardClip);
    painter.setPen(Qt::NoPen);
    painter.setBrush(glow);
    painter.drawRect(cardRect);
    painter.restore();
}
