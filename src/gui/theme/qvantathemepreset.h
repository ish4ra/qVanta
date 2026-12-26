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

#include <QColor>
#include <QList>
#include <QMetaEnum>
#include <QString>

namespace QVantaTheme
{
    Q_NAMESPACE

    enum class ThemeMode
    {
        AutoSystem,
        FixedPreset,
        External,
        SystemNative
    };
    Q_ENUM_NS(ThemeMode)

    enum class ProgressBarStyle
    {
        FollowTheme,
        ThinLine,
        FilledPill,
        Classic
    };
    Q_ENUM_NS(ProgressBarStyle)

    enum class PresetCategory
    {
        Reference,
        Signature,
        Platform,
        Community
    };
    Q_ENUM_NS(PresetCategory)

    enum class LayoutDensity
    {
        Compact,
        Comfortable,
        Spacious
    };
    Q_ENUM_NS(LayoutDensity)

    enum class WindowsBackdrop
    {
        Mica,
        MicaAlt,
        Acrylic,
        SolidCanvas
    };
    Q_ENUM_NS(WindowsBackdrop)

    struct LayoutDensityMetrics
    {
        int transferRowMinHeight = 28;
        int treeItemPaddingV = 3;
        int treeItemPaddingH = 6;
        int headerPaddingV = 6;
        int headerPaddingH = 8;
        int sidebarItemPaddingV = 4;
        int sidebarItemPaddingH = 8;
        int toolbarPaddingV = 4;
        int toolbarPaddingH = 8;
        int toolButtonPaddingV = 5;
        int toolButtonPaddingH = 7;
        int splitterHandleWidth = 6;
        int centralMarginH = 7;
        int centralMarginV = 3;
    };

    struct AccentSwatch
    {
        QString name;
        QColor color;
    };

    struct Preset
    {
        QString id;
        QString name;
        QString description;
        PresetCategory category = PresetCategory::Reference;
        bool isDark = true;
        ProgressBarStyle defaultProgressStyle = ProgressBarStyle::ThinLine;

        // Core surface hierarchy
        QColor canvas;
        QColor card;
        QColor cardElevated;
        QColor active;
        QColor hover;
        QColor border;
        QColor borderSubtle;

        // Typography
        QColor textPrimary;
        QColor textSecondary;
        QColor textMuted;
        QColor activeText;

        // Accent & interactive highlights
        QColor accent;
        QColor accentHover;
        QColor accentText;

        // Pieces bar
        QColor piecesColor;
        QColor piecesPartial;
        QColor piecesMissing;
        QColor piecesBorder;

        // Progress bar
        QColor progressTrack;
        QColor progressFill;
        QColor progressComplete;
        QColor progressPaused;
        QColor progressError;

        // Dynamic SVG icons
        QColor iconDefault;
        QColor iconActive;
        QColor iconMuted;

        // Semantic torrent / log states
        QColor statusDownloading;
        QColor statusSeeding;
        QColor statusCompleted;
        QColor statusPaused;
        QColor statusQueued;
        QColor statusChecking;
        QColor statusError;
        QColor statusWarning;

        // Geometry tokens
        int cardRadius = 10;
        int controlRadius = 6;
        int pillRadius = 7;
    };

    inline constexpr char16_t DEFAULT_DARK_PRESET_ID[] = u"vanta-slate-dark";
    inline constexpr char16_t DEFAULT_LIGHT_PRESET_ID[] = u"vanta-slate-light";

    const QList<Preset> &builtInPresets();
    const Preset *findPresetById(const QString &id);
    const Preset &defaultPresetForAppearance(bool isDark);

    const QList<AccentSwatch> &curatedAccentSwatches();
    Preset applyCustomAccent(const Preset &basePreset, const QColor &accentColor);
    LayoutDensityMetrics densityMetrics(LayoutDensity density);

    QString themeModeToString(ThemeMode mode);
    ThemeMode themeModeFromString(const QString &value, ThemeMode fallback = ThemeMode::AutoSystem);

    QString progressBarStyleToString(ProgressBarStyle style);
    ProgressBarStyle progressBarStyleFromString(const QString &value, ProgressBarStyle fallback = ProgressBarStyle::FollowTheme);

    QString layoutDensityToString(LayoutDensity density);
    LayoutDensity layoutDensityFromString(const QString &value, LayoutDensity fallback = LayoutDensity::Comfortable);

    QString windowsBackdropToString(WindowsBackdrop backdrop);
    WindowsBackdrop windowsBackdropFromString(const QString &value, WindowsBackdrop fallback = WindowsBackdrop::Mica);
}
