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

#include <functional>

#include <QColor>
#include <QDialog>
#include <QList>
#include <QString>

class QLabel;
class QLineEdit;
class QListWidget;

struct QVantaCommandItem
{
    QString id {};
    QString title {};
    QString subtitle {};
    QString category {};
    QString shortcut {};
    QString keywords {};
    QColor swatchColor {};
    QColor secondarySwatchColor {};
    std::function<void()> execute {};
};

class QVantaCommandPalette final : public QDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaCommandPalette)

public:
    explicit QVantaCommandPalette(QWidget *parent = nullptr);

    void setItems(QList<QVantaCommandItem> items);
    void setSearchText(const QString &text);
    void openCentered(QWidget *anchor = nullptr);

    int visibleItemCount() const;
    QString selectedItemId() const;
    bool triggerSelected();

    // Pure ranked fuzzy matcher (returns >= 0 for match, -1 for no match)
    static int fuzzyScore(const QString &query, const QVantaCommandItem &item);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void rebuildFilteredList();
    void moveSelection(int delta);
    void activateRow(int row);
    void refreshTheme();

    QList<QVantaCommandItem> m_allItems;
    QList<int> m_filteredIndices;

    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_searchIconLabel = nullptr;
    QLabel *m_escBadgeLabel = nullptr;
    QListWidget *m_listWidget = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QLabel *m_footerHintLabel = nullptr;
    QLabel *m_footerCountLabel = nullptr;
};
