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

#include "qvantasupportdialog.h"

#include <algorithm>

#include <QDesktopServices>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "base/global.h"
#include "gui/uithememanager.h"
#include "qvantathemeengine.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QIcon makeChannelIcon(const QColor &color)
    {
        QPixmap pm(24, 24);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);

        QColor bg = color;
        bg.setAlpha(36);
        p.setPen(QPen(color, 1.4));
        p.setBrush(bg);
        p.drawRoundedRect(QRectF(1.5, 1.5, 21.0, 21.0), 7.0, 7.0);

        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(12.0, 12.0), 4.5, 4.5);
        p.end();
        return QIcon(pm);
    }
}

QList<QVantaSupportDialog::SupportChannel> QVantaSupportDialog::supportChannels()
{
    return {
        {
            .id = u"github-sponsors"_s,
            .name = tr("GitHub Sponsors"),
            .subtitle = tr("Monthly or one-time sponsorship · github.com/sponsors/ish4ra"),
            .url = u"https://github.com/sponsors/ish4ra"_s,
            .badgeColor = QColor(u"#EA4AAA"_s)
        },
        {
            .id = u"ko-fi"_s,
            .name = tr("Ko-fi"),
            .subtitle = tr("Quick one-time coffee tip · ko-fi.com/ish4ra"),
            .url = u"https://ko-fi.com/ish4ra"_s,
            .badgeColor = QColor(u"#29ABE0"_s)
        },
        {
            .id = u"patreon"_s,
            .name = tr("Patreon"),
            .subtitle = tr("Ongoing membership & project updates · patreon.com/c/ish4ra"),
            .url = u"https://www.patreon.com/c/ish4ra"_s,
            .badgeColor = QColor(u"#FF424D"_s)
        }
    };
}

QVantaSupportDialog::QVantaSupportDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Support qVanta"));
    setMinimumWidth(460);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 22, 24, 20);
    rootLayout->setSpacing(12);

    // Header row
    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(14);

    m_emblemLabel = new QLabel(this);
    m_emblemLabel->setFixedSize(48, 48);
    headerLayout->addWidget(m_emblemLabel);

    auto *headerTextLayout = new QVBoxLayout;
    headerTextLayout->setSpacing(3);

    m_titleLabel = new QLabel(tr("Support qVanta"), this);
    QFont titleFont = font();
    titleFont.setPointSizeF(std::max(13.0, titleFont.pointSizeF() + 3.0));
    titleFont.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(titleFont);
    headerTextLayout->addWidget(m_titleLabel);

    m_subtitleLabel = new QLabel(
        tr("qVanta is free, ad-free, and open source (GPL-2.0-or-later). Your support funds ongoing macOS, Windows, Linux, and Android development."),
        this);
    m_subtitleLabel->setWordWrap(true);
    headerTextLayout->addWidget(m_subtitleLabel);

    headerLayout->addLayout(headerTextLayout, 1);
    rootLayout->addLayout(headerLayout);

    rootLayout->addSpacing(4);

    // Clickable channel cards
    for (const SupportChannel &channel : supportChannels())
    {
        QString buttonSubtitle = channel.subtitle;
        buttonSubtitle.replace(u"&"_s, u"&&"_s);
        auto *btn = new QPushButton(makeChannelIcon(channel.badgeColor),
            u"%1\n%2"_s.arg(channel.name, buttonSubtitle), this);
        btn->setProperty("qvantaSupportCard", true);
        btn->setProperty("qvantaSupportUrl", channel.url);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIconSize(QSize(24, 24));
        btn->setMinimumHeight(54);
        btn->setToolTip(channel.url);
        const QString url = channel.url;
        connect(btn, &QPushButton::clicked, this, [url]
        {
            QDesktopServices::openUrl(QUrl(url));
        });
        rootLayout->addWidget(btn);
        m_channelButtons.append(btn);
    }

    rootLayout->addSpacing(4);

    auto *footerLayout = new QHBoxLayout;
    m_footerLabel = new QLabel(tr("Thank you for supporting independent open-source software."), this);
    QFont footerFont = font();
    footerFont.setPointSizeF(std::max(8.5, footerFont.pointSizeF() - 1.0));
    m_footerLabel->setFont(footerFont);
    footerLayout->addWidget(m_footerLabel, 1);

    auto *closeBtn = new QPushButton(tr("Close"), this);
    closeBtn->setProperty("qvantaAccent", true);
    closeBtn->setDefault(true);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout->addWidget(closeBtn);

    rootLayout->addLayout(footerLayout);

    refreshTheme();
    if (const auto *themeManager = UIThemeManager::instance())
        connect(themeManager, &UIThemeManager::themeChanged, this, &QVantaSupportDialog::refreshTheme);

    adjustSize();
}

void QVantaSupportDialog::refreshTheme()
{
    const auto *engine = QVantaThemeEngine::instance();
    const bool builtIn = engine && engine->isBuiltInThemeActive();
    const QColor textPrimary = builtIn ? engine->activePreset().textPrimary : palette().color(QPalette::Text);
    const QColor textSecondary = builtIn ? engine->activePreset().textSecondary : palette().color(QPalette::PlaceholderText);
    const QColor textMuted = builtIn ? engine->activePreset().textMuted : palette().color(QPalette::PlaceholderText);
    const QColor cardBg = builtIn ? engine->activePreset().card : palette().color(QPalette::Base);
    const QColor hoverBg = builtIn ? engine->activePreset().hover : palette().color(QPalette::AlternateBase);
    const QColor borderCol = builtIn ? engine->activePreset().border : palette().color(QPalette::Mid);
    const QColor accentCol = builtIn ? engine->activePreset().accent : palette().color(QPalette::Highlight);

    QPixmap emblem;
    if (const auto *themeManager = UIThemeManager::instance())
        emblem = themeManager->getScaledPixmap(u"qbittorrent"_s, 32);

    const qreal dpr = std::max<qreal>(1.0, devicePixelRatioF());
    const int size = 48;
    QPixmap badge(static_cast<int>(size * dpr), static_cast<int>(size * dpr));
    badge.setDevicePixelRatio(dpr);
    badge.fill(Qt::transparent);

    QPainter bp(&badge);
    bp.setRenderHint(QPainter::Antialiasing, true);
    bp.setPen(QPen(borderCol, 1.0));
    bp.setBrush(cardBg);
    bp.drawRoundedRect(QRectF(1.0, 1.0, size - 2.0, size - 2.0), 13.0, 13.0);

    if (!emblem.isNull())
    {
        const QSizeF logicalSize = QSizeF(emblem.size()) / emblem.devicePixelRatio();
        bp.drawPixmap(QPointF((size - logicalSize.width()) / 2.0, (size - logicalSize.height()) / 2.0), emblem);
    }
    else
    {
        bp.setPen(QPen(accentCol, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath chevron;
        chevron.moveTo(15.0, 16.0);
        chevron.lineTo(24.0, 27.5);
        chevron.lineTo(33.0, 16.0);
        bp.drawPath(chevron);
        bp.drawLine(QPointF(14.5, 33.0), QPointF(33.5, 33.0));
    }
    bp.end();
    m_emblemLabel->setPixmap(badge);

    m_titleLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textPrimary.name(QColor::HexRgb)));
    m_subtitleLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textSecondary.name(QColor::HexRgb)));
    m_footerLabel->setStyleSheet(u"QLabel { color: %1; background: transparent; }"_s.arg(textMuted.name(QColor::HexRgb)));

    const QString cardCss = uR"(
QPushButton[qvantaSupportCard="true"] {
    text-align: left;
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: 10px;
    padding: 10px 14px;
    font-weight: 500;
}
QPushButton[qvantaSupportCard="true"]:hover {
    background-color: %4;
    border-color: %5;
}
)"_s.arg(cardBg.name(QColor::HexRgb), textPrimary.name(QColor::HexRgb),
         borderCol.name(QColor::HexRgb), hoverBg.name(QColor::HexRgb), accentCol.name(QColor::HexRgb));

    for (QPushButton *btn : m_channelButtons)
        btn->setStyleSheet(cardCss);
}
