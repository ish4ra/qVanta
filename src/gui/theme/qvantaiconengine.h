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

#pragma once

#include <QByteArray>
#include <QColor>
#include <QHash>
#include <QIcon>
#include <QIconEngine>
#include <QPixmap>
#include <QString>

#include "qvantathemepreset.h"

namespace QVantaTheme
{
    struct IconPalette
    {
        QColor normal;
        QColor active;
        QColor selected;
        QColor disabled;
        QColor downloading;
        QColor seeding;
        QColor completed;
        QColor paused;
        QColor queued;
        QColor checking;
        QColor error;
        QColor warning;
        QColor accent;

        static IconPalette fromPreset(const Preset &preset);
    };

    class SvgIconEngine final : public QIconEngine
    {
    public:
        SvgIconEngine(const QString &iconId, const QString &svgPath, const IconPalette &palette);
        SvgIconEngine(const SvgIconEngine &other);

        void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override;
        QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override;
        QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override;
        QIconEngine *clone() const override;
        QString key() const override;

        static bool isUntouchedBrandIcon(const QString &iconId);
        static QByteArray recolorSvgData(const QString &iconId, const QByteArray &svgData, const IconPalette &palette, QIcon::Mode mode);

    private:
        QPixmap renderPixmap(const QSize &size, qreal scale, QIcon::Mode mode);

        QString m_iconId;
        QString m_svgPath;
        IconPalette m_palette;
        QByteArray m_sourceSvg;
        QHash<QString, QPixmap> m_cache;
    };

    QIcon createDynamicSvgIcon(const QString &iconId, const QString &iconPath, const Preset &preset);
}
