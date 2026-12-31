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

#include <QWidget>

class QLabel;
class QPushButton;
class QResizeEvent;
class QShowEvent;
class QVBoxLayout;

class QVantaEmptyStateOverlay final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaEmptyStateOverlay)

public:
    enum class Mode
    {
        EmptySession,
        NoMatches
    };

    explicit QVantaEmptyStateOverlay(QWidget *parent = nullptr);

    Mode mode() const;
    void setMode(Mode mode);

signals:
    void addMagnetRequested();
    void addTorrentFileRequested();
    void openThemeGalleryRequested();
    void clearFiltersRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void refreshTheme();
    void syncModeVisibility();
    void updateResponsiveLayout();

    Mode m_mode = Mode::EmptySession;
    QVBoxLayout *m_outerLayout = nullptr;
    QVBoxLayout *m_cardLayout = nullptr;
    QWidget *m_card = nullptr;
    QLabel *m_iconLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QLabel *m_shortcutHintLabel = nullptr;
    QPushButton *m_btnAddMagnet = nullptr;
    QPushButton *m_btnAddFile = nullptr;
    QPushButton *m_btnThemeGallery = nullptr;
    QPushButton *m_btnClearFilters = nullptr;
};
