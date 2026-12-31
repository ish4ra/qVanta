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

#include "qvantaiconengine.h"

#include <cmath>

#include <QFile>
#include <QGuiApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>

#include "base/global.h"

using namespace Qt::Literals::StringLiterals;

namespace QVantaTheme
{
    namespace
    {
        QColor blendColors(const QColor &a, const QColor &b, const qreal ratio)
        {
            const qreal inv = 1.0 - ratio;
            return QColor::fromRgbF(
                (a.redF() * inv) + (b.redF() * ratio),
                (a.greenF() * inv) + (b.greenF() * ratio),
                (a.blueF() * inv) + (b.blueF() * ratio),
                (a.alphaF() * inv) + (b.alphaF() * ratio)
            );
        }

        QColor modeAdjustedSemantic(const QColor &baseColor, const IconPalette &palette, const QIcon::Mode mode)
        {
            switch (mode)
            {
            case QIcon::Disabled:
                return palette.disabled;
            case QIcon::Active:
                return blendColors(baseColor, palette.active, 0.22);
            case QIcon::Selected:
                return blendColors(baseColor, palette.selected, 0.18);
            case QIcon::Normal:
            default:
                return baseColor;
            }
        }

        QColor resolveSingleToneColor(const QString &iconId, const IconPalette &palette, const QIcon::Mode mode)
        {
            // Semantic status & toolbar icons keep tasteful accent colors tailored to the active preset
            if ((iconId == u"downloading") || (iconId == u"torrent-start") || (iconId == u"torrent-start-forced")
                || (iconId == u"connected") || (iconId == u"security-high") || (iconId == u"task-complete")
                || (iconId == u"list-add") || (iconId == u"filter-all"))
            {
                return modeAdjustedSemantic(palette.downloading, palette, mode);
            }

            if (iconId == u"stalledDL")
                return modeAdjustedSemantic(blendColors(palette.downloading, palette.normal, 0.25), palette, mode);

            if ((iconId == u"upload") || (iconId == u"tags"))
                return modeAdjustedSemantic(palette.seeding, palette, mode);

            if (iconId == u"stalledUP")
                return modeAdjustedSemantic(palette.warning, palette, mode);

            if (iconId == u"checked-completed")
                return modeAdjustedSemantic(palette.downloading, palette, mode);

            if ((iconId == u"queued") || (iconId == u"directory") || (iconId == u"view-categories")
                || (iconId == u"folder-new") || (iconId == u"folder-remote") || (iconId == u"set-location"))
            {
                return modeAdjustedSemantic(palette.queued, palette, mode);
            }

            if (iconId == u"force-recheck")
                return modeAdjustedSemantic(palette.checking, palette, mode);

            if ((iconId == u"error") || (iconId == u"tracker-error") || (iconId == u"disconnected")
                || (iconId == u"ip-blocked") || (iconId == u"task-reject") || (iconId == u"list-remove"))
            {
                return modeAdjustedSemantic(palette.error, palette, mode);
            }

            if ((iconId == u"dialog-warning") || (iconId == u"tracker-warning")
                || (iconId == u"firewalled") || (iconId == u"security-low")
                || (iconId == u"insert-link") || (iconId == u"torrent-stop") || (iconId == u"pause-session")
                || (iconId == u"object-locked"))
            {
                return modeAdjustedSemantic(palette.warning, palette, mode);
            }

            if ((iconId == u"stopped") || (iconId == u"paused") || (iconId == u"trackerless") || (iconId == u"rss_read_article"))
                return modeAdjustedSemantic(palette.paused, palette, mode);

            if ((iconId == u"rss_unread_article") || (iconId == u"wallet-open"))
                return modeAdjustedSemantic(palette.accent, palette, mode);

            // Neutral UI chrome (queue arrows, settings, preferences, navigation)
            switch (mode)
            {
            case QIcon::Disabled:
                return palette.disabled;
            case QIcon::Active:
                return palette.active;
            case QIcon::Selected:
                return palette.selected;
            case QIcon::Normal:
            default:
                return palette.normal;
            }
        }

        QString replaceHexToken(QString svgText, const QString &hexPattern, const QColor &targetColor)
        {
            const QRegularExpression re(hexPattern, QRegularExpression::CaseInsensitiveOption);
            return svgText.replace(re, targetColor.name(QColor::HexRgb));
        }

        QString replaceAllHexTokens(QString svgText, const QColor &targetColor)
        {
            static const QRegularExpression allHexRegex(u"#[0-9a-fA-F]{3}(?:[0-9a-fA-F]{3})?\\b"_s);
            return svgText.replace(allHexRegex, targetColor.name(QColor::HexRgb));
        }
    }

    IconPalette IconPalette::fromPreset(const Preset &preset)
    {
        return IconPalette {
            .normal = preset.iconDefault,
            .active = preset.iconActive,
            .selected = preset.activeText,
            .disabled = preset.iconMuted,
            .downloading = preset.statusDownloading,
            .seeding = preset.statusSeeding,
            .completed = preset.statusCompleted,
            .paused = preset.statusPaused,
            .queued = preset.statusQueued,
            .checking = preset.statusChecking,
            .error = preset.statusError,
            .warning = preset.statusWarning,
            .accent = preset.accent
        };
    }

    SvgIconEngine::SvgIconEngine(const QString &iconId, const QString &svgPath, const IconPalette &palette)
        : m_iconId {iconId}
        , m_svgPath {svgPath}
        , m_palette {palette}
    {
        QFile file(m_svgPath);
        if (file.open(QIODevice::ReadOnly))
            m_sourceSvg = file.readAll();
    }

    SvgIconEngine::SvgIconEngine(const SvgIconEngine &other)
        : QIconEngine(other)
        , m_iconId {other.m_iconId}
        , m_svgPath {other.m_svgPath}
        , m_palette {other.m_palette}
        , m_sourceSvg {other.m_sourceSvg}
    {
    }

    bool SvgIconEngine::isUntouchedBrandIcon(const QString &iconId)
    {
        return (iconId == u"qbittorrent")
            || (iconId == u"qbittorrent_mac")
            || (iconId == u"qbittorrent-tray")
            || (iconId == u"qbittorrent-tray-mono")
            || (iconId == u"qbittorrent-tray-light")
            || (iconId == u"qbittorrent-tray-dark")
            || (iconId == u"fileicon");
    }

    QByteArray SvgIconEngine::recolorSvgData(const QString &iconId, const QByteArray &svgData, const IconPalette &palette, const QIcon::Mode mode)
    {
        if (svgData.isEmpty() || isUntouchedBrandIcon(iconId))
            return svgData;

        QString svgText = QString::fromUtf8(svgData);

        const QColor neutralTone = (mode == QIcon::Disabled)
            ? palette.disabled
            : ((mode == QIcon::Active) ? palette.active
                : ((mode == QIcon::Selected) ? palette.selected : palette.normal));

        // Dual-color semantic icons preserve distinct primary/secondary visual cues
        if (iconId == u"filter-active")
        {
            svgText = replaceHexToken(svgText, u"#008000\\b"_s, modeAdjustedSemantic(palette.downloading, palette, mode));
            svgText = replaceHexToken(svgText, u"#4169e1\\b"_s, modeAdjustedSemantic(palette.seeding, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"filter-stalled")
        {
            svgText = replaceHexToken(svgText, u"#3cb371\\b"_s, modeAdjustedSemantic(palette.downloading, palette, mode));
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, modeAdjustedSemantic(palette.seeding, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"slow")
        {
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#f00\\b"_s, modeAdjustedSemantic(palette.warning, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"slow_off")
        {
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#32cd32\\b"_s, modeAdjustedSemantic(palette.downloading, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"torrent-magnet")
        {
            svgText = replaceHexToken(svgText, u"#808080\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#f00\\b"_s, modeAdjustedSemantic(palette.error, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"peers-add")
        {
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#008000\\b"_s, modeAdjustedSemantic(palette.downloading, palette, mode));
            return svgText.toUtf8();
        }

        if (iconId == u"peers-remove")
        {
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#f00\\b"_s, modeAdjustedSemantic(palette.error, palette, mode));
            return svgText.toUtf8();
        }

        if ((iconId == u"chart-line") || (iconId == u"view-statistics") || (iconId == u"mail-inbox"))
        {
            svgText = replaceHexToken(svgText, u"#1e90ff\\b"_s, neutralTone);
            svgText = replaceHexToken(svgText, u"#(?:008000|32cd32)\\b"_s, modeAdjustedSemantic(palette.accent, palette, mode));
            return svgText.toUtf8();
        }

        const QColor targetColor = resolveSingleToneColor(iconId, palette, mode);
        svgText = replaceAllHexTokens(svgText, targetColor);
        return svgText.toUtf8();
    }

    QPixmap SvgIconEngine::renderPixmap(const QSize &size, const qreal scale, const QIcon::Mode mode)
    {
        if (size.isEmpty() || m_sourceSvg.isEmpty())
            return {};

        const qreal effectiveScale = std::max<qreal>(1.0, scale);
        const QString cacheKey = u"%1x%2@%3:%4"_s.arg(size.width()).arg(size.height())
            .arg(static_cast<int>(std::lround(effectiveScale * 100.0)))
            .arg(static_cast<int>(mode));

        if (const auto iter = m_cache.constFind(cacheKey); iter != m_cache.cend())
            return *iter;

        const QSize pixelSize(
            std::max(1, static_cast<int>(std::lround(size.width() * effectiveScale))),
            std::max(1, static_cast<int>(std::lround(size.height() * effectiveScale))));

        QPixmap pixmap(pixelSize);
        pixmap.setDevicePixelRatio(effectiveScale);
        pixmap.fill(Qt::transparent);

        const QByteArray themedSvg = recolorSvgData(m_iconId, m_sourceSvg, m_palette, mode);
        QSvgRenderer renderer(themedSvg);
        if (renderer.isValid())
        {
            renderer.setAspectRatioMode(Qt::KeepAspectRatio);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            if ((mode == QIcon::Disabled) && isUntouchedBrandIcon(m_iconId))
                painter.setOpacity(0.45);
            renderer.render(&painter, QRectF(QPointF(0.0, 0.0), QSizeF(size)));
        }

        m_cache.insert(cacheKey, pixmap);
        return pixmap;
    }

    void SvgIconEngine::paint(QPainter *painter, const QRect &rect, const QIcon::Mode mode, [[maybe_unused]] const QIcon::State state)
    {
        if (!painter || rect.isEmpty())
            return;

        const qreal dpr = (painter->device() != nullptr) ? painter->device()->devicePixelRatioF() : 1.0;
        const QPixmap pm = renderPixmap(rect.size(), dpr, mode);
        if (!pm.isNull())
            painter->drawPixmap(rect, pm);
    }

    QPixmap SvgIconEngine::pixmap(const QSize &size, const QIcon::Mode mode, const QIcon::State state)
    {
        const qreal dpr = (qApp != nullptr) ? qApp->devicePixelRatio() : 1.0;
        return scaledPixmap(size, mode, state, dpr);
    }

    QPixmap SvgIconEngine::scaledPixmap(const QSize &size, const QIcon::Mode mode, [[maybe_unused]] const QIcon::State state, const qreal scale)
    {
        return renderPixmap(size, scale, mode);
    }

    QIconEngine *SvgIconEngine::clone() const
    {
        return new SvgIconEngine(*this);
    }

    QString SvgIconEngine::key() const
    {
        return u"QVantaSvgIconEngine"_s;
    }

    QIcon createDynamicSvgIcon(const QString &iconId, const QString &iconPath, const Preset &preset)
    {
        if (iconPath.isEmpty())
            return {};

        if (!iconPath.endsWith(u".svg"_s, Qt::CaseInsensitive) || SvgIconEngine::isUntouchedBrandIcon(iconId))
            return QIcon(iconPath);

        return QIcon(new SvgIconEngine(iconId, iconPath, IconPalette::fromPreset(preset)));
    }
}
