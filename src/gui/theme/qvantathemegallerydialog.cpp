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

#include "qvantathemegallerydialog.h"

#include <algorithm>

#include <QButtonGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "base/global.h"
#include "base/path.h"
#include "base/preferences.h"
#include "gui/dialoggeometry.h"
#include "gui/flowlayout.h"
#include "gui/progressbarpainter.h"
#include "gui/uithememanager.h"

#define SETTINGS_KEY(name) u"GUI/QVantaThemeGalleryDialog/" name

using namespace Qt::Literals::StringLiterals;

namespace
{
    QString progressStyleLabel(const QVantaTheme::ProgressBarStyle style)
    {
        switch (style)
        {
        case QVantaTheme::ProgressBarStyle::ThinLine:
            return QVantaThemeGalleryDialog::tr("Thin Line");
        case QVantaTheme::ProgressBarStyle::FilledPill:
            return QVantaThemeGalleryDialog::tr("Filled Pill");
        case QVantaTheme::ProgressBarStyle::Classic:
            return QVantaThemeGalleryDialog::tr("Classic");
        case QVantaTheme::ProgressBarStyle::FollowTheme:
        default:
            return QVantaThemeGalleryDialog::tr("Theme Default");
        }
    }
}

// ============================================================================
// QVantaThemeCardWidget
// ============================================================================

QVantaThemeCardWidget::QVantaThemeCardWidget(const QVantaTheme::Preset &preset, QWidget *parent)
    : QWidget(parent)
    , m_preset {preset}
{
    setFixedSize(252, 184);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setToolTip(m_preset.description);
}

const QVantaTheme::Preset &QVantaThemeCardWidget::preset() const
{
    return m_preset;
}

void QVantaThemeCardWidget::setCardState(const bool isActive, const bool isAutoDark, const bool isAutoLight,
    const QVantaTheme::ProgressBarStyle previewProgressStyle)
{
    if ((m_isActive == isActive)
        && (m_isAutoDark == isAutoDark)
        && (m_isAutoLight == isAutoLight)
        && (m_previewProgressStyle == previewProgressStyle))
    {
        return;
    }

    m_isActive = isActive;
    m_isAutoDark = isAutoDark;
    m_isAutoLight = isAutoLight;
    m_previewProgressStyle = previewProgressStyle;
    update();
}

QSize QVantaThemeCardWidget::sizeHint() const
{
    return {252, 184};
}

void QVantaThemeCardWidget::enterEvent(QEnterEvent *event)
{
    m_isHovered = true;
    update();
    QWidget::enterEvent(event);
}

void QVantaThemeCardWidget::leaveEvent(QEvent *event)
{
    m_isHovered = false;
    update();
    QWidget::leaveEvent(event);
}

void QVantaThemeCardWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if ((event->button() == Qt::LeftButton) && rect().contains(event->pos()))
    {
        emit clicked(m_preset.id);
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void QVantaThemeCardWidget::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter) || (event->key() == Qt::Key_Space))
    {
        emit clicked(m_preset.id);
        event->accept();
        return;
    }

    QWidget::keyPressEvent(event);
}

void QVantaThemeCardWidget::contextMenuEvent(QContextMenuEvent *event)
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addAction(tr("Apply \"%1\" Now").arg(m_preset.name), this, [this]
    {
        emit clicked(m_preset.id);
    });
    menu->addSeparator();
    menu->addAction(tr("Use as Auto Dark Theme"), this, [this]
    {
        emit assignAutoDarkRequested(m_preset.id);
    });
    menu->addAction(tr("Use as Auto Light Theme"), this, [this]
    {
        emit assignAutoLightRequested(m_preset.id);
    });
    menu->popup(event->globalPos());
}

void QVantaThemeCardWidget::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPalette &appPal = palette();
    const QColor cardBg = appPal.color(QPalette::Base);
    const QColor cardBorder = m_isActive
        ? m_preset.accent
        : (m_isHovered ? appPal.color(QPalette::Link) : appPal.color(QPalette::Mid));

    // Outer card shell
    const QRectF outerRect = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
    painter.setPen(QPen(cardBorder, m_isActive ? 2.0 : 1.0));
    painter.setBrush(cardBg);
    painter.drawRoundedRect(outerRect, 11.0, 11.0);

    // ------------------------------------------------------------------
    // Miniature Live Preview Window (Canvas + Floating Cards + Progress + Pieces)
    // ------------------------------------------------------------------
    const QRectF previewRect(outerRect.left() + 8.0, outerRect.top() + 8.0, outerRect.width() - 16.0, 110.0);
    QPainterPath previewClip;
    previewClip.addRoundedRect(previewRect, 8.0, 8.0);

    painter.save();
    painter.setClipPath(previewClip);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_preset.canvas);
    painter.drawRect(previewRect);

    // Subtle macOS-style top chrome strip
    const qreal topBarH = 14.0;
    painter.setPen(QPen(m_preset.borderSubtle, 1.0));
    painter.drawLine(QPointF(previewRect.left(), previewRect.top() + topBarH),
        QPointF(previewRect.right(), previewRect.top() + topBarH));

    // Three window chrome dots + mini toolbar glyphs
    const QColor dotColors[3] = {QColor(u"#FF5F57"_s), QColor(u"#FEBC2E"_s), QColor(u"#28C840"_s)};
    for (int i = 0; i < 3; ++i)
    {
        QColor dot = dotColors[i];
        dot.setAlpha(m_preset.isDark ? 200 : 220);
        painter.setPen(Qt::NoPen);
        painter.setBrush(dot);
        painter.drawEllipse(QPointF(previewRect.left() + 9.0 + (i * 8.0), previewRect.top() + 7.0), 2.3, 2.3);
    }

    // Mini search pill on right of toolbar
    const QRectF searchPill(previewRect.right() - 52.0, previewRect.top() + 3.0, 44.0, 8.0);
    painter.setBrush(m_preset.cardElevated);
    painter.setPen(QPen(m_preset.border, 0.7));
    painter.drawRoundedRect(searchPill, 3.5, 3.5);

    // Body area below top bar
    const QRectF bodyRect(previewRect.left() + 5.0, previewRect.top() + topBarH + 5.0,
        previewRect.width() - 10.0, previewRect.height() - topBarH - 10.0);

    // Left floating sidebar card
    const qreal sidebarW = 58.0;
    const QRectF sidebarRect(bodyRect.left(), bodyRect.top(), sidebarW, bodyRect.height());
    painter.setBrush(m_preset.card);
    painter.setPen(QPen(m_preset.border, 0.8));
    painter.drawRoundedRect(sidebarRect, 5.0, 5.0);

    // Active pill in sidebar
    const QRectF activePill(sidebarRect.left() + 4.0, sidebarRect.top() + 7.0, sidebarRect.width() - 8.0, 13.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_preset.active);
    painter.drawRoundedRect(activePill, 4.0, 4.0);

    // Mini dot + bar inside active pill
    painter.setBrush(m_preset.accent);
    painter.drawEllipse(QPointF(activePill.left() + 6.0, activePill.center().y()), 2.0, 2.0);
    painter.setBrush(m_preset.activeText);
    painter.drawRoundedRect(QRectF(activePill.left() + 12.0, activePill.center().y() - 1.5, 28.0, 3.0), 1.5, 1.5);

    // Secondary sidebar items
    for (int row = 1; row <= 4; ++row)
    {
        const qreal y = sidebarRect.top() + 9.0 + (row * 14.5);
        if ((y + 4.0) > sidebarRect.bottom())
            break;
        painter.setBrush(m_preset.iconMuted);
        painter.drawEllipse(QPointF(sidebarRect.left() + 10.0, y + 2.0), 1.8, 1.8);
        painter.setBrush(m_preset.textMuted);
        const qreal w = (row % 2 == 0) ? 26.0 : 32.0;
        painter.drawRoundedRect(QRectF(sidebarRect.left() + 16.0, y + 0.7, w, 2.6), 1.3, 1.3);
    }

    // Right column: Transfer list floating card + Pieces bar floating card
    const qreal rightX = sidebarRect.right() + 5.0;
    const qreal rightW = bodyRect.right() - rightX;
    const qreal piecesCardH = 19.0;
    const QRectF listCardRect(rightX, bodyRect.top(), rightW, bodyRect.height() - piecesCardH - 5.0);
    const QRectF piecesCardRect(rightX, listCardRect.bottom() + 5.0, rightW, piecesCardH);

    // Draw Transfer List card
    painter.setBrush(m_preset.card);
    painter.setPen(QPen(m_preset.border, 0.8));
    painter.drawRoundedRect(listCardRect, 5.0, 5.0);

    const QVantaTheme::ProgressBarStyle effectiveStyle =
        (m_previewProgressStyle == QVantaTheme::ProgressBarStyle::FollowTheme)
        ? m_preset.defaultProgressStyle
        : m_previewProgressStyle;

    // 3 miniature transfer rows with actual Thin-Line or Filled-Pill progress bars
    struct SampleRow
    {
        int progress;
        QColor fillColor;
        QColor dotColor;
        bool selected;
    };

    const SampleRow rows[3] = {
        {74, m_preset.progressFill, m_preset.statusDownloading, true},
        {100, m_preset.progressComplete, m_preset.statusSeeding, false},
        {38, m_preset.progressPaused, m_preset.statusPaused, false}
    };

    const qreal rowStartY = listCardRect.top() + 5.0;
    const qreal rowH = (listCardRect.height() - 10.0) / 3.0;
    QFont miniFont = font();
    miniFont.setPointSizeF(6.0);

    for (int i = 0; i < 3; ++i)
    {
        const QRectF rowRect(listCardRect.left() + 3.0, rowStartY + (i * rowH), listCardRect.width() - 6.0, rowH - 1.5);
        if (rows[i].selected)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(m_preset.active);
            painter.drawRoundedRect(rowRect, 3.5, 3.5);
        }

        // Status dot & miniature title line
        painter.setPen(Qt::NoPen);
        painter.setBrush(rows[i].dotColor);
        painter.drawEllipse(QPointF(rowRect.left() + 6.0, rowRect.center().y()), 2.1, 2.1);

        painter.setBrush(rows[i].selected ? m_preset.activeText : m_preset.textPrimary);
        const qreal nameW = (i == 0) ? 46.0 : ((i == 1) ? 38.0 : 42.0);
        painter.drawRoundedRect(QRectF(rowRect.left() + 12.0, rowRect.center().y() - 1.6, nameW, 3.2), 1.5, 1.5);

        // Mini progress bar area on the right half of the row
        const QRectF barArea(rowRect.right() - 78.0, rowRect.top() + 1.0, 74.0, rowRect.height() - 2.0);
        if (effectiveStyle == QVantaTheme::ProgressBarStyle::ThinLine)
        {
            const qreal lineH = 3.0;
            const QRectF track(barArea.left(), barArea.center().y() - (lineH / 2.0), barArea.width() - 22.0, lineH);
            painter.setBrush(m_preset.progressTrack);
            painter.drawRoundedRect(track, 1.5, 1.5);

            const qreal fillW = track.width() * (rows[i].progress / 100.0);
            painter.setBrush(rows[i].fillColor);
            painter.drawRoundedRect(QRectF(track.left(), track.top(), std::max(3.0, fillW), lineH), 1.5, 1.5);

            painter.setFont(miniFont);
            painter.setPen(rows[i].selected ? m_preset.activeText : m_preset.textSecondary);
            painter.drawText(QRectF(track.right() + 2.0, barArea.top(), 20.0, barArea.height()),
                Qt::AlignRight | Qt::AlignVCenter, u"%1%"_s.arg(rows[i].progress));
        }
        else
        {
            const qreal pillH = std::min<qreal>(11.0, barArea.height() - 2.0);
            const QRectF pill(barArea.left() + 4.0, barArea.center().y() - (pillH / 2.0), barArea.width() - 6.0, pillH);
            const qreal r = (effectiveStyle == QVantaTheme::ProgressBarStyle::FilledPill) ? (pillH / 2.0) : 2.0;

            QPainterPath pPath;
            pPath.addRoundedRect(pill, r, r);

            painter.setPen(Qt::NoPen);
            painter.setBrush(m_preset.progressTrack);
            painter.drawPath(pPath);

            const qreal fillW = pill.width() * (rows[i].progress / 100.0);
            painter.save();
            painter.setClipPath(pPath);
            painter.setBrush(rows[i].fillColor);
            painter.drawRoundedRect(QRectF(pill.left(), pill.top(), fillW, pill.height()), r, r);
            painter.restore();

            painter.setFont(miniFont);
            painter.setPen(rows[i].progress >= 50
                ? ProgressBarPainter::contrastingTextColor(rows[i].fillColor)
                : m_preset.textPrimary);
            painter.drawText(pill, Qt::AlignCenter, u"%1%"_s.arg(rows[i].progress));
        }
    }

    // Draw Pieces Bar card
    painter.setBrush(m_preset.card);
    painter.setPen(QPen(m_preset.border, 0.8));
    painter.drawRoundedRect(piecesCardRect, 4.5, 4.5);

    const QRectF piecesTrack = piecesCardRect.adjusted(6.0, 5.5, -6.0, -5.5);
    QPainterPath piecesClip;
    piecesClip.addRoundedRect(piecesTrack, 2.5, 2.5);

    painter.save();
    painter.setClipPath(piecesClip);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_preset.piecesMissing);
    painter.drawRect(piecesTrack);

    // Representative piece availability segments in exact preset.piecesColor & piecesPartial
    const qreal w = piecesTrack.width();
    painter.setBrush(m_preset.piecesColor);
    painter.drawRect(QRectF(piecesTrack.left(), piecesTrack.top(), w * 0.36, piecesTrack.height()));
    painter.drawRect(QRectF(piecesTrack.left() + (w * 0.44), piecesTrack.top(), w * 0.24, piecesTrack.height()));
    painter.drawRect(QRectF(piecesTrack.left() + (w * 0.78), piecesTrack.top(), w * 0.14, piecesTrack.height()));

    painter.setBrush(m_preset.piecesPartial);
    painter.drawRect(QRectF(piecesTrack.left() + (w * 0.38), piecesTrack.top(), w * 0.05, piecesTrack.height()));
    painter.drawRect(QRectF(piecesTrack.left() + (w * 0.71), piecesTrack.top(), w * 0.05, piecesTrack.height()));
    painter.restore();

    painter.setPen(QPen(m_preset.piecesBorder, 0.8));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(piecesTrack, 2.5, 2.5);

    painter.restore();

    // Subtle crisp frame around preview viewport
    painter.setPen(QPen(m_preset.border, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(previewRect, 8.0, 8.0);

    // ------------------------------------------------------------------
    // Bottom Metadata Row (Title, Badges, Color Swatches)
    // ------------------------------------------------------------------
    const qreal metaTop = previewRect.bottom() + 8.0;

    // Four signature color swatches (canvas, card, active, pieces)
    const QColor swatches[4] = {m_preset.canvas, m_preset.card, m_preset.active, m_preset.piecesColor};
    const qreal swatchSize = 9.5;
    const qreal swatchGap = 3.0;
    const qreal swatchTotalW = (4 * swatchSize) + (3 * swatchGap);
    const qreal swatchStartX = outerRect.right() - 10.0 - swatchTotalW;
    const qreal swatchY = metaTop + 5.0;
    for (int i = 0; i < 4; ++i)
    {
        const QRectF dotRect(swatchStartX + (i * (swatchSize + swatchGap)), swatchY, swatchSize, swatchSize);
        painter.setBrush(swatches[i]);
        painter.setPen(QPen(appPal.color(QPalette::Mid), 0.9));
        painter.drawEllipse(dotRect);
    }

    const QRectF titleRect(outerRect.left() + 10.0, metaTop, (swatchStartX - outerRect.left()) - 16.0, 20.0);

    QFont titleFont = font();
    titleFont.setWeight(QFont::DemiBold);
    titleFont.setPointSizeF(std::max(9.0, titleFont.pointSizeF() - 0.5));
    painter.setFont(titleFont);
    painter.setPen(appPal.color(QPalette::Text));
    const QString elidedTitle = QFontMetrics(titleFont).elidedText(m_preset.name, Qt::ElideRight, static_cast<int>(titleRect.width()));
    painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, elidedTitle);

    // Compact pills row below title
    const qreal badgeY = metaTop + 24.0;
    qreal badgeX = outerRect.left() + 10.0;
    QFont badgeFont = font();
    badgeFont.setPointSizeF(std::max(7.5, badgeFont.pointSizeF() - 1.5));
    badgeFont.setWeight(QFont::Medium);
    painter.setFont(badgeFont);
    const QFontMetrics badgeFm(badgeFont);

    const auto drawBadge = [&](const QString &label, const QColor &bg, const QColor &fg)
    {
        const qreal bw = badgeFm.horizontalAdvance(label) + 12.0;
        const QRectF br(badgeX, badgeY, bw, 18.0);
        if (br.right() > (outerRect.right() - 8.0))
            return;

        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawRoundedRect(br, 9.0, 9.0);
        painter.setPen(fg);
        painter.drawText(br, Qt::AlignCenter, label);
        badgeX += bw + 5.0;
    };

    if (m_isActive)
        drawBadge(tr("Active"), m_preset.accent, m_preset.accentText);

    if (m_preset.category == QVantaTheme::PresetCategory::Reference)
        drawBadge(tr("Reference"), appPal.color(QPalette::Highlight), appPal.color(QPalette::HighlightedText));

    drawBadge(progressStyleLabel(m_preset.defaultProgressStyle), appPal.color(QPalette::Button), appPal.color(QPalette::Text));

    if (m_isAutoDark)
        drawBadge(tr("Auto Dark"), appPal.color(QPalette::Button), appPal.color(QPalette::Link));
    else if (m_isAutoLight)
        drawBadge(tr("Auto Light"), appPal.color(QPalette::Button), appPal.color(QPalette::Link));
}

// ============================================================================
// QVantaThemeGalleryDialog
// ============================================================================

QVantaThemeGalleryDialog::QVantaThemeGalleryDialog(QWidget *parent)
    : QDialog(parent)
{
    if (const auto *engine = QVantaThemeEngine::instance())
        m_initialSnapshot = engine->captureSnapshot();

    setWindowTitle(tr("qVanta Theme Gallery"));
    setMinimumSize(640, 520);
    resize(860, 680);

    setupUi();
    populateAutoCombos();
    populateCards();
    syncFromEngine();

    if (const auto *themeManager = UIThemeManager::instance())
        connect(themeManager, &UIThemeManager::themeChanged, this, &QVantaThemeGalleryDialog::syncFromEngine);

    DialogGeometry::restore(this, SETTINGS_KEY(u"Geometry"_s), SETTINGS_KEY(u"Size"_s));
}

QVantaThemeGalleryDialog::~QVantaThemeGalleryDialog()
{
    DialogGeometry::save(this, SETTINGS_KEY(u"Geometry"_s));
}

void QVantaThemeGalleryDialog::setupUi()
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 14, 16, 14);
    rootLayout->setSpacing(12);

    // Header row
    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(10);

    auto *titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(2);

    auto *titleLabel = new QLabel(tr("Theme Gallery"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() + 5.0);
    titleFont.setWeight(QFont::DemiBold);
    titleLabel->setFont(titleFont);

    m_subtitleLabel = new QLabel(this);
    titleColumn->addWidget(titleLabel);
    titleColumn->addWidget(m_subtitleLabel);
    headerLayout->addLayout(titleColumn, 1);

    m_btnExternalTheme = new QPushButton(tr("Load .qbtheme..."), this);
    m_btnExternalTheme->setToolTip(tr("Load an external .qbtheme or config.json theme package without restarting"));
    connect(m_btnExternalTheme, &QPushButton::clicked, this, &QVantaThemeGalleryDialog::chooseExternalThemeFile);
    headerLayout->addWidget(m_btnExternalTheme);

    m_btnSystemNative = new QPushButton(tr("System Native"), this);
    m_btnSystemNative->setCheckable(true);
    m_btnSystemNative->setToolTip(tr("Disable built-in qVanta styling and use native Qt appearance"));
    connect(m_btnSystemNative, &QPushButton::clicked, this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setThemeMode(QVantaTheme::ThemeMode::SystemNative);
    });
    headerLayout->addWidget(m_btnSystemNative);

    rootLayout->addLayout(headerLayout);

    // Controls container (Auto System Pair + Progress Style + Filter)
    auto *controlsFrame = new QFrame(this);
    controlsFrame->setObjectName(u"qvantaCard"_s);
    auto *controlsLayout = new QVBoxLayout(controlsFrame);
    controlsLayout->setContentsMargins(12, 10, 12, 10);
    controlsLayout->setSpacing(8);

    // Row 1: Auto System Light/Dark pair
    auto *autoRow = new QHBoxLayout;
    autoRow->setSpacing(8);

    m_checkAutoSystem = new QCheckBox(tr("Auto System Light / Dark Pair"), controlsFrame);
    connect(m_checkAutoSystem, &QCheckBox::toggled, this, [this](const bool checked)
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
        {
            engine->setThemeMode(checked
                ? QVantaTheme::ThemeMode::AutoSystem
                : QVantaTheme::ThemeMode::FixedPreset);
        }
    });
    autoRow->addWidget(m_checkAutoSystem);

    autoRow->addWidget(new QLabel(tr("Light:"), controlsFrame));
    m_comboAutoLight = new QComboBox(controlsFrame);
    m_comboAutoLight->setMinimumWidth(155);
    connect(m_comboAutoLight, &QComboBox::currentIndexChanged, this, [this]
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoLightPresetId(m_comboAutoLight->currentData().toString());
    });
    autoRow->addWidget(m_comboAutoLight);

    autoRow->addWidget(new QLabel(tr("Dark:"), controlsFrame));
    m_comboAutoDark = new QComboBox(controlsFrame);
    m_comboAutoDark->setMinimumWidth(155);
    connect(m_comboAutoDark, &QComboBox::currentIndexChanged, this, [this]
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoDarkPresetId(m_comboAutoDark->currentData().toString());
    });
    autoRow->addWidget(m_comboAutoDark);

    m_btnQuickPairs = new QPushButton(tr("Pairs"), controlsFrame);
    auto *pairsMenu = new QMenu(m_btnQuickPairs);
    pairsMenu->addAction(tr("Vanta Slate (Light + Dark)"), this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoPresetPair(u"vanta-slate-light"_s, u"vanta-slate-dark"_s);
    });
    pairsMenu->addAction(tr("Warm Parchment + Obsidian Pine"), this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoPresetPair(u"warm-parchment-light"_s, u"obsidian-pine-dark"_s);
    });
    pairsMenu->addAction(tr("macOS Tahoe (Light + Dark)"), this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoPresetPair(u"macos-tahoe-light"_s, u"macos-tahoe-dark"_s);
    });
    pairsMenu->addAction(tr("Catppuccin (Latte + Mocha)"), this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoPresetPair(u"catppuccin-latte"_s, u"catppuccin-mocha"_s);
    });
    pairsMenu->addAction(tr("Gruvbox (Light + Dark)"), this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setAutoPresetPair(u"gruvbox-light"_s, u"gruvbox-dark"_s);
    });
    m_btnQuickPairs->setMenu(pairsMenu);
    autoRow->addWidget(m_btnQuickPairs);
#ifdef Q_OS_MACOS
    m_checkMacVibrancy = new QCheckBox(tr("Sidebar vibrancy"), controlsFrame);
    m_checkMacVibrancy->setToolTip(tr("Enable native macOS translucent sidebar vibrancy (NSVisualEffectView)"));
    connect(m_checkMacVibrancy, &QCheckBox::toggled, this, [this](const bool checked)
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setMacSidebarVibrancyEnabled(checked);
    });
    autoRow->addWidget(m_checkMacVibrancy);
#endif
#ifdef Q_OS_WIN
    autoRow->addWidget(new QLabel(tr("Backdrop:"), controlsFrame));
    m_comboWinBackdrop = new QComboBox(controlsFrame);
    m_comboWinBackdrop->setToolTip(tr("Windows 11 DWM titlebar and frame backdrop material"));
    m_comboWinBackdrop->addItem(tr("Mica"), QVariant::fromValue(QVantaTheme::WindowsBackdrop::Mica));
    m_comboWinBackdrop->addItem(tr("Mica Alt"), QVariant::fromValue(QVantaTheme::WindowsBackdrop::MicaAlt));
    m_comboWinBackdrop->addItem(tr("Acrylic"), QVariant::fromValue(QVantaTheme::WindowsBackdrop::Acrylic));
    m_comboWinBackdrop->addItem(tr("Solid Canvas"), QVariant::fromValue(QVantaTheme::WindowsBackdrop::SolidCanvas));
    connect(m_comboWinBackdrop, &QComboBox::currentIndexChanged, this, [this]
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setWindowsBackdrop(m_comboWinBackdrop->currentData().value<QVantaTheme::WindowsBackdrop>());
    });
    autoRow->addWidget(m_comboWinBackdrop);
#endif
    autoRow->addStretch();
    controlsLayout->addLayout(autoRow);

    // Row 2: Progress bar style & gallery filters
    auto *secondRow = new QHBoxLayout;
    secondRow->setSpacing(6);

    secondRow->addWidget(new QLabel(tr("Progress Bar:"), controlsFrame));
    m_progressGroup = new QButtonGroup(this);
    m_progressGroup->setExclusive(true);

    const std::pair<QString, QVantaTheme::ProgressBarStyle> progressButtons[] = {
        {tr("Theme Default"), QVantaTheme::ProgressBarStyle::FollowTheme},
        {tr("Thin Line"), QVantaTheme::ProgressBarStyle::ThinLine},
        {tr("Filled Pill"), QVantaTheme::ProgressBarStyle::FilledPill},
        {tr("Classic"), QVantaTheme::ProgressBarStyle::Classic}
    };

    for (const auto &[label, style] : progressButtons)
    {
        auto *btn = new QPushButton(label, controlsFrame);
        btn->setCheckable(true);
        m_progressGroup->addButton(btn, static_cast<int>(style));
        secondRow->addWidget(btn);
    }

    connect(m_progressGroup, &QButtonGroup::idClicked, this, [this](const int id)
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setProgressBarStyleSetting(static_cast<QVantaTheme::ProgressBarStyle>(id));
    });

    secondRow->addStretch();

    m_filterGroup = new QButtonGroup(this);
    m_filterGroup->setExclusive(true);

    const std::pair<QString, GalleryFilter> filterButtons[] = {
        {tr("All"), GalleryFilter::All},
        {tr("Reference"), GalleryFilter::Reference},
        {tr("Dark"), GalleryFilter::Dark},
        {tr("Light"), GalleryFilter::Light}
    };

    for (const auto &[label, filter] : filterButtons)
    {
        auto *btn = new QPushButton(label, controlsFrame);
        btn->setCheckable(true);
        if (filter == GalleryFilter::All)
            btn->setChecked(true);
        m_filterGroup->addButton(btn, static_cast<int>(filter));
        secondRow->addWidget(btn);
    }

    connect(m_filterGroup, &QButtonGroup::idClicked, this, [this](const int id)
    {
        applyFilter(static_cast<GalleryFilter>(id));
    });

    controlsLayout->addLayout(secondRow);

    // Row 3: Layout density & custom accent override
    auto *thirdRow = new QHBoxLayout;
    thirdRow->setSpacing(6);

    thirdRow->addWidget(new QLabel(tr("Density:"), controlsFrame));
    m_densityGroup = new QButtonGroup(this);
    m_densityGroup->setExclusive(true);

    const std::pair<QString, QVantaTheme::LayoutDensity> densityButtons[] = {
        {tr("Compact"), QVantaTheme::LayoutDensity::Compact},
        {tr("Comfortable"), QVantaTheme::LayoutDensity::Comfortable},
        {tr("Spacious"), QVantaTheme::LayoutDensity::Spacious}
    };
    for (const auto &[label, density] : densityButtons)
    {
        auto *btn = new QPushButton(label, controlsFrame);
        btn->setCheckable(true);
        m_densityGroup->addButton(btn, static_cast<int>(density));
        thirdRow->addWidget(btn);
    }
    connect(m_densityGroup, &QButtonGroup::idClicked, this, [this](const int id)
    {
        if (m_syncing)
            return;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setLayoutDensity(static_cast<QVantaTheme::LayoutDensity>(id));
    });

    thirdRow->addSpacing(12);
    thirdRow->addWidget(new QLabel(tr("Accent:"), controlsFrame));

    m_btnDefaultAccent = new QPushButton(tr("Theme"), controlsFrame);
    m_btnDefaultAccent->setCheckable(true);
    m_btnDefaultAccent->setToolTip(tr("Use the active theme preset's native accent color"));
    connect(m_btnDefaultAccent, &QPushButton::clicked, this, []
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->clearCustomAccent();
    });
    thirdRow->addWidget(m_btnDefaultAccent);

    for (const QVantaTheme::AccentSwatch &swatch : QVantaTheme::curatedAccentSwatches())
    {
        auto *swatchBtn = new QPushButton(controlsFrame);
        swatchBtn->setCheckable(true);
        swatchBtn->setFixedSize(22, 22);
        swatchBtn->setCursor(Qt::PointingHandCursor);
        swatchBtn->setToolTip(u"%1 (%2)"_s.arg(swatch.name, swatch.color.name(QColor::HexRgb).toUpper()));
        swatchBtn->setProperty("qvantaSwatchHex", swatch.color.name(QColor::HexRgb));
        const QColor swatchColor = swatch.color;
        connect(swatchBtn, &QPushButton::clicked, this, [swatchColor]
        {
            if (auto *engine = QVantaThemeEngine::instance())
                engine->setCustomAccentColor(swatchColor);
        });
        thirdRow->addWidget(swatchBtn);
        m_accentSwatchButtons.append(swatchBtn);
    }

    m_btnCustomAccent = new QPushButton(tr("Custom..."), controlsFrame);
    m_btnCustomAccent->setCheckable(true);
    m_btnCustomAccent->setToolTip(tr("Pick any custom accent color override"));
    connect(m_btnCustomAccent, &QPushButton::clicked, this, [this]
    {
        auto *engine = QVantaThemeEngine::instance();
        if (!engine)
            return;
        const QColor initial = engine->customAccentEnabled() ? engine->customAccentColor() : engine->activePreset().accent;
        const QColor chosen = QColorDialog::getColor(initial, this, tr("Choose Custom Accent Color"));
        if (chosen.isValid())
            engine->setCustomAccentColor(chosen);
        else
            syncFromEngine();
    });
    thirdRow->addWidget(m_btnCustomAccent);
    thirdRow->addStretch();

    controlsLayout->addLayout(thirdRow);
    rootLayout->addWidget(controlsFrame);

    // Scrollable card grid
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_cardsContainer = new QWidget(m_scrollArea);
    auto *flowLayout = new FlowLayout(m_cardsContainer, 6, 12, 12);
    m_cardsContainer->setLayout(flowLayout);
    m_scrollArea->setWidget(m_cardsContainer);
    rootLayout->addWidget(m_scrollArea, 1);

    // Footer bar
    auto *footerLayout = new QHBoxLayout;
    footerLayout->setSpacing(10);

    m_footerStatusLabel = new QLabel(this);
    footerLayout->addWidget(m_footerStatusLabel, 1);

    m_btnExportProfile = new QPushButton(tr("Export JSON..."), this);
    m_btnExportProfile->setToolTip(tr("Save your current qVanta theme preset, custom accent, and density profile as JSON"));
    connect(m_btnExportProfile, &QPushButton::clicked, this, &QVantaThemeGalleryDialog::exportThemeProfile);
    footerLayout->addWidget(m_btnExportProfile);

    m_btnImportProfile = new QPushButton(tr("Import JSON..."), this);
    m_btnImportProfile->setToolTip(tr("Load and apply a shared qVanta theme profile JSON live"));
    connect(m_btnImportProfile, &QPushButton::clicked, this, &QVantaThemeGalleryDialog::importThemeProfile);
    footerLayout->addWidget(m_btnImportProfile);

    m_btnRevert = new QPushButton(tr("Revert"), this);
    connect(m_btnRevert, &QPushButton::clicked, this, [this]
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->restoreSnapshot(m_initialSnapshot);
    });
    footerLayout->addWidget(m_btnRevert);

    m_btnDone = new QPushButton(tr("Done"), this);
    m_btnDone->setProperty("qvantaAccent", true);
    m_btnDone->setDefault(true);
    connect(m_btnDone, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout->addWidget(m_btnDone);

    rootLayout->addLayout(footerLayout);
}

void QVantaThemeGalleryDialog::populateAutoCombos()
{
    m_syncing = true;
    m_comboAutoLight->clear();
    m_comboAutoDark->clear();

    const QList<QVantaTheme::Preset> &presets = QVantaTheme::builtInPresets();

    // Put matching light presets first in Light combo, dark presets first in Dark combo
    for (const QVantaTheme::Preset &preset : presets)
    {
        if (!preset.isDark)
            m_comboAutoLight->addItem(preset.name, preset.id);
    }
    m_comboAutoLight->insertSeparator(m_comboAutoLight->count());
    for (const QVantaTheme::Preset &preset : presets)
    {
        if (preset.isDark)
            m_comboAutoLight->addItem(preset.name, preset.id);
    }

    for (const QVantaTheme::Preset &preset : presets)
    {
        if (preset.isDark)
            m_comboAutoDark->addItem(preset.name, preset.id);
    }
    m_comboAutoDark->insertSeparator(m_comboAutoDark->count());
    for (const QVantaTheme::Preset &preset : presets)
    {
        if (!preset.isDark)
            m_comboAutoDark->addItem(preset.name, preset.id);
    }

    m_syncing = false;
}

void QVantaThemeGalleryDialog::populateCards()
{
    auto *flowLayout = static_cast<FlowLayout *>(m_cardsContainer->layout());
    const QList<QVantaTheme::Preset> &presets = QVantaTheme::builtInPresets();

    for (const QVantaTheme::Preset &preset : presets)
    {
        auto *card = new QVantaThemeCardWidget(preset, m_cardsContainer);
        connect(card, &QVantaThemeCardWidget::clicked, this, [](const QString &presetId)
        {
            if (auto *engine = QVantaThemeEngine::instance())
                engine->selectPreset(presetId);
        });
        connect(card, &QVantaThemeCardWidget::assignAutoDarkRequested, this, [](const QString &presetId)
        {
            if (auto *engine = QVantaThemeEngine::instance())
                engine->setAutoPresetPair(engine->autoLightPresetId(), presetId);
        });
        connect(card, &QVantaThemeCardWidget::assignAutoLightRequested, this, [](const QString &presetId)
        {
            if (auto *engine = QVantaThemeEngine::instance())
                engine->setAutoPresetPair(presetId, engine->autoDarkPresetId());
        });

        flowLayout->addWidget(card);
        m_cards.append(card);
    }
}

void QVantaThemeGalleryDialog::syncFromEngine()
{
    const auto *engine = QVantaThemeEngine::instance();
    if (!engine)
        return;

    m_syncing = true;

    const QVantaTheme::ThemeMode mode = engine->themeMode();
    const QString activeId = engine->isBuiltInThemeActive() ? engine->activePreset().id : QString();
    const QString autoDarkId = engine->autoDarkPresetId();
    const QString autoLightId = engine->autoLightPresetId();
    const QVantaTheme::ProgressBarStyle progressSetting = engine->progressBarStyleSetting();

    m_checkAutoSystem->setChecked(mode == QVantaTheme::ThemeMode::AutoSystem);
    m_btnSystemNative->setChecked(mode == QVantaTheme::ThemeMode::SystemNative);
#ifdef Q_OS_MACOS
    if (m_checkMacVibrancy)
    {
        m_checkMacVibrancy->setChecked(engine->macSidebarVibrancyEnabled());
        m_checkMacVibrancy->setEnabled(mode != QVantaTheme::ThemeMode::External);
    }
#endif
#ifdef Q_OS_WIN
    if (m_comboWinBackdrop)
    {
        if (const int idx = m_comboWinBackdrop->findData(QVariant::fromValue(engine->windowsBackdrop())); idx >= 0)
            m_comboWinBackdrop->setCurrentIndex(idx);
        m_comboWinBackdrop->setEnabled(engine->isBuiltInThemeActive());
    }
#endif

    if (const int idx = m_comboAutoLight->findData(autoLightId); idx >= 0)
        m_comboAutoLight->setCurrentIndex(idx);
    if (const int idx = m_comboAutoDark->findData(autoDarkId); idx >= 0)
        m_comboAutoDark->setCurrentIndex(idx);

    if (auto *progressBtn = m_progressGroup->button(static_cast<int>(progressSetting)))
        progressBtn->setChecked(true);

    if (m_densityGroup)
    {
        if (auto *densityBtn = m_densityGroup->button(static_cast<int>(engine->layoutDensity())))
            densityBtn->setChecked(true);
    }

    const bool hasCustomAccent = engine->customAccentEnabled();
    const QColor customAccent = hasCustomAccent ? engine->customAccentColor() : QColor {};
    const QString ringColor = engine->activePreset().textPrimary.name(QColor::HexRgb);
    const QString idleBorder = engine->activePreset().border.name(QColor::HexRgb);
    bool matchedSwatch = false;

    if (m_btnDefaultAccent)
        m_btnDefaultAccent->setChecked(!hasCustomAccent);

    for (QPushButton *swatchBtn : m_accentSwatchButtons)
    {
        const QString hexStr = swatchBtn->property("qvantaSwatchHex").toString();
        const bool selected = hasCustomAccent && (customAccent.name(QColor::HexRgb).compare(hexStr, Qt::CaseInsensitive) == 0);
        if (selected)
            matchedSwatch = true;
        swatchBtn->setChecked(selected);
        swatchBtn->setStyleSheet(u"QPushButton { background-color: %1; border: %2px solid %3; border-radius: 11px; padding: 0px; min-height: 0px; }"_s
            .arg(hexStr, selected ? u"2"_s : u"1"_s, selected ? ringColor : idleBorder));
    }

    if (m_btnCustomAccent)
    {
        m_btnCustomAccent->setChecked(hasCustomAccent && !matchedSwatch);
        if (hasCustomAccent && !matchedSwatch)
            m_btnCustomAccent->setText(customAccent.name(QColor::HexRgb).toUpper());
        else
            m_btnCustomAccent->setText(tr("Custom..."));
    }

    for (QVantaThemeCardWidget *card : m_cards)
    {
        const QString &id = card->preset().id;
        card->setCardState(
            (id == activeId),
            (id == autoDarkId),
            (id == autoLightId),
            progressSetting);
    }

    if (mode == QVantaTheme::ThemeMode::AutoSystem)
    {
        const QVantaTheme::Preset &active = engine->activePreset();
        m_subtitleLabel->setText(tr("Auto System active (%1) · %2 · Instant zero-restart switching")
            .arg(active.name, progressStyleLabel(engine->effectiveProgressBarStyle())));
    }
    else if (mode == QVantaTheme::ThemeMode::FixedPreset)
    {
        const QVantaTheme::Preset &active = engine->activePreset();
        m_subtitleLabel->setText(tr("Active preset: %1 · %2 · Click any theme to switch live")
            .arg(active.name, progressStyleLabel(engine->effectiveProgressBarStyle())));
    }
    else if (mode == QVantaTheme::ThemeMode::External)
    {
        const Path extPath = Preferences::instance()->customUIThemePath();
        m_subtitleLabel->setText(tr("External theme active: %1").arg(extPath.filename()));
    }
    else
    {
        m_subtitleLabel->setText(tr("System Native Qt style active · Click any card to enable qVanta theming"));
    }

    m_footerStatusLabel->setText(tr("Tip: Right-click any card to assign it to your Auto Light/Dark pair."));

    m_syncing = false;
}

void QVantaThemeGalleryDialog::applyFilter(const GalleryFilter filter)
{
    m_filter = filter;
    for (QVantaThemeCardWidget *card : m_cards)
    {
        bool visible = true;
        switch (filter)
        {
        case GalleryFilter::All:
            visible = true;
            break;
        case GalleryFilter::Reference:
            visible = (card->preset().category == QVantaTheme::PresetCategory::Reference);
            break;
        case GalleryFilter::Dark:
            visible = card->preset().isDark;
            break;
        case GalleryFilter::Light:
            visible = !card->preset().isDark;
            break;
        }
        card->setVisible(visible);
    }

    m_cardsContainer->adjustSize();
}

void QVantaThemeGalleryDialog::chooseExternalThemeFile()
{
    const Path currentPath = Preferences::instance()->customUIThemePath();
    const QString initialDir = currentPath.isEmpty() ? QDir::homePath() : currentPath.parentPath().data();

    const QString selected = QFileDialog::getOpenFileName(
        this,
        tr("Select External UI Theme File"),
        initialDir,
        tr("qBittorrent UI Theme files (*.qbtheme config.json)"));

    if (selected.isEmpty())
        return;

    if (auto *engine = QVantaThemeEngine::instance())
        engine->selectExternalTheme(Path(selected));
}

void QVantaThemeGalleryDialog::exportThemeProfile()
{
    const auto *engine = QVantaThemeEngine::instance();
    if (!engine)
        return;

    const QString defaultFile = QDir::homePath() + u"/qvanta-theme-profile.json"_s;
    const QString targetPath = QFileDialog::getSaveFileName(
        this,
        tr("Export qVanta Theme Profile"),
        defaultFile,
        tr("qVanta Theme Profile (*.json)"));

    if (targetPath.isEmpty())
        return;

    QFile file(targetPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        QMessageBox::warning(this, tr("Export Failed"),
            tr("Could not write theme profile to \"%1\": %2").arg(targetPath, file.errorString()));
        return;
    }

    const QByteArray payload = QVantaThemeEngine::exportThemeProfileJson(engine->captureSnapshot());
    if (file.write(payload) != payload.size())
    {
        QMessageBox::warning(this, tr("Export Failed"),
            tr("Failed to write complete theme profile to \"%1\".").arg(targetPath));
        return;
    }

    m_footerStatusLabel->setText(tr("Theme profile exported to %1").arg(Path(targetPath).filename()));
}

void QVantaThemeGalleryDialog::importThemeProfile()
{
    auto *engine = QVantaThemeEngine::instance();
    if (!engine)
        return;

    const QString sourcePath = QFileDialog::getOpenFileName(
        this,
        tr("Import qVanta Theme Profile"),
        QDir::homePath(),
        tr("qVanta Theme Profile (*.json)"));

    if (sourcePath.isEmpty())
        return;

    QFile file(sourcePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(this, tr("Import Failed"),
            tr("Could not read theme profile \"%1\": %2").arg(sourcePath, file.errorString()));
        return;
    }

    // Cap profile read at 256 KiB to protect against accidentally opening huge files
    const QByteArray raw = file.read(256 * 1024);
    QString parseError;
    const std::optional<QVantaThemeEngine::ThemeSnapshot> parsed =
        QVantaThemeEngine::parseThemeProfileJson(raw, &parseError);
    if (!parsed)
    {
        QMessageBox::warning(this, tr("Invalid Theme Profile"), parseError);
        return;
    }

    engine->restoreSnapshot(*parsed);
    m_footerStatusLabel->setText(tr("Imported theme profile from %1").arg(Path(sourcePath).filename()));
}
