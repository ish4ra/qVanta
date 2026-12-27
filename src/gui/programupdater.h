/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
 * Copyright (C) 2021  Mike Tzou (Chocobo1)
 * Copyright (C) 2010  Christophe Dumez <chris@qbittorrent.org>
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

#include <memory>
#include <optional>

#include <QCryptographicHash>
#include <QFile>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

class ProgramUpdater final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ProgramUpdater)

public:
    struct ReleaseAsset
    {
        QString name;
        QUrl downloadUrl;
        qint64 sizeBytes = 0;
        QUrl sha256Url;
    };

    struct UpdateInfo
    {
        QString version;
        QString tagName;
        QString title;
        QString releaseNotes;
        QString publishedAt;
        QUrl htmlUrl;
        bool isPrerelease = false;
        ReleaseAsset asset;
    };

    explicit ProgramUpdater(QObject *parent = nullptr);
    ~ProgramUpdater() override;

    static QString currentVersion();
    static QString currentPlatformId();
    static bool isPrereleaseVersion(const QString &version);
    static int compareVersions(const QString &lhs, const QString &rhs);
    static bool isVersionMoreRecent(const QString &remoteVersion, const QString &current = currentVersion());
    static std::optional<UpdateInfo> parseReleasesJson(
        const QByteArray &jsonData,
        const QString &current = currentVersion(),
        bool includePrereleases = false,
        const QString &platformId = currentPlatformId());
    static QString extractSha256Hex(const QByteArray &shaFileData);
    static bool isRunningInFlatpak();
    static bool isRunningAsAppImage();

    void checkForUpdates(bool includePrereleases = false);
    bool hasUpdate() const;
    const UpdateInfo &updateInfo() const;
    QString errorMessage() const;

    QString getNewVersion() const;
    QString getNewContent() const;
    QString getNextUpdate() const;
    bool updateProgram() const;

    void downloadUpdate();
    void cancelDownload();
    bool isDownloading() const;

signals:
    void updateCheckFinished();
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadStatusChanged(const QString &status);
    void downloadFinished(const QString &localFilePath, bool sha256Verified);
    void downloadFailed(const QString &error);

private:
    void handleReleasesReply(QNetworkReply *reply);
    void startBinaryDownload(const QString &expectedSha256);
    void handleSha256Reply(QNetworkReply *reply);
    void handleBinaryReadyRead();
    void handleBinaryFinished();
    void cleanupDownloadState(bool removePartialFile);

    QNetworkAccessManager *m_networkManager = nullptr;
    QPointer<QNetworkReply> m_checkReply;
    QPointer<QNetworkReply> m_downloadReply;

    bool m_includePrereleases = false;
    bool m_hasUpdate = false;
    UpdateInfo m_updateInfo;
    QString m_errorMessage;

    QString m_expectedSha256;
    QString m_downloadPath;
    std::unique_ptr<QFile> m_downloadFile;
    QCryptographicHash m_downloadHash {QCryptographicHash::Sha256};
};
