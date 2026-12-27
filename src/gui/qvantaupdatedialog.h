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
#include <QString>

class QCheckBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QTextBrowser;

class ProgramUpdater;

class QVantaUpdateDialog final : public QDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaUpdateDialog)

public:
    explicit QVantaUpdateDialog(ProgramUpdater *updater, QWidget *parent = nullptr);
    ~QVantaUpdateDialog() override = default;

private:
    void applyThemeStyling();
    void handlePrimaryAction();
    void handleDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void handleDownloadFinished(const QString &localFilePath, bool sha256Verified);
    void handleDownloadFailed(const QString &error);
    void installDownloadedPackage();

    ProgramUpdater *m_updater = nullptr;
    QString m_downloadedFilePath;

    QLabel *m_emblemLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_versionBadge = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QTextBrowser *m_notesBrowser = nullptr;
    QCheckBox *m_betaChannelCheck = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_copyHelperBtn = nullptr;
    QPushButton *m_skipBtn = nullptr;
    QPushButton *m_githubBtn = nullptr;
    QPushButton *m_laterBtn = nullptr;
    QPushButton *m_primaryBtn = nullptr;
};
