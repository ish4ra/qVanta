/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2006  Christophe Dumez <chris@qbittorrent.org>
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

#include "transferlistdelegate.h"

#include <algorithm>

#include <QModelIndex>

#include "base/preferences.h"
#include "theme/qvantathemeengine.h"
#include "transferlistmodel.h"
#include "uithememanager.h"

TransferListDelegate::TransferListDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
    connect(UIThemeManager::instance(), &UIThemeManager::themeChanged, this, [this]
    {
        m_nameColHeight = -1;
    });
}

QSize TransferListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // Reimplementing sizeHint() because the 'name' column contains text+icon.
    // When that WHOLE column goes out of view(eg user scrolls horizontally)
    // the rows shrink if the text's height is smaller than the icon's height.
    // This happens because icon from the 'name' column is no longer drawn.

    if (m_nameColHeight == -1)
    {
        const QModelIndex nameColumn = index.sibling(index.row(), TransferListModel::TR_NAME);
        m_nameColHeight = QStyledItemDelegate::sizeHint(option, nameColumn).height();
    }

    QSize size = QStyledItemDelegate::sizeHint(option, index);
    int minHeight = std::max(m_nameColHeight, size.height());
    if (const auto *engine = QVantaThemeEngine::instance(); engine && engine->isBuiltInThemeActive())
        minHeight = std::max(minHeight, QVantaTheme::densityMetrics(engine->layoutDensity()).transferRowMinHeight);

    size.setHeight(minHeight);
    return size;
}

void TransferListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const auto *engine = QVantaThemeEngine::instance();
    const bool builtInTheme = engine && engine->isBuiltInThemeActive();

    switch (index.column())
    {
    case TransferListModel::TR_PROGRESS:
        {
            using namespace BitTorrent;

            const auto isEnableState = [](const TorrentState state) -> bool
            {
                switch (state)
                {
                case TorrentState::Error:
                case TorrentState::MissingFiles:
                case TorrentState::StoppedDownloading:
                case TorrentState::Unknown:
                    return false;
                default:
                    return true;
                }
            };

            const auto toProgressState = [](const TorrentState state, const int progressValue) -> ProgressBarPainter::ProgressState
            {
                switch (state)
                {
                case TorrentState::Error:
                case TorrentState::MissingFiles:
                    return ProgressBarPainter::ProgressState::Error;
                case TorrentState::StoppedDownloading:
                case TorrentState::Unknown:
                    return ProgressBarPainter::ProgressState::Paused;
                case TorrentState::Uploading:
                case TorrentState::StalledUploading:
                case TorrentState::ForcedUploading:
                case TorrentState::StoppedUploading:
                    return ProgressBarPainter::ProgressState::Completed;
                default:
                    return (progressValue >= 100)
                        ? ProgressBarPainter::ProgressState::Completed
                        : ProgressBarPainter::ProgressState::Normal;
                }
            };

            const int progress = static_cast<int>(index.data(TransferListModel::UnderlyingDataRole).toReal());

            const QModelIndex statusIndex = index.siblingAtColumn(TransferListModel::TR_STATUS);
            const auto torrentState = statusIndex.data(TransferListModel::UnderlyingDataRole).value<TorrentState>();

            QStyleOptionViewItem customOption {option};
            customOption.state.setFlag(QStyle::State_Enabled, isEnableState(torrentState));
            if (builtInTheme)
                customOption.state.setFlag(QStyle::State_HasFocus, false);

            const QColor color = Preferences::instance()->getProgressBarFollowsTextColor() ? index.data(Qt::ForegroundRole).value<QColor>() : QColor();

            m_progressBarPainter.paint(painter, customOption, index.data().toString(), progress, color, toProgressState(torrentState, progress));
        }
        break;
    default:
        if (builtInTheme)
        {
            QStyleOptionViewItem cleanOption {option};
            cleanOption.state.setFlag(QStyle::State_HasFocus, false);
            QStyledItemDelegate::paint(painter, cleanOption, index);
        }
        else
        {
            QStyledItemDelegate::paint(painter, option, index);
        }
        break;
    }
}
