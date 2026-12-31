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

#include <functional>
#include <memory>

#include <QColor>

class QWidget;

namespace MacUtils
{
    enum class WindowAppearance
    {
        System,
        Light,
        Dark
    };

    // Reads true macOS System Dark Mode state (AppleInterfaceStyle),
    // independent of any per-window or app-level NSAppearance override.
    bool isSystemDarkMode();

    // Updates the macOS Dock icon for the active appearance. On macOS 26+ with a compiled
    // Assets.car icon catalog matching system appearance, clears any custom NSApp override
    // so native Liquid Glass Light/Dark/Tinted/Clear icons render seamlessly; otherwise
    // switches between Horizon Light (qbittorrent_mac.icns) and Horizon Dark (qVanta-Dark.icns).
    void updateDockIconForAppearance(bool isDark);

    // Synchronizes a top-level QWidget's NSWindow appearance and optional canvas background color.
    void applyWindowAppearance(QWidget *window, WindowAppearance appearance, const QColor &backgroundColor = {});

    // Observes live macOS System Appearance changes (AppleInterfaceThemeChangedNotification),
    // synchronizes the Horizon Light/Dark Dock icon automatically, and applies active
    // window appearance to newly created top-level dialogs.
    class SystemAppearanceObserver final
    {
    public:
        explicit SystemAppearanceObserver(std::function<void(bool isSystemDark)> onChanged = {});
        ~SystemAppearanceObserver();

        SystemAppearanceObserver(const SystemAppearanceObserver &) = delete;
        SystemAppearanceObserver &operator=(const SystemAppearanceObserver &) = delete;

        void syncDockIcon(bool isDark);
        void setWindowAppearance(WindowAppearance appearance, const QColor &backgroundColor = {});

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };

    // Configures a main window with native modern macOS unified transparent titlebar chrome
    // (NSWindowStyleMaskFullSizeContentView + titlebarAppearsTransparent + NSTitlebarSeparatorStyleNone),
    // tracks native fullscreen transitions, and reports dynamic top titlebar inset height.
    class UnifiedTitlebarController final
    {
    public:
        UnifiedTitlebarController(QWidget *window, std::function<void(int topInset)> onInsetChanged);
        ~UnifiedTitlebarController();

        UnifiedTitlebarController(const UnifiedTitlebarController &) = delete;
        UnifiedTitlebarController &operator=(const UnifiedTitlebarController &) = delete;

        void applyStyle(WindowAppearance appearance, const QColor &canvasColor, bool unifiedTransparent);
        int currentTopInset() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };

    // Hosts a native NSVisualEffectView (NSVisualEffectMaterialSidebar, BehindWindow blending)
    // directly beneath a sidebar widget's native QNSView, keeping geometry, corner radius,
    // visibility, and Dark/Light appearance synchronized live.
    class SidebarVibrancyController final
    {
    public:
        explicit SidebarVibrancyController(QWidget *sidebarWidget);
        ~SidebarVibrancyController();

        SidebarVibrancyController(const SidebarVibrancyController &) = delete;
        SidebarVibrancyController &operator=(const SidebarVibrancyController &) = delete;

        void configure(bool enabled, WindowAppearance appearance, int cornerRadius);
        void syncGeometry();

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
