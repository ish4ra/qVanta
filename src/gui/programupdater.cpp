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

#include "programupdater.h"

#include <algorithm>
#include <array>

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QtEnvironmentVariables>
#include <QtSystemDetection>

#include "base/global.h"
#include "base/version.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QString releasesApiUrl()
    {
        return u"https://api.github.com/repos/ish4ra/qVanta/releases?per_page=15"_s;
    }

    QString fallbackReleasesUrl()
    {
        return u"https://github.com/ish4ra/qVanta/releases"_s;
    }

    struct ParsedSemVer
    {
        bool valid = false;
        std::array<int, 4> core {0, 0, 0, 0};
        QStringList prerelease;
    };

    ParsedSemVer parseSemVer(const QString &raw)
    {
        ParsedSemVer out;
        QString text = raw.trimmed();
        if (text.startsWith(u'v', Qt::CaseInsensitive))
            text.remove(0, 1);

        const qsizetype plusIdx = text.indexOf(u'+');
        if (plusIdx >= 0)
            text.truncate(plusIdx);

        QString corePart = text;
        QString prePart;
        const qsizetype dashIdx = text.indexOf(u'-');
        if (dashIdx >= 0)
        {
            corePart = text.left(dashIdx);
            prePart = text.mid(dashIdx + 1);
        }

        const QStringList coreTokens = corePart.split(u'.', Qt::KeepEmptyParts);
        if ((coreTokens.size() < 2) || (coreTokens.size() > 4))
            return out;

        for (qsizetype i = 0; i < coreTokens.size(); ++i)
        {
            bool ok = false;
            const int val = coreTokens.at(i).toInt(&ok);
            if (!ok || (val < 0))
                return out;
            out.core[static_cast<std::size_t>(i)] = val;
        }

        if (!prePart.isEmpty())
            out.prerelease = prePart.split(u'.', Qt::SkipEmptyParts);

        out.valid = true;
        return out;
    }

    QNetworkRequest makeGitHubRequest(const QUrl &url, const bool jsonApi)
    {
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("qVanta/" QVANTA_VERSION " ProgramUpdater (+https://github.com/ish4ra/qVanta)"));
        if (jsonApi)
        {
            request.setRawHeader(QByteArrayLiteral("Accept"), QByteArrayLiteral("application/vnd.github+json"));
            request.setRawHeader(QByteArrayLiteral("X-GitHub-Api-Version"), QByteArrayLiteral("2022-11-28"));
        }
        return request;
    }

    int scoreAssetForPlatform(const QString &name, const QString &platformId)
    {
        if (name.endsWith(u".sha256"_s, Qt::CaseInsensitive))
            return 0;

        if (platformId == u"macos-arm64"_s)
        {
            if (name.endsWith(u"-macos-arm64.dmg"_s, Qt::CaseInsensitive))
                return 100;
            if (name.endsWith(u".dmg"_s, Qt::CaseInsensitive))
                return 60;
        }
        else if (platformId == u"windows-x64"_s)
        {
            if (name.endsWith(u"-windows-x64-setup.exe"_s, Qt::CaseInsensitive))
                return 100;
            if (name.endsWith(u"-windows-x64-portable.zip"_s, Qt::CaseInsensitive))
                return 60;
        }
        else if (platformId == u"linux-x86_64"_s)
        {
            if (name.endsWith(u"-linux-x86_64.AppImage"_s, Qt::CaseInsensitive))
                return 100;
            if (name.endsWith(u".AppImage"_s, Qt::CaseInsensitive))
                return 60;
        }

        return 0;
    }

    ProgramUpdater::ReleaseAsset selectBestAsset(const QJsonArray &assets, const QString &platformId)
    {
        ProgramUpdater::ReleaseAsset best;
        int bestScore = 0;

        for (const QJsonValue &val : assets)
        {
            if (!val.isObject())
                continue;

            const QJsonObject obj = val.toObject();
            const QString name = obj.value(u"name"_s).toString();
            const int score = scoreAssetForPlatform(name, platformId);
            if (score > bestScore)
            {
                const QUrl downloadUrl(obj.value(u"browser_download_url"_s).toString());
                if (!downloadUrl.isValid() || (downloadUrl.scheme() != u"https"_s))
                    continue;

                bestScore = score;
                best.name = name;
                best.downloadUrl = downloadUrl;
                best.sizeBytes = static_cast<qint64>(obj.value(u"size"_s).toDouble(0.0));
                best.sha256Url.clear();
            }
        }

        if (!best.name.isEmpty())
        {
            const QString shaAssetName = best.name + u".sha256"_s;
            for (const QJsonValue &val : assets)
            {
                if (!val.isObject())
                    continue;

                const QJsonObject obj = val.toObject();
                if (obj.value(u"name"_s).toString().compare(shaAssetName, Qt::CaseInsensitive) == 0)
                {
                    const QUrl shaUrl(obj.value(u"browser_download_url"_s).toString());
                    if (shaUrl.isValid() && (shaUrl.scheme() == u"https"_s))
                        best.sha256Url = shaUrl;
                    break;
                }
            }
        }

        return best;
    }
}

ProgramUpdater::ProgramUpdater(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
}

ProgramUpdater::~ProgramUpdater()
{
    cancelDownload();
    if (m_checkReply)
    {
        m_checkReply->abort();
        m_checkReply->deleteLater();
    }
}

QString ProgramUpdater::currentVersion()
{
    return QStringLiteral(QVANTA_VERSION);
}

QString ProgramUpdater::currentPlatformId()
{
#ifdef Q_OS_MACOS
    return u"macos-arm64"_s;
#elif defined(Q_OS_WIN)
    return u"windows-x64"_s;
#else
    return u"linux-x86_64"_s;
#endif
}

bool ProgramUpdater::isPrereleaseVersion(const QString &version)
{
    const ParsedSemVer parsed = parseSemVer(version);
    return parsed.valid && !parsed.prerelease.isEmpty();
}

int ProgramUpdater::compareVersions(const QString &lhs, const QString &rhs)
{
    const ParsedSemVer a = parseSemVer(lhs);
    const ParsedSemVer b = parseSemVer(rhs);
    if (!a.valid && !b.valid)
        return 0;
    if (!a.valid)
        return -1;
    if (!b.valid)
        return 1;

    for (std::size_t i = 0; i < a.core.size(); ++i)
    {
        if (a.core[i] != b.core[i])
            return (a.core[i] < b.core[i]) ? -1 : 1;
    }

    if (a.prerelease.isEmpty() && b.prerelease.isEmpty())
        return 0;
    if (a.prerelease.isEmpty())
        return 1;
    if (b.prerelease.isEmpty())
        return -1;

    const qsizetype count = std::min(a.prerelease.size(), b.prerelease.size());
    for (qsizetype i = 0; i < count; ++i)
    {
        const QString &segA = a.prerelease.at(i);
        const QString &segB = b.prerelease.at(i);
        bool okA = false;
        bool okB = false;
        const int numA = segA.toInt(&okA);
        const int numB = segB.toInt(&okB);

        if (okA && okB)
        {
            if (numA != numB)
                return (numA < numB) ? -1 : 1;
        }
        else if (okA != okB)
        {
            return okA ? -1 : 1;
        }
        else
        {
            const int cmp = segA.compare(segB, Qt::CaseInsensitive);
            if (cmp != 0)
                return (cmp < 0) ? -1 : 1;
        }
    }

    if (a.prerelease.size() != b.prerelease.size())
        return (a.prerelease.size() < b.prerelease.size()) ? -1 : 1;

    return 0;
}

bool ProgramUpdater::isVersionMoreRecent(const QString &remoteVersion, const QString &current)
{
    return compareVersions(remoteVersion, current) > 0;
}

std::optional<ProgramUpdater::UpdateInfo> ProgramUpdater::parseReleasesJson(
    const QByteArray &jsonData,
    const QString &current,
    const bool includePrereleases,
    const QString &platformId)
{
    QJsonParseError parseError {};
    const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);
    if ((parseError.error != QJsonParseError::NoError) || !doc.isArray())
        return std::nullopt;

    std::optional<UpdateInfo> bestUpdate;
    const QJsonArray releases = doc.array();

    for (const QJsonValue &val : releases)
    {
        if (!val.isObject())
            continue;

        const QJsonObject rel = val.toObject();
        if (rel.value(u"draft"_s).toBool(false))
            continue;

        const QString tagName = rel.value(u"tag_name"_s).toString().trimmed();
        if (tagName.isEmpty())
            continue;

        QString version = tagName;
        if (version.startsWith(u'v', Qt::CaseInsensitive))
            version.remove(0, 1);

        const bool isPre = rel.value(u"prerelease"_s).toBool(false) || isPrereleaseVersion(version);
        if (isPre && !includePrereleases)
            continue;

        if (!isVersionMoreRecent(version, current))
            continue;

        if (bestUpdate.has_value() && (compareVersions(version, bestUpdate->version) <= 0))
            continue;

        UpdateInfo info;
        info.version = version;
        info.tagName = tagName;
        info.title = rel.value(u"name"_s).toString().trimmed();
        if (info.title.isEmpty())
            info.title = u"qVanta "_s + tagName;
        info.releaseNotes = rel.value(u"body"_s).toString().trimmed();
        info.publishedAt = rel.value(u"published_at"_s).toString().trimmed();
        info.htmlUrl = QUrl(rel.value(u"html_url"_s).toString().trimmed());
        if (!info.htmlUrl.isValid())
            info.htmlUrl = QUrl(fallbackReleasesUrl());
        info.isPrerelease = isPre;
        info.asset = selectBestAsset(rel.value(u"assets"_s).toArray(), platformId);

        bestUpdate = std::move(info);
    }

    return bestUpdate;
}

QString ProgramUpdater::extractSha256Hex(const QByteArray &shaFileData)
{
    const QString text = QString::fromUtf8(shaFileData).trimmed();
    static const QRegularExpression re(u"\\b([0-9a-fA-F]{64})\\b"_s);
    const QRegularExpressionMatch match = re.match(text);
    return match.hasMatch() ? match.captured(1).toLower() : QString {};
}

bool ProgramUpdater::isRunningInFlatpak()
{
    return qEnvironmentVariableIsSet("FLATPAK_ID");
}

bool ProgramUpdater::isRunningAsAppImage()
{
    return qEnvironmentVariableIsSet("APPIMAGE");
}

void ProgramUpdater::checkForUpdates(const bool includePrereleases)
{
    if (m_checkReply)
    {
        m_checkReply->abort();
        m_checkReply->deleteLater();
        m_checkReply = nullptr;
    }

    m_includePrereleases = includePrereleases;
    m_hasUpdate = false;
    m_updateInfo = {};
    m_errorMessage.clear();

    const QNetworkRequest request = makeGitHubRequest(QUrl(releasesApiUrl()), true);
    QNetworkReply *reply = m_networkManager->get(request);
    m_checkReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        handleReleasesReply(reply);
    });
}

bool ProgramUpdater::hasUpdate() const
{
    return m_hasUpdate;
}

const ProgramUpdater::UpdateInfo &ProgramUpdater::updateInfo() const
{
    return m_updateInfo;
}

QString ProgramUpdater::errorMessage() const
{
    return m_errorMessage;
}

QString ProgramUpdater::getNewVersion() const
{
    return m_hasUpdate ? m_updateInfo.version : QString {};
}

QString ProgramUpdater::getNewContent() const
{
    return m_hasUpdate ? m_updateInfo.releaseNotes : QString {};
}

QString ProgramUpdater::getNextUpdate() const
{
    return {};
}

bool ProgramUpdater::updateProgram() const
{
    const QUrl target = m_updateInfo.htmlUrl.isValid()
        ? m_updateInfo.htmlUrl
        : QUrl(fallbackReleasesUrl());
    return QDesktopServices::openUrl(target);
}

void ProgramUpdater::downloadUpdate()
{
    if (!m_hasUpdate || !m_updateInfo.asset.downloadUrl.isValid())
    {
        emit downloadFailed(tr("No downloadable update package is available for this platform."));
        return;
    }

    cancelDownload();
    m_expectedSha256.clear();

    if (m_updateInfo.asset.sha256Url.isValid())
    {
        emit downloadStatusChanged(tr("Fetching SHA-256 checksum..."));
        const QNetworkRequest req = makeGitHubRequest(m_updateInfo.asset.sha256Url, false);
        QNetworkReply *reply = m_networkManager->get(req);
        m_downloadReply = reply;
        connect(reply, &QNetworkReply::finished, this, [this, reply]()
        {
            handleSha256Reply(reply);
        });
    }
    else
    {
        startBinaryDownload({});
    }
}

void ProgramUpdater::cancelDownload()
{
    if (m_downloadReply)
    {
        QNetworkReply *reply = m_downloadReply;
        m_downloadReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    cleanupDownloadState(true);
}

bool ProgramUpdater::isDownloading() const
{
    return !m_downloadReply.isNull();
}

void ProgramUpdater::handleReleasesReply(QNetworkReply *reply)
{
    if (reply != m_checkReply)
    {
        reply->deleteLater();
        return;
    }

    m_checkReply = nullptr;

    if (reply->error() != QNetworkReply::NoError)
    {
        m_errorMessage = reply->errorString();
        reply->deleteLater();
        emit updateCheckFinished();
        return;
    }

    const QByteArray payload = reply->readAll();
    reply->deleteLater();

    const auto parsed = parseReleasesJson(payload, currentVersion(), m_includePrereleases, currentPlatformId());
    if (parsed.has_value())
    {
        m_hasUpdate = true;
        m_updateInfo = parsed.value();
    }

    emit updateCheckFinished();
}

void ProgramUpdater::handleSha256Reply(QNetworkReply *reply)
{
    if (reply != m_downloadReply)
    {
        reply->deleteLater();
        return;
    }

    m_downloadReply = nullptr;
    QString expectedSha;

    if (reply->error() == QNetworkReply::NoError)
    {
        expectedSha = extractSha256Hex(reply->readAll());
    }

    reply->deleteLater();

    if (expectedSha.isEmpty())
    {
        emit downloadFailed(tr("Failed to fetch a valid SHA-256 checksum for this release. Update aborted for safety."));
        return;
    }

    startBinaryDownload(expectedSha);
}

void ProgramUpdater::startBinaryDownload(const QString &expectedSha256)
{
    m_expectedSha256 = expectedSha256;

    const QString updatesDirPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + u"/qVanta-updates"_s;
    QDir updatesDir(updatesDirPath);
    if (!updatesDir.exists() && !updatesDir.mkpath(u"."_s))
    {
        emit downloadFailed(tr("Unable to create temporary update directory."));
        return;
    }

    const QString safeFileName = QFileInfo(m_updateInfo.asset.name).fileName();
    if (safeFileName.isEmpty())
    {
        emit downloadFailed(tr("Invalid update asset filename."));
        return;
    }

    m_downloadPath = updatesDir.filePath(safeFileName);
    m_downloadFile = std::make_unique<QFile>(m_downloadPath);
    if (!m_downloadFile->open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        const QString err = m_downloadFile->errorString();
        cleanupDownloadState(true);
        emit downloadFailed(tr("Cannot write update file: %1").arg(err));
        return;
    }

    m_downloadHash.reset();
    emit downloadStatusChanged(tr("Downloading %1...").arg(safeFileName));

    const QNetworkRequest req = makeGitHubRequest(m_updateInfo.asset.downloadUrl, false);
    QNetworkReply *reply = m_networkManager->get(req);
    m_downloadReply = reply;

    connect(reply, &QNetworkReply::readyRead, this, &ProgramUpdater::handleBinaryReadyRead);
    connect(reply, &QNetworkReply::downloadProgress, this, &ProgramUpdater::downloadProgress);
    connect(reply, &QNetworkReply::finished, this, &ProgramUpdater::handleBinaryFinished);
}

void ProgramUpdater::handleBinaryReadyRead()
{
    if (!m_downloadReply || !m_downloadFile)
        return;

    const QByteArray chunk = m_downloadReply->readAll();
    if (chunk.isEmpty())
        return;

    m_downloadHash.addData(chunk);
    if (m_downloadFile->write(chunk) != chunk.size())
    {
        const QString err = m_downloadFile->errorString();
        cancelDownload();
        emit downloadFailed(tr("Disk write error while downloading update: %1").arg(err));
    }
}

void ProgramUpdater::handleBinaryFinished()
{
    if (!m_downloadReply)
        return;

    QNetworkReply *reply = m_downloadReply;
    m_downloadReply = nullptr;

    // Flush any remaining unread bytes before checking status
    if (m_downloadFile && (reply->bytesAvailable() > 0))
    {
        const QByteArray tail = reply->readAll();
        m_downloadHash.addData(tail);
        m_downloadFile->write(tail);
    }

    const QNetworkReply::NetworkError netErr = reply->error();
    const QString netErrStr = reply->errorString();
    reply->deleteLater();

    if (netErr != QNetworkReply::NoError)
    {
        cleanupDownloadState(true);
        if (netErr != QNetworkReply::OperationCanceledError)
            emit downloadFailed(tr("Download failed: %1").arg(netErrStr));
        return;
    }

    if (m_downloadFile)
    {
        m_downloadFile->flush();
        m_downloadFile->close();
        m_downloadFile.reset();
    }

    emit downloadStatusChanged(tr("Verifying SHA-256 checksum..."));
    const QString actualSha = QString::fromLatin1(m_downloadHash.result().toHex()).toLower();
    bool verified = false;

    if (!m_expectedSha256.isEmpty())
    {
        if (actualSha != m_expectedSha256)
        {
            QFile::remove(m_downloadPath);
            m_downloadPath.clear();
            emit downloadFailed(tr("SHA-256 checksum mismatch! Expected %1, got %2. File deleted for safety.")
                .arg(m_expectedSha256.left(16), actualSha.left(16)));
            return;
        }
        verified = true;
    }

    const QString finalPath = m_downloadPath;
    emit downloadFinished(finalPath, verified);
}

void ProgramUpdater::cleanupDownloadState(const bool removePartialFile)
{
    if (m_downloadFile)
    {
        m_downloadFile->close();
        m_downloadFile.reset();
    }
    if (removePartialFile && !m_downloadPath.isEmpty())
    {
        QFile::remove(m_downloadPath);
    }
    m_downloadPath.clear();
}
