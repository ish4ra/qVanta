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

#include "qvantathemepreset.h"

#include <QCoreApplication>

#include "base/global.h"

using namespace Qt::Literals::StringLiterals;

namespace QVantaTheme
{
    namespace
    {
        QList<Preset> createBuiltInPresets()
        {
            QList<Preset> presets;
            presets.reserve(15);

            // ------------------------------------------------------------------
            // Reference Presets (4)
            // ------------------------------------------------------------------

            // (1) Vanta Slate Dark
            presets.append(Preset {
                .id = u"vanta-slate-dark"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Vanta Slate Dark"),
                .description = QCoreApplication::translate("QVantaTheme", "Neutral carbon surfaces, mint-teal pieces, and minimalist thin-line progress."),
                .category = PresetCategory::Reference,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#121212"_s),
                .card = QColor(u"#191919"_s),
                .cardElevated = QColor(u"#212121"_s),
                .active = QColor(u"#292929"_s),
                .hover = QColor(u"#222222"_s),
                .border = QColor(u"#2B2B2B"_s),
                .borderSubtle = QColor(u"#222222"_s),

                .textPrimary = QColor(u"#ECECEC"_s),
                .textSecondary = QColor(u"#A0A0A0"_s),
                .textMuted = QColor(u"#6E6E6E"_s),
                .activeText = QColor(u"#F5F5F5"_s),

                .accent = QColor(u"#52C3AF"_s),
                .accentHover = QColor(u"#64D2BE"_s),
                .accentText = QColor(u"#0E1413"_s),

                .piecesColor = QColor(u"#52C3AF"_s),
                .piecesPartial = QColor(u"#E0AF68"_s),
                .piecesMissing = QColor(u"#232323"_s),
                .piecesBorder = QColor(u"#2F2F2F"_s),

                .progressTrack = QColor(u"#2B2B2B"_s),
                .progressFill = QColor(u"#52C3AF"_s),
                .progressComplete = QColor(u"#52C3AF"_s),
                .progressPaused = QColor(u"#666666"_s),
                .progressError = QColor(u"#E56B6F"_s),

                .iconDefault = QColor(u"#B4B4B4"_s),
                .iconActive = QColor(u"#F2F2F2"_s),
                .iconMuted = QColor(u"#666666"_s),

                .statusDownloading = QColor(u"#52C3AF"_s),
                .statusSeeding = QColor(u"#68A8F8"_s),
                .statusCompleted = QColor(u"#8E9AA6"_s),
                .statusPaused = QColor(u"#7D7D7D"_s),
                .statusQueued = QColor(u"#D9AA5B"_s),
                .statusChecking = QColor(u"#52C3AF"_s),
                .statusError = QColor(u"#E56B6F"_s),
                .statusWarning = QColor(u"#E0A458"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (2) Vanta Slate Light
            presets.append(Preset {
                .id = u"vanta-slate-light"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Vanta Slate Light"),
                .description = QCoreApplication::translate("QVantaTheme", "Warm stone canvas, alabaster cards, deep teal pieces, and thin-line progress."),
                .category = PresetCategory::Reference,
                .isDark = false,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#EBEAE6"_s),
                .card = QColor(u"#FBFAF8"_s),
                .cardElevated = QColor(u"#F3F2EE"_s),
                .active = QColor(u"#E9E8E6"_s),
                .hover = QColor(u"#F1F0EC"_s),
                .border = QColor(u"#DCDAD4"_s),
                .borderSubtle = QColor(u"#E6E4DF"_s),

                .textPrimary = QColor(u"#1D1D1C"_s),
                .textSecondary = QColor(u"#5E5D5A"_s),
                .textMuted = QColor(u"#8E8C86"_s),
                .activeText = QColor(u"#151514"_s),

                .accent = QColor(u"#1F766D"_s),
                .accentHover = QColor(u"#186159"_s),
                .accentText = QColor(u"#FFFFFF"_s),

                .piecesColor = QColor(u"#1F766D"_s),
                .piecesPartial = QColor(u"#C98A2E"_s),
                .piecesMissing = QColor(u"#E5E3DD"_s),
                .piecesBorder = QColor(u"#D2D0C9"_s),

                .progressTrack = QColor(u"#DFDDD7"_s),
                .progressFill = QColor(u"#1F766D"_s),
                .progressComplete = QColor(u"#1F766D"_s),
                .progressPaused = QColor(u"#9E9C95"_s),
                .progressError = QColor(u"#C74348"_s),

                .iconDefault = QColor(u"#4E4D4A"_s),
                .iconActive = QColor(u"#1F766D"_s),
                .iconMuted = QColor(u"#94928B"_s),

                .statusDownloading = QColor(u"#1F766D"_s),
                .statusSeeding = QColor(u"#2B6CB0"_s),
                .statusCompleted = QColor(u"#5A6570"_s),
                .statusPaused = QColor(u"#7A7872"_s),
                .statusQueued = QColor(u"#A3721D"_s),
                .statusChecking = QColor(u"#1F766D"_s),
                .statusError = QColor(u"#C74348"_s),
                .statusWarning = QColor(u"#B8741E"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (3) Obsidian Pine Dark
            presets.append(Preset {
                .id = u"obsidian-pine-dark"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Obsidian Pine Dark"),
                .description = QCoreApplication::translate("QVantaTheme", "Deep obsidian-pine cards, forest active pills, steel blue pieces, and filled-pill progress."),
                .category = PresetCategory::Reference,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#0F1110"_s),
                .card = QColor(u"#161A19"_s),
                .cardElevated = QColor(u"#1D2321"_s),
                .active = QColor(u"#16302D"_s),
                .hover = QColor(u"#1B2422"_s),
                .border = QColor(u"#252E2C"_s),
                .borderSubtle = QColor(u"#1E2523"_s),

                .textPrimary = QColor(u"#E9F0EE"_s),
                .textSecondary = QColor(u"#94A6A1"_s),
                .textMuted = QColor(u"#62736E"_s),
                .activeText = QColor(u"#C8F5EC"_s),

                .accent = QColor(u"#38B29A"_s),
                .accentHover = QColor(u"#4AC4AC"_s),
                .accentText = QColor(u"#0A1412"_s),

                .piecesColor = QColor(u"#4D92CD"_s),
                .piecesPartial = QColor(u"#38B29A"_s),
                .piecesMissing = QColor(u"#1E2523"_s),
                .piecesBorder = QColor(u"#2A3532"_s),

                .progressTrack = QColor(u"#202927"_s),
                .progressFill = QColor(u"#4D92CD"_s),
                .progressComplete = QColor(u"#2E8B78"_s),
                .progressPaused = QColor(u"#4B5854"_s),
                .progressError = QColor(u"#D9626B"_s),

                .iconDefault = QColor(u"#9DB0AA"_s),
                .iconActive = QColor(u"#5AD4BC"_s),
                .iconMuted = QColor(u"#586964"_s),

                .statusDownloading = QColor(u"#4D92CD"_s),
                .statusSeeding = QColor(u"#4CC9B0"_s),
                .statusCompleted = QColor(u"#88A09A"_s),
                .statusPaused = QColor(u"#6D7D78"_s),
                .statusQueued = QColor(u"#D4A959"_s),
                .statusChecking = QColor(u"#4D92CD"_s),
                .statusError = QColor(u"#E56B6F"_s),
                .statusWarning = QColor(u"#E0A458"_s),

                .cardRadius = 11,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // (4) Warm Parchment Light
            presets.append(Preset {
                .id = u"warm-parchment-light"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Warm Parchment Light"),
                .description = QCoreApplication::translate("QVantaTheme", "Editorial parchment canvas, ivory cards, seafoam active pills, and filled-pill progress."),
                .category = PresetCategory::Reference,
                .isDark = false,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#ECE7E1"_s),
                .card = QColor(u"#F9F8F4"_s),
                .cardElevated = QColor(u"#F1EDE7"_s),
                .active = QColor(u"#D6F5F0"_s),
                .hover = QColor(u"#EEEAE3"_s),
                .border = QColor(u"#DDD6CC"_s),
                .borderSubtle = QColor(u"#E7E1D8"_s),

                .textPrimary = QColor(u"#1E201F"_s),
                .textSecondary = QColor(u"#5F5B54"_s),
                .textMuted = QColor(u"#8E887F"_s),
                .activeText = QColor(u"#114E47"_s),

                .accent = QColor(u"#1A7F74"_s),
                .accentHover = QColor(u"#14685F"_s),
                .accentText = QColor(u"#FFFFFF"_s),

                .piecesColor = QColor(u"#4D92CD"_s),
                .piecesPartial = QColor(u"#2A9D8F"_s),
                .piecesMissing = QColor(u"#E5E0D8"_s),
                .piecesBorder = QColor(u"#D3CCC2"_s),

                .progressTrack = QColor(u"#E4DFD7"_s),
                .progressFill = QColor(u"#4D92CD"_s),
                .progressComplete = QColor(u"#2A9D8F"_s),
                .progressPaused = QColor(u"#A8A298"_s),
                .progressError = QColor(u"#C74348"_s),

                .iconDefault = QColor(u"#545049"_s),
                .iconActive = QColor(u"#166E64"_s),
                .iconMuted = QColor(u"#969086"_s),

                .statusDownloading = QColor(u"#2E73B0"_s),
                .statusSeeding = QColor(u"#1A7F74"_s),
                .statusCompleted = QColor(u"#5F6A68"_s),
                .statusPaused = QColor(u"#7C766E"_s),
                .statusQueued = QColor(u"#A3721D"_s),
                .statusChecking = QColor(u"#2E73B0"_s),
                .statusError = QColor(u"#C74348"_s),
                .statusWarning = QColor(u"#B8741E"_s),

                .cardRadius = 11,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // ------------------------------------------------------------------
            // Curated Signature Extras (2)
            // ------------------------------------------------------------------

            // (5) Vanta OLED
            presets.append(Preset {
                .id = u"vanta-oled"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Vanta OLED"),
                .description = QCoreApplication::translate("QVantaTheme", "Pitch-black OLED canvas with hairline borders and Shard emerald-teal accents."),
                .category = PresetCategory::Signature,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#000000"_s),
                .card = QColor(u"#0A0B0D"_s),
                .cardElevated = QColor(u"#131519"_s),
                .active = QColor(u"#1B2026"_s),
                .hover = QColor(u"#14171C"_s),
                .border = QColor(u"#20242B"_s),
                .borderSubtle = QColor(u"#16191F"_s),

                .textPrimary = QColor(u"#F4F6F8"_s),
                .textSecondary = QColor(u"#9BA3AF"_s),
                .textMuted = QColor(u"#626975"_s),
                .activeText = QColor(u"#FFFFFF"_s),

                .accent = QColor(u"#34D399"_s),
                .accentHover = QColor(u"#4AE0A9"_s),
                .accentText = QColor(u"#04150E"_s),

                .piecesColor = QColor(u"#34D399"_s),
                .piecesPartial = QColor(u"#2DD4BF"_s),
                .piecesMissing = QColor(u"#14171C"_s),
                .piecesBorder = QColor(u"#222730"_s),

                .progressTrack = QColor(u"#1A1D24"_s),
                .progressFill = QColor(u"#34D399"_s),
                .progressComplete = QColor(u"#2DD4BF"_s),
                .progressPaused = QColor(u"#555B66"_s),
                .progressError = QColor(u"#F87171"_s),

                .iconDefault = QColor(u"#A8B0BC"_s),
                .iconActive = QColor(u"#34D399"_s),
                .iconMuted = QColor(u"#565D68"_s),

                .statusDownloading = QColor(u"#34D399"_s),
                .statusSeeding = QColor(u"#60A5FA"_s),
                .statusCompleted = QColor(u"#94A3B8"_s),
                .statusPaused = QColor(u"#6B7280"_s),
                .statusQueued = QColor(u"#FBBF24"_s),
                .statusChecking = QColor(u"#2DD4BF"_s),
                .statusError = QColor(u"#F87171"_s),
                .statusWarning = QColor(u"#F59E0B"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (6) Vanta Noir
            presets.append(Preset {
                .id = u"vanta-noir"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Vanta Noir"),
                .description = QCoreApplication::translate("QVantaTheme", "Stealth monochrome graphite surfaces with crisp silver accents and restrained contrast."),
                .category = PresetCategory::Signature,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#0C0D10"_s),
                .card = QColor(u"#15171C"_s),
                .cardElevated = QColor(u"#1C1F26"_s),
                .active = QColor(u"#262A34"_s),
                .hover = QColor(u"#1E2129"_s),
                .border = QColor(u"#2A2E38"_s),
                .borderSubtle = QColor(u"#20232B"_s),

                .textPrimary = QColor(u"#E4E4E7"_s),
                .textSecondary = QColor(u"#A1A1AA"_s),
                .textMuted = QColor(u"#71717A"_s),
                .activeText = QColor(u"#FAFAFA"_s),

                .accent = QColor(u"#D4D4D8"_s),
                .accentHover = QColor(u"#F4F4F5"_s),
                .accentText = QColor(u"#09090B"_s),

                .piecesColor = QColor(u"#94A3B8"_s),
                .piecesPartial = QColor(u"#CBD5E1"_s),
                .piecesMissing = QColor(u"#1F222A"_s),
                .piecesBorder = QColor(u"#2D323D"_s),

                .progressTrack = QColor(u"#252831"_s),
                .progressFill = QColor(u"#CBD5E1"_s),
                .progressComplete = QColor(u"#94A3B8"_s),
                .progressPaused = QColor(u"#52525B"_s),
                .progressError = QColor(u"#EF6C6C"_s),

                .iconDefault = QColor(u"#A1A1AA"_s),
                .iconActive = QColor(u"#F4F4F5"_s),
                .iconMuted = QColor(u"#52525B"_s),

                .statusDownloading = QColor(u"#D4D4D8"_s),
                .statusSeeding = QColor(u"#94A3B8"_s),
                .statusCompleted = QColor(u"#A1A1AA"_s),
                .statusPaused = QColor(u"#71717A"_s),
                .statusQueued = QColor(u"#D4A959"_s),
                .statusChecking = QColor(u"#CBD5E1"_s),
                .statusError = QColor(u"#EF6C6C"_s),
                .statusWarning = QColor(u"#E0A458"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // ------------------------------------------------------------------
            // Platform Presets (2)
            // ------------------------------------------------------------------

            // (7) macOS Tahoe Dark
            presets.append(Preset {
                .id = u"macos-tahoe-dark"_s,
                .name = QCoreApplication::translate("QVantaTheme", "macOS Tahoe Dark"),
                .description = QCoreApplication::translate("QVantaTheme", "Modern macOS dark chrome with soft elevated panels and Apple system blue pills."),
                .category = PresetCategory::Platform,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#1C1C1E"_s),
                .card = QColor(u"#242426"_s),
                .cardElevated = QColor(u"#2C2C2E"_s),
                .active = QColor(u"#1F3B5C"_s),
                .hover = QColor(u"#2E2E31"_s),
                .border = QColor(u"#38383A"_s),
                .borderSubtle = QColor(u"#2F2F32"_s),

                .textPrimary = QColor(u"#F5F5F7"_s),
                .textSecondary = QColor(u"#AEAEB2"_s),
                .textMuted = QColor(u"#7C7C80"_s),
                .activeText = QColor(u"#FFFFFF"_s),

                .accent = QColor(u"#0A84FF"_s),
                .accentHover = QColor(u"#409CFF"_s),
                .accentText = QColor(u"#FFFFFF"_s),

                .piecesColor = QColor(u"#0A84FF"_s),
                .piecesPartial = QColor(u"#30D158"_s),
                .piecesMissing = QColor(u"#2C2C2E"_s),
                .piecesBorder = QColor(u"#3A3A3C"_s),

                .progressTrack = QColor(u"#313135"_s),
                .progressFill = QColor(u"#0A84FF"_s),
                .progressComplete = QColor(u"#30D158"_s),
                .progressPaused = QColor(u"#636366"_s),
                .progressError = QColor(u"#FF453A"_s),

                .iconDefault = QColor(u"#B8B8BD"_s),
                .iconActive = QColor(u"#0A84FF"_s),
                .iconMuted = QColor(u"#636366"_s),

                .statusDownloading = QColor(u"#30D158"_s),
                .statusSeeding = QColor(u"#0A84FF"_s),
                .statusCompleted = QColor(u"#BF5AF2"_s),
                .statusPaused = QColor(u"#8E8E93"_s),
                .statusQueued = QColor(u"#FFD60A"_s),
                .statusChecking = QColor(u"#64D2FF"_s),
                .statusError = QColor(u"#FF453A"_s),
                .statusWarning = QColor(u"#FF9F0A"_s),

                .cardRadius = 12,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // (8) macOS Tahoe Light
            presets.append(Preset {
                .id = u"macos-tahoe-light"_s,
                .name = QCoreApplication::translate("QVantaTheme", "macOS Tahoe Light"),
                .description = QCoreApplication::translate("QVantaTheme", "Bright macOS translucent-inspired panels with crisp whites and system blue pills."),
                .category = PresetCategory::Platform,
                .isDark = false,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#EFEFF4"_s),
                .card = QColor(u"#FFFFFF"_s),
                .cardElevated = QColor(u"#F7F7FA"_s),
                .active = QColor(u"#DCEBFF"_s),
                .hover = QColor(u"#F2F2F7"_s),
                .border = QColor(u"#D8D8DF"_s),
                .borderSubtle = QColor(u"#E8E8ED"_s),

                .textPrimary = QColor(u"#1D1D1F"_s),
                .textSecondary = QColor(u"#636366"_s),
                .textMuted = QColor(u"#8E8E93"_s),
                .activeText = QColor(u"#004D99"_s),

                .accent = QColor(u"#007AFF"_s),
                .accentHover = QColor(u"#0062CC"_s),
                .accentText = QColor(u"#FFFFFF"_s),

                .piecesColor = QColor(u"#007AFF"_s),
                .piecesPartial = QColor(u"#34C759"_s),
                .piecesMissing = QColor(u"#E5E5EA"_s),
                .piecesBorder = QColor(u"#D1D1D6"_s),

                .progressTrack = QColor(u"#E5E5EA"_s),
                .progressFill = QColor(u"#007AFF"_s),
                .progressComplete = QColor(u"#28A745"_s),
                .progressPaused = QColor(u"#AEAEB2"_s),
                .progressError = QColor(u"#FF3B30"_s),

                .iconDefault = QColor(u"#58585C"_s),
                .iconActive = QColor(u"#007AFF"_s),
                .iconMuted = QColor(u"#AEAEB2"_s),

                .statusDownloading = QColor(u"#248A3D"_s),
                .statusSeeding = QColor(u"#007AFF"_s),
                .statusCompleted = QColor(u"#8944AB"_s),
                .statusPaused = QColor(u"#7C7C80"_s),
                .statusQueued = QColor(u"#B25000"_s),
                .statusChecking = QColor(u"#0071A4"_s),
                .statusError = QColor(u"#D70015"_s),
                .statusWarning = QColor(u"#C93400"_s),

                .cardRadius = 12,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // ------------------------------------------------------------------
            // Community Presets (7)
            // ------------------------------------------------------------------

            // (9) Catppuccin Mocha
            presets.append(Preset {
                .id = u"catppuccin-mocha"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Catppuccin Mocha"),
                .description = QCoreApplication::translate("QVantaTheme", "Soothing pastel dark palette with Mocha surfaces, mauve accents, and teal pieces."),
                .category = PresetCategory::Community,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#181825"_s),
                .card = QColor(u"#1E1E2E"_s),
                .cardElevated = QColor(u"#26263A"_s),
                .active = QColor(u"#313244"_s),
                .hover = QColor(u"#28293D"_s),
                .border = QColor(u"#3B3D52"_s),
                .borderSubtle = QColor(u"#2A2B3D"_s),

                .textPrimary = QColor(u"#CDD6F4"_s),
                .textSecondary = QColor(u"#A6ADC8"_s),
                .textMuted = QColor(u"#6C7086"_s),
                .activeText = QColor(u"#F5E0DC"_s),

                .accent = QColor(u"#CBA6F7"_s),
                .accentHover = QColor(u"#D8BBFA"_s),
                .accentText = QColor(u"#11111B"_s),

                .piecesColor = QColor(u"#94E2D5"_s),
                .piecesPartial = QColor(u"#F9E2AF"_s),
                .piecesMissing = QColor(u"#292A3C"_s),
                .piecesBorder = QColor(u"#45475A"_s),

                .progressTrack = QColor(u"#2B2C3E"_s),
                .progressFill = QColor(u"#89B4FA"_s),
                .progressComplete = QColor(u"#A6E3A1"_s),
                .progressPaused = QColor(u"#585B70"_s),
                .progressError = QColor(u"#F38BA8"_s),

                .iconDefault = QColor(u"#BAC2DE"_s),
                .iconActive = QColor(u"#CBA6F7"_s),
                .iconMuted = QColor(u"#6C7086"_s),

                .statusDownloading = QColor(u"#A6E3A1"_s),
                .statusSeeding = QColor(u"#89B4FA"_s),
                .statusCompleted = QColor(u"#CBA6F7"_s),
                .statusPaused = QColor(u"#7F849C"_s),
                .statusQueued = QColor(u"#F9E2AF"_s),
                .statusChecking = QColor(u"#94E2D5"_s),
                .statusError = QColor(u"#F38BA8"_s),
                .statusWarning = QColor(u"#FAB387"_s),

                .cardRadius = 11,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // (10) Catppuccin Latte
            presets.append(Preset {
                .id = u"catppuccin-latte"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Catppuccin Latte"),
                .description = QCoreApplication::translate("QVantaTheme", "Soft daytime Catppuccin palette with airy Latte surfaces and vibrant pastel accents."),
                .category = PresetCategory::Community,
                .isDark = false,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#E6E9EF"_s),
                .card = QColor(u"#EFF1F5"_s),
                .cardElevated = QColor(u"#F6F7FA"_s),
                .active = QColor(u"#DCE0E8"_s),
                .hover = QColor(u"#E4E7EE"_s),
                .border = QColor(u"#CCD0DA"_s),
                .borderSubtle = QColor(u"#DCE0E8"_s),

                .textPrimary = QColor(u"#4C4F69"_s),
                .textSecondary = QColor(u"#6C6F85"_s),
                .textMuted = QColor(u"#8C8FA1"_s),
                .activeText = QColor(u"#3B3D54"_s),

                .accent = QColor(u"#8839EF"_s),
                .accentHover = QColor(u"#7428DC"_s),
                .accentText = QColor(u"#FFFFFF"_s),

                .piecesColor = QColor(u"#179299"_s),
                .piecesPartial = QColor(u"#DF8E1D"_s),
                .piecesMissing = QColor(u"#DCE0E8"_s),
                .piecesBorder = QColor(u"#BCC0CC"_s),

                .progressTrack = QColor(u"#DCE0E8"_s),
                .progressFill = QColor(u"#1E66F5"_s),
                .progressComplete = QColor(u"#40A02B"_s),
                .progressPaused = QColor(u"#9CA0B0"_s),
                .progressError = QColor(u"#D20F39"_s),

                .iconDefault = QColor(u"#5C5F77"_s),
                .iconActive = QColor(u"#8839EF"_s),
                .iconMuted = QColor(u"#9CA0B0"_s),

                .statusDownloading = QColor(u"#40A02B"_s),
                .statusSeeding = QColor(u"#1E66F5"_s),
                .statusCompleted = QColor(u"#8839EF"_s),
                .statusPaused = QColor(u"#7C7F93"_s),
                .statusQueued = QColor(u"#DF8E1D"_s),
                .statusChecking = QColor(u"#179299"_s),
                .statusError = QColor(u"#D20F39"_s),
                .statusWarning = QColor(u"#FE640B"_s),

                .cardRadius = 11,
                .controlRadius = 7,
                .pillRadius = 8
            });

            // (11) Nord
            presets.append(Preset {
                .id = u"nord"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Nord"),
                .description = QCoreApplication::translate("QVantaTheme", "Arctic Polar Night surfaces paired with cool Frost cyan accents and thin-line progress."),
                .category = PresetCategory::Community,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#2E3440"_s),
                .card = QColor(u"#3B4252"_s),
                .cardElevated = QColor(u"#434C5E"_s),
                .active = QColor(u"#4C566A"_s),
                .hover = QColor(u"#434C5E"_s),
                .border = QColor(u"#4C566A"_s),
                .borderSubtle = QColor(u"#434C5E"_s),

                .textPrimary = QColor(u"#ECEFF4"_s),
                .textSecondary = QColor(u"#D8DEE9"_s),
                .textMuted = QColor(u"#8190A5"_s),
                .activeText = QColor(u"#ECEFF4"_s),

                .accent = QColor(u"#88C0D0"_s),
                .accentHover = QColor(u"#8FBCBB"_s),
                .accentText = QColor(u"#2E3440"_s),

                .piecesColor = QColor(u"#88C0D0"_s),
                .piecesPartial = QColor(u"#EBCB8B"_s),
                .piecesMissing = QColor(u"#343B49"_s),
                .piecesBorder = QColor(u"#4C566A"_s),

                .progressTrack = QColor(u"#434C5E"_s),
                .progressFill = QColor(u"#88C0D0"_s),
                .progressComplete = QColor(u"#A3BE8C"_s),
                .progressPaused = QColor(u"#6B778D"_s),
                .progressError = QColor(u"#BF616A"_s),

                .iconDefault = QColor(u"#D8DEE9"_s),
                .iconActive = QColor(u"#88C0D0"_s),
                .iconMuted = QColor(u"#758299"_s),

                .statusDownloading = QColor(u"#A3BE8C"_s),
                .statusSeeding = QColor(u"#81A1C1"_s),
                .statusCompleted = QColor(u"#B48EAD"_s),
                .statusPaused = QColor(u"#8D99AE"_s),
                .statusQueued = QColor(u"#EBCB8B"_s),
                .statusChecking = QColor(u"#88C0D0"_s),
                .statusError = QColor(u"#BF616A"_s),
                .statusWarning = QColor(u"#D08770"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (12) Tokyo Night
            presets.append(Preset {
                .id = u"tokyo-night"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Tokyo Night"),
                .description = QCoreApplication::translate("QVantaTheme", "Midnight indigo surfaces illuminated by electric sapphire and neon cyan accents."),
                .category = PresetCategory::Community,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#16161E"_s),
                .card = QColor(u"#1A1B26"_s),
                .cardElevated = QColor(u"#24283B"_s),
                .active = QColor(u"#292E42"_s),
                .hover = QColor(u"#222638"_s),
                .border = QColor(u"#2F3549"_s),
                .borderSubtle = QColor(u"#23273A"_s),

                .textPrimary = QColor(u"#C0CAF5"_s),
                .textSecondary = QColor(u"#9AA5CE"_s),
                .textMuted = QColor(u"#565F89"_s),
                .activeText = QColor(u"#E0E7FF"_s),

                .accent = QColor(u"#7AA2F7"_s),
                .accentHover = QColor(u"#8FB2FF"_s),
                .accentText = QColor(u"#15161E"_s),

                .piecesColor = QColor(u"#7AA2F7"_s),
                .piecesPartial = QColor(u"#7DCFFF"_s),
                .piecesMissing = QColor(u"#232638"_s),
                .piecesBorder = QColor(u"#343B58"_s),

                .progressTrack = QColor(u"#292E42"_s),
                .progressFill = QColor(u"#7AA2F7"_s),
                .progressComplete = QColor(u"#9ECE6A"_s),
                .progressPaused = QColor(u"#565F89"_s),
                .progressError = QColor(u"#F7768E"_s),

                .iconDefault = QColor(u"#A9B1D6"_s),
                .iconActive = QColor(u"#7DCFFF"_s),
                .iconMuted = QColor(u"#565F89"_s),

                .statusDownloading = QColor(u"#9ECE6A"_s),
                .statusSeeding = QColor(u"#7AA2F7"_s),
                .statusCompleted = QColor(u"#BB9AF7"_s),
                .statusPaused = QColor(u"#737AA2"_s),
                .statusQueued = QColor(u"#E0AF68"_s),
                .statusChecking = QColor(u"#7DCFFF"_s),
                .statusError = QColor(u"#F7768E"_s),
                .statusWarning = QColor(u"#FF9E64"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (13) Dracula
            presets.append(Preset {
                .id = u"dracula"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Dracula"),
                .description = QCoreApplication::translate("QVantaTheme", "Iconic Dracula charcoal surfaces with purple highlights and vivid cyan-green pills."),
                .category = PresetCategory::Community,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::FilledPill,

                .canvas = QColor(u"#21222C"_s),
                .card = QColor(u"#282A36"_s),
                .cardElevated = QColor(u"#343746"_s),
                .active = QColor(u"#44475A"_s),
                .hover = QColor(u"#373A4A"_s),
                .border = QColor(u"#44475A"_s),
                .borderSubtle = QColor(u"#343746"_s),

                .textPrimary = QColor(u"#F8F8F2"_s),
                .textSecondary = QColor(u"#BFBFBF"_s),
                .textMuted = QColor(u"#6272A4"_s),
                .activeText = QColor(u"#FFFFFF"_s),

                .accent = QColor(u"#BD93F9"_s),
                .accentHover = QColor(u"#CAA7FB"_s),
                .accentText = QColor(u"#191A21"_s),

                .piecesColor = QColor(u"#8BE9FD"_s),
                .piecesPartial = QColor(u"#FFB86C"_s),
                .piecesMissing = QColor(u"#343746"_s),
                .piecesBorder = QColor(u"#4D5166"_s),

                .progressTrack = QColor(u"#343746"_s),
                .progressFill = QColor(u"#BD93F9"_s),
                .progressComplete = QColor(u"#50FA7B"_s),
                .progressPaused = QColor(u"#6272A4"_s),
                .progressError = QColor(u"#FF5555"_s),

                .iconDefault = QColor(u"#D6D6D0"_s),
                .iconActive = QColor(u"#BD93F9"_s),
                .iconMuted = QColor(u"#6272A4"_s),

                .statusDownloading = QColor(u"#50FA7B"_s),
                .statusSeeding = QColor(u"#8BE9FD"_s),
                .statusCompleted = QColor(u"#BD93F9"_s),
                .statusPaused = QColor(u"#8B94B8"_s),
                .statusQueued = QColor(u"#F1FA8C"_s),
                .statusChecking = QColor(u"#8BE9FD"_s),
                .statusError = QColor(u"#FF5555"_s),
                .statusWarning = QColor(u"#FFB86C"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 8
            });

            // (14) Gruvbox Dark
            presets.append(Preset {
                .id = u"gruvbox-dark"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Gruvbox Dark"),
                .description = QCoreApplication::translate("QVantaTheme", "Retro warm earth dark tones with ochre gold accents and aqua pieces."),
                .category = PresetCategory::Community,
                .isDark = true,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#1D2021"_s),
                .card = QColor(u"#282828"_s),
                .cardElevated = QColor(u"#32302F"_s),
                .active = QColor(u"#3C3836"_s),
                .hover = QColor(u"#32302F"_s),
                .border = QColor(u"#504945"_s),
                .borderSubtle = QColor(u"#3C3836"_s),

                .textPrimary = QColor(u"#EBDBB2"_s),
                .textSecondary = QColor(u"#BDAE93"_s),
                .textMuted = QColor(u"#928374"_s),
                .activeText = QColor(u"#FBF1C7"_s),

                .accent = QColor(u"#FABD2F"_s),
                .accentHover = QColor(u"#FBC952"_s),
                .accentText = QColor(u"#1D2021"_s),

                .piecesColor = QColor(u"#83A598"_s),
                .piecesPartial = QColor(u"#FABD2F"_s),
                .piecesMissing = QColor(u"#32302F"_s),
                .piecesBorder = QColor(u"#504945"_s),

                .progressTrack = QColor(u"#3C3836"_s),
                .progressFill = QColor(u"#B8BB26"_s),
                .progressComplete = QColor(u"#8EC07C"_s),
                .progressPaused = QColor(u"#7C6F64"_s),
                .progressError = QColor(u"#FB4934"_s),

                .iconDefault = QColor(u"#D5C4A1"_s),
                .iconActive = QColor(u"#FABD2F"_s),
                .iconMuted = QColor(u"#7C6F64"_s),

                .statusDownloading = QColor(u"#B8BB26"_s),
                .statusSeeding = QColor(u"#83A598"_s),
                .statusCompleted = QColor(u"#D3869B"_s),
                .statusPaused = QColor(u"#928374"_s),
                .statusQueued = QColor(u"#FABD2F"_s),
                .statusChecking = QColor(u"#8EC07C"_s),
                .statusError = QColor(u"#FB4934"_s),
                .statusWarning = QColor(u"#FE8019"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            // (15) Gruvbox Light
            presets.append(Preset {
                .id = u"gruvbox-light"_s,
                .name = QCoreApplication::translate("QVantaTheme", "Gruvbox Light"),
                .description = QCoreApplication::translate("QVantaTheme", "Warm cream Gruvbox paper surfaces with deep pine-aqua pieces and earthy contrast."),
                .category = PresetCategory::Community,
                .isDark = false,
                .defaultProgressStyle = ProgressBarStyle::ThinLine,

                .canvas = QColor(u"#EBDBB2"_s),
                .card = QColor(u"#FBF1C7"_s),
                .cardElevated = QColor(u"#F2E5BC"_s),
                .active = QColor(u"#DFCFA4"_s),
                .hover = QColor(u"#F2E5BC"_s),
                .border = QColor(u"#D5C4A1"_s),
                .borderSubtle = QColor(u"#E6D7AF"_s),

                .textPrimary = QColor(u"#3C3836"_s),
                .textSecondary = QColor(u"#665C54"_s),
                .textMuted = QColor(u"#928374"_s),
                .activeText = QColor(u"#282828"_s),

                .accent = QColor(u"#B57614"_s),
                .accentHover = QColor(u"#96610F"_s),
                .accentText = QColor(u"#FBF1C7"_s),

                .piecesColor = QColor(u"#427B58"_s),
                .piecesPartial = QColor(u"#B57614"_s),
                .piecesMissing = QColor(u"#E6D7AF"_s),
                .piecesBorder = QColor(u"#BDAE93"_s),

                .progressTrack = QColor(u"#E2D3AA"_s),
                .progressFill = QColor(u"#427B58"_s),
                .progressComplete = QColor(u"#79740E"_s),
                .progressPaused = QColor(u"#A89984"_s),
                .progressError = QColor(u"#CC241D"_s),

                .iconDefault = QColor(u"#504945"_s),
                .iconActive = QColor(u"#B57614"_s),
                .iconMuted = QColor(u"#A89984"_s),

                .statusDownloading = QColor(u"#79740E"_s),
                .statusSeeding = QColor(u"#076678"_s),
                .statusCompleted = QColor(u"#8F3F71"_s),
                .statusPaused = QColor(u"#7C6F64"_s),
                .statusQueued = QColor(u"#B57614"_s),
                .statusChecking = QColor(u"#427B58"_s),
                .statusError = QColor(u"#CC241D"_s),
                .statusWarning = QColor(u"#AF3A03"_s),

                .cardRadius = 10,
                .controlRadius = 6,
                .pillRadius = 7
            });

            return presets;
        }
    }

    const QList<Preset> &builtInPresets()
    {
        static const QList<Preset> presets = createBuiltInPresets();
        return presets;
    }

    const Preset *findPresetById(const QString &id)
    {
        const QList<Preset> &presets = builtInPresets();
        for (const Preset &preset : presets)
        {
            if (preset.id.compare(id, Qt::CaseInsensitive) == 0)
                return &preset;
        }
        return nullptr;
    }

    const Preset &defaultPresetForAppearance(const bool isDark)
    {
        const QString defaultId = isDark ? QString::fromUtf16(DEFAULT_DARK_PRESET_ID)
                                         : QString::fromUtf16(DEFAULT_LIGHT_PRESET_ID);
        const Preset *preset = findPresetById(defaultId);
        Q_ASSERT(preset != nullptr);
        return *preset;
    }

    QString themeModeToString(const ThemeMode mode)
    {
        switch (mode)
        {
        case ThemeMode::AutoSystem:
            return u"auto"_s;
        case ThemeMode::FixedPreset:
            return u"preset"_s;
        case ThemeMode::External:
            return u"external"_s;
        case ThemeMode::SystemNative:
            return u"native"_s;
        }

        return u"auto"_s;
    }

    ThemeMode themeModeFromString(const QString &value, const ThemeMode fallback)
    {
        if (value.compare(u"auto"_s, Qt::CaseInsensitive) == 0)
            return ThemeMode::AutoSystem;
        if (value.compare(u"preset"_s, Qt::CaseInsensitive) == 0)
            return ThemeMode::FixedPreset;
        if (value.compare(u"external"_s, Qt::CaseInsensitive) == 0)
            return ThemeMode::External;
        if (value.compare(u"native"_s, Qt::CaseInsensitive) == 0)
            return ThemeMode::SystemNative;
        return fallback;
    }

    QString progressBarStyleToString(const ProgressBarStyle style)
    {
        switch (style)
        {
        case ProgressBarStyle::FollowTheme:
            return u"theme"_s;
        case ProgressBarStyle::ThinLine:
            return u"thin-line"_s;
        case ProgressBarStyle::FilledPill:
            return u"filled-pill"_s;
        case ProgressBarStyle::Classic:
            return u"classic"_s;
        }

        return u"theme"_s;
    }

    ProgressBarStyle progressBarStyleFromString(const QString &value, const ProgressBarStyle fallback)
    {
        if (value.compare(u"theme"_s, Qt::CaseInsensitive) == 0)
            return ProgressBarStyle::FollowTheme;
        if (value.compare(u"thin-line"_s, Qt::CaseInsensitive) == 0)
            return ProgressBarStyle::ThinLine;
        if (value.compare(u"filled-pill"_s, Qt::CaseInsensitive) == 0)
            return ProgressBarStyle::FilledPill;
        if (value.compare(u"classic"_s, Qt::CaseInsensitive) == 0)
            return ProgressBarStyle::Classic;
        return fallback;
    }

    const QList<AccentSwatch> &curatedAccentSwatches()
    {
        static const QList<AccentSwatch> swatches = {
            {QCoreApplication::translate("QVantaTheme", "Horizon Teal"), QColor(u"#2FA396"_s)},
            {QCoreApplication::translate("QVantaTheme", "Emerald"), QColor(u"#34D399"_s)},
            {QCoreApplication::translate("QVantaTheme", "Ocean Blue"), QColor(u"#0A84FF"_s)},
            {QCoreApplication::translate("QVantaTheme", "Cobalt"), QColor(u"#4D92CD"_s)},
            {QCoreApplication::translate("QVantaTheme", "Violet"), QColor(u"#8B5CF6"_s)},
            {QCoreApplication::translate("QVantaTheme", "Rose"), QColor(u"#F43F5E"_s)},
            {QCoreApplication::translate("QVantaTheme", "Amber"), QColor(u"#F59E0B"_s)},
            {QCoreApplication::translate("QVantaTheme", "Crimson"), QColor(u"#EF4444"_s)}
        };
        return swatches;
    }

    Preset applyCustomAccent(const Preset &basePreset, const QColor &accentColor)
    {
        if (!accentColor.isValid())
            return basePreset;

        const auto blend = [](const QColor &a, const QColor &b, const qreal ratio) -> QColor
        {
            const qreal inv = 1.0 - ratio;
            return QColor::fromRgbF(
                (a.redF() * inv) + (b.redF() * ratio),
                (a.greenF() * inv) + (b.greenF() * ratio),
                (a.blueF() * inv) + (b.blueF() * ratio),
                1.0);
        };

        Preset result = basePreset;
        const QColor cleanAccent = QColor::fromRgb(accentColor.red(), accentColor.green(), accentColor.blue());
        const qreal luma = (0.2126 * cleanAccent.redF())
            + (0.7152 * cleanAccent.greenF())
            + (0.0722 * cleanAccent.blueF());

        result.accent = cleanAccent;
        result.accentHover = basePreset.isDark
            ? blend(cleanAccent, QColor(u"#FFFFFF"_s), 0.14)
            : blend(cleanAccent, QColor(u"#000000"_s), 0.12);
        result.accentText = (luma > 0.56) ? QColor(u"#111413"_s) : QColor(u"#FFFFFF"_s);

        result.active = blend(basePreset.card, cleanAccent, basePreset.isDark ? 0.24 : 0.18);
        result.activeText = basePreset.isDark ? QColor(u"#FFFFFF"_s) : QColor(u"#111413"_s);
        result.progressFill = cleanAccent;
        result.progressComplete = blend(cleanAccent, basePreset.progressComplete, 0.35);
        result.piecesColor = cleanAccent;
        result.iconActive = cleanAccent;

        return result;
    }

    LayoutDensityMetrics densityMetrics(const LayoutDensity density)
    {
        switch (density)
        {
        case LayoutDensity::Compact:
            return LayoutDensityMetrics {
                .transferRowMinHeight = 23,
                .treeItemPaddingV = 1,
                .treeItemPaddingH = 5,
                .headerPaddingV = 4,
                .headerPaddingH = 6,
                .sidebarItemPaddingV = 2,
                .sidebarItemPaddingH = 6,
                .toolbarPaddingV = 2,
                .toolbarPaddingH = 6,
                .toolButtonPaddingV = 3,
                .toolButtonPaddingH = 5,
                .splitterHandleWidth = 4,
                .centralMarginH = 4,
                .centralMarginV = 2
            };
        case LayoutDensity::Spacious:
            return LayoutDensityMetrics {
                .transferRowMinHeight = 34,
                .treeItemPaddingV = 5,
                .treeItemPaddingH = 8,
                .headerPaddingV = 8,
                .headerPaddingH = 10,
                .sidebarItemPaddingV = 6,
                .sidebarItemPaddingH = 10,
                .toolbarPaddingV = 6,
                .toolbarPaddingH = 10,
                .toolButtonPaddingV = 7,
                .toolButtonPaddingH = 9,
                .splitterHandleWidth = 8,
                .centralMarginH = 10,
                .centralMarginV = 5
            };
        case LayoutDensity::Comfortable:
        default:
            return LayoutDensityMetrics {};
        }
    }

    QString layoutDensityToString(const LayoutDensity density)
    {
        switch (density)
        {
        case LayoutDensity::Compact:
            return u"compact"_s;
        case LayoutDensity::Spacious:
            return u"spacious"_s;
        case LayoutDensity::Comfortable:
        default:
            return u"comfortable"_s;
        }
    }

    LayoutDensity layoutDensityFromString(const QString &value, const LayoutDensity fallback)
    {
        if (value.compare(u"compact"_s, Qt::CaseInsensitive) == 0)
            return LayoutDensity::Compact;
        if (value.compare(u"comfortable"_s, Qt::CaseInsensitive) == 0)
            return LayoutDensity::Comfortable;
        if (value.compare(u"spacious"_s, Qt::CaseInsensitive) == 0)
            return LayoutDensity::Spacious;
        return fallback;
    }

    QString windowsBackdropToString(const WindowsBackdrop backdrop)
    {
        switch (backdrop)
        {
        case WindowsBackdrop::Mica:
            return u"mica"_s;
        case WindowsBackdrop::MicaAlt:
            return u"mica-alt"_s;
        case WindowsBackdrop::Acrylic:
            return u"acrylic"_s;
        case WindowsBackdrop::SolidCanvas:
            return u"solid"_s;
        }
        return u"mica"_s;
    }

    WindowsBackdrop windowsBackdropFromString(const QString &value, const WindowsBackdrop fallback)
    {
        if (value.compare(u"mica"_s, Qt::CaseInsensitive) == 0)
            return WindowsBackdrop::Mica;
        if (value.compare(u"mica-alt"_s, Qt::CaseInsensitive) == 0)
            return WindowsBackdrop::MicaAlt;
        if (value.compare(u"acrylic"_s, Qt::CaseInsensitive) == 0)
            return WindowsBackdrop::Acrylic;
        if (value.compare(u"solid"_s, Qt::CaseInsensitive) == 0)
            return WindowsBackdrop::SolidCanvas;
        return fallback;
    }
}
