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

#include "qvantathemeengine.h"

#include <QtVersionChecks>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPalette>
#include <QStyleHints>

#include "base/global.h"
#include "base/preferences.h"
#include "qvantaiconengine.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QColor mixColor(const QColor &a, const QColor &b, const qreal ratio)
    {
        const qreal inv = 1.0 - ratio;
        return QColor::fromRgbF(
            (a.redF() * inv) + (b.redF() * ratio),
            (a.greenF() * inv) + (b.greenF() * ratio),
            (a.blueF() * inv) + (b.blueF() * ratio),
            (a.alphaF() * inv) + (b.alphaF() * ratio));
    }

    QString hex(const QColor &color)
    {
        return color.name(QColor::HexRgb);
    }

    QString rgbaCss(const QColor &color, const qreal alpha)
    {
        return u"rgba(%1, %2, %3, %4)"_s
            .arg(color.red())
            .arg(color.green())
            .arg(color.blue())
            .arg(alpha, 0, 'f', 2);
    }
}

QVantaThemeEngine *QVantaThemeEngine::m_instance = nullptr;

void QVantaThemeEngine::initInstance()
{
    if (!m_instance)
        m_instance = new QVantaThemeEngine;
}

void QVantaThemeEngine::freeInstance()
{
    delete m_instance;
    m_instance = nullptr;
}

QVantaThemeEngine *QVantaThemeEngine::instance()
{
    return m_instance;
}

QVantaThemeEngine::QVantaThemeEngine()
    : m_themeModeSetting {u"Appearance/QVanta/ThemeMode"_s}
    , m_fixedPresetSetting {u"Appearance/QVanta/PresetId"_s}
    , m_autoDarkPresetSetting {u"Appearance/QVanta/AutoDarkPresetId"_s}
    , m_autoLightPresetSetting {u"Appearance/QVanta/AutoLightPresetId"_s}
    , m_progressBarStyleSetting {u"Appearance/QVanta/ProgressBarStyle"_s}
    , m_layoutDensitySetting {u"Appearance/QVanta/LayoutDensity"_s}
    , m_windowsBackdropSetting {u"Appearance/QVanta/WindowsBackdrop"_s}
    , m_customAccentEnabledSetting {u"Appearance/QVanta/CustomAccentEnabled"_s}
    , m_customAccentColorSetting {u"Appearance/QVanta/CustomAccentColor"_s}
    , m_macSidebarVibrancySetting {u"Appearance/QVanta/MacSidebarVibrancy"_s}
    , m_initialPaletteIsDark {qApp ? (qApp->palette().color(QPalette::Active, QPalette::Window).lightness() < 128) : true}
{
    // Preserve compatibility for existing users migrating from external .qbtheme files
    if (m_themeModeSetting.get().isEmpty())
    {
        const auto *pref = Preferences::instance();
        if (pref && pref->useCustomUITheme() && !pref->customUIThemePath().isEmpty())
            m_themeModeSetting = QVantaTheme::themeModeToString(QVantaTheme::ThemeMode::External);
    }

    resolveActivePreset();
}

QVantaTheme::ThemeMode QVantaThemeEngine::themeMode() const
{
    return QVantaTheme::themeModeFromString(m_themeModeSetting.get(), QVantaTheme::ThemeMode::AutoSystem);
}

void QVantaThemeEngine::setThemeMode(const QVantaTheme::ThemeMode mode)
{
    const QString serialized = QVantaTheme::themeModeToString(mode);
    if ((m_themeModeSetting.get() == serialized) && (mode != QVantaTheme::ThemeMode::External))
        return;

    m_themeModeSetting = serialized;
    if (auto *pref = Preferences::instance())
        pref->setUseCustomUITheme(mode == QVantaTheme::ThemeMode::External);

    resolveActivePreset();
    notifyThemeChanged();
}

QString QVantaThemeEngine::fixedPresetId() const
{
    const QString stored = m_fixedPresetSetting.get();
    if (!stored.isEmpty() && QVantaTheme::findPresetById(stored))
        return stored;
    return QString::fromUtf16(QVantaTheme::DEFAULT_DARK_PRESET_ID);
}

void QVantaThemeEngine::setFixedPresetId(const QString &presetId)
{
    if (!QVantaTheme::findPresetById(presetId))
        return;

    const bool changed = (m_fixedPresetSetting.get() != presetId);
    m_fixedPresetSetting = presetId;

    if (changed && (themeMode() == QVantaTheme::ThemeMode::FixedPreset))
    {
        resolveActivePreset();
        notifyThemeChanged();
    }
}

QString QVantaThemeEngine::autoDarkPresetId() const
{
    const QString stored = m_autoDarkPresetSetting.get();
    if (!stored.isEmpty() && QVantaTheme::findPresetById(stored))
        return stored;
    return QString::fromUtf16(QVantaTheme::DEFAULT_DARK_PRESET_ID);
}

void QVantaThemeEngine::setAutoDarkPresetId(const QString &presetId)
{
    if (!QVantaTheme::findPresetById(presetId))
        return;

    const bool changed = (m_autoDarkPresetSetting.get() != presetId);
    m_autoDarkPresetSetting = presetId;

    if (changed && (themeMode() == QVantaTheme::ThemeMode::AutoSystem))
    {
        resolveActivePreset();
        notifyThemeChanged();
    }
}

QString QVantaThemeEngine::autoLightPresetId() const
{
    const QString stored = m_autoLightPresetSetting.get();
    if (!stored.isEmpty() && QVantaTheme::findPresetById(stored))
        return stored;
    return QString::fromUtf16(QVantaTheme::DEFAULT_LIGHT_PRESET_ID);
}

void QVantaThemeEngine::setAutoLightPresetId(const QString &presetId)
{
    if (!QVantaTheme::findPresetById(presetId))
        return;

    const bool changed = (m_autoLightPresetSetting.get() != presetId);
    m_autoLightPresetSetting = presetId;

    if (changed && (themeMode() == QVantaTheme::ThemeMode::AutoSystem))
    {
        resolveActivePreset();
        notifyThemeChanged();
    }
}

void QVantaThemeEngine::setAutoPresetPair(const QString &lightPresetId, const QString &darkPresetId)
{
    if (QVantaTheme::findPresetById(lightPresetId))
        m_autoLightPresetSetting = lightPresetId;
    if (QVantaTheme::findPresetById(darkPresetId))
        m_autoDarkPresetSetting = darkPresetId;

    m_themeModeSetting = QVantaTheme::themeModeToString(QVantaTheme::ThemeMode::AutoSystem);
    if (auto *pref = Preferences::instance())
        pref->setUseCustomUITheme(false);

    resolveActivePreset();
    notifyThemeChanged();
}

QVantaTheme::ProgressBarStyle QVantaThemeEngine::progressBarStyleSetting() const
{
    return QVantaTheme::progressBarStyleFromString(
        m_progressBarStyleSetting.get(), QVantaTheme::ProgressBarStyle::FollowTheme);
}

void QVantaThemeEngine::setProgressBarStyleSetting(const QVantaTheme::ProgressBarStyle style)
{
    const QString serialized = QVantaTheme::progressBarStyleToString(style);
    if (m_progressBarStyleSetting.get() == serialized)
        return;

    m_progressBarStyleSetting = serialized;
    notifyThemeChanged();
}

QVantaTheme::ProgressBarStyle QVantaThemeEngine::effectiveProgressBarStyle() const
{
    const QVantaTheme::ProgressBarStyle setting = progressBarStyleSetting();
    if (setting != QVantaTheme::ProgressBarStyle::FollowTheme)
        return setting;

    if (!isBuiltInThemeActive())
        return QVantaTheme::ProgressBarStyle::Classic;

    return activePreset().defaultProgressStyle;
}

QVantaTheme::LayoutDensity QVantaThemeEngine::layoutDensity() const
{
    return QVantaTheme::layoutDensityFromString(
        m_layoutDensitySetting.get(), QVantaTheme::LayoutDensity::Comfortable);
}

void QVantaThemeEngine::setLayoutDensity(const QVantaTheme::LayoutDensity density)
{
    const QString serialized = QVantaTheme::layoutDensityToString(density);
    if (m_layoutDensitySetting.get() == serialized)
        return;

    m_layoutDensitySetting = serialized;
    notifyThemeChanged();
}

QVantaTheme::WindowsBackdrop QVantaThemeEngine::windowsBackdrop() const
{
    return QVantaTheme::windowsBackdropFromString(
        m_windowsBackdropSetting.get(), QVantaTheme::WindowsBackdrop::Mica);
}

void QVantaThemeEngine::setWindowsBackdrop(const QVantaTheme::WindowsBackdrop backdrop)
{
    const QString serialized = QVantaTheme::windowsBackdropToString(backdrop);
    if (m_windowsBackdropSetting.get() == serialized)
        return;

    m_windowsBackdropSetting = serialized;
    notifyThemeChanged();
}

bool QVantaThemeEngine::customAccentEnabled() const
{
    if (!m_customAccentEnabledSetting.get(false))
        return false;

    const QColor color = customAccentColor();
    return color.isValid();
}

QColor QVantaThemeEngine::customAccentColor() const
{
    const QString stored = m_customAccentColorSetting.get();
    if (stored.isEmpty())
        return {};

    const QColor color(stored);
    return color.isValid() ? color : QColor {};
}

void QVantaThemeEngine::setCustomAccentColor(const QColor &color)
{
    if (!color.isValid())
        return;

    const QString hexValue = color.name(QColor::HexRgb);
    const bool alreadySame = m_customAccentEnabledSetting.get(false)
        && (m_customAccentColorSetting.get().compare(hexValue, Qt::CaseInsensitive) == 0);
    if (alreadySame)
        return;

    m_customAccentColorSetting = hexValue;
    m_customAccentEnabledSetting = true;
    resolveActivePreset();
    notifyThemeChanged();
}

void QVantaThemeEngine::clearCustomAccent()
{
    if (!m_customAccentEnabledSetting.get(false))
        return;

    m_customAccentEnabledSetting = false;
    resolveActivePreset();
    notifyThemeChanged();
}

bool QVantaThemeEngine::macSidebarVibrancyEnabled() const
{
    return m_macSidebarVibrancySetting.get(true);
}

void QVantaThemeEngine::setMacSidebarVibrancyEnabled(const bool enabled)
{
    if (macSidebarVibrancyEnabled() == enabled)
        return;

    m_macSidebarVibrancySetting = enabled;
    notifyThemeChanged();
}

void QVantaThemeEngine::selectPreset(const QString &presetId)
{
    if (!QVantaTheme::findPresetById(presetId))
        return;

    m_fixedPresetSetting = presetId;
    m_themeModeSetting = QVantaTheme::themeModeToString(QVantaTheme::ThemeMode::FixedPreset);
    if (auto *pref = Preferences::instance())
        pref->setUseCustomUITheme(false);

    resolveActivePreset();
    notifyThemeChanged();
}

void QVantaThemeEngine::selectExternalTheme(const Path &themePath)
{
    if (auto *pref = Preferences::instance())
    {
        pref->setCustomUIThemePath(themePath);
        pref->setUseCustomUITheme(!themePath.isEmpty());
    }

    m_themeModeSetting = QVantaTheme::themeModeToString(
        themePath.isEmpty() ? QVantaTheme::ThemeMode::AutoSystem : QVantaTheme::ThemeMode::External);

    resolveActivePreset();
    notifyThemeChanged();
}

void QVantaThemeEngine::setSystemDarkHint(const bool isDark)
{
    const bool hadHint = m_hasExplicitSystemDarkHint;
    m_hasExplicitSystemDarkHint = true;
    if (hadHint && (m_systemDarkHint == isDark))
        return;

    m_systemDarkHint = isDark;
    if (themeMode() == QVantaTheme::ThemeMode::AutoSystem)
    {
        resolveActivePreset();
        notifyThemeChanged();
    }
}

void QVantaThemeEngine::refreshForSystemColorSchemeChange()
{
    if (themeMode() != QVantaTheme::ThemeMode::AutoSystem)
        return;

    const QVantaTheme::Preset *previous = m_activePreset;
    resolveActivePreset();
    if (previous != m_activePreset)
        notifyThemeChanged();
}

void QVantaThemeEngine::syncResolvedPreset()
{
    resolveActivePreset();
}

bool QVantaThemeEngine::isBuiltInThemeActive() const
{
    const QVantaTheme::ThemeMode mode = themeMode();
    return (mode == QVantaTheme::ThemeMode::AutoSystem) || (mode == QVantaTheme::ThemeMode::FixedPreset);
}

bool QVantaThemeEngine::isSystemDark() const
{
    if (m_hasExplicitSystemDarkHint)
        return m_systemDarkHint;

    if (const auto *hints = QGuiApplication::styleHints())
    {
        const Qt::ColorScheme scheme = hints->colorScheme();
        if (scheme == Qt::ColorScheme::Dark)
            return true;
        if (scheme == Qt::ColorScheme::Light)
            return false;
    }

    return m_initialPaletteIsDark;
}

const QVantaTheme::Preset &QVantaThemeEngine::activePreset() const
{
    if (m_hasEffectivePreset)
        return m_effectivePreset;

    if (m_activePreset)
        return *m_activePreset;

    return QVantaTheme::defaultPresetForAppearance(isSystemDark());
}

const QVantaTheme::Preset &QVantaThemeEngine::presetForMode() const
{
    return activePreset();
}

QColor QVantaThemeEngine::getColor(const QString &colorId) const
{
    return resolveThemeColor(activePreset(), colorId);
}

QIcon QVantaThemeEngine::getIcon(const QString &iconId, const QString &svgPath) const
{
    return QVantaTheme::createDynamicSvgIcon(iconId, svgPath, activePreset());
}

QVantaThemeEngine::ThemeSnapshot QVantaThemeEngine::captureSnapshot() const
{
    const auto *pref = Preferences::instance();
    return ThemeSnapshot {
        .mode = themeMode(),
        .fixedPresetId = fixedPresetId(),
        .autoDarkPresetId = autoDarkPresetId(),
        .autoLightPresetId = autoLightPresetId(),
        .progressBarStyle = progressBarStyleSetting(),
        .layoutDensity = layoutDensity(),
        .windowsBackdrop = windowsBackdrop(),
        .customAccentEnabled = customAccentEnabled(),
        .customAccentColor = customAccentColor(),
        .macSidebarVibrancy = macSidebarVibrancyEnabled(),
        .useExternalTheme = (pref != nullptr) ? pref->useCustomUITheme() : false,
        .externalThemePath = (pref != nullptr) ? pref->customUIThemePath() : Path {}
    };
}

void QVantaThemeEngine::restoreSnapshot(const ThemeSnapshot &snapshot)
{
    m_fixedPresetSetting = snapshot.fixedPresetId;
    m_autoDarkPresetSetting = snapshot.autoDarkPresetId;
    m_autoLightPresetSetting = snapshot.autoLightPresetId;
    m_progressBarStyleSetting = QVantaTheme::progressBarStyleToString(snapshot.progressBarStyle);
    m_layoutDensitySetting = QVantaTheme::layoutDensityToString(snapshot.layoutDensity);
    m_windowsBackdropSetting = QVantaTheme::windowsBackdropToString(snapshot.windowsBackdrop);
    m_customAccentEnabledSetting = snapshot.customAccentEnabled;
    m_customAccentColorSetting = snapshot.customAccentColor.isValid()
        ? snapshot.customAccentColor.name(QColor::HexRgb)
        : QString {};
    m_macSidebarVibrancySetting = snapshot.macSidebarVibrancy;
    m_themeModeSetting = QVantaTheme::themeModeToString(snapshot.mode);

    if (auto *pref = Preferences::instance())
    {
        pref->setCustomUIThemePath(snapshot.externalThemePath);
        pref->setUseCustomUITheme(snapshot.useExternalTheme);
    }

    resolveActivePreset();
    notifyThemeChanged();
}

QByteArray QVantaThemeEngine::exportThemeProfileJson(const ThemeSnapshot &snapshot)
{
    QJsonObject root;
    root.insert(u"app"_s, u"qVanta"_s);
    root.insert(u"formatVersion"_s, 1);

    const QVantaTheme::ThemeMode exportedMode = (snapshot.mode == QVantaTheme::ThemeMode::External)
        ? QVantaTheme::ThemeMode::AutoSystem
        : snapshot.mode;
    root.insert(u"mode"_s, QVantaTheme::themeModeToString(exportedMode));
    root.insert(u"fixedPresetId"_s, snapshot.fixedPresetId);
    root.insert(u"autoDarkPresetId"_s, snapshot.autoDarkPresetId);
    root.insert(u"autoLightPresetId"_s, snapshot.autoLightPresetId);
    root.insert(u"progressBarStyle"_s, QVantaTheme::progressBarStyleToString(snapshot.progressBarStyle));
    root.insert(u"layoutDensity"_s, QVantaTheme::layoutDensityToString(snapshot.layoutDensity));
    root.insert(u"windowsBackdrop"_s, QVantaTheme::windowsBackdropToString(snapshot.windowsBackdrop));
    root.insert(u"customAccentEnabled"_s, snapshot.customAccentEnabled);
    root.insert(u"customAccentColor"_s, (snapshot.customAccentEnabled && snapshot.customAccentColor.isValid())
        ? snapshot.customAccentColor.name(QColor::HexRgb)
        : QString {});
    root.insert(u"macSidebarVibrancy"_s, snapshot.macSidebarVibrancy);

    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

std::optional<QVantaThemeEngine::ThemeSnapshot> QVantaThemeEngine::parseThemeProfileJson(
    const QByteArray &jsonBytes, QString *errorMessage)
{
    const auto fail = [&](const QString &msg) -> std::optional<ThemeSnapshot>
    {
        if (errorMessage)
            *errorMessage = msg;
        return std::nullopt;
    };

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return fail(tr("Invalid JSON: %1").arg(parseError.errorString()));
    if (!doc.isObject())
        return fail(tr("Theme profile root must be a JSON object."));

    const QJsonObject root = doc.object();
    const int formatVersion = root.value(u"formatVersion"_s).toInt(-1);
    if (formatVersion != 1)
        return fail(tr("Unsupported qVanta theme profile formatVersion: %1").arg(formatVersion));

    const QString modeStr = root.value(u"mode"_s).toString();
    if ((modeStr != u"auto") && (modeStr != u"preset") && (modeStr != u"native"))
        return fail(tr("Unsupported theme mode '%1' in theme profile.").arg(modeStr));

    const QString fixedId = root.value(u"fixedPresetId"_s).toString();
    const QString autoDarkId = root.value(u"autoDarkPresetId"_s).toString();
    const QString autoLightId = root.value(u"autoLightPresetId"_s).toString();

    if (!QVantaTheme::findPresetById(fixedId))
        return fail(tr("Unknown preset ID '%1' in fixedPresetId.").arg(fixedId));
    if (!QVantaTheme::findPresetById(autoDarkId))
        return fail(tr("Unknown preset ID '%1' in autoDarkPresetId.").arg(autoDarkId));
    if (!QVantaTheme::findPresetById(autoLightId))
        return fail(tr("Unknown preset ID '%1' in autoLightPresetId.").arg(autoLightId));

    const bool customAccentEnabled = root.value(u"customAccentEnabled"_s).toBool(false);
    QColor customAccentColor;
    if (customAccentEnabled)
    {
        const QString hexStr = root.value(u"customAccentColor"_s).toString().trimmed();
        if (!QColor::isValidColorName(hexStr))
            return fail(tr("Invalid customAccentColor '%1'.").arg(hexStr));
        customAccentColor = QColor(hexStr);
        if (!customAccentColor.isValid())
            return fail(tr("Invalid customAccentColor '%1'.").arg(hexStr));
    }

    ThemeSnapshot snapshot;
    snapshot.mode = QVantaTheme::themeModeFromString(modeStr);
    snapshot.fixedPresetId = fixedId;
    snapshot.autoDarkPresetId = autoDarkId;
    snapshot.autoLightPresetId = autoLightId;
    snapshot.progressBarStyle = QVantaTheme::progressBarStyleFromString(root.value(u"progressBarStyle"_s).toString());
    snapshot.layoutDensity = QVantaTheme::layoutDensityFromString(root.value(u"layoutDensity"_s).toString());
    snapshot.windowsBackdrop = QVantaTheme::windowsBackdropFromString(root.value(u"windowsBackdrop"_s).toString());
    snapshot.customAccentEnabled = customAccentEnabled;
    snapshot.customAccentColor = customAccentColor;
    snapshot.macSidebarVibrancy = root.value(u"macSidebarVibrancy"_s).toBool(true);
    snapshot.useExternalTheme = false;
    snapshot.externalThemePath = {};
    return snapshot;
}

void QVantaThemeEngine::resolveActivePreset()
{
    QString targetId;
    if (themeMode() == QVantaTheme::ThemeMode::FixedPreset)
        targetId = fixedPresetId();
    else
        targetId = isSystemDark() ? autoDarkPresetId() : autoLightPresetId();

    const QVantaTheme::Preset *preset = QVantaTheme::findPresetById(targetId);
    m_activePreset = preset ? preset : &QVantaTheme::defaultPresetForAppearance(isSystemDark());

    if (customAccentEnabled())
    {
        m_effectivePreset = QVantaTheme::applyCustomAccent(*m_activePreset, customAccentColor());
        m_hasEffectivePreset = true;
    }
    else
    {
        m_hasEffectivePreset = false;
    }
}

void QVantaThemeEngine::notifyThemeChanged()
{
    emit themeApplied();
}

QColor QVantaThemeEngine::resolveThemeColor(const QVantaTheme::Preset &preset, const QString &colorId)
{
    // Pieces bar
    if (colorId == u"PiecesBar.Piece")
        return preset.piecesColor;
    if (colorId == u"PiecesBar.PartialPiece")
        return preset.piecesPartial;
    if (colorId == u"PiecesBar.MissingPiece")
        return preset.piecesMissing;
    if (colorId == u"PiecesBar.Border")
        return preset.piecesBorder;

    // Progress bar
    if (colorId == u"ProgressBar")
        return preset.progressFill;

    // Transfer list torrent states
    if ((colorId == u"TransferList.Downloading")
        || (colorId == u"TransferList.ForcedDownloading")
        || (colorId == u"TransferList.DownloadingMetadata")
        || (colorId == u"TransferList.ForcedDownloadingMetadata"))
    {
        return preset.statusDownloading;
    }

    if (colorId == u"TransferList.StalledDownloading")
        return mixColor(preset.statusDownloading, preset.textSecondary, 0.30);

    if ((colorId == u"TransferList.Uploading") || (colorId == u"TransferList.ForcedUploading"))
        return preset.statusSeeding;

    if (colorId == u"TransferList.StalledUploading")
        return mixColor(preset.statusSeeding, preset.textSecondary, 0.30);

    if ((colorId == u"TransferList.QueuedDownloading") || (colorId == u"TransferList.QueuedUploading"))
        return preset.statusQueued;

    if ((colorId == u"TransferList.CheckingDownloading")
        || (colorId == u"TransferList.CheckingUploading")
        || (colorId == u"TransferList.CheckingResumeData")
        || (colorId == u"TransferList.Moving"))
    {
        return preset.statusChecking;
    }

    if (colorId == u"TransferList.StoppedDownloading")
        return preset.statusPaused;

    if (colorId == u"TransferList.StoppedUploading")
        return preset.statusCompleted;

    if ((colorId == u"TransferList.MissingFiles") || (colorId == u"TransferList.Error"))
        return preset.statusError;

    // Execution log
    if (colorId == u"Log.TimeStamp")
        return preset.textMuted;
    if (colorId == u"Log.Normal")
        return preset.textPrimary;
    if (colorId == u"Log.Info")
        return preset.statusSeeding;
    if (colorId == u"Log.Warning")
        return preset.statusWarning;
    if ((colorId == u"Log.Critical") || (colorId == u"Log.BannedPeer"))
        return preset.statusError;

    // RSS
    if (colorId == u"RSS.ReadArticle")
        return preset.textSecondary;
    if (colorId == u"RSS.UnreadArticle")
        return preset.accent;

    // Extended qVanta design tokens
    if (colorId == u"QVanta.Canvas")
        return preset.canvas;
    if (colorId == u"QVanta.Card")
        return preset.card;
    if (colorId == u"QVanta.CardElevated")
        return preset.cardElevated;
    if (colorId == u"QVanta.Active")
        return preset.active;
    if (colorId == u"QVanta.ActiveText")
        return preset.activeText;
    if (colorId == u"QVanta.Border")
        return preset.border;
    if (colorId == u"QVanta.BorderSubtle")
        return preset.borderSubtle;
    if (colorId == u"QVanta.Accent")
        return preset.accent;
    if (colorId == u"QVanta.ProgressTrack")
        return preset.progressTrack;
    if (colorId == u"QVanta.ProgressFill")
        return preset.progressFill;
    if (colorId == u"QVanta.ProgressComplete")
        return preset.progressComplete;
    if (colorId == u"QVanta.ProgressPaused")
        return preset.progressPaused;
    if (colorId == u"QVanta.ProgressError")
        return preset.progressError;

    return {};
}

QPalette QVantaThemeEngine::buildPalette(const QVantaTheme::Preset &preset)
{
    QPalette palette;

    const QColor alternateBase = mixColor(preset.card, preset.cardElevated, 0.45);
    const QColor inactiveActive = mixColor(preset.active, preset.card, 0.25);
    const QColor disabledCard = mixColor(preset.card, preset.canvas, 0.45);
    const QColor disabledHighlight = mixColor(preset.active, preset.card, 0.55);

    const auto setGroup = [&](const QPalette::ColorGroup group, const QColor &text, const QColor &buttonText,
        const QColor &highlight, const QColor &highlightedText)
    {
        palette.setColor(group, QPalette::Window, preset.canvas);
        palette.setColor(group, QPalette::WindowText, text);
        palette.setColor(group, QPalette::Base, preset.card);
        palette.setColor(group, QPalette::AlternateBase, alternateBase);
        palette.setColor(group, QPalette::ToolTipBase, preset.cardElevated);
        palette.setColor(group, QPalette::ToolTipText, preset.textPrimary);
        palette.setColor(group, QPalette::PlaceholderText, preset.textMuted);
        palette.setColor(group, QPalette::Text, text);
        palette.setColor(group, QPalette::Button, preset.cardElevated);
        palette.setColor(group, QPalette::ButtonText, buttonText);
        palette.setColor(group, QPalette::BrightText, preset.accentText);
        palette.setColor(group, QPalette::Highlight, highlight);
        palette.setColor(group, QPalette::HighlightedText, highlightedText);
        palette.setColor(group, QPalette::Link, preset.accent);
        palette.setColor(group, QPalette::LinkVisited, mixColor(preset.accent, preset.textSecondary, 0.35));
        palette.setColor(group, QPalette::Light, preset.cardElevated);
        palette.setColor(group, QPalette::Midlight, preset.hover);
        palette.setColor(group, QPalette::Mid, preset.border);
        palette.setColor(group, QPalette::Dark, preset.borderSubtle);
        palette.setColor(group, QPalette::Shadow, preset.canvas);
#if (QT_VERSION >= QT_VERSION_CHECK(6, 6, 0))
        palette.setColor(group, QPalette::Accent, preset.accent);
#endif
    };

    setGroup(QPalette::Active, preset.textPrimary, preset.textPrimary, preset.active, preset.activeText);
    setGroup(QPalette::Inactive, preset.textPrimary, preset.textPrimary, inactiveActive, preset.activeText);
    setGroup(QPalette::Disabled, preset.textMuted, preset.textMuted, disabledHighlight, preset.textMuted);
    palette.setColor(QPalette::Disabled, QPalette::Base, disabledCard);
    palette.setColor(QPalette::Disabled, QPalette::Button, disabledCard);

    return palette;
}

QString QVantaThemeEngine::buildStyleSheet(const QVantaTheme::Preset &preset, const QVantaTheme::LayoutDensity density)
{
    const QVantaTheme::LayoutDensityMetrics metrics = QVantaTheme::densityMetrics(density);
    const QColor alternateRow = mixColor(preset.card, preset.cardElevated, 0.42);
    const QColor pressedBg = mixColor(preset.active, preset.accent, 0.14);
    const QColor checkedBorder = mixColor(preset.border, preset.accent, 0.45);
    const QColor scrollbarThumb = mixColor(preset.border, preset.textMuted, 0.35);
    const QColor scrollbarHover = mixColor(preset.textMuted, preset.textSecondary, 0.50);
    const QColor disabledSurface = mixColor(preset.card, preset.canvas, 0.40);

    QString qss;
    qss.reserve(18432);

    // Base surfaces and typography
    qss += uR"(
QMainWindow, QDialog, QMessageBox, QInputDialog, QFileDialog {
    background-color: %1;
    color: %2;
}

QWidget#centralWidget {
    background-color: %1;
}

QLabel {
    background-color: transparent;
    color: %2;
}

QLabel:disabled {
    color: %3;
}

QFrame#qvantaCard {
    background-color: %5;
    border: 1px solid %6;
    border-radius: %7px;
}

QSplitter {
    background-color: %1;
}

QSplitter::handle {
    background-color: transparent;
}

QSplitter::handle:horizontal {
    width: %8px;
}

QSplitter::handle:vertical {
    height: %8px;
}

QSplitter::handle:hover {
    background-color: %4;
    border-radius: 3px;
}
)"_s.arg(hex(preset.canvas), hex(preset.textPrimary), hex(preset.textMuted), rgbaCss(preset.accent, 0.25),
         hex(preset.card), hex(preset.border), QString::number(preset.cardRadius),
         QString::number(metrics.splitterHandleWidth));

    // Menu bar and menus
    qss += uR"(
QMenuBar {
    background-color: %1;
    color: %2;
    border-bottom: 1px solid %3;
    spacing: 2px;
    padding: 2px 6px;
}

QMenuBar::item {
    background-color: transparent;
    padding: 4px 9px;
    border-radius: %4px;
}

QMenuBar::item:selected, QMenuBar::item:pressed {
    background-color: %5;
    color: %6;
}

QMenu {
    background-color: %7;
    color: %2;
    border: 1px solid %8;
    border-radius: 8px;
    padding: 4px;
}

QMenu::item {
    background-color: transparent;
    padding: 6px 24px 6px 12px;
    border-radius: %4px;
    margin: 1px 2px;
}

QMenu::item:selected {
    background-color: %5;
    color: %6;
}

QMenu::item:disabled {
    color: %9;
}

QMenu::separator {
    height: 1px;
    background-color: %3;
    margin: 4px 8px;
}
)"_s.arg(hex(preset.canvas), hex(preset.textPrimary), hex(preset.borderSubtle),
         QString::number(preset.controlRadius), hex(preset.active), hex(preset.activeText),
         hex(preset.cardElevated), hex(preset.border), hex(preset.textMuted));

    // Toolbar and tool buttons
    const QString propTabIdleBg = rgbaCss(preset.cardElevated, preset.isDark ? 0.65 : 0.78);
    const QString propTabActiveBg = rgbaCss(preset.accent, preset.isDark ? 0.15 : 0.12);
    const QString propTabActiveBorder = rgbaCss(preset.accent, preset.isDark ? 0.42 : 0.36);

    qss += uR"(
QToolBar {
    background-color: %1;
    border: none;
    spacing: 2px;
    padding: %10px %11px;
}

QMainWindow[qvantaMacUnifiedTitlebar="true"] QToolBar,
QToolBar[qvantaMacUnifiedTitlebar="true"] {
    background-color: transparent;
    border: none;
    spacing: 2px;
    padding: 3px %11px 5px %11px;
}

QToolBar::separator {
    width: 1px;
    background-color: %2;
    margin: 7px 6px;
}

QToolButton {
    background-color: transparent;
    color: %3;
    border: 1px solid transparent;
    border-radius: %4px;
    padding: %12px %13px;
}

QToolButton[popupMode="1"] {
    padding-right: 16px;
}

QToolButton::menu-button {
    border: none;
    background: transparent;
    width: 13px;
    border-top-right-radius: %4px;
    border-bottom-right-radius: %4px;
}

QToolButton#qvantaCommandPaletteBtn {
    background-color: %14;
    color: %15;
    border: 1px solid %8;
    border-radius: %4px;
    padding: 3px 8px;
    font-size: 11px;
    font-weight: 600;
}

QToolButton#qvantaCommandPaletteBtn:hover {
    background-color: %5;
    color: %3;
    border-color: %16;
}

QToolButton#qvantaThemeSwitcherBtn::menu-indicator {
    image: none;
    width: 0px;
}

QToolButton:hover {
    background-color: %5;
}

QToolButton:pressed, QToolButton:checked {
    background-color: %6;
    color: %7;
    border-color: %8;
}

QToolButton:disabled {
    color: %9;
}
)"_s.arg(hex(preset.canvas), hex(preset.borderSubtle), hex(preset.textPrimary),
         QString::number(preset.controlRadius), hex(preset.hover), hex(preset.active),
         hex(preset.activeText), hex(preset.border), hex(preset.textMuted))
        .arg(QString::number(metrics.toolbarPaddingV), QString::number(metrics.toolbarPaddingH),
             QString::number(metrics.toolButtonPaddingV), QString::number(metrics.toolButtonPaddingH),
             hex(preset.card), hex(preset.textSecondary), hex(checkedBorder));

    // Floating cards: Transfer list, Sidebar filter card, Properties card
    const qreal vibrancyCardAlpha = (preset.category == QVantaTheme::PresetCategory::Platform)
        ? (preset.isDark ? 0.16 : 0.24)
        : (preset.isDark ? 0.30 : 0.42);
    const qreal vibrancyBorderAlpha = preset.isDark ? 0.65 : 0.72;

    qss += uR"(
TransferListWidget,
PropertiesWidget,
TransferListFiltersWidget {
    background-color: %1;
    border: 1px solid %2;
    border-radius: %3px;
}

PropertiesWidget QScrollArea,
PropertiesWidget QScrollArea > QWidget,
PropertiesWidget QScrollArea > QWidget > QWidget,
PropertiesWidget QStackedWidget,
PropertiesWidget QWidget#pageGeneral,
PropertiesWidget QWidget#pageTrackers,
PropertiesWidget QWidget#pagePeers,
PropertiesWidget QWidget#pageSources,
PropertiesWidget QWidget#pageContents,
PropertiesWidget QWidget#pageSpeed {
    background-color: transparent;
    border: none;
}

PropertiesWidget QLabel[qvantaMetaLabel="true"] {
    color: %4;
}

PropertiesWidget QTreeView,
PropertiesWidget QTableView,
PropertiesWidget QListView {
    background-color: transparent;
    border: none;
    border-radius: 0px;
}

TransferListFiltersWidget[qvantaMacVibrancy="true"] {
    background-color: %10;
    border: 1px solid %11;
    border-radius: %3px;
}

TransferListFiltersWidget QScrollArea,
TransferListFiltersWidget QScrollArea > QWidget,
TransferListFiltersWidget QScrollArea > QWidget > QWidget,
TransferListFiltersWidget QListWidget,
TransferListFiltersWidget QTreeView {
    background-color: transparent;
    border: none;
    outline: 0;
}

TransferListFiltersWidget QCheckBox {
    color: %4;
    font-size: 12px;
    font-weight: 600;
    padding: 4px 8px;
}

TransferListFiltersWidget QListWidget::item,
TransferListFiltersWidget QTreeView::item {
    color: %5;
    padding: %12px %13px;
    margin: 1px 6px;
    border-radius: %6px;
}

TransferListFiltersWidget QListWidget::item:hover,
TransferListFiltersWidget QTreeView::item:hover {
    background-color: %7;
}

TransferListFiltersWidget QListWidget::item:selected,
TransferListFiltersWidget QTreeView::item:selected {
    background-color: %8;
    color: %9;
    font-weight: 500;
}
)"_s.arg(hex(preset.card), hex(preset.border), QString::number(preset.cardRadius),
         hex(preset.textSecondary), hex(preset.textPrimary), QString::number(preset.pillRadius),
         hex(preset.hover), hex(preset.active), hex(preset.activeText))
        .arg(rgbaCss(preset.card, vibrancyCardAlpha), rgbaCss(preset.border, vibrancyBorderAlpha),
             QString::number(metrics.sidebarItemPaddingV), QString::number(metrics.sidebarItemPaddingH));

    // Item views, tables, trees, lists, and headers
    qss += uR"(
QTreeView, QTableView, QListView {
    background-color: %1;
    alternate-background-color: %2;
    color: %3;
    border: 1px solid %4;
    border-radius: %5px;
    gridline-color: %6;
    selection-background-color: %7;
    selection-color: %8;
    outline: 0;
    show-decoration-selected: 1;
}

QTreeView::item, QTableView::item, QListView::item {
    padding: %11px %12px;
    border: none;
}

QTreeView::item:hover, QTableView::item:hover, QListView::item:hover {
    background-color: %9;
}

QTreeView::item:selected, QTableView::item:selected, QListView::item:selected {
    background-color: %7;
    color: %8;
}

QTreeView::branch:selected {
    background-color: %7;
}

QHeaderView {
    background-color: transparent;
    border: none;
}

QHeaderView::section {
    background-color: transparent;
    color: %10;
    border: none;
    border-bottom: 1px solid %6;
    padding: %13px %14px;
    font-weight: 500;
}

QHeaderView::section:hover {
    background-color: %9;
    color: %3;
}
)"_s.arg(hex(preset.card), hex(alternateRow), hex(preset.textPrimary), hex(preset.border),
         QString::number(preset.cardRadius), hex(preset.borderSubtle), hex(preset.active),
         hex(preset.activeText), hex(preset.hover))
        .arg(hex(preset.textSecondary), QString::number(metrics.treeItemPaddingV),
             QString::number(metrics.treeItemPaddingH), QString::number(metrics.headerPaddingV),
             QString::number(metrics.headerPaddingH));

    // Tabs and properties tab bar buttons
    qss += uR"(
QTabWidget::pane {
    background-color: transparent;
    border: none;
}

QTabBar::tab {
    background-color: transparent;
    color: %1;
    border: 1px solid transparent;
    border-radius: %2px;
    padding: 4px 11px;
    margin: 2px 2px 5px 2px;
    font-weight: 500;
}

QTabBar::tab:hover {
    background-color: %3;
    color: %4;
}

QTabBar::tab:selected {
    background-color: %8;
    color: %9;
    border-color: %7;
    font-weight: 600;
}

QPushButton[qvantaPropTab="true"] {
    background-color: %10;
    color: %1;
    border: 1px solid %5;
    border-radius: %6px;
    padding: 4px 11px;
    min-height: 20px;
    font-weight: 500;
}

QPushButton[qvantaPropTab="true"]:hover {
    background-color: %3;
    color: %4;
    border-color: %7;
}

QPushButton[qvantaPropTab="true"][qvantaTabSelected="true"],
QPushButton[qvantaPropTab="true"]:pressed,
QPushButton[qvantaPropTab="true"]:checked {
    background-color: %8;
    color: %9;
    border-color: %7;
    font-weight: 600;
}
)"_s.arg(hex(preset.textSecondary), QString::number(preset.controlRadius), hex(preset.hover),
         hex(preset.textPrimary), hex(preset.borderSubtle), QString::number(preset.pillRadius),
         propTabActiveBorder, propTabActiveBg, hex(preset.accent))
        .arg(propTabIdleBg);

    // Inputs, buttons, combo boxes, spinboxes
    const QString chevronDownIcon = preset.isDark
        ? u":/icons/qvanta-chevron-down-dark.svg"_s
        : u":/icons/qvanta-chevron-down-light.svg"_s;
    const QString chevronUpIcon = preset.isDark
        ? u":/icons/qvanta-chevron-up-dark.svg"_s
        : u":/icons/qvanta-chevron-up-light.svg"_s;
    const bool darkGlyphOnAccent = (preset.accentText.lightness() < 128);
    const QString checkIcon = darkGlyphOnAccent
        ? u":/icons/qvanta-check-dark.svg"_s
        : u":/icons/qvanta-check-light.svg"_s;
    const QString minusIcon = darkGlyphOnAccent
        ? u":/icons/qvanta-minus-dark.svg"_s
        : u":/icons/qvanta-minus-light.svg"_s;
    const QString radioDotIcon = darkGlyphOnAccent
        ? u":/icons/qvanta-radio-dark.svg"_s
        : u":/icons/qvanta-radio-light.svg"_s;
    const QColor indicatorBorder = mixColor(preset.border, preset.textMuted, 0.45);
    const QColor accentPressedBg = mixColor(preset.accent, preset.canvas, 0.18);

    qss += uR"(
QLabel[qvantaHintLabel="true"] {
    color: %1;
    font-size: 11px;
}

QFrame#qvantaDialogFooterDivider {
    background-color: %2;
    border: none;
    max-height: 1px;
}
)"_s.arg(hex(preset.textSecondary), hex(preset.borderSubtle));

    qss += uR"(
QPushButton {
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: %4px;
    padding: 5px 14px;
    min-height: 20px;
    font-weight: 500;
}

QPushButton:hover {
    background-color: %5;
    border-color: %6;
}

QPushButton:pressed {
    background-color: %7;
    color: %8;
}

QPushButton:checked {
    background-color: %9;
    color: %8;
    border-color: %10;
}

QPushButton:disabled {
    background-color: %11;
    color: %12;
    border-color: %13;
}

QPushButton[qvantaAccent="true"] {
    background-color: %14;
    color: %15;
    border-color: %14;
    font-weight: 600;
}

QPushButton[qvantaAccent="true"]:hover {
    background-color: %16;
    border-color: %16;
}

QPushButton[qvantaAccent="true"]:pressed {
    background-color: %17;
    border-color: %17;
}

QPushButton[qvantaAccent="true"]:disabled {
    background-color: %11;
    color: %12;
    border-color: %13;
}
)"_s.arg(hex(preset.cardElevated), hex(preset.textPrimary), hex(preset.border),
         QString::number(preset.controlRadius), hex(preset.hover), hex(checkedBorder),
         hex(pressedBg), hex(preset.activeText), hex(preset.active))
        .arg(hex(checkedBorder), hex(disabledSurface), hex(preset.textMuted), hex(preset.borderSubtle),
             hex(preset.accent), hex(preset.accentText), hex(preset.accentHover), hex(accentPressedBg));

    qss += uR"(
QPushButton[qvantaSecondaryAccent="true"] {
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: %4px;
    font-weight: 600;
}

QPushButton[qvantaSecondaryAccent="true"]:hover {
    background-color: %5;
    border-color: %2;
}
)"_s.arg(propTabActiveBg, hex(preset.accent), propTabActiveBorder,
         QString::number(preset.controlRadius), rgbaCss(preset.accent, preset.isDark ? 0.24 : 0.20));

    qss += uR"(
QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateTimeEdit {
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: %4px;
    padding: 5px 10px;
    min-height: 20px;
    selection-background-color: %6;
    selection-color: %7;
}

QLineEdit:hover, QTextEdit:hover, QPlainTextEdit:hover,
QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover, QDateTimeEdit:hover {
    border-color: %5;
}

QComboBox {
    padding: 5px 28px 5px 10px;
}

QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 24px;
    border: none;
    background: transparent;
}

QComboBox::down-arrow {
    image: url(%13);
    width: 12px;
    height: 12px;
}

QSpinBox, QDoubleSpinBox, QDateTimeEdit {
    padding-right: 24px;
}

QSpinBox::up-button, QDoubleSpinBox::up-button, QDateTimeEdit::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 20px;
    border: none;
    border-left: 1px solid %10;
    border-top-right-radius: %4px;
    background: transparent;
}

QSpinBox::down-button, QDoubleSpinBox::down-button, QDateTimeEdit::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 20px;
    border: none;
    border-left: 1px solid %10;
    border-bottom-right-radius: %4px;
    background: transparent;
}

QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QDateTimeEdit::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover, QDateTimeEdit::down-button:hover {
    background-color: %12;
}

QSpinBox::up-arrow, QDoubleSpinBox::up-arrow, QDateTimeEdit::up-arrow {
    image: url(%14);
    width: 10px;
    height: 10px;
}

QSpinBox::down-arrow, QDoubleSpinBox::down-arrow, QDateTimeEdit::down-arrow {
    image: url(%13);
    width: 10px;
    height: 10px;
}

QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus,
QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateTimeEdit:focus {
    border-color: %11;
}

QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QDateTimeEdit:disabled {
    background-color: %8;
    color: %9;
    border-color: %10;
}

QComboBox QAbstractItemView {
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: %4px;
    padding: 4px;
    selection-background-color: %6;
    selection-color: %7;
    outline: 0;
}

QComboBox QAbstractItemView::item {
    min-height: 24px;
    padding: 4px 10px;
    border-radius: 5px;
}
)"_s.arg(hex(preset.cardElevated), hex(preset.textPrimary), hex(preset.border),
         QString::number(preset.controlRadius), hex(checkedBorder), hex(preset.active),
         hex(preset.activeText), hex(disabledSurface), hex(preset.textMuted))
        .arg(hex(preset.borderSubtle), hex(preset.accent), hex(preset.hover),
             chevronDownIcon, chevronUpIcon);

    // CheckBox, RadioButton, GroupBox indicator
    qss += uR"(
QCheckBox, QRadioButton {
    spacing: 8px;
    color: %1;
    background-color: transparent;
    padding: 2px 0px;
}

QCheckBox:disabled, QRadioButton:disabled {
    color: %2;
}

QCheckBox::indicator, QGroupBox::indicator {
    width: 16px;
    height: 16px;
    border-radius: 4px;
    border: 1.5px solid %3;
    background-color: %4;
}

QCheckBox::indicator:hover, QGroupBox::indicator:hover {
    border-color: %5;
}

QCheckBox::indicator:checked, QGroupBox::indicator:checked {
    background-color: %5;
    border-color: %5;
    image: url(%6);
}

QCheckBox::indicator:indeterminate {
    background-color: %5;
    border-color: %5;
    image: url(%7);
}

QCheckBox::indicator:disabled, QGroupBox::indicator:disabled {
    background-color: %9;
    border-color: %10;
}

QRadioButton::indicator {
    width: 16px;
    height: 16px;
    border-radius: 8px;
    border: 1.5px solid %3;
    background-color: %4;
}

QRadioButton::indicator:hover {
    border-color: %5;
}

QRadioButton::indicator:checked {
    background-color: %5;
    border-color: %5;
    image: url(%8);
}

QRadioButton::indicator:disabled {
    background-color: %9;
    border-color: %10;
}
)"_s.arg(hex(preset.textPrimary), hex(preset.textMuted), hex(indicatorBorder),
         hex(preset.cardElevated), hex(preset.accent), checkIcon, minusIcon, radioDotIcon,
         hex(disabledSurface))
        .arg(hex(preset.borderSubtle));

    // OptionsDialog modern sidebar & content surface
    qss += uR"(
OptionsDialog QListWidget#tabSelection {
    background-color: %1;
    border: 1px solid %2;
    border-radius: %3px;
    padding: 8px 6px;
    outline: 0;
}

OptionsDialog QListWidget#tabSelection::item {
    color: %5;
    border: 1px solid transparent;
    border-radius: %4px;
    padding: 6px 10px;
    margin: 1px 0px;
    font-weight: 500;
}

OptionsDialog QListWidget#tabSelection::item:hover {
    background-color: %6;
    color: %7;
}

OptionsDialog QListWidget#tabSelection::item:selected {
    background-color: %8;
    color: %7;
    border: 1px solid %9;
    font-weight: 600;
}

OptionsDialog QScrollArea,
OptionsDialog QScrollArea > QWidget,
OptionsDialog QScrollArea > QWidget > QWidget,
OptionsDialog QStackedWidget {
    background-color: transparent;
    border: none;
}

OptionsDialog QFrame#qvantaSupportHeroCard,
OptionsDialog QFrame#qvantaSupportCommunityCard,
OptionsDialog QFrame[qvantaSupportChannelCard="true"] {
    background-color: %1;
    border: 1px solid %2;
    border-radius: %3px;
}

OptionsDialog QFrame[qvantaSupportChannelCard="true"]:hover {
    border-color: %9;
}
)"_s.arg(hex(preset.card), hex(preset.border), QString::number(preset.cardRadius),
         QString::number(preset.pillRadius), hex(preset.textSecondary), hex(preset.hover),
         hex(preset.textPrimary), propTabActiveBg, propTabActiveBorder);

    // GroupBox, ProgressBar, StatusBar, ToolTip, ScrollBars
    qss += uR"(
QGroupBox {
    background-color: %1;
    border: 1px solid %2;
    border-radius: %3px;
    margin-top: 6px;
    margin-bottom: 4px;
    padding: 34px 14px 14px 14px;
    font-weight: 600;
    color: %4;
}

QGroupBox::title {
    subcontrol-origin: padding;
    subcontrol-position: top left;
    top: 10px;
    left: 14px;
    padding: 0px;
    background-color: transparent;
    color: %4;
}

QGroupBox QGroupBox {
    background-color: %6;
    border: 1px solid %8;
    border-radius: 8px;
    margin-top: 6px;
    margin-bottom: 2px;
    padding: 32px 12px 12px 12px;
}

QGroupBox QGroupBox::title {
    top: 9px;
    left: 12px;
    color: %5;
}

PropertiesWidget QGroupBox {
    background-color: transparent;
    border: none;
    border-radius: 0px;
    margin-top: 14px;
    margin-bottom: 0px;
    padding: 8px 2px 4px 2px;
    font-weight: 600;
    color: %4;
}

PropertiesWidget QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    top: 0px;
    left: 2px;
    padding: 0px;
    background-color: transparent;
    color: %4;
}

PropertiesWidget QFrame#lineBelowBars,
PropertiesWidget QFrame#qvantaPropTabDivider {
    background-color: %8;
    border: none;
    max-height: 1px;
}

QStatusBar {
    background-color: %7;
    color: %5;
    border-top: 1px solid %8;
    padding: 2px 10px;
}

QStatusBar::item {
    border: none;
}

QFrame#qvantaStatusDivider {
    background-color: %8;
    margin: 0px 4px;
}

QStatusBar QLabel[qvantaStatusPill="true"] {
    background-color: transparent;
    color: %5;
    border: none;
    padding: 2px 6px;
}

QStatusBar QPushButton {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 5px;
    padding: 2px 6px;
    color: %5;
    min-height: 18px;
}

QStatusBar QPushButton[qvantaStatusIconPill="true"],
QStatusBar QPushButton[qvantaAltSpeedPill="true"],
QStatusBar QPushButton[qvantaSpeedPill="true"] {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 5px;
    padding: 2px 6px;
    color: %4;
}

QStatusBar QPushButton[qvantaSpeedPill="true"] {
    text-align: left;
    font-weight: 500;
}

QStatusBar QPushButton:hover {
    background-color: %9;
    border-color: %8;
}

QStatusBar QPushButton[qvantaAltSpeedPill="true"][qvantaActive="true"] {
    background-color: %14;
    border-color: %15;
    color: %4;
}

QStatusBar QLabel {
    color: %5;
}

QToolTip {
    background-color: %6;
    color: %4;
    border: 1px solid %2;
    border-radius: 6px;
    padding: 5px 8px;
}

QProgressBar {
    background-color: %10;
    color: %4;
    border: none;
    border-radius: 6px;
    text-align: center;
}

QProgressBar::chunk {
    background-color: %11;
    border-radius: 6px;
}

QScrollBar:vertical {
    background-color: transparent;
    width: 9px;
    margin: 2px 1px 2px 1px;
}

QScrollBar::handle:vertical {
    background-color: %12;
    border-radius: 4px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background-color: %13;
}

QScrollBar:horizontal {
    background-color: transparent;
    height: 9px;
    margin: 1px 2px 1px 2px;
}

QScrollBar::handle:horizontal {
    background-color: %12;
    border-radius: 4px;
    min-width: 28px;
}

QScrollBar::handle:horizontal:hover {
    background-color: %13;
}

QScrollBar::add-line, QScrollBar::sub-line,
QScrollBar::add-page, QScrollBar::sub-page {
    background: transparent;
    width: 0px;
    height: 0px;
}
)"_s.arg(hex(preset.card), hex(preset.border), QString::number(preset.cardRadius),
         hex(preset.textPrimary), hex(preset.textSecondary), hex(preset.cardElevated),
         hex(preset.canvas), hex(preset.borderSubtle), hex(preset.hover),
         hex(preset.progressTrack), hex(preset.progressFill),
         hex(scrollbarThumb), hex(scrollbarHover), hex(preset.active), hex(checkedBorder));

    return qss;
}
