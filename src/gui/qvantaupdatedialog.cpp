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

#include "qvantaupdatedialog.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>
#include <QtEnvironmentVariables>
#include <QtSystemDetection>

#include "base/global.h"
#include "base/preferences.h"
#include "gui/programupdater.h"
#include "gui/theme/qvantathemeengine.h"
#include "gui/uithememanager.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QString formatMiB(const qint64 bytes)
    {
        if (bytes <= 0)
            return u"0 B"_s;
        if (bytes < 1024 * 1024)
            return QString::number(static_cast<double>(bytes) / 1024.0, 'f', 1) + u" KiB"_s;
        return QString::number(static_cast<double>(bytes) / (1024.0 * 1024.0), 'f', 1) + u" MiB"_s;
    }
}

QVantaUpdateDialog::QVantaUpdateDialog(ProgramUpdater *updater, QWidget *parent)
    : QDialog(parent)
    , m_updater(updater)
{
    Q_ASSERT(m_updater);

    const auto &info = m_updater->updateInfo();
    setWindowTitle(tr("qVanta Update Available"));
    setMinimumWidth(520);
    setMinimumHeight(420);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 20, 24, 18);
    rootLayout->setSpacing(12);

    // Header
    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(14);

    m_emblemLabel = new QLabel(this);
    m_emblemLabel->setFixedSize(48, 48);
    headerLayout->addWidget(m_emblemLabel);

    auto *headerText = new QVBoxLayout;
    headerText->setSpacing(4);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(8);

    m_titleLabel = new QLabel(tr("qVanta v%1 is available").arg(info.version), this);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);
    titleRow->addWidget(m_titleLabel);

    m_versionBadge = new QLabel(info.isPrerelease ? tr("Pre-release") : tr("Stable"), this);
    m_versionBadge->setAlignment(Qt::AlignCenter);
    titleRow->addWidget(m_versionBadge);
    titleRow->addStretch();
    headerText->addLayout(titleRow);

    const QString packageSummary = !info.asset.name.isEmpty()
        ? tr("Current: v%1  →  New: v%2  ·  Package: %3 (%4)")
            .arg(ProgramUpdater::currentVersion(), info.version, info.asset.name, formatMiB(info.asset.sizeBytes))
        : tr("Current: v%1  →  New: v%2")
            .arg(ProgramUpdater::currentVersion(), info.version);
    m_subtitleLabel = new QLabel(packageSummary, this);
    m_subtitleLabel->setWordWrap(true);
    headerText->addWidget(m_subtitleLabel);

    headerLayout->addLayout(headerText, 1);
    rootLayout->addLayout(headerLayout);

    // Release notes viewer
    m_notesBrowser = new QTextBrowser(this);
    m_notesBrowser->setOpenExternalLinks(true);
    m_notesBrowser->setReadOnly(true);
    m_notesBrowser->setMinimumHeight(180);
    const QString notes = info.releaseNotes.isEmpty()
        ? tr("View full release notes on GitHub.")
        : info.releaseNotes;
    m_notesBrowser->setMarkdown(notes);
    rootLayout->addWidget(m_notesBrowser, 1);

    // Beta channel toggle
    m_betaChannelCheck = new QCheckBox(tr("Include beta / pre-release updates"), this);
    m_betaChannelCheck->setChecked(Preferences::instance()->isBetaUpdateChannelEnabled());
    connect(m_betaChannelCheck, &QCheckBox::toggled, this, [](const bool checked)
    {
        Preferences::instance()->setBetaUpdateChannelEnabled(checked);
    });
    rootLayout->addWidget(m_betaChannelCheck);

    // Progress + status
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);
    rootLayout->addWidget(m_progressBar);

    auto *statusRow = new QHBoxLayout;
    statusRow->setSpacing(8);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setVisible(false);
    statusRow->addWidget(m_statusLabel, 1);

    m_copyHelperBtn = new QPushButton(this);
    m_copyHelperBtn->setVisible(false);
    statusRow->addWidget(m_copyHelperBtn);
    rootLayout->addLayout(statusRow);

    // Footer buttons
    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(8);

    m_skipBtn = new QPushButton(tr("Skip Version"), this);
    connect(m_skipBtn, &QPushButton::clicked, this, [this]()
    {
        Preferences::instance()->setSkippedUpdateVersion(m_updater->updateInfo().version);
        reject();
    });
    buttonRow->addWidget(m_skipBtn);

    m_githubBtn = new QPushButton(tr("Open on GitHub"), this);
    connect(m_githubBtn, &QPushButton::clicked, this, [this]()
    {
        m_updater->updateProgram();
    });
    buttonRow->addWidget(m_githubBtn);

    buttonRow->addStretch();

    m_laterBtn = new QPushButton(tr("Later"), this);
    connect(m_laterBtn, &QPushButton::clicked, this, [this]()
    {
        if (m_updater->isDownloading())
            m_updater->cancelDownload();
        reject();
    });
    buttonRow->addWidget(m_laterBtn);

    m_primaryBtn = new QPushButton(this);
    m_primaryBtn->setDefault(true);
    connect(m_primaryBtn, &QPushButton::clicked, this, &QVantaUpdateDialog::handlePrimaryAction);
    buttonRow->addWidget(m_primaryBtn);

    rootLayout->addLayout(buttonRow);

    if (ProgramUpdater::isRunningInFlatpak())
    {
        m_statusLabel->setText(tr("Installed via Flatpak. Update safely with: flatpak update io.github.ish4ra.qVanta"));
        m_statusLabel->setVisible(true);
        m_copyHelperBtn->setText(tr("Copy Command"));
        m_copyHelperBtn->setVisible(true);
        connect(m_copyHelperBtn, &QPushButton::clicked, this, [this]()
        {
            QApplication::clipboard()->setText(u"flatpak update io.github.ish4ra.qVanta"_s);
            m_copyHelperBtn->setText(tr("Copied!"));
        });
        m_primaryBtn->setText(tr("Open Release Page"));
    }
    else if (!info.asset.downloadUrl.isValid())
    {
        m_statusLabel->setText(tr("No direct installer asset attached yet for this platform. You can view the release on GitHub."));
        m_statusLabel->setVisible(true);
        m_primaryBtn->setText(tr("Open Release Page"));
    }
    else
    {
        m_primaryBtn->setText(tr("Download Update"));
    }

    connect(m_updater, &ProgramUpdater::downloadProgress, this, &QVantaUpdateDialog::handleDownloadProgress);
    connect(m_updater, &ProgramUpdater::downloadStatusChanged, this, [this](const QString &status)
    {
        m_statusLabel->setText(status);
        m_statusLabel->setVisible(true);
    });
    connect(m_updater, &ProgramUpdater::downloadFinished, this, &QVantaUpdateDialog::handleDownloadFinished);
    connect(m_updater, &ProgramUpdater::downloadFailed, this, &QVantaUpdateDialog::handleDownloadFailed);

    applyThemeStyling();
    if (auto *engine = QVantaThemeEngine::instance())
    {
        connect(engine, &QVantaThemeEngine::themeApplied, this, &QVantaUpdateDialog::applyThemeStyling);
    }
}

void QVantaUpdateDialog::applyThemeStyling()
{
    m_emblemLabel->setPixmap(UIThemeManager::instance()->getScaledPixmap(u"qbittorrent"_s, 44));

    QColor accent(u"#38BDF8"_s);
    QColor warning(u"#F59E0B"_s);
    QColor mutedText(u"#94A3B8"_s);
    QColor border(u"#334155"_s);
    QColor surface(u"#151821"_s);

    if (auto *engine = QVantaThemeEngine::instance())
    {
        const auto &preset = engine->activePreset();
        accent = preset.accent;
        warning = preset.statusWarning;
        mutedText = preset.textSecondary;
        border = preset.border;
        surface = preset.card;
    }

    const QColor badgeFg = m_updater->updateInfo().isPrerelease ? warning : accent;
    QColor badgeBg = badgeFg;
    badgeBg.setAlpha(40);
    m_versionBadge->setStyleSheet(
        u"QLabel { background-color: %1; color: %2; border: 1px solid %2; border-radius: 9px; padding: 2px 9px; font-size: 11px; font-weight: 600; }"_s
            .arg(badgeBg.name(QColor::HexArgb), badgeFg.name()));
    m_subtitleLabel->setStyleSheet(u"QLabel { color: %1; font-size: 12px; }"_s.arg(mutedText.name()));
    m_notesBrowser->setStyleSheet(
        u"QTextBrowser { background-color: %1; border: 1px solid %2; border-radius: 10px; padding: 10px; }"_s
            .arg(surface.name(), border.name()));
}

void QVantaUpdateDialog::handlePrimaryAction()
{
    if (ProgramUpdater::isRunningInFlatpak() || !m_updater->updateInfo().asset.downloadUrl.isValid())
    {
        m_updater->updateProgram();
        return;
    }

    if (!m_downloadedFilePath.isEmpty())
    {
        installDownloadedPackage();
        return;
    }

    if (m_updater->isDownloading())
    {
        m_updater->cancelDownload();
        m_progressBar->setVisible(false);
        m_statusLabel->setText(tr("Download cancelled."));
        m_primaryBtn->setText(tr("Download Update"));
        return;
    }

    m_progressBar->setRange(0, 0);
    m_progressBar->setVisible(true);
    m_statusLabel->setText(tr("Preparing secure download..."));
    m_statusLabel->setVisible(true);
    m_primaryBtn->setText(tr("Cancel Download"));
    m_skipBtn->setEnabled(false);

    m_updater->downloadUpdate();
}

void QVantaUpdateDialog::handleDownloadProgress(const qint64 bytesReceived, const qint64 bytesTotal)
{
    if (bytesTotal > 0)
    {
        m_progressBar->setRange(0, 100);
        const int percent = static_cast<int>((bytesReceived * 100) / bytesTotal);
        m_progressBar->setValue(qBound(0, percent, 100));
        m_statusLabel->setText(tr("Downloading %1 — %2 / %3 (%4%)")
            .arg(m_updater->updateInfo().asset.name, formatMiB(bytesReceived), formatMiB(bytesTotal))
            .arg(percent));
    }
    else
    {
        m_progressBar->setRange(0, 0);
        m_statusLabel->setText(tr("Downloading %1 — %2...")
            .arg(m_updater->updateInfo().asset.name, formatMiB(bytesReceived)));
    }
}

void QVantaUpdateDialog::handleDownloadFinished(const QString &localFilePath, const bool sha256Verified)
{
    m_downloadedFilePath = localFilePath;
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(100);
    m_skipBtn->setEnabled(true);

    const QString verifyText = sha256Verified
        ? tr("SHA-256 verified.")
        : tr("Downloaded (no companion checksum published).");

#ifdef Q_OS_MACOS
    m_statusLabel->setText(tr("%1 Open the DMG to drag qVanta.app into Applications, then clear Gatekeeper once (or use Homebrew: brew upgrade --cask ish4ra/tap/qvanta).").arg(verifyText));
    m_primaryBtn->setText(tr("Open DMG"));
    m_copyHelperBtn->setText(tr("Copy xattr Command"));
    m_copyHelperBtn->setVisible(true);
    m_copyHelperBtn->disconnect();
    connect(m_copyHelperBtn, &QPushButton::clicked, this, [this]()
    {
        QApplication::clipboard()->setText(u"xattr -cr /Applications/qVanta.app"_s);
        m_copyHelperBtn->setText(tr("Copied!"));
    });
#elif defined(Q_OS_WIN)
    m_statusLabel->setText(tr("%1 Ready to launch the installer and quit qVanta.").arg(verifyText));
    m_primaryBtn->setText(tr("Install & Quit"));
#else
    if (ProgramUpdater::isRunningAsAppImage())
    {
        m_statusLabel->setText(tr("%1 Ready to replace the current AppImage and restart qVanta.").arg(verifyText));
        m_primaryBtn->setText(tr("Replace & Restart"));
    }
    else
    {
        m_statusLabel->setText(tr("%1 Saved to %2").arg(verifyText, localFilePath));
        m_primaryBtn->setText(tr("Open Download Folder"));
    }
#endif
}

void QVantaUpdateDialog::handleDownloadFailed(const QString &error)
{
    m_progressBar->setVisible(false);
    m_statusLabel->setText(error);
    m_statusLabel->setVisible(true);
    m_primaryBtn->setText(tr("Retry Download"));
    m_skipBtn->setEnabled(true);
}

void QVantaUpdateDialog::installDownloadedPackage()
{
    if (m_downloadedFilePath.isEmpty() || !QFile::exists(m_downloadedFilePath))
    {
        m_statusLabel->setText(tr("Downloaded update file is no longer available."));
        return;
    }

#ifdef Q_OS_MACOS
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadedFilePath));
    accept();
#elif defined(Q_OS_WIN)
    const QFileInfo fi(m_downloadedFilePath);
    if (fi.suffix().compare(u"exe"_s, Qt::CaseInsensitive) == 0)
    {
        if (QProcess::startDetached(m_downloadedFilePath, {}))
        {
            accept();
            QCoreApplication::quit();
        }
        else
        {
            QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
        }
    }
    else
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
        accept();
    }
#else
    QFile::setPermissions(m_downloadedFilePath,
        QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner
        | QFile::ReadGroup | QFile::ExeGroup
        | QFile::ReadOther | QFile::ExeOther);

    const QString currentAppImage = qEnvironmentVariable("APPIMAGE");
    if (!currentAppImage.isEmpty())
    {
        const QFileInfo targetInfo(currentAppImage);
        if (targetInfo.isWritable())
        {
            const QString backupPath = currentAppImage + u".bak"_s;
            QFile::remove(backupPath);
            if (QFile::rename(currentAppImage, backupPath))
            {
                if (QFile::copy(m_downloadedFilePath, currentAppImage))
                {
                    QFile::setPermissions(currentAppImage,
                        QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner
                        | QFile::ReadGroup | QFile::ExeGroup
                        | QFile::ReadOther | QFile::ExeOther);
                    QFile::remove(backupPath);
                    QFile::remove(m_downloadedFilePath);
                    if (QProcess::startDetached(currentAppImage, {}))
                    {
                        accept();
                        QCoreApplication::quit();
                        return;
                    }
                }
                else
                {
                    // Restore original AppImage on copy failure
                    QFile::rename(backupPath, currentAppImage);
                }
            }
        }
    }

    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_downloadedFilePath).absolutePath()));
    accept();
#endif
}
