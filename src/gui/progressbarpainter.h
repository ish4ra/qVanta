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

#pragma once

#include <QColor>
#include <QFont>
#include <QObject>
#include <QProgressBar>
#include <QRect>

#include "theme/qvantathemepreset.h"

class QPainter;
class QStyleOptionViewItem;

class ProgressBarPainter : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ProgressBarPainter)

public:
    enum class ProgressState
    {
        Normal,
        Completed,
        Paused,
        Error
    };

    explicit ProgressBarPainter(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, int progress, const QColor &color = {}) const;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, int progress, const QColor &color, ProgressState state) const;

    static void paintThinLine(QPainter *painter, const QRect &rect, const QString &text, int progress,
        const QColor &trackColor, const QColor &fillColor, const QColor &textColor, const QFont &font);

    static void paintFilledPill(QPainter *painter, const QRect &rect, const QString &text, int progress,
        const QColor &trackColor, const QColor &borderColor, const QColor &fillColor,
        const QColor &trackTextColor, const QFont &font);

    static QColor contrastingTextColor(const QColor &background);

private:
    void applyUITheme();
    void paintClassic(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, int progress, const QColor &color) const;
    QColor resolveFillColor(const QStyleOptionViewItem &option, int progress, const QColor &color, ProgressState state) const;

    QVantaTheme::ProgressBarStyle m_style = QVantaTheme::ProgressBarStyle::Classic;
    QColor m_chunkColor;
    QColor m_trackColor;
    QColor m_completeColor;
    QColor m_pausedColor;
    QColor m_errorColor;
    QColor m_borderColor;
    QColor m_textColor;
    QColor m_selectedTextColor;
    QColor m_mutedTextColor;

    // for painting progressbar with stylesheet option, a dummy progress bar is required
    QProgressBar m_dummyProgressBar;
};
