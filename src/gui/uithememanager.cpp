/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023-2026  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2019, 2021  Prince Gupta <jagannatharjun11@gmail.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301,
 * USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the
 * file(s), but you are not obligated to do so. If you do not wish to do so,
 * delete this exception statement from your version.
 */

#include "uithememanager.h"

#include <QApplication>
#include <QPalette>
#include <QPixmapCache>
#include <QResource>
#include <QScopeGuard>
#include <QStyle>
#include <QStyleHints>
#include <QWidget>

#include "base/logger.h"
#include "base/path.h"
#include "base/profile.h"
#include "base/preferences.h"
#include "theme/qvantathemeengine.h"
#include "uithemecommon.h"

#ifdef Q_OS_WIN
#include "base/utils/reg.h"
#include "winappearance.h"
#endif

#ifdef Q_OS_MACOS
#include "macosappearance.h"
#endif

using namespace Qt::Literals::StringLiterals;

namespace
{
    bool isDarkPalette()
    {
        const QPalette palette = qApp->palette();
        const QColor &color = palette.color(QPalette::Active, QPalette::Base);
        return (color.lightness() < 127);
    }

    Path resolveThemePath(const Path &themePath)
    {
        return (themePath.isAbsolute() ? themePath : (Profile::instance()->location(SpecialFolder::Config) / themePath));
    }
}

UIThemeManager *UIThemeManager::m_instance = nullptr;

void UIThemeManager::freeInstance()
{
    delete m_instance;
    m_instance = nullptr;
}

void UIThemeManager::initInstance()
{
    if (!m_instance)
        m_instance = new UIThemeManager;
}

UIThemeManager::UIThemeManager()
#ifdef QBT_HAS_COLORSCHEME_OPTION
    : m_colorSchemeSetting {u"Appearance/ColorScheme"_s}
    , m_trayIconStyleSetting {u"Appearance/TrayIconStyle"_s}
#else
    : m_trayIconStyleSetting {u"Appearance/TrayIconStyle"_s}
#endif
#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    , m_useSystemIcons {Preferences::instance()->useSystemIcons()}
#endif
    , m_originalStyleName {QApplication::style() ? QApplication::style()->name() : QString()}
    , m_originalPalette {qApp->palette()}
{
    QVantaThemeEngine::initInstance();

#ifdef Q_OS_WIN
    m_winAppearanceObserver = std::make_unique<WinUtils::WindowAppearanceObserver>();
    updateSystemColorMode();
#endif

#ifdef Q_OS_MACOS
    if (auto *engine = QVantaThemeEngine::instance())
        engine->setSystemDarkHint(MacUtils::isSystemDarkMode());

    m_macAppearanceObserver = std::make_unique<MacUtils::SystemAppearanceObserver>([](const bool isSystemDark)
    {
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setSystemDarkHint(isSystemDark);
    });
#endif

    connect(QApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &UIThemeManager::onColorSchemeChanged);
    connect(QVantaThemeEngine::instance(), &QVantaThemeEngine::themeApplied, this, &UIThemeManager::applyCurrentTheme);

    applyCurrentTheme();
}

UIThemeManager::~UIThemeManager()
{
#ifdef Q_OS_WIN
    m_winAppearanceObserver.reset();
#endif
#ifdef Q_OS_MACOS
    m_macAppearanceObserver.reset();
#endif
    unregisterExternalResource();
    QVantaThemeEngine::freeInstance();
}

UIThemeManager *UIThemeManager::instance()
{
    return m_instance;
}

#ifdef QBT_HAS_COLORSCHEME_OPTION
ColorScheme UIThemeManager::colorScheme() const
{
    return m_colorSchemeSetting.get(ColorScheme::System);
}

void UIThemeManager::setColorScheme(const ColorScheme value)
{
    if (value == colorScheme())
        return;

    m_colorSchemeSetting = value;
    if (const auto *engine = QVantaThemeEngine::instance(); !engine || !engine->isBuiltInThemeActive())
        applyCurrentTheme();
}

void UIThemeManager::applyColorScheme() const
{
    switch (colorScheme())
    {
    case ColorScheme::System:
    default:
        qApp->styleHints()->unsetColorScheme();
        break;
    case ColorScheme::Light:
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Light);
        break;
    case ColorScheme::Dark:
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        break;
    }
}
#endif

TrayIconStyle UIThemeManager::trayIconStyle() const
{
    return m_trayIconStyleSetting.get(TrayIconStyle::Normal);
}

void UIThemeManager::setTrayIconStyle(const TrayIconStyle value)
{
    if (value == trayIconStyle())
        return;

    m_trayIconStyleSetting = value;
    emit themeChanged();
}

void UIThemeManager::reloadTheme()
{
    applyCurrentTheme();
}

void UIThemeManager::unregisterExternalResource()
{
    if (!m_registeredResourcePath.isEmpty())
    {
        QResource::unregisterResource(m_registeredResourcePath, u"/uitheme"_s);
        m_registeredResourcePath.clear();
    }
}

void UIThemeManager::applyCurrentTheme()
{
    if (m_isApplyingTheme)
        return;

    m_isApplyingTheme = true;
    [[maybe_unused]] const auto guard = qScopeGuard([this] { m_isApplyingTheme = false; });

#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    m_useSystemIcons = Preferences::instance()->useSystemIcons();
#endif

    m_icons.clear();
    m_darkModeIcons.clear();
    QPixmapCache::clear();

    unregisterExternalResource();

    auto *engine = QVantaThemeEngine::instance();
    const QVantaTheme::ThemeMode mode = engine ? engine->themeMode() : QVantaTheme::ThemeMode::SystemNative;

    const auto applyPreferredStyle = [this]
    {
        const QString styleName = Preferences::instance()->getStyle();
        if (styleName.compare(u"system"_s, Qt::CaseInsensitive) != 0)
        {
            if (!QApplication::style() || (QApplication::style()->name().compare(styleName, Qt::CaseInsensitive) != 0))
            {
                if (!QApplication::setStyle(styleName))
                    LogMsg(tr("Set app style failed. Unknown style: \"%1\"").arg(styleName), Log::WARNING);
            }
        }
        else if (!m_originalStyleName.isEmpty()
            && (!QApplication::style() || (QApplication::style()->name().compare(m_originalStyleName, Qt::CaseInsensitive) != 0)))
        {
            QApplication::setStyle(m_originalStyleName);
        }
    };

    if ((mode == QVantaTheme::ThemeMode::AutoSystem) || (mode == QVantaTheme::ThemeMode::FixedPreset))
    {
        m_themeSource = std::make_unique<DefaultThemeSource>();

        // Use Fusion base style for consistent cross-platform + modern macOS floating-card QSS rendering
        if (!QApplication::style() || (QApplication::style()->name().compare(u"fusion"_s, Qt::CaseInsensitive) != 0))
            QApplication::setStyle(u"Fusion"_s);

#ifdef QBT_HAS_COLORSCHEME_OPTION
        if (mode == QVantaTheme::ThemeMode::AutoSystem)
        {
            qApp->styleHints()->unsetColorScheme();
            engine->syncResolvedPreset();
        }
#endif

        const QVantaTheme::Preset &preset = engine->activePreset();

#ifdef QBT_HAS_COLORSCHEME_OPTION
        if (mode == QVantaTheme::ThemeMode::FixedPreset)
            qApp->styleHints()->setColorScheme(preset.isDark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#endif

        qApp->setPalette(QVantaThemeEngine::buildPalette(preset));
        qApp->setStyleSheet(QVantaThemeEngine::buildStyleSheet(preset, engine->layoutDensity()));
    }
    else if (mode == QVantaTheme::ThemeMode::External)
    {
        m_themeSource.reset();
        const Path themePath = resolveThemePath(Preferences::instance()->customUIThemePath());

        if (themePath.hasExtension(u".qbtheme"_s))
        {
            if (QResource::registerResource(themePath.data(), u"/uitheme"_s))
            {
                m_registeredResourcePath = themePath.data();
                m_themeSource = std::make_unique<QRCThemeSource>();
            }
            else
            {
                LogMsg(tr("Failed to load UI theme from file: \"%1\"").arg(themePath.toString()), Log::WARNING);
            }
        }
        else if (themePath.filename() == CONFIG_FILE_NAME)
        {
            m_themeSource = std::make_unique<FolderThemeSource>(themePath.parentPath());
        }

        const bool loadedExternal = (m_themeSource != nullptr);
        if (!loadedExternal)
            m_themeSource = std::make_unique<DefaultThemeSource>();

        applyPreferredStyle();
#ifdef QBT_HAS_COLORSCHEME_OPTION
        applyColorScheme();
#endif
        qApp->setPalette(m_originalPalette);
        if (loadedExternal)
        {
            applyPalette();
            applyStyleSheet();
        }
        else
        {
            qApp->setStyleSheet({});
        }
    }
    else
    {
        m_themeSource = std::make_unique<DefaultThemeSource>();
        qApp->setStyleSheet({});
        applyPreferredStyle();
#ifdef QBT_HAS_COLORSCHEME_OPTION
        applyColorScheme();
#endif
        qApp->setPalette(m_originalPalette);
    }

    const QWidgetList topLevelWidgets = QApplication::topLevelWidgets();
#ifdef Q_OS_WIN
    if (m_winAppearanceObserver)
    {
        const bool builtIn = engine && engine->isBuiltInThemeActive();
        WinUtils::WindowChromeSpec winSpec;
        winSpec.useBuiltInTheme = builtIn;
        if (builtIn)
        {
            const QVantaTheme::Preset &preset = engine->activePreset();
            winSpec.isDark = preset.isDark;
            winSpec.captionColor = preset.canvas;
            winSpec.textColor = preset.textPrimary;
            winSpec.borderColor = preset.border;
            winSpec.backdrop = engine->windowsBackdrop();
        }
        else
        {
            winSpec.isDark = (effectiveColorMode() == ColorMode::Dark);
        }
        m_winAppearanceObserver->setChromeSpec(winSpec);
    }
#endif
#ifdef Q_OS_MACOS
    const MacUtils::WindowAppearance macWindowAppearance = (engine && engine->isBuiltInThemeActive())
        ? (engine->activePreset().isDark ? MacUtils::WindowAppearance::Dark : MacUtils::WindowAppearance::Light)
        : MacUtils::WindowAppearance::System;
    const QColor macWindowCanvas = (engine && engine->isBuiltInThemeActive())
        ? engine->activePreset().canvas
        : QColor {};
    MacUtils::updateDockIconForAppearance(MacUtils::isSystemDarkMode());
#endif
    for (QWidget *widget : topLevelWidgets)
    {
        if (widget)
        {
#ifdef Q_OS_MACOS
            if (widget->isWindow())
                MacUtils::applyWindowAppearance(widget, macWindowAppearance, macWindowCanvas);
#endif
            widget->update();
        }
    }

    emit themeChanged();
}

void UIThemeManager::applyStyleSheet() const
{
    qApp->setStyleSheet(QString::fromUtf8(m_themeSource->readStyleSheet()));
}

void UIThemeManager::onColorSchemeChanged()
{
    if (m_isApplyingTheme)
        return;

    if (auto *engine = QVantaThemeEngine::instance())
    {
        if (engine->themeMode() == QVantaTheme::ThemeMode::AutoSystem)
        {
            engine->refreshForSystemColorSchemeChange();
            return;
        }

        if (engine->isBuiltInThemeActive())
            return;
    }

    m_icons.clear();
    m_darkModeIcons.clear();
    QPixmapCache::clear();
    emit themeChanged();

    // workaround to refresh styled controls once color scheme is changed
    if (QApplication::style())
        QApplication::setStyle(QApplication::style()->name());
}

ColorMode UIThemeManager::effectiveColorMode() const
{
    if (const auto *engine = QVantaThemeEngine::instance(); engine && engine->isBuiltInThemeActive())
        return engine->activePreset().isDark ? ColorMode::Dark : ColorMode::Light;

    return isDarkPalette() ? ColorMode::Dark : ColorMode::Light;
}

QIcon UIThemeManager::getIcon(const QString &iconId, [[maybe_unused]] const QString &fallback, const ColorMode colorMode) const
{
    auto &icons = (colorMode == ColorMode::Dark) ? m_darkModeIcons : m_icons;

    const auto iter = icons.find(iconId);
    if (iter != icons.end())
        return *iter;

#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    // Don't cache system icons because users might change them at run time
    if (m_useSystemIcons)
    {
        auto icon = QIcon::fromTheme(iconId);
        if (icon.isNull() || icon.availableSizes().isEmpty())
            icon = QIcon::fromTheme(fallback, QIcon(m_themeSource->getIconPath(iconId, colorMode).data()));
        return icon;
    }
#endif

    Path iconPath = m_themeSource->getIconPath(iconId, colorMode);
    if (iconPath.isEmpty() && !fallback.isEmpty())
        iconPath = m_themeSource->getIconPath(fallback, colorMode);

    QIcon icon;
    if (const auto *engine = QVantaThemeEngine::instance(); engine && engine->isBuiltInThemeActive())
        icon = engine->getIcon(iconId, iconPath.data());
    else
        icon = QIcon {iconPath.data()};

    icons[iconId] = icon;
    return icon;
}

QIcon UIThemeManager::getIcon(const QString &iconId, const QString &fallback) const
{
    return getIcon(iconId, fallback, effectiveColorMode());
}

QIcon UIThemeManager::getSystrayIcon() const
{
#ifdef Q_OS_WIN
    const auto colorMode = m_systemColorMode;
#else
    const auto colorMode = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark)
            ? ColorMode::Dark : ColorMode::Light;
#endif
    const QString fallback = (colorMode == ColorMode::Light)
            ? u"qbittorrent-tray-light"_s : u"qbittorrent-tray-dark"_s;

    switch (trayIconStyle())
    {
    case TrayIconStyle::Normal:
        return getIcon(u"qbittorrent-tray"_s, {}, colorMode);

    case TrayIconStyle::Monochrome:
        return getIcon(u"qbittorrent-tray-mono"_s, fallback, colorMode);
    }

    Q_UNREACHABLE_RETURN({});
}

QIcon UIThemeManager::getFlagIcon(const QString &countryIsoCode) const
{
    if (countryIsoCode.isEmpty())
        return {};

    const QString key = countryIsoCode.toLower();
    const auto iter = m_flags.constFind(key);
    if (iter != m_flags.cend())
        return *iter;

    const QIcon icon {u":/icons/flags/" + key + u".svg"};
    m_flags[key] = icon;
    return icon;
}

QPixmap UIThemeManager::getScaledPixmap(const QString &iconId, const int height) const
{
    // (workaround) svg images require the use of `QIcon()` to load and scale losslessly,
    // otherwise other image classes will convert it to pixmap first and follow-up scaling will become lossy.

    Q_ASSERT(height > 0);

    const QString cacheKey = iconId + u'@' + QString::number(height);

    QPixmap pixmap;
    if (!QPixmapCache::find(cacheKey, &pixmap))
    {
        pixmap = getIcon(iconId).pixmap(height);
        QPixmapCache::insert(cacheKey, pixmap);
    }

    return pixmap;
}

QColor UIThemeManager::getColor(const QString &id) const
{
    if (const auto *engine = QVantaThemeEngine::instance(); engine && engine->isBuiltInThemeActive())
    {
        const QColor color = engine->getColor(id);
        if (color.isValid())
            return color;
    }

    const QColor color = m_themeSource->getColor(id, effectiveColorMode());
    return color;
}

#ifdef Q_OS_WIN
void UIThemeManager::updateSystemColorMode()
{
    const HKEY hkRoot = HKEY_CURRENT_USER;
    const REGSAM samDesired = KEY_READ;

    HKEY hkPersonalize = nullptr;
    const LSTATUS status = ::RegOpenKeyExW(hkRoot, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, samDesired, &hkPersonalize);
    if (status != ERROR_SUCCESS)
        return;

    [[maybe_unused]] const auto hkPersonalizeGuard = qScopeGuard([&hkPersonalize] { ::RegCloseKey(hkPersonalize); });

    const ulong val = Utils::Reg::getULongValue(hkPersonalize, u"SystemUsesLightTheme"_s);
    const auto systemUsesLightTheme = static_cast<bool>(val);
    const auto systemColorMode = systemUsesLightTheme ? ColorMode::Light : ColorMode::Dark;
    if (systemColorMode != m_systemColorMode)
    {
        m_systemColorMode = systemColorMode;
        if (auto *engine = QVantaThemeEngine::instance())
            engine->setSystemDarkHint(systemColorMode == ColorMode::Dark);
        onColorSchemeChanged();
    }
}
#endif

void UIThemeManager::applyPalette() const
{
    struct ColorDescriptor
    {
        QString id;
        QPalette::ColorRole colorRole;
        QPalette::ColorGroup colorGroup;
    };

    const ColorDescriptor paletteColorDescriptors[] =
    {
        {u"Palette.Window"_s, QPalette::Window, QPalette::Normal},
        {u"Palette.WindowText"_s, QPalette::WindowText, QPalette::Normal},
        {u"Palette.Base"_s, QPalette::Base, QPalette::Normal},
        {u"Palette.AlternateBase"_s, QPalette::AlternateBase, QPalette::Normal},
        {u"Palette.Text"_s, QPalette::Text, QPalette::Normal},
        {u"Palette.ToolTipBase"_s, QPalette::ToolTipBase, QPalette::All},
        {u"Palette.ToolTipText"_s, QPalette::ToolTipText, QPalette::All},
        {u"Palette.BrightText"_s, QPalette::BrightText, QPalette::Normal},
        {u"Palette.Highlight"_s, QPalette::Highlight, QPalette::Normal},
        {u"Palette.HighlightedText"_s, QPalette::HighlightedText, QPalette::Normal},
        {u"Palette.Button"_s, QPalette::Button, QPalette::Normal},
        {u"Palette.ButtonText"_s, QPalette::ButtonText, QPalette::Normal},
        {u"Palette.Link"_s, QPalette::Link, QPalette::Normal},
        {u"Palette.LinkVisited"_s, QPalette::LinkVisited, QPalette::Normal},
        {u"Palette.Light"_s, QPalette::Light, QPalette::Normal},
        {u"Palette.Midlight"_s, QPalette::Midlight, QPalette::Normal},
        {u"Palette.Mid"_s, QPalette::Mid, QPalette::Normal},
        {u"Palette.Dark"_s, QPalette::Dark, QPalette::Normal},
        {u"Palette.Shadow"_s, QPalette::Shadow, QPalette::Normal},
        {u"Palette.WindowTextDisabled"_s, QPalette::WindowText, QPalette::Disabled},
        {u"Palette.TextDisabled"_s, QPalette::Text, QPalette::Disabled},
        {u"Palette.ToolTipTextDisabled"_s, QPalette::ToolTipText, QPalette::Disabled},
        {u"Palette.BrightTextDisabled"_s, QPalette::BrightText, QPalette::Disabled},
        {u"Palette.HighlightedTextDisabled"_s, QPalette::HighlightedText, QPalette::Disabled},
        {u"Palette.ButtonTextDisabled"_s, QPalette::ButtonText, QPalette::Disabled}
    };

    QPalette palette = qApp->palette();
    for (const ColorDescriptor &colorDescriptor : paletteColorDescriptors)
    {
        // For backward compatibility, the palette color overrides are read from the section of the "light mode" colors
        const QColor newColor = m_themeSource->getColor(colorDescriptor.id, ColorMode::Light);
        if (newColor.isValid())
            palette.setColor(colorDescriptor.colorGroup, colorDescriptor.colorRole, newColor);
    }

    qApp->setPalette(palette);
}
