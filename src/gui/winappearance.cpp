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

#include "winappearance.h"

#include <windows.h>

#include <cstring>

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QObject>
#include <QWidget>

using namespace Qt::Literals::StringLiterals;

namespace
{
    // Official Windows DWM attribute IDs (defined explicitly for compatibility with older SDK headers)
    constexpr DWORD QBT_DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 = 19;
    constexpr DWORD QBT_DWMWA_USE_IMMERSIVE_DARK_MODE = 20;
    constexpr DWORD QBT_DWMWA_WINDOW_CORNER_PREFERENCE = 33;
    constexpr DWORD QBT_DWMWA_BORDER_COLOR = 34;
    constexpr DWORD QBT_DWMWA_CAPTION_COLOR = 35;
    constexpr DWORD QBT_DWMWA_TEXT_COLOR = 36;
    constexpr DWORD QBT_DWMWA_SYSTEMBACKDROP_TYPE = 38;

    constexpr DWORD QBT_DWMWA_COLOR_DEFAULT = 0xFFFFFFFFu;
    constexpr DWORD QBT_DWMWCP_DEFAULT = 0;
    constexpr DWORD QBT_DWMWCP_ROUND = 2;

    constexpr DWORD QBT_DWMSBT_AUTO = 0;
    constexpr DWORD QBT_DWMSBT_NONE = 1;
    constexpr DWORD QBT_DWMSBT_MAINWINDOW = 2;      // Mica
    constexpr DWORD QBT_DWMSBT_TRANSIENTWINDOW = 3; // Acrylic
    constexpr DWORD QBT_DWMSBT_TABBEDWINDOW = 4;    // Mica Alt

    using DwmSetWindowAttributeFn = HRESULT (WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    using RtlGetVersionFn = LONG (WINAPI *)(PRTL_OSVERSIONINFOW);

    bool isWindowsPlatform()
    {
        return QGuiApplication::instance()
            && (QGuiApplication::platformName().compare(u"windows"_s, Qt::CaseInsensitive) == 0);
    }

    DWORD windowsBuildNumber()
    {
        static const DWORD s_build = []() -> DWORD
        {
            const HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
            if (!ntdll)
                return 0;

            const FARPROC proc = ::GetProcAddress(ntdll, "RtlGetVersion");
            if (!proc)
                return 0;

            RtlGetVersionFn rtlGetVersion = nullptr;
            static_assert(sizeof(rtlGetVersion) == sizeof(proc));
            std::memcpy(&rtlGetVersion, &proc, sizeof(proc));

            RTL_OSVERSIONINFOW info {};
            info.dwOSVersionInfoSize = sizeof(info);
            if (rtlGetVersion(&info) == 0)
                return info.dwBuildNumber;

            return 0;
        }();
        return s_build;
    }

    DwmSetWindowAttributeFn resolveDwmSetWindowAttribute()
    {
        static const DwmSetWindowAttributeFn s_fn = []() -> DwmSetWindowAttributeFn
        {
            HMODULE dwmapi = ::GetModuleHandleW(L"dwmapi.dll");
            if (!dwmapi)
                dwmapi = ::LoadLibraryW(L"dwmapi.dll");
            if (!dwmapi)
                return nullptr;

            const FARPROC proc = ::GetProcAddress(dwmapi, "DwmSetWindowAttribute");
            if (!proc)
                return nullptr;

            DwmSetWindowAttributeFn fn = nullptr;
            static_assert(sizeof(fn) == sizeof(proc));
            std::memcpy(&fn, &proc, sizeof(proc));
            return fn;
        }();
        return s_fn;
    }

    DWORD toColorRef(const QColor &color)
    {
        return static_cast<DWORD>(color.red() & 0xFF)
            | (static_cast<DWORD>(color.green() & 0xFF) << 8)
            | (static_cast<DWORD>(color.blue() & 0xFF) << 16);
    }

    bool isDecoratedTopLevelWindow(const QWidget *widget)
    {
        if (!widget || !widget->isWindow())
            return false;

        const Qt::WindowType type = widget->windowType();
        if ((type == Qt::Popup) || (type == Qt::ToolTip) || (type == Qt::SplashScreen) || (type == Qt::Desktop))
            return false;

        if (widget->windowFlags().testFlag(Qt::FramelessWindowHint))
            return false;

        return true;
    }

    DWORD mapBackdropType(const QVantaTheme::WindowsBackdrop backdrop)
    {
        switch (backdrop)
        {
        case QVantaTheme::WindowsBackdrop::Mica:
            return QBT_DWMSBT_MAINWINDOW;
        case QVantaTheme::WindowsBackdrop::MicaAlt:
            return QBT_DWMSBT_TABBEDWINDOW;
        case QVantaTheme::WindowsBackdrop::Acrylic:
            return QBT_DWMSBT_TRANSIENTWINDOW;
        case QVantaTheme::WindowsBackdrop::SolidCanvas:
            return QBT_DWMSBT_NONE;
        }
        return QBT_DWMSBT_MAINWINDOW;
    }

    class AppWindowEventFilter final : public QObject
    {
    public:
        explicit AppWindowEventFilter(const WinUtils::WindowChromeSpec *specPtr, QObject *parent = nullptr)
            : QObject(parent)
            , m_specPtr(specPtr)
        {
        }

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            if (event && watched && watched->isWidgetType())
            {
                const QEvent::Type type = event->type();
                if ((type == QEvent::Show) || (type == QEvent::WinIdChange))
                {
                    auto *widget = static_cast<QWidget *>(watched);
                    if (isDecoratedTopLevelWindow(widget) && m_specPtr)
                        WinUtils::applyWindowChrome(widget, *m_specPtr);
                }
            }
            return false;
        }

    private:
        const WinUtils::WindowChromeSpec *m_specPtr = nullptr;
    };
}

namespace WinUtils
{
    bool isWindows11OrLater()
    {
        return windowsBuildNumber() >= 22000;
    }

    bool supportsSystemBackdrop()
    {
        return windowsBuildNumber() >= 22621;
    }

    void applyWindowChrome(QWidget *window, const WindowChromeSpec &spec)
    {
        if (!isWindowsPlatform() || !isDecoratedTopLevelWindow(window))
            return;

        // Avoid forcing native handle creation on unshown widgets unnecessarily
        if (!window->testAttribute(Qt::WA_WState_Created) && !window->isVisible())
            return;

        const WId wid = window->winId();
        if (wid == 0)
            return;

        const HWND hwnd = reinterpret_cast<HWND>(wid);
        if (!hwnd || !::IsWindow(hwnd))
            return;

        const DwmSetWindowAttributeFn setAttr = resolveDwmSetWindowAttribute();
        if (!setAttr)
            return;

        // 1. Immersive Dark Mode titlebar (Windows 10 1809+ and Windows 11)
        const BOOL useDark = spec.isDark ? TRUE : FALSE;
        if (FAILED(setAttr(hwnd, QBT_DWMWA_USE_IMMERSIVE_DARK_MODE, &useDark, sizeof(useDark))))
            setAttr(hwnd, QBT_DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &useDark, sizeof(useDark));

        // 2. Windows 11 caption/border/text styling + system backdrop (Mica / Mica Alt / Acrylic / Solid)
        if (!isWindows11OrLater())
            return;

        if (spec.useBuiltInTheme)
        {
            const DWORD cornerPref = QBT_DWMWCP_ROUND;
            setAttr(hwnd, QBT_DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));

            const bool useDynamicBackdrop = supportsSystemBackdrop()
                && (spec.backdrop != QVantaTheme::WindowsBackdrop::SolidCanvas);

            if (supportsSystemBackdrop())
            {
                const DWORD backdropType = mapBackdropType(spec.backdrop);
                setAttr(hwnd, QBT_DWMWA_SYSTEMBACKDROP_TYPE, &backdropType, sizeof(backdropType));
            }

            // When Mica/MicaAlt/Acrylic is active on Win11 22H2+, leave caption color at default
            // so the native translucent backdrop material shines through the titlebar.
            // Otherwise (SolidCanvas or Win11 21H2), paint exact theme canvas color seamlessly.
            const DWORD captionColor = (!useDynamicBackdrop && spec.captionColor.isValid())
                ? toColorRef(spec.captionColor)
                : QBT_DWMWA_COLOR_DEFAULT;
            setAttr(hwnd, QBT_DWMWA_CAPTION_COLOR, &captionColor, sizeof(captionColor));

            const DWORD textColor = spec.textColor.isValid()
                ? toColorRef(spec.textColor)
                : QBT_DWMWA_COLOR_DEFAULT;
            setAttr(hwnd, QBT_DWMWA_TEXT_COLOR, &textColor, sizeof(textColor));

            const DWORD borderColor = spec.borderColor.isValid()
                ? toColorRef(spec.borderColor)
                : QBT_DWMWA_COLOR_DEFAULT;
            setAttr(hwnd, QBT_DWMWA_BORDER_COLOR, &borderColor, sizeof(borderColor));
        }
        else
        {
            const DWORD cornerDefault = QBT_DWMWCP_DEFAULT;
            setAttr(hwnd, QBT_DWMWA_WINDOW_CORNER_PREFERENCE, &cornerDefault, sizeof(cornerDefault));

            const DWORD colorDefault = QBT_DWMWA_COLOR_DEFAULT;
            setAttr(hwnd, QBT_DWMWA_CAPTION_COLOR, &colorDefault, sizeof(colorDefault));
            setAttr(hwnd, QBT_DWMWA_TEXT_COLOR, &colorDefault, sizeof(colorDefault));
            setAttr(hwnd, QBT_DWMWA_BORDER_COLOR, &colorDefault, sizeof(colorDefault));

            if (supportsSystemBackdrop())
            {
                const DWORD autoBackdrop = QBT_DWMSBT_AUTO;
                setAttr(hwnd, QBT_DWMWA_SYSTEMBACKDROP_TYPE, &autoBackdrop, sizeof(autoBackdrop));
            }
        }
    }

    struct WindowAppearanceObserver::Impl
    {
        WindowChromeSpec spec;
        std::unique_ptr<AppWindowEventFilter> filter;
    };

    WindowAppearanceObserver::WindowAppearanceObserver()
        : m_impl(std::make_unique<Impl>())
    {
        if (qApp && isWindowsPlatform())
        {
            m_impl->filter = std::make_unique<AppWindowEventFilter>(&m_impl->spec);
            qApp->installEventFilter(m_impl->filter.get());
        }
    }

    WindowAppearanceObserver::~WindowAppearanceObserver()
    {
        if (m_impl && m_impl->filter && qApp)
            qApp->removeEventFilter(m_impl->filter.get());
    }

    void WindowAppearanceObserver::setChromeSpec(const WindowChromeSpec &spec)
    {
        if (!m_impl)
            return;

        m_impl->spec = spec;
        applyToAllTopLevelWindows();
    }

    void WindowAppearanceObserver::applyToAllTopLevelWindows() const
    {
        if (!m_impl || !isWindowsPlatform())
            return;

        const QWidgetList widgets = QApplication::topLevelWidgets();
        for (QWidget *widget : widgets)
        {
            if (isDecoratedTopLevelWindow(widget))
                applyWindowChrome(widget, m_impl->spec);
        }
    }
}
