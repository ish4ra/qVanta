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

#include <optional>

#include <QByteArray>
#include <QColor>
#include <QIcon>
#include <QObject>
#include <QPalette>
#include <QString>

#include "base/path.h"
#include "base/settingvalue.h"
#include "qvantathemepreset.h"

class QVantaThemeEngine final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(QVantaThemeEngine)

public:
    struct ThemeSnapshot
    {
        QVantaTheme::ThemeMode mode = QVantaTheme::ThemeMode::AutoSystem;
        QString fixedPresetId;
        QString autoDarkPresetId;
        QString autoLightPresetId;
        QVantaTheme::ProgressBarStyle progressBarStyle = QVantaTheme::ProgressBarStyle::FollowTheme;
        QVantaTheme::LayoutDensity layoutDensity = QVantaTheme::LayoutDensity::Comfortable;
        QVantaTheme::WindowsBackdrop windowsBackdrop = QVantaTheme::WindowsBackdrop::Mica;
        bool customAccentEnabled = false;
        QColor customAccentColor;
        bool macSidebarVibrancy = true;
        bool useExternalTheme = false;
        Path externalThemePath;
    };

    static void initInstance();
    static void freeInstance();
    static QVantaThemeEngine *instance();

    QVantaTheme::ThemeMode themeMode() const;
    void setThemeMode(QVantaTheme::ThemeMode mode);

    QString fixedPresetId() const;
    void setFixedPresetId(const QString &presetId);

    QString autoDarkPresetId() const;
    void setAutoDarkPresetId(const QString &presetId);

    QString autoLightPresetId() const;
    void setAutoLightPresetId(const QString &presetId);

    void setAutoPresetPair(const QString &lightPresetId, const QString &darkPresetId);

    QVantaTheme::ProgressBarStyle progressBarStyleSetting() const;
    void setProgressBarStyleSetting(QVantaTheme::ProgressBarStyle style);
    QVantaTheme::ProgressBarStyle effectiveProgressBarStyle() const;

    QVantaTheme::LayoutDensity layoutDensity() const;
    void setLayoutDensity(QVantaTheme::LayoutDensity density);

    QVantaTheme::WindowsBackdrop windowsBackdrop() const;
    void setWindowsBackdrop(QVantaTheme::WindowsBackdrop backdrop);

    bool customAccentEnabled() const;
    QColor customAccentColor() const;
    void setCustomAccentColor(const QColor &color);
    void clearCustomAccent();

    bool macSidebarVibrancyEnabled() const;
    void setMacSidebarVibrancyEnabled(bool enabled);

    // Convenience live-switch actions (zero restart)
    void selectPreset(const QString &presetId);
    void selectExternalTheme(const Path &themePath);
    void setSystemDarkHint(bool isDark);
    void refreshForSystemColorSchemeChange();
    void syncResolvedPreset();

    bool isBuiltInThemeActive() const;
    bool isSystemDark() const;
    const QVantaTheme::Preset &activePreset() const;
    const QVantaTheme::Preset &presetForMode() const;

    QColor getColor(const QString &colorId) const;
    QIcon getIcon(const QString &iconId, const QString &svgPath) const;

    ThemeSnapshot captureSnapshot() const;
    void restoreSnapshot(const ThemeSnapshot &snapshot);

    static QByteArray exportThemeProfileJson(const ThemeSnapshot &snapshot);
    static std::optional<ThemeSnapshot> parseThemeProfileJson(const QByteArray &jsonBytes, QString *errorMessage = nullptr);

    // Pure builders exposed for rendering and unit testing
    static QPalette buildPalette(const QVantaTheme::Preset &preset);
    static QString buildStyleSheet(const QVantaTheme::Preset &preset,
        QVantaTheme::LayoutDensity density = QVantaTheme::LayoutDensity::Comfortable);
    static QColor resolveThemeColor(const QVantaTheme::Preset &preset, const QString &colorId);

signals:
    void themeApplied();

private:
    QVantaThemeEngine();

    void resolveActivePreset();
    void notifyThemeChanged();

    static QVantaThemeEngine *m_instance;

    SettingValue<QString> m_themeModeSetting;
    SettingValue<QString> m_fixedPresetSetting;
    SettingValue<QString> m_autoDarkPresetSetting;
    SettingValue<QString> m_autoLightPresetSetting;
    SettingValue<QString> m_progressBarStyleSetting;
    SettingValue<QString> m_layoutDensitySetting;
    SettingValue<QString> m_windowsBackdropSetting;
    SettingValue<bool> m_customAccentEnabledSetting;
    SettingValue<QString> m_customAccentColorSetting;
    SettingValue<bool> m_macSidebarVibrancySetting;

    const QVantaTheme::Preset *m_activePreset = nullptr;
    QVantaTheme::Preset m_effectivePreset;
    bool m_hasEffectivePreset = false;
    bool m_hasExplicitSystemDarkHint = false;
    bool m_systemDarkHint = true;
    bool m_initialPaletteIsDark = true;
};
