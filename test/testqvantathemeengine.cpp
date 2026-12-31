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

#include <cmath>

#include <QApplication>
#include <QBitArray>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QImage>
#include <QMouseEvent>
#include <QObject>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "base/global.h"
#include "base/logger.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/settingsstorage.h"
#include "gui/progressbarpainter.h"
#include "gui/properties/downloadedpiecesbar.h"
#include "gui/properties/pieceavailabilitybar.h"
#include "gui/properties/speedplotview.h"
#include "gui/theme/qvantacommandpalette.h"
#include "gui/theme/qvantaemptystateoverlay.h"
#include "gui/theme/qvantaiconengine.h"
#include "gui/theme/qvantasupportdialog.h"
#include "gui/theme/qvantathemeengine.h"
#include "gui/theme/qvantathemegallerydialog.h"
#include "gui/theme/qvantathemepreset.h"
#include "gui/uithememanager.h"

using namespace Qt::Literals::StringLiterals;

class TestQVantaThemeEngine final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestQVantaThemeEngine)

public:
    TestQVantaThemeEngine() = default;

private slots:
    void testReferencePresetsExactTokens() const
    {
        // (1) Vanta Slate Dark
        const QVantaTheme::Preset *slateDark = QVantaTheme::findPresetById(u"vanta-slate-dark"_s);
        QVERIFY(slateDark != nullptr);
        QCOMPARE(slateDark->isDark, true);
        QCOMPARE(slateDark->defaultProgressStyle, QVantaTheme::ProgressBarStyle::ThinLine);
        QCOMPARE(slateDark->canvas, QColor(u"#121212"_s));
        QCOMPARE(slateDark->card, QColor(u"#191919"_s));
        QCOMPARE(slateDark->active, QColor(u"#292929"_s));
        QCOMPARE(slateDark->piecesColor, QColor(u"#52C3AF"_s));

        // (2) Vanta Slate Light
        const QVantaTheme::Preset *slateLight = QVantaTheme::findPresetById(u"vanta-slate-light"_s);
        QVERIFY(slateLight != nullptr);
        QCOMPARE(slateLight->isDark, false);
        QCOMPARE(slateLight->defaultProgressStyle, QVantaTheme::ProgressBarStyle::ThinLine);
        QCOMPARE(slateLight->canvas, QColor(u"#EBEAE6"_s));
        QCOMPARE(slateLight->card, QColor(u"#FBFAF8"_s));
        QCOMPARE(slateLight->active, QColor(u"#E9E8E6"_s));
        QCOMPARE(slateLight->piecesColor, QColor(u"#1F766D"_s));

        // (3) Obsidian Pine Dark
        const QVantaTheme::Preset *obsidianPine = QVantaTheme::findPresetById(u"obsidian-pine-dark"_s);
        QVERIFY(obsidianPine != nullptr);
        QCOMPARE(obsidianPine->isDark, true);
        QCOMPARE(obsidianPine->defaultProgressStyle, QVantaTheme::ProgressBarStyle::FilledPill);
        QCOMPARE(obsidianPine->canvas, QColor(u"#0F1110"_s));
        QCOMPARE(obsidianPine->card, QColor(u"#161A19"_s));
        QCOMPARE(obsidianPine->active, QColor(u"#16302D"_s));
        QCOMPARE(obsidianPine->piecesColor, QColor(u"#4D92CD"_s));

        // (4) Warm Parchment Light
        const QVantaTheme::Preset *warmParchment = QVantaTheme::findPresetById(u"warm-parchment-light"_s);
        QVERIFY(warmParchment != nullptr);
        QCOMPARE(warmParchment->isDark, false);
        QCOMPARE(warmParchment->defaultProgressStyle, QVantaTheme::ProgressBarStyle::FilledPill);
        QCOMPARE(warmParchment->canvas, QColor(u"#ECE7E1"_s));
        QCOMPARE(warmParchment->card, QColor(u"#F9F8F4"_s));
        QCOMPARE(warmParchment->active, QColor(u"#D6F5F0"_s));
        QCOMPARE(warmParchment->piecesColor, QColor(u"#4D92CD"_s));
    }

    void testCuratedExtrasAndUniqueness() const
    {
        const QStringList expectedIds = {
            u"vanta-slate-dark"_s,
            u"vanta-slate-light"_s,
            u"obsidian-pine-dark"_s,
            u"warm-parchment-light"_s,
            u"vanta-oled"_s,
            u"vanta-noir"_s,
            u"macos-tahoe-dark"_s,
            u"macos-tahoe-light"_s,
            u"catppuccin-mocha"_s,
            u"catppuccin-latte"_s,
            u"nord"_s,
            u"tokyo-night"_s,
            u"dracula"_s,
            u"gruvbox-dark"_s,
            u"gruvbox-light"_s
        };

        const QList<QVantaTheme::Preset> &presets = QVantaTheme::builtInPresets();
        QCOMPARE(presets.size(), expectedIds.size());

        QSet<QString> seenIds;
        for (const QVantaTheme::Preset &preset : presets)
        {
            QVERIFY(!preset.id.isEmpty());
            QVERIFY(!preset.name.isEmpty());
            QVERIFY(!seenIds.contains(preset.id));
            seenIds.insert(preset.id);

            QVERIFY(preset.canvas.isValid());
            QVERIFY(preset.card.isValid());
            QVERIFY(preset.cardElevated.isValid());
            QVERIFY(preset.active.isValid());
            QVERIFY(preset.border.isValid());
            QVERIFY(preset.textPrimary.isValid());
            QVERIFY(preset.accent.isValid());
            QVERIFY(preset.piecesColor.isValid());
            QVERIFY(preset.progressTrack.isValid());
            QVERIFY(preset.progressFill.isValid());
            QVERIFY(preset.iconDefault.isValid());
        }

        for (const QString &id : expectedIds)
            QVERIFY2(QVantaTheme::findPresetById(id) != nullptr, qUtf8Printable(id));
    }

    void testPaletteAndStyleSheetGeneration() const
    {
        const QRegularExpression unreplacedPlaceholder(u"%\\d+"_s);

        for (const QVantaTheme::Preset &preset : QVantaTheme::builtInPresets())
        {
            const QPalette pal = QVantaThemeEngine::buildPalette(preset);
            QCOMPARE(pal.color(QPalette::Active, QPalette::Window), preset.canvas);
            QCOMPARE(pal.color(QPalette::Active, QPalette::Base), preset.card);
            QCOMPARE(pal.color(QPalette::Active, QPalette::Highlight), preset.active);
            QCOMPARE(pal.color(QPalette::Active, QPalette::HighlightedText), preset.activeText);
            QCOMPARE(pal.color(QPalette::Active, QPalette::Text), preset.textPrimary);

            const QString qss = QVantaThemeEngine::buildStyleSheet(preset);
            QVERIFY(!qss.isEmpty());
            QVERIFY2(!unreplacedPlaceholder.match(qss).hasMatch(), qUtf8Printable(preset.id));
            QVERIFY(qss.contains(preset.canvas.name(QColor::HexRgb), Qt::CaseInsensitive));
            QVERIFY(qss.contains(preset.card.name(QColor::HexRgb), Qt::CaseInsensitive));
            QVERIFY(qss.contains(preset.active.name(QColor::HexRgb), Qt::CaseInsensitive));
            QVERIFY(qss.contains(u"qvantaMacUnifiedTitlebar=\"true\""_s));
            QVERIFY(qss.contains(u"qvantaMacVibrancy=\"true\""_s));
            QVERIFY(qss.contains(u"qvantaMetaLabel=\"true\""_s));
            QVERIFY(qss.contains(u"qvantaTabSelected=\"true\""_s));
            QVERIFY(qss.contains(u"QFrame#qvantaPropTabDivider"_s));
            QVERIFY(qss.contains(u"QFrame#qvantaStatusDivider"_s));
            QVERIFY(qss.contains(u"QComboBox::down-arrow"_s));
            QVERIFY(qss.contains(u"QSpinBox::up-arrow"_s));
            QVERIFY(qss.contains(u"QCheckBox::indicator:checked"_s));
            QVERIFY(qss.contains(u"QRadioButton::indicator:checked"_s));
            QVERIFY(qss.contains(u"OptionsDialog QListWidget#tabSelection"_s));
            QVERIFY(qss.contains(u"qvantaSecondaryAccent=\"true\""_s));
            QVERIFY(qss.contains(u"qvantaHintLabel=\"true\""_s));
            QVERIFY(qss.contains(u"QFrame#qvantaDialogFooterDivider"_s));
            QVERIFY(qss.contains(preset.isDark
                ? u":/icons/qvanta-chevron-down-dark.svg"_s
                : u":/icons/qvanta-chevron-down-light.svg"_s));

            QCOMPARE(QVantaThemeEngine::resolveThemeColor(preset, u"PiecesBar.Piece"_s), preset.piecesColor);
            QCOMPARE(QVantaThemeEngine::resolveThemeColor(preset, u"ProgressBar"_s), preset.progressFill);
            QCOMPARE(QVantaThemeEngine::resolveThemeColor(preset, u"TransferList.Downloading"_s), preset.statusDownloading);
            QCOMPARE(QVantaThemeEngine::resolveThemeColor(preset, u"TransferList.Error"_s), preset.statusError);
        }
    }

    void testDynamicSvgRecoloring() const
    {
        const QVantaTheme::Preset *slateDark = QVantaTheme::findPresetById(u"vanta-slate-dark"_s);
        QVERIFY(slateDark != nullptr);
        const QVantaTheme::IconPalette iconPalette = QVantaTheme::IconPalette::fromPreset(*slateDark);

        // Neutral chrome icon recolors to iconDefault / iconActive / iconMuted
        const QByteArray sampleConfigure = "<svg><path fill=\"#1e90ff\" stroke=\"#1e90ff\"/></svg>";
        const QString normalSvg = QString::fromUtf8(
            QVantaTheme::SvgIconEngine::recolorSvgData(u"configure"_s, sampleConfigure, iconPalette, QIcon::Normal));
        QVERIFY(normalSvg.contains(slateDark->iconDefault.name(QColor::HexRgb), Qt::CaseInsensitive));
        QVERIFY(!normalSvg.contains(u"#1e90ff"_s, Qt::CaseInsensitive));

        const QString disabledSvg = QString::fromUtf8(
            QVantaTheme::SvgIconEngine::recolorSvgData(u"configure"_s, sampleConfigure, iconPalette, QIcon::Disabled));
        QVERIFY(disabledSvg.contains(slateDark->iconMuted.name(QColor::HexRgb), Qt::CaseInsensitive));

        // Dual-color icon preserves distinct downloading + seeding tones
        const QByteArray sampleFilterActive = "<svg><path fill=\"#008000\"/><path fill=\"#4169e1\"/></svg>";
        const QString dualSvg = QString::fromUtf8(
            QVantaTheme::SvgIconEngine::recolorSvgData(u"filter-active"_s, sampleFilterActive, iconPalette, QIcon::Normal));
        QVERIFY(dualSvg.contains(slateDark->statusDownloading.name(QColor::HexRgb), Qt::CaseInsensitive));
        QVERIFY(dualSvg.contains(slateDark->statusSeeding.name(QColor::HexRgb), Qt::CaseInsensitive));

        // Brand icons remain byte-for-byte untouched
        const QByteArray sampleBrand = "<svg><path fill=\"#2dd4bf\"/></svg>";
        const QByteArray untouched = QVantaTheme::SvgIconEngine::recolorSvgData(u"qbittorrent-tray"_s, sampleBrand, iconPalette, QIcon::Normal);
        QCOMPARE(untouched, sampleBrand);
    }

    void testProgressBarPaintersAndCardRender() const
    {
        const QVantaTheme::Preset *slateDark = QVantaTheme::findPresetById(u"vanta-slate-dark"_s);
        const QVantaTheme::Preset *warmParchment = QVantaTheme::findPresetById(u"warm-parchment-light"_s);
        QVERIFY(slateDark != nullptr);
        QVERIFY(warmParchment != nullptr);

        // Contrast helper checks
        QCOMPARE(ProgressBarPainter::contrastingTextColor(QColor(u"#1F766D"_s)), QColor(u"#FFFFFF"_s));
        QCOMPARE(ProgressBarPainter::contrastingTextColor(QColor(u"#F9F8F4"_s)), QColor(u"#111413"_s));

        // Thin-Line offscreen render test
        QImage thinImg(180, 28, QImage::Format_ARGB32_Premultiplied);
        thinImg.fill(slateDark->card);
        {
            QPainter p(&thinImg);
            ProgressBarPainter::paintThinLine(&p, thinImg.rect(), u"68.5%"_s, 69,
                slateDark->progressTrack, slateDark->progressFill, slateDark->textPrimary, QFont());
        }
        QVERIFY(!thinImg.isNull());

        // Filled-Pill offscreen render test
        QImage pillImg(180, 28, QImage::Format_ARGB32_Premultiplied);
        pillImg.fill(warmParchment->card);
        {
            QPainter p(&pillImg);
            ProgressBarPainter::paintFilledPill(&p, pillImg.rect(), u"50.0%"_s, 50,
                warmParchment->progressTrack, warmParchment->borderSubtle, warmParchment->progressFill,
                warmParchment->textPrimary, QFont());
        }
        QVERIFY(!pillImg.isNull());

        // Verify pixels actually changed from uniform background
        bool thinHasFill = false;
        bool pillHasFill = false;
        for (int y = 0; y < 28; ++y)
        {
            for (int x = 0; x < 180; ++x)
            {
                if (thinImg.pixelColor(x, y) != slateDark->card)
                    thinHasFill = true;
                if (pillImg.pixelColor(x, y) != warmParchment->card)
                    pillHasFill = true;
            }
        }
        QVERIFY(thinHasFill);
        QVERIFY(pillHasFill);

        // Theme preview card offscreen paint test
        QVantaThemeCardWidget card(*slateDark);
        card.setCardState(true, true, false, QVantaTheme::ProgressBarStyle::FollowTheme);
        const QPixmap cardPixmap = card.grab();
        QVERIFY(!cardPixmap.isNull());
        QCOMPARE(cardPixmap.size(), card.size());
    }

    void testLiveSwitchingAutoPairAndExternalFallback() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        auto *themeManager = UIThemeManager::instance();
        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(themeManager != nullptr);
        QVERIFY(engine != nullptr);

        QSignalSpy changedSpy(themeManager, &UIThemeManager::themeChanged);

        // Auto System pair defaults to Vanta Slate Dark / Light
        QCOMPARE(engine->themeMode(), QVantaTheme::ThemeMode::AutoSystem);
        engine->setSystemDarkHint(true);
        QCOMPARE(engine->activePreset().id, u"vanta-slate-dark"_s);
        QCOMPARE(engine->effectiveProgressBarStyle(), QVantaTheme::ProgressBarStyle::ThinLine);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), QColor(u"#52C3AF"_s));
        QCOMPARE(qApp->palette().color(QPalette::Active, QPalette::Window), QColor(u"#121212"_s));

        // OS switches to Light -> live switch to Vanta Slate Light with zero restart
        engine->setSystemDarkHint(false);
        QCOMPARE(engine->activePreset().id, u"vanta-slate-light"_s);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), QColor(u"#1F766D"_s));
        QCOMPARE(qApp->palette().color(QPalette::Active, QPalette::Window), QColor(u"#EBEAE6"_s));
        QVERIFY(changedSpy.count() >= 1);

        // Switch Auto pair to Warm Parchment Light + Obsidian Pine Dark
        engine->setAutoPresetPair(u"warm-parchment-light"_s, u"obsidian-pine-dark"_s);
        QCOMPARE(engine->activePreset().id, u"warm-parchment-light"_s);
        QCOMPARE(engine->effectiveProgressBarStyle(), QVantaTheme::ProgressBarStyle::FilledPill);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), QColor(u"#4D92CD"_s));

        engine->setSystemDarkHint(true);
        QCOMPARE(engine->activePreset().id, u"obsidian-pine-dark"_s);
        QCOMPARE(qApp->palette().color(QPalette::Active, QPalette::Highlight), QColor(u"#16302D"_s));

        // Capture snapshot & test FixedPreset + progress bar override + macOS vibrancy toggle
        QCOMPARE(engine->macSidebarVibrancyEnabled(), true);
        const QVantaThemeEngine::ThemeSnapshot snapshot = engine->captureSnapshot();
        engine->selectPreset(u"catppuccin-mocha"_s);
        QCOMPARE(engine->themeMode(), QVantaTheme::ThemeMode::FixedPreset);
        QCOMPARE(engine->activePreset().id, u"catppuccin-mocha"_s);

        engine->setProgressBarStyleSetting(QVantaTheme::ProgressBarStyle::ThinLine);
        QCOMPARE(engine->effectiveProgressBarStyle(), QVantaTheme::ProgressBarStyle::ThinLine);

        const int spyBeforeVibrancy = changedSpy.count();
        engine->setMacSidebarVibrancyEnabled(false);
        QCOMPARE(engine->macSidebarVibrancyEnabled(), false);
        QVERIFY(changedSpy.count() > spyBeforeVibrancy);

        // External folder theme (config.json + stylesheet.qss) live fallback
        const QString extDir = tempDir.filePath(u"ext_theme"_s);
        QVERIFY(QDir().mkpath(extDir));
        {
            QFile cfg(extDir + u"/config.json"_s);
            QVERIFY(cfg.open(QIODevice::WriteOnly));
            cfg.write("{\"colors\":{\"PiecesBar.Piece\":\"#FF5500\"}}");
        }
        {
            QFile qssFile(extDir + u"/stylesheet.qss"_s);
            QVERIFY(qssFile.open(QIODevice::WriteOnly));
            qssFile.write("QWidget { color: #FF5500; }");
        }
        engine->selectExternalTheme(Path(extDir + u"/config.json"_s));
        QCOMPARE(engine->themeMode(), QVantaTheme::ThemeMode::External);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), QColor(u"#FF5500"_s));
        QVERIFY(qApp->styleSheet().contains(u"#FF5500"_s));

        // Switch to SystemNative cleanly clears stylesheet
        engine->setThemeMode(QVantaTheme::ThemeMode::SystemNative);
        QVERIFY(qApp->styleSheet().isEmpty());

        // Restore snapshot cleanly returns to Obsidian Pine Dark Auto pair and vibrancy enabled
        engine->restoreSnapshot(snapshot);
        QCOMPARE(engine->themeMode(), QVantaTheme::ThemeMode::AutoSystem);
        QCOMPARE(engine->activePreset().id, u"obsidian-pine-dark"_s);
        QCOMPARE(engine->progressBarStyleSetting(), QVantaTheme::ProgressBarStyle::FollowTheme);
        QCOMPARE(engine->macSidebarVibrancyEnabled(), true);

        // Test Milestone 3: Custom accent override, layout density, and Windows backdrop + Revert snapshot
        const QVantaThemeEngine::ThemeSnapshot m3Snapshot = engine->captureSnapshot();
        QCOMPARE(engine->customAccentEnabled(), false);
        QCOMPARE(engine->layoutDensity(), QVantaTheme::LayoutDensity::Comfortable);
        QCOMPARE(engine->windowsBackdrop(), QVantaTheme::WindowsBackdrop::Mica);

        const QColor violetAccent(u"#8B5CF6"_s);
        engine->setCustomAccentColor(violetAccent);
        QCOMPARE(engine->customAccentEnabled(), true);
        QCOMPARE(engine->customAccentColor(), violetAccent);
        QCOMPARE(engine->activePreset().accent, violetAccent);
        QCOMPARE(engine->activePreset().progressFill, violetAccent);
        QCOMPARE(engine->activePreset().piecesColor, violetAccent);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), violetAccent);
        QCOMPARE(qApp->palette().color(QPalette::Active, QPalette::Link), violetAccent);

        // Layout density live switching updates generated QSS padding & splitter handle width
        engine->setLayoutDensity(QVantaTheme::LayoutDensity::Compact);
        QCOMPARE(engine->layoutDensity(), QVantaTheme::LayoutDensity::Compact);
        QVERIFY(qApp->styleSheet().contains(u"width: 4px;"_s));
        QVERIFY(qApp->styleSheet().contains(u"padding: 1px 5px;"_s));

        engine->setLayoutDensity(QVantaTheme::LayoutDensity::Spacious);
        QCOMPARE(engine->layoutDensity(), QVantaTheme::LayoutDensity::Spacious);
        QVERIFY(qApp->styleSheet().contains(u"width: 8px;"_s));
        QVERIFY(qApp->styleSheet().contains(u"padding: 5px 8px;"_s));

        engine->setWindowsBackdrop(QVantaTheme::WindowsBackdrop::Acrylic);
        QCOMPARE(engine->windowsBackdrop(), QVantaTheme::WindowsBackdrop::Acrylic);

        engine->restoreSnapshot(m3Snapshot);
        QCOMPARE(engine->customAccentEnabled(), false);
        QCOMPARE(engine->layoutDensity(), QVantaTheme::LayoutDensity::Comfortable);
        QCOMPARE(engine->windowsBackdrop(), QVantaTheme::WindowsBackdrop::Mica);
        QCOMPARE(themeManager->getColor(u"PiecesBar.Piece"_s), QColor(u"#4D92CD"_s));

        // Live Theme Gallery dialog render check (and optional PNG dump for visual inspection)
        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");
        QVantaThemeGalleryDialog gallery;
        gallery.resize(900, 700);
        gallery.show();
        QCoreApplication::processEvents();
        QVERIFY(!gallery.grab().isNull());

        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            const QStringList previewIds = {
                u"vanta-slate-dark"_s,
                u"vanta-slate-light"_s,
                u"obsidian-pine-dark"_s,
                u"warm-parchment-light"_s
            };
            for (const QString &id : previewIds)
            {
                engine->selectPreset(id);
                QCoreApplication::processEvents();
                gallery.grab().save(dumpDir + u"/gallery_"_s + id + u".png"_s);
            }

            // Render side-by-side Thin-Line & Filled-Pill progress showcase across the 4 reference presets
            QImage showcase(760, 320, QImage::Format_ARGB32_Premultiplied);
            showcase.fill(QColor(u"#101012"_s));
            QPainter p(&showcase);
            int yOffset = 12;
            for (const QString &id : previewIds)
            {
                const QVantaTheme::Preset *preset = QVantaTheme::findPresetById(id);
                QVERIFY(preset != nullptr);
                QRect rowBg(12, yOffset, 736, 68);
                p.fillRect(rowBg, preset->card);
                p.setPen(preset->border);
                p.drawRect(rowBg);

                p.setPen(preset->textPrimary);
                p.drawText(QRect(24, yOffset + 6, 170, 26), Qt::AlignVCenter | Qt::AlignLeft, preset->name);
                p.setPen(preset->textSecondary);
                p.drawText(QRect(24, yOffset + 34, 170, 26), Qt::AlignVCenter | Qt::AlignLeft,
                    (preset->defaultProgressStyle == QVantaTheme::ProgressBarStyle::ThinLine) ? u"Thin-Line default"_s : u"Filled-Pill default"_s);

                // Thin-Line sample (68%)
                ProgressBarPainter::paintThinLine(&p, QRect(200, yOffset + 4, 250, 28), u"68.4%"_s, 68,
                    preset->progressTrack, preset->progressFill, preset->textPrimary, QFont());
                ProgressBarPainter::paintThinLine(&p, QRect(200, yOffset + 36, 250, 28), u"100%"_s, 100,
                    preset->progressTrack, preset->progressComplete, preset->textPrimary, QFont());

                // Filled-Pill sample (50% dual-clip contrast + 100% complete)
                ProgressBarPainter::paintFilledPill(&p, QRect(470, yOffset + 4, 260, 28), u"50.0%"_s, 50,
                    preset->progressTrack, preset->borderSubtle, preset->progressFill, preset->textPrimary, QFont());
                ProgressBarPainter::paintFilledPill(&p, QRect(470, yOffset + 36, 260, 28), u"100%"_s, 100,
                    preset->progressTrack, preset->borderSubtle, preset->progressComplete, preset->textPrimary, QFont());

                yOffset += 76;
            }
            p.end();
            showcase.save(dumpDir + u"/progress_showcase.png"_s);
        }
    }

    void testCustomAccentAndDensityHelpers() const
    {
        QVERIFY(!QVantaTheme::curatedAccentSwatches().isEmpty());

        const QVantaTheme::Preset *slateDark = QVantaTheme::findPresetById(u"vanta-slate-dark"_s);
        QVERIFY(slateDark != nullptr);

        // Bright accent -> dark contrasting accentText
        const QVantaTheme::Preset brightOverride = QVantaTheme::applyCustomAccent(*slateDark, QColor(u"#FACC15"_s));
        QCOMPARE(brightOverride.accent, QColor(u"#FACC15"_s));
        QCOMPARE(brightOverride.accentText, QColor(u"#111413"_s));
        QCOMPARE(brightOverride.piecesColor, QColor(u"#FACC15"_s));

        // Deep accent -> white contrasting accentText
        const QVantaTheme::Preset deepOverride = QVantaTheme::applyCustomAccent(*slateDark, QColor(u"#1D4ED8"_s));
        QCOMPARE(deepOverride.accentText, QColor(u"#FFFFFF"_s));

        // Density ordering invariant
        const auto compact = QVantaTheme::densityMetrics(QVantaTheme::LayoutDensity::Compact);
        const auto comfortable = QVantaTheme::densityMetrics(QVantaTheme::LayoutDensity::Comfortable);
        const auto spacious = QVantaTheme::densityMetrics(QVantaTheme::LayoutDensity::Spacious);
        QVERIFY(compact.transferRowMinHeight < comfortable.transferRowMinHeight);
        QVERIFY(comfortable.transferRowMinHeight < spacious.transferRowMinHeight);

        const QRegularExpression unreplacedPlaceholder(u"%\\d+"_s);
        for (const QVantaTheme::LayoutDensity density : {
            QVantaTheme::LayoutDensity::Compact,
            QVantaTheme::LayoutDensity::Comfortable,
            QVantaTheme::LayoutDensity::Spacious})
        {
            const QString qss = QVantaThemeEngine::buildStyleSheet(*slateDark, density);
            QVERIFY(!unreplacedPlaceholder.match(qss).hasMatch());
        }
    }

    void testSerializationRoundTrip() const
    {
        for (const QVantaTheme::ThemeMode mode : {
            QVantaTheme::ThemeMode::AutoSystem,
            QVantaTheme::ThemeMode::FixedPreset,
            QVantaTheme::ThemeMode::External,
            QVantaTheme::ThemeMode::SystemNative})
        {
            QCOMPARE(QVantaTheme::themeModeFromString(QVantaTheme::themeModeToString(mode)), mode);
        }

        for (const QVantaTheme::ProgressBarStyle style : {
            QVantaTheme::ProgressBarStyle::FollowTheme,
            QVantaTheme::ProgressBarStyle::ThinLine,
            QVantaTheme::ProgressBarStyle::FilledPill,
            QVantaTheme::ProgressBarStyle::Classic})
        {
            QCOMPARE(QVantaTheme::progressBarStyleFromString(QVantaTheme::progressBarStyleToString(style)), style);
        }

        for (const QVantaTheme::LayoutDensity density : {
            QVantaTheme::LayoutDensity::Compact,
            QVantaTheme::LayoutDensity::Comfortable,
            QVantaTheme::LayoutDensity::Spacious})
        {
            QCOMPARE(QVantaTheme::layoutDensityFromString(QVantaTheme::layoutDensityToString(density)), density);
        }

        for (const QVantaTheme::WindowsBackdrop backdrop : {
            QVantaTheme::WindowsBackdrop::Mica,
            QVantaTheme::WindowsBackdrop::MicaAlt,
            QVantaTheme::WindowsBackdrop::Acrylic,
            QVantaTheme::WindowsBackdrop::SolidCanvas})
        {
            QCOMPARE(QVantaTheme::windowsBackdropFromString(QVantaTheme::windowsBackdropToString(backdrop)), backdrop);
        }
    }

    void testSpeedPlotViewSmoothCurvesAndThemeSync() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(engine != nullptr);

        SpeedPlotView plot;
        plot.resize(780, 300);
        plot.setPeriod(SpeedPlotView::MIN5);
        plot.setGraphEnable(SpeedPlotView::DOWN, true);
        plot.setGraphEnable(SpeedPlotView::UP, true);

        // Push 120 seconds of synthetic multi-harmonic DL/UL transfer speeds
        for (int i = 0; i < 120; ++i)
        {
            const double t = static_cast<double>(i);
            const double dlBase = 8.4 + (4.2 * std::sin(t * 0.085)) + (1.9 * std::cos(t * 0.21));
            const double ulBase = 2.6 + (1.3 * std::sin((t * 0.065) + 1.2)) + (0.6 * std::cos(t * 0.17));
            SpeedPlotView::SampleData sample {};
            sample[SpeedPlotView::DOWN] = static_cast<quint64>(std::max(0.2, dlBase) * 1024.0 * 1024.0);
            sample[SpeedPlotView::UP] = static_cast<quint64>(std::max(0.1, ulBase) * 1024.0 * 1024.0);
            plot.pushSampleDirect(1s, sample);
        }

        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");

        // Dark theme render check
        engine->selectPreset(u"vanta-slate-dark"_s);
        plot.show();
        QCoreApplication::processEvents();
        const QImage darkImg = plot.grab().toImage();
        QVERIFY(!darkImg.isNull());
        QCOMPARE(darkImg.size(), QSize(780, 300));
        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            darkImg.save(dumpDir + u"/speedgraph_vanta-slate-dark.png"_s);
        }

        // Hover crosshair + floating inspector card render check
        const QPointF hoverPt(620.0, 140.0);
        QMouseEvent moveEvent(QEvent::MouseMove, hoverPt, plot.viewport()->mapToGlobal(hoverPt.toPoint()), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(plot.viewport(), &moveEvent);
        QCoreApplication::processEvents();
        const QImage hoverImg = plot.grab().toImage();
        QVERIFY(!hoverImg.isNull());
        QVERIFY(hoverImg != darkImg);
        if (!dumpDir.isEmpty())
            hoverImg.save(dumpDir + u"/speedgraph_hover_dark.png"_s);

        // Leave event cleanly dismisses hover overlay
        QEvent leaveEvent(QEvent::Leave);
        QCoreApplication::sendEvent(&plot, &leaveEvent);
        QCoreApplication::processEvents();

        // Live switch to Light theme updates canvas and curve palette
        engine->selectPreset(u"vanta-slate-light"_s);
        QCoreApplication::processEvents();
        const QImage lightImg = plot.grab().toImage();
        QVERIFY(!lightImg.isNull());
        QVERIFY(lightImg.pixelColor(4, 4) != darkImg.pixelColor(4, 4));
        if (!dumpDir.isEmpty())
            lightImg.save(dumpDir + u"/speedgraph_vanta-slate-light.png"_s);
    }

    void testThemeProfileJsonRoundTrip() const
    {
        QVantaThemeEngine::ThemeSnapshot snap;
        snap.mode = QVantaTheme::ThemeMode::FixedPreset;
        snap.fixedPresetId = u"tokyo-night"_s;
        snap.autoDarkPresetId = u"obsidian-pine-dark"_s;
        snap.autoLightPresetId = u"warm-parchment-light"_s;
        snap.progressBarStyle = QVantaTheme::ProgressBarStyle::FilledPill;
        snap.layoutDensity = QVantaTheme::LayoutDensity::Compact;
        snap.windowsBackdrop = QVantaTheme::WindowsBackdrop::Acrylic;
        snap.customAccentEnabled = true;
        snap.customAccentColor = QColor(u"#8B5CF6"_s);
        snap.macSidebarVibrancy = false;

        const QByteArray json = QVantaThemeEngine::exportThemeProfileJson(snap);
        QVERIFY(!json.isEmpty());

        QString err;
        const auto parsed = QVantaThemeEngine::parseThemeProfileJson(json, &err);
        QVERIFY2(parsed.has_value(), qPrintable(err));
        QCOMPARE(parsed->mode, QVantaTheme::ThemeMode::FixedPreset);
        QCOMPARE(parsed->fixedPresetId, u"tokyo-night"_s);
        QCOMPARE(parsed->autoDarkPresetId, u"obsidian-pine-dark"_s);
        QCOMPARE(parsed->autoLightPresetId, u"warm-parchment-light"_s);
        QCOMPARE(parsed->progressBarStyle, QVantaTheme::ProgressBarStyle::FilledPill);
        QCOMPARE(parsed->layoutDensity, QVantaTheme::LayoutDensity::Compact);
        QCOMPARE(parsed->windowsBackdrop, QVantaTheme::WindowsBackdrop::Acrylic);
        QCOMPARE(parsed->customAccentEnabled, true);
        QCOMPARE(parsed->customAccentColor, QColor(u"#8B5CF6"_s));
        QCOMPARE(parsed->macSidebarVibrancy, false);
        QCOMPARE(parsed->useExternalTheme, false);

        // SystemNative mode round-trips via "native"
        snap.mode = QVantaTheme::ThemeMode::SystemNative;
        snap.customAccentEnabled = false;
        const auto nativeParsed = QVantaThemeEngine::parseThemeProfileJson(QVantaThemeEngine::exportThemeProfileJson(snap), &err);
        QVERIFY2(nativeParsed.has_value(), qPrintable(err));
        QCOMPARE(nativeParsed->mode, QVantaTheme::ThemeMode::SystemNative);

        // External paths are never exported into shareable JSON profiles
        snap.mode = QVantaTheme::ThemeMode::External;
        snap.externalThemePath = Path(u"/tmp/untrusted.qbtheme"_s);
        const QByteArray safeJson = QVantaThemeEngine::exportThemeProfileJson(snap);
        QVERIFY(!safeJson.contains("untrusted.qbtheme"));
        const auto safeParsed = QVantaThemeEngine::parseThemeProfileJson(safeJson, &err);
        QVERIFY2(safeParsed.has_value(), qPrintable(err));
        QCOMPARE(safeParsed->mode, QVantaTheme::ThemeMode::AutoSystem);
        QVERIFY(safeParsed->externalThemePath.isEmpty());

        // Reject malformed JSON, unsupported version, unknown preset, and bad hex accent
        QVERIFY(!QVantaThemeEngine::parseThemeProfileJson("{not-json", &err).has_value());
        QVERIFY(!err.isEmpty());
        QVERIFY(!QVantaThemeEngine::parseThemeProfileJson(
            R"({"formatVersion":99,"mode":"auto","fixedPresetId":"vanta-slate-dark","autoDarkPresetId":"vanta-slate-dark","autoLightPresetId":"vanta-slate-light"})", &err).has_value());
        QVERIFY(!QVantaThemeEngine::parseThemeProfileJson(
            R"({"formatVersion":1,"mode":"preset","fixedPresetId":"nonexistent-theme","autoDarkPresetId":"vanta-slate-dark","autoLightPresetId":"vanta-slate-light"})", &err).has_value());
        QVERIFY(!QVantaThemeEngine::parseThemeProfileJson(
            R"({"formatVersion":1,"mode":"auto","fixedPresetId":"vanta-slate-dark","autoDarkPresetId":"vanta-slate-dark","autoLightPresetId":"vanta-slate-light","customAccentEnabled":true,"customAccentColor":"not-a-color"})", &err).has_value());
    }

    void testCommandPaletteFuzzySearchAndExecution() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(engine != nullptr);

        // Fuzzy ranking invariants
        const QVantaCommandItem prefixItem {
            .id = u"t1"_s,
            .title = u"Theme: Obsidian Pine Dark"_s,
            .subtitle = u"Deep pine dark preset"_s,
            .category = u"Theme"_s
        };
        const QVantaCommandItem subseqItem {
            .id = u"t2"_s,
            .title = u"Open BitTorrent Preferences"_s,
            .subtitle = u"Configure options"_s,
            .category = u"Action"_s
        };
        const int prefixScore = QVantaCommandPalette::fuzzyScore(u"obsidian"_s, prefixItem);
        const int subseqScore = QVantaCommandPalette::fuzzyScore(u"obp"_s, subseqItem);
        QVERIFY(prefixScore > 0);
        QVERIFY(subseqScore > 0);
        QVERIFY(prefixScore > subseqScore);
        QCOMPARE(QVantaCommandPalette::fuzzyScore(u"zzzz-no-match"_s, prefixItem), -1);

        QString executedId;
        QVantaCommandPalette palette;
        QList<QVantaCommandItem> items;
        items.append({
            .id = u"action:add-magnet"_s,
            .title = u"Add Magnet / Torrent Link"_s,
            .subtitle = u"Download from magnet URI or HTTP(S) torrent link"_s,
            .category = u"Action"_s,
            .shortcut = u"Ctrl+Shift+O"_s,
            .keywords = u"magnet link url"_s,
            .execute = [&] { executedId = u"action:add-magnet"_s; }
        });
        items.append({
            .id = u"theme:vanta-slate-dark"_s,
            .title = u"Theme: Vanta Slate Dark"_s,
            .subtitle = u"Neutral charcoal floating cards with teal accents"_s,
            .category = u"Theme"_s,
            .keywords = u"dark slate"_s,
            .swatchColor = QColor(u"#121212"_s),
            .secondarySwatchColor = QColor(u"#52C3AF"_s),
            .execute = [&] { executedId = u"theme:vanta-slate-dark"_s; }
        });
        items.append({
            .id = u"theme:obsidian-pine-dark"_s,
            .title = u"Theme: Obsidian Pine Dark"_s,
            .subtitle = u"Deep pine surfaces with filled-pill progress bars"_s,
            .category = u"Theme"_s,
            .keywords = u"dark pine"_s,
            .swatchColor = QColor(u"#101715"_s),
            .secondarySwatchColor = QColor(u"#4D92CD"_s),
            .execute = [&] { executedId = u"theme:obsidian-pine-dark"_s; }
        });
        items.append({
            .id = u"torrent:ubuntu-iso"_s,
            .title = u"ubuntu-24.04.2-desktop-amd64.iso"_s,
            .subtitle = u"74.2% · 5.80 GiB · Jump to transfer"_s,
            .category = u"Torrent"_s,
            .keywords = u"linux iso"_s,
            .execute = [&] { executedId = u"torrent:ubuntu-iso"_s; }
        });
        palette.setItems(items);

        QCOMPARE(palette.visibleItemCount(), 4);

        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");
        engine->selectPreset(u"vanta-slate-dark"_s);
        palette.show();
        QCoreApplication::processEvents();
        const QImage darkPaletteImg = palette.grab().toImage();
        QVERIFY(!darkPaletteImg.isNull());
        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            darkPaletteImg.save(dumpDir + u"/command_palette_dark.png"_s);
        }

        engine->selectPreset(u"vanta-slate-light"_s);
        QCoreApplication::processEvents();
        const QImage lightPaletteImg = palette.grab().toImage();
        QVERIFY(!lightPaletteImg.isNull());
        if (!dumpDir.isEmpty())
            lightPaletteImg.save(dumpDir + u"/command_palette_light.png"_s);

        // Multi-token filter + execute selected item
        palette.setSearchText(u"obsidian pine"_s);
        QCOMPARE(palette.visibleItemCount(), 1);
        QCOMPARE(palette.selectedItemId(), u"theme:obsidian-pine-dark"_s);
        QVERIFY(palette.triggerSelected());
        QCOMPARE(executedId, u"theme:obsidian-pine-dark"_s);
    }

    void testEmptyStateOverlayModesAndActions() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(engine != nullptr);

        QVantaEmptyStateOverlay overlay;
        overlay.resize(760, 420);
        QCOMPARE(overlay.mode(), QVantaEmptyStateOverlay::Mode::EmptySession);
        QVERIFY(!overlay.acceptDrops());

        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");

        engine->selectPreset(u"vanta-slate-dark"_s);
        overlay.show();
        QCoreApplication::processEvents();
        const QImage darkEmptyImg = overlay.grab().toImage();
        QVERIFY(!darkEmptyImg.isNull());
        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            darkEmptyImg.save(dumpDir + u"/empty_state_dark.png"_s);
        }

        engine->selectPreset(u"vanta-slate-light"_s);
        overlay.setMode(QVantaEmptyStateOverlay::Mode::NoMatches);
        QCOMPARE(overlay.mode(), QVantaEmptyStateOverlay::Mode::NoMatches);
        QCoreApplication::processEvents();
        const QImage lightNoMatchImg = overlay.grab().toImage();
        QVERIFY(!lightNoMatchImg.isNull());
        QVERIFY(lightNoMatchImg != darkEmptyImg);
        if (!dumpDir.isEmpty())
            lightNoMatchImg.save(dumpDir + u"/empty_state_nomatches_light.png"_s);

        // Clicking Clear Search & Filters emits clearFiltersRequested
        QSignalSpy clearSpy(&overlay, &QVantaEmptyStateOverlay::clearFiltersRequested);
        const QList<QPushButton *> buttons = overlay.findChildren<QPushButton *>();
        QPushButton *visibleClearBtn = nullptr;
        for (QPushButton *btn : buttons)
        {
            if (btn->isVisible())
                visibleClearBtn = btn;
        }
        QVERIFY(visibleClearBtn != nullptr);
        visibleClearBtn->click();
        QCOMPARE(clearSpy.count(), 1);

        // Verify responsive tiers at smaller viewport heights/widths never crash or clip actions
        overlay.setMode(QVantaEmptyStateOverlay::Mode::EmptySession);
        overlay.resize(600, 170);
        QCoreApplication::processEvents();
        QVERIFY(!overlay.grab().toImage().isNull());

        overlay.resize(600, 100);
        QCoreApplication::processEvents();
        QVERIFY(!overlay.grab().toImage().isNull());

        overlay.resize(600, 50);
        QCoreApplication::processEvents();
        QVERIFY(!overlay.grab().toImage().isNull());
    }

    void testPiecesBarRoundedRenderingAndThemeSync() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(engine != nullptr);

        QBitArray donePieces(120, false);
        QBitArray activePieces(120, false);
        for (int i = 0; i < 48; ++i)
            donePieces.setBit(i, true);
        for (int i = 62; i < 94; ++i)
            donePieces.setBit(i, true);
        for (int i = 48; i < 55; ++i)
            activePieces.setBit(i, true);
        for (int i = 96; i < 102; ++i)
            activePieces.setBit(i, true);

        DownloadedPiecesBar dlBar(nullptr);
        dlBar.resize(620, 22);
        dlBar.setProgress(donePieces, activePieces);

        QList<int> avail(120, 2);
        for (int i = 0; i < 40; ++i)
            avail[i] = 6;
        for (int i = 80; i < 100; ++i)
            avail[i] = 0;

        PieceAvailabilityBar availBar(nullptr);
        availBar.resize(620, 22);
        availBar.setAvailability(avail);

        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");

        engine->selectPreset(u"vanta-slate-dark"_s);
        dlBar.show();
        availBar.show();
        QCoreApplication::processEvents();
        const QImage darkDlImg = dlBar.grab().toImage();
        const QImage darkAvailImg = availBar.grab().toImage();
        QVERIFY(!darkDlImg.isNull());
        QVERIFY(!darkAvailImg.isNull());
        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            darkDlImg.save(dumpDir + u"/piecesbar_downloaded_dark.png"_s);
            darkAvailImg.save(dumpDir + u"/piecesbar_availability_dark.png"_s);
        }

        engine->selectPreset(u"warm-parchment-light"_s);
        QCoreApplication::processEvents();
        const QImage lightDlImg = dlBar.grab().toImage();
        QVERIFY(!lightDlImg.isNull());
        QVERIFY(lightDlImg != darkDlImg);
        if (!dumpDir.isEmpty())
            lightDlImg.save(dumpDir + u"/piecesbar_downloaded_light.png"_s);
    }

    void testSupportDialogChannelsAndRender() const
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        Logger::initInstance();
        Profile::initInstance(Path(tempDir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        UIThemeManager::initInstance();

        [[maybe_unused]] const auto teardown = qScopeGuard([]
        {
            UIThemeManager::freeInstance();
            Preferences::freeInstance();
            SettingsStorage::freeInstance();
            Profile::freeInstance();
            Logger::freeInstance();
        });

        const auto channels = QVantaSupportDialog::supportChannels();
        QCOMPARE(channels.size(), 3);
        QCOMPARE(channels.at(0).url, u"https://github.com/sponsors/ish4ra"_s);
        QCOMPARE(channels.at(1).url, u"https://ko-fi.com/ish4ra"_s);
        QCOMPARE(channels.at(2).url, u"https://www.patreon.com/c/ish4ra"_s);

        auto *engine = QVantaThemeEngine::instance();
        QVERIFY(engine != nullptr);

        QVantaSupportDialog dlg;
        const QString dumpDir = qEnvironmentVariable("QVANTA_VISUAL_DUMP_DIR");

        engine->selectPreset(u"vanta-slate-dark"_s);
        dlg.show();
        QCoreApplication::processEvents();
        const QImage darkImg = dlg.grab().toImage();
        QVERIFY(!darkImg.isNull());
        if (!dumpDir.isEmpty())
        {
            QDir().mkpath(dumpDir);
            darkImg.save(dumpDir + u"/support_dialog_dark.png"_s);
        }

        engine->selectPreset(u"vanta-slate-light"_s);
        QCoreApplication::processEvents();
        const QImage lightImg = dlg.grab().toImage();
        QVERIFY(!lightImg.isNull());
        QVERIFY(lightImg != darkImg);
        if (!dumpDir.isEmpty())
            lightImg.save(dumpDir + u"/support_dialog_light.png"_s);
    }
};

QTEST_MAIN(TestQVantaThemeEngine)
#include "testqvantathemeengine.moc"
