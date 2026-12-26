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

#include <QDialog>
#include <QList>
#include <QWidget>

#include "qvantathemeengine.h"
#include "qvantathemepreset.h"

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QScrollArea;

class QVantaThemeCardWidget final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaThemeCardWidget)

public:
    explicit QVantaThemeCardWidget(const QVantaTheme::Preset &preset, QWidget *parent = nullptr);

    const QVantaTheme::Preset &preset() const;
    void setCardState(bool isActive, bool isAutoDark, bool isAutoLight, QVantaTheme::ProgressBarStyle previewProgressStyle);

    QSize sizeHint() const override;

signals:
    void clicked(const QString &presetId);
    void assignAutoDarkRequested(const QString &presetId);
    void assignAutoLightRequested(const QString &presetId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    const QVantaTheme::Preset m_preset;
    bool m_isActive = false;
    bool m_isAutoDark = false;
    bool m_isAutoLight = false;
    bool m_isHovered = false;
    QVantaTheme::ProgressBarStyle m_previewProgressStyle = QVantaTheme::ProgressBarStyle::FollowTheme;
};

class QVantaThemeGalleryDialog final : public QDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaThemeGalleryDialog)

public:
    explicit QVantaThemeGalleryDialog(QWidget *parent = nullptr);
    ~QVantaThemeGalleryDialog() override;

private:
    enum class GalleryFilter
    {
        All,
        Reference,
        Dark,
        Light
    };

    void setupUi();
    void populateAutoCombos();
    void populateCards();
    void syncFromEngine();
    void applyFilter(GalleryFilter filter);
    void chooseExternalThemeFile();
    void exportThemeProfile();
    void importThemeProfile();

    QVantaThemeEngine::ThemeSnapshot m_initialSnapshot;
    GalleryFilter m_filter = GalleryFilter::All;
    bool m_syncing = false;

    QLabel *m_subtitleLabel = nullptr;
    QLabel *m_footerStatusLabel = nullptr;

    QCheckBox *m_checkAutoSystem = nullptr;
    QComboBox *m_comboAutoLight = nullptr;
    QComboBox *m_comboAutoDark = nullptr;
    QPushButton *m_btnQuickPairs = nullptr;
#ifdef Q_OS_MACOS
    QCheckBox *m_checkMacVibrancy = nullptr;
#endif
#ifdef Q_OS_WIN
    QComboBox *m_comboWinBackdrop = nullptr;
#endif

    QButtonGroup *m_progressGroup = nullptr;
    QButtonGroup *m_densityGroup = nullptr;
    QButtonGroup *m_filterGroup = nullptr;

    QPushButton *m_btnDefaultAccent = nullptr;
    QPushButton *m_btnCustomAccent = nullptr;
    QList<QPushButton *> m_accentSwatchButtons;

    QPushButton *m_btnExternalTheme = nullptr;
    QPushButton *m_btnSystemNative = nullptr;
    QPushButton *m_btnExportProfile = nullptr;
    QPushButton *m_btnImportProfile = nullptr;
    QPushButton *m_btnRevert = nullptr;
    QPushButton *m_btnDone = nullptr;

    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_cardsContainer = nullptr;
    QList<QVantaThemeCardWidget *> m_cards;
};
