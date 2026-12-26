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

#include <memory>

#include <QColor>

#include "theme/qvantathemepreset.h"

class QWidget;

namespace WinUtils
{
    struct WindowChromeSpec
    {
        bool useBuiltInTheme = true;
        bool isDark = true;
        QColor captionColor;
        QColor textColor;
        QColor borderColor;
        QVantaTheme::WindowsBackdrop backdrop = QVantaTheme::WindowsBackdrop::Mica;
    };

    // True on Windows 11 (build >= 22000).
    bool isWindows11OrLater();

    // True on Windows 11 22H2+ (build >= 22621) where DWMWA_SYSTEMBACKDROP_TYPE is supported.
    bool supportsSystemBackdrop();

    // Applies native DWM immersive dark mode, Windows 11 caption/border/text colors,
    // rounded corners, and Mica / Mica Alt / Acrylic / Solid Canvas backdrop to a top-level QWidget.
    void applyWindowChrome(QWidget *window, const WindowChromeSpec &spec);

    // Installs an application-wide event filter so every newly shown top-level window
    // and dialog automatically receives matching Windows 11 DWM titlebar and backdrop chrome.
    class WindowAppearanceObserver final
    {
    public:
        WindowAppearanceObserver();
        ~WindowAppearanceObserver();

        WindowAppearanceObserver(const WindowAppearanceObserver &) = delete;
        WindowAppearanceObserver &operator=(const WindowAppearanceObserver &) = delete;

        void setChromeSpec(const WindowChromeSpec &spec);
        void applyToAllTopLevelWindows() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
