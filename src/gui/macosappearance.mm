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

#include "macosappearance.h"

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>
#import <QuartzCore/QuartzCore.h>

#include <atomic>
#include <cmath>
#include <utility>

#include <QEvent>
#include <QGuiApplication>
#include <QObject>
#include <QPointer>
#include <QScrollArea>
#include <QWidget>

using namespace Qt::Literals::StringLiterals;

namespace
{
    bool isCocoaPlatform()
    {
        return QGuiApplication::instance()
            && (QGuiApplication::platformName().compare(u"cocoa"_s, Qt::CaseInsensitive) == 0);
    }

    NSAppearance *resolveNSAppearance(const MacUtils::WindowAppearance appearance)
    {
        switch (appearance)
        {
        case MacUtils::WindowAppearance::Dark:
            return [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        case MacUtils::WindowAppearance::Light:
            return [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        case MacUtils::WindowAppearance::System:
        default:
            return nil;
        }
    }

    NSColor *toNSColor(const QColor &color)
    {
        if (!color.isValid())
            return nil;

        return [NSColor colorWithSRGBRed:static_cast<CGFloat>(color.redF())
                                   green:static_cast<CGFloat>(color.greenF())
                                    blue:static_cast<CGFloat>(color.blueF())
                                   alpha:static_cast<CGFloat>(color.alphaF())];
    }

    NSWindow *nsWindowForWidget(QWidget *widget)
    {
        if (!isCocoaPlatform() || !widget)
            return nil;

        const WId wid = widget->winId();
        if (wid == 0)
            return nil;

        NSView *view = reinterpret_cast<NSView *>(wid);
        return view ? [view window] : nil;
    }

    NSImage *cachedDockIcon(const bool isDark)
    {
        static NSImage *s_lightIcon = nil;
        static NSImage *s_darkIcon = nil;
        static bool s_loadedLight = false;
        static bool s_loadedDark = false;

        NSBundle *bundle = [NSBundle mainBundle];
        if (!bundle)
            return nil;

        if (isDark)
        {
            if (!s_loadedDark)
            {
                s_loadedDark = true;
                NSString *darkPath = [bundle pathForResource:@"qVanta-Dark" ofType:@"icns"];
                if (darkPath)
                    s_darkIcon = [[NSImage alloc] initWithContentsOfFile:darkPath];
            }
            if (s_darkIcon)
                return s_darkIcon;
        }

        if (!s_loadedLight)
        {
            s_loadedLight = true;
            NSString *lightPath = [bundle pathForResource:@"qbittorrent_mac" ofType:@"icns"];
            if (lightPath)
                s_lightIcon = [[NSImage alloc] initWithContentsOfFile:lightPath];
        }
        return s_lightIcon;
    }

    int computeTitlebarInset(NSWindow *nsWindow, const bool unifiedTransparent)
    {
        if (!nsWindow || !unifiedTransparent)
            return 0;

        if ((nsWindow.styleMask & NSWindowStyleMaskFullScreen) != 0)
            return 0;

        const NSRect frameRect = nsWindow.frame;
        const NSRect layoutRect = nsWindow.contentLayoutRect;
        if (layoutRect.size.height > 0.0)
        {
            const CGFloat delta = frameRect.size.height - layoutRect.size.height;
            if ((delta >= 0.0) && (delta <= 80.0))
                return static_cast<int>(std::lround(delta));
        }

        return 28;
    }

    // Lightweight non-Q_OBJECT QObject event filter to forward Qt widget lifecycle events
    class WidgetEventRelay final : public QObject
    {
    public:
        explicit WidgetEventRelay(std::function<void(QEvent::Type)> callback, QObject *parent = nullptr)
            : QObject(parent)
            , m_callback(std::move(callback))
        {
        }

    protected:
        bool eventFilter([[maybe_unused]] QObject *watched, QEvent *event) override
        {
            if (event && m_callback)
                m_callback(event->type());
            return false;
        }

    private:
        std::function<void(QEvent::Type)> m_callback;
    };
}

namespace MacUtils
{
    bool isSystemDarkMode()
    {
        @autoreleasepool
        {
            NSString *interfaceStyle = [[NSUserDefaults standardUserDefaults] stringForKey:@"AppleInterfaceStyle"];
            return (interfaceStyle != nil)
                && ([interfaceStyle caseInsensitiveCompare:@"Dark"] == NSOrderedSame);
        }
    }

    void updateDockIconForAppearance(const bool isDark)
    {
        if (!isCocoaPlatform() || !NSApp)
            return;

        @autoreleasepool
        {
            static int s_lastAppliedMode = -1;
            const int targetMode = isDark ? 1 : 0;
            if (s_lastAppliedMode == targetMode)
                return;

            NSImage *icon = cachedDockIcon(isDark);
            if (!icon)
                return;

            [NSApp setApplicationIconImage:icon];
            [NSApp.dockTile display];
            s_lastAppliedMode = targetMode;
        }
    }

    void applyWindowAppearance(QWidget *window, const WindowAppearance appearance, const QColor &backgroundColor)
    {
        if (!isCocoaPlatform() || !window)
            return;

        @autoreleasepool
        {
            NSWindow *nsWindow = nsWindowForWidget(window);
            if (!nsWindow)
                return;

            nsWindow.appearance = resolveNSAppearance(appearance);
            if (backgroundColor.isValid())
                nsWindow.backgroundColor = toNSColor(backgroundColor);
            else if (appearance == WindowAppearance::System)
                nsWindow.backgroundColor = [NSColor windowBackgroundColor];
        }
    }

    // =========================================================================
    // SystemAppearanceObserver
    // =========================================================================

    struct SystemAppearanceObserver::Impl
    {
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
        std::function<void(bool)> onChanged;
        id themeObserver = nil;
    };

    SystemAppearanceObserver::SystemAppearanceObserver(std::function<void(bool isSystemDark)> onChanged)
        : m_impl(std::make_unique<Impl>())
    {
        m_impl->onChanged = std::move(onChanged);

        if (!isCocoaPlatform())
            return;

        @autoreleasepool
        {
            const bool initialDark = isSystemDarkMode();
            updateDockIconForAppearance(initialDark);

            std::shared_ptr<std::atomic<bool>> alive = m_impl->alive;
            Impl *implPtr = m_impl.get();

            id observer = [[NSDistributedNotificationCenter defaultCenter]
                addObserverForName:@"AppleInterfaceThemeChangedNotification"
                            object:nil
                             queue:[NSOperationQueue mainQueue]
                        usingBlock:^([[maybe_unused]] NSNotification *notification)
                        {
                            if (!alive->load(std::memory_order_acquire))
                                return;

                            const bool darkNow = isSystemDarkMode();
                            updateDockIconForAppearance(darkNow);
                            if (implPtr->onChanged)
                                implPtr->onChanged(darkNow);
                        }];

            m_impl->themeObserver = [observer retain];
        }
    }

    SystemAppearanceObserver::~SystemAppearanceObserver()
    {
        if (!m_impl)
            return;

        m_impl->alive->store(false, std::memory_order_release);

        @autoreleasepool
        {
            if (m_impl->themeObserver)
            {
                [[NSDistributedNotificationCenter defaultCenter] removeObserver:m_impl->themeObserver];
                [m_impl->themeObserver release];
                m_impl->themeObserver = nil;
            }
        }
    }

    void SystemAppearanceObserver::syncDockIcon(const bool isDark)
    {
        updateDockIconForAppearance(isDark);
    }

    // =========================================================================
    // UnifiedTitlebarController
    // =========================================================================

    struct UnifiedTitlebarController::Impl
    {
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
        QPointer<QWidget> window;
        std::function<void(int)> onInsetChanged;
        std::unique_ptr<WidgetEventRelay> eventRelay;

        WindowAppearance appearance = WindowAppearance::System;
        QColor canvasColor;
        bool unifiedTransparent = true;
        int lastReportedInset = -1;

        NSWindow *observedWindow = nil;
        id willEnterFullScreenObs = nil;
        id didEnterFullScreenObs = nil;
        id willExitFullScreenObs = nil;
        id didExitFullScreenObs = nil;

        void detachWindowObservers()
        {
            NSNotificationCenter *center = [NSNotificationCenter defaultCenter];
            if (willEnterFullScreenObs)
            {
                [center removeObserver:willEnterFullScreenObs];
                [willEnterFullScreenObs release];
                willEnterFullScreenObs = nil;
            }
            if (didEnterFullScreenObs)
            {
                [center removeObserver:didEnterFullScreenObs];
                [didEnterFullScreenObs release];
                didEnterFullScreenObs = nil;
            }
            if (willExitFullScreenObs)
            {
                [center removeObserver:willExitFullScreenObs];
                [willExitFullScreenObs release];
                willExitFullScreenObs = nil;
            }
            if (didExitFullScreenObs)
            {
                [center removeObserver:didExitFullScreenObs];
                [didExitFullScreenObs release];
                didExitFullScreenObs = nil;
            }
            observedWindow = nil;
        }

        void reportInset(const int inset)
        {
            if (inset == lastReportedInset)
                return;

            lastReportedInset = inset;
            if (onInsetChanged)
                onInsetChanged(inset);
        }

        void attachObserversIfNeeded(NSWindow *nsWindow)
        {
            if (!nsWindow || (observedWindow == nsWindow))
                return;

            detachWindowObservers();
            observedWindow = nsWindow;

            NSNotificationCenter *center = [NSNotificationCenter defaultCenter];
            Impl *const selfPtr = this;
            const std::shared_ptr<std::atomic<bool>> aliveCopy = alive;

            const auto makeObserver = [center, nsWindow, selfPtr, aliveCopy](NSNotificationName name, const bool forceZero) -> id
            {
                const std::shared_ptr<std::atomic<bool>> blockAlive = aliveCopy;
                id token = [center addObserverForName:name
                                               object:nsWindow
                                                queue:[NSOperationQueue mainQueue]
                                           usingBlock:^([[maybe_unused]] NSNotification *notification)
                                           {
                                               if (!blockAlive->load(std::memory_order_acquire) || !selfPtr->window)
                                                   return;

                                               if (forceZero)
                                                   selfPtr->reportInset(0);
                                               else
                                                   selfPtr->applyNow();
                                           }];
                return [token retain];
            };

            willEnterFullScreenObs = makeObserver(NSWindowWillEnterFullScreenNotification, true);
            didEnterFullScreenObs = makeObserver(NSWindowDidEnterFullScreenNotification, true);
            willExitFullScreenObs = makeObserver(NSWindowWillExitFullScreenNotification, false);
            didExitFullScreenObs = makeObserver(NSWindowDidExitFullScreenNotification, false);
        }

        void applyNow()
        {
            if (!isCocoaPlatform() || !window)
                return;

            @autoreleasepool
            {
                NSWindow *nsWindow = nsWindowForWidget(window);
                if (!nsWindow)
                    return;

                attachObserversIfNeeded(nsWindow);

                nsWindow.appearance = resolveNSAppearance(appearance);

                if (unifiedTransparent)
                {
                    nsWindow.titlebarAppearsTransparent = YES;
                    nsWindow.styleMask |= NSWindowStyleMaskFullSizeContentView;
                    nsWindow.titleVisibility = NSWindowTitleVisible;
                    nsWindow.movableByWindowBackground = NO;
                    if (@available(macOS 11.0, *))
                        nsWindow.titlebarSeparatorStyle = NSTitlebarSeparatorStyleNone;

                    if (canvasColor.isValid())
                        nsWindow.backgroundColor = toNSColor(canvasColor);
                    else
                        nsWindow.backgroundColor = [NSColor windowBackgroundColor];
                }
                else
                {
                    nsWindow.titlebarAppearsTransparent = NO;
                    nsWindow.styleMask = nsWindow.styleMask & ~static_cast<NSWindowStyleMask>(NSWindowStyleMaskFullSizeContentView);
                    nsWindow.titleVisibility = NSWindowTitleVisible;
                    if (@available(macOS 11.0, *))
                        nsWindow.titlebarSeparatorStyle = NSTitlebarSeparatorStyleAutomatic;

                    nsWindow.backgroundColor = [NSColor windowBackgroundColor];
                }

                reportInset(computeTitlebarInset(nsWindow, unifiedTransparent));
            }
        }
    };

    UnifiedTitlebarController::UnifiedTitlebarController(QWidget *window, std::function<void(int topInset)> onInsetChanged)
        : m_impl(std::make_unique<Impl>())
    {
        m_impl->window = window;
        m_impl->onInsetChanged = std::move(onInsetChanged);

        if (window && isCocoaPlatform())
        {
            Impl *implPtr = m_impl.get();
            m_impl->eventRelay = std::make_unique<WidgetEventRelay>([implPtr](const QEvent::Type type)
            {
                if ((type == QEvent::Show) || (type == QEvent::WinIdChange) || (type == QEvent::WindowStateChange))
                    implPtr->applyNow();
            });
            window->installEventFilter(m_impl->eventRelay.get());
        }
    }

    UnifiedTitlebarController::~UnifiedTitlebarController()
    {
        if (!m_impl)
            return;

        m_impl->alive->store(false, std::memory_order_release);

        if (m_impl->window && m_impl->eventRelay)
            m_impl->window->removeEventFilter(m_impl->eventRelay.get());

        @autoreleasepool
        {
            m_impl->detachWindowObservers();
        }
    }

    void UnifiedTitlebarController::applyStyle(const WindowAppearance appearance, const QColor &canvasColor, const bool unifiedTransparent)
    {
        if (!m_impl)
            return;

        m_impl->appearance = appearance;
        m_impl->canvasColor = canvasColor;
        m_impl->unifiedTransparent = unifiedTransparent;
        m_impl->applyNow();
    }

    int UnifiedTitlebarController::currentTopInset() const
    {
        if (!m_impl)
            return 0;

        return (m_impl->lastReportedInset >= 0) ? m_impl->lastReportedInset : 0;
    }

    // =========================================================================
    // SidebarVibrancyController
    // =========================================================================

    struct SidebarVibrancyController::Impl
    {
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
        QPointer<QWidget> sidebarWidget;
        std::unique_ptr<WidgetEventRelay> eventRelay;

        bool enabled = false;
        WindowAppearance appearance = WindowAppearance::System;
        int cornerRadius = 10;

        NSVisualEffectView *effectView = nil;
        NSView *observedSidebarView = nil;
        id frameObserver = nil;

        void detachFrameObserver()
        {
            if (frameObserver)
            {
                [[NSNotificationCenter defaultCenter] removeObserver:frameObserver];
                [frameObserver release];
                frameObserver = nil;
            }
            observedSidebarView = nil;
        }

        void destroyEffectView()
        {
            detachFrameObserver();
            if (effectView)
            {
                [effectView removeFromSuperview];
                [effectView release];
                effectView = nil;
            }
        }

        void configureScrollAreaTransparency(const bool transparent) const
        {
            if (!sidebarWidget)
                return;

            const QList<QScrollArea *> scrollAreas = sidebarWidget->findChildren<QScrollArea *>();
            for (QScrollArea *scrollArea : scrollAreas)
            {
                if (!scrollArea)
                    continue;

                scrollArea->setAutoFillBackground(!transparent);
                if (QWidget *viewport = scrollArea->viewport())
                    viewport->setAutoFillBackground(!transparent);
                if (QWidget *content = scrollArea->widget())
                    content->setAutoFillBackground(!transparent);
            }
        }

        void ensureFrameObserver(NSView *sidebarView)
        {
            if (!sidebarView || (observedSidebarView == sidebarView))
                return;

            detachFrameObserver();
            observedSidebarView = sidebarView;
            [sidebarView setPostsFrameChangedNotifications:YES];

            Impl *const selfPtr = this;
            const std::shared_ptr<std::atomic<bool>> aliveFlag = alive;
            id token = [[NSNotificationCenter defaultCenter]
                addObserverForName:NSViewFrameDidChangeNotification
                            object:sidebarView
                             queue:[NSOperationQueue mainQueue]
                        usingBlock:^([[maybe_unused]] NSNotification *notification)
                        {
                            if (!aliveFlag->load(std::memory_order_acquire))
                                return;

                            selfPtr->syncNow();
                        }];
            frameObserver = [token retain];
        }

        void syncNow()
        {
            if (!isCocoaPlatform() || !sidebarWidget)
                return;

            @autoreleasepool
            {
                if (!enabled)
                {
                    destroyEffectView();
                    return;
                }

                const WId wid = sidebarWidget->winId();
                if (wid == 0)
                    return;

                NSView *sidebarView = reinterpret_cast<NSView *>(wid);
                if (!sidebarView)
                    return;

                sidebarView.wantsLayer = YES;
                if (CALayer *sidebarLayer = sidebarView.layer)
                {
                    sidebarLayer.opaque = NO;
                    sidebarLayer.backgroundColor = NSColor.clearColor.CGColor;
                }

                NSView *hostView = [sidebarView superview];
                if (!hostView)
                {
                    if (effectView)
                        [effectView setHidden:YES];
                    return;
                }

                if (!effectView)
                {
                    effectView = [[NSVisualEffectView alloc] initWithFrame:[sidebarView frame]];
                    effectView.material = NSVisualEffectMaterialSidebar;
                    effectView.blendingMode = NSVisualEffectBlendingModeBehindWindow;
                    effectView.state = NSVisualEffectStateFollowsWindowActiveState;
                    effectView.wantsLayer = YES;
                }

                const NSUInteger effectIdx = [hostView.subviews indexOfObjectIdenticalTo:effectView];
                const NSUInteger sidebarIdx = [hostView.subviews indexOfObjectIdenticalTo:sidebarView];
                if (([effectView superview] != hostView)
                    || (effectIdx == NSNotFound)
                    || ((sidebarIdx != NSNotFound) && (effectIdx > sidebarIdx)))
                {
                    [effectView removeFromSuperview];
                    [hostView addSubview:effectView positioned:NSWindowBelow relativeTo:sidebarView];
                }

                effectView.appearance = resolveNSAppearance(appearance);
                if (CALayer *effectLayer = effectView.layer)
                {
                    effectLayer.cornerRadius = static_cast<CGFloat>(cornerRadius);
                    effectLayer.masksToBounds = YES;
                }

                ensureFrameObserver(sidebarView);

                const bool visibleNow = sidebarWidget->isVisible()
                    && (sidebarWidget->width() > 0)
                    && (sidebarWidget->height() > 0)
                    && ![sidebarView isHiddenOrHasHiddenAncestor];

                [effectView setHidden:(visibleNow ? NO : YES)];
                if (visibleNow)
                    [effectView setFrame:[sidebarView frame]];
            }
        }
    };

    SidebarVibrancyController::SidebarVibrancyController(QWidget *sidebarWidget)
        : m_impl(std::make_unique<Impl>())
    {
        m_impl->sidebarWidget = sidebarWidget;

        if (sidebarWidget && isCocoaPlatform())
        {
            Impl *implPtr = m_impl.get();
            m_impl->eventRelay = std::make_unique<WidgetEventRelay>([implPtr](const QEvent::Type type)
            {
                switch (type)
                {
                case QEvent::Move:
                case QEvent::Resize:
                case QEvent::Show:
                case QEvent::Hide:
                case QEvent::ParentChange:
                case QEvent::WinIdChange:
                case QEvent::LayoutRequest:
                    implPtr->syncNow();
                    break;
                default:
                    break;
                }
            });
            sidebarWidget->installEventFilter(m_impl->eventRelay.get());
        }
    }

    SidebarVibrancyController::~SidebarVibrancyController()
    {
        if (!m_impl)
            return;

        m_impl->alive->store(false, std::memory_order_release);

        if (m_impl->sidebarWidget && m_impl->eventRelay)
            m_impl->sidebarWidget->removeEventFilter(m_impl->eventRelay.get());

        @autoreleasepool
        {
            m_impl->destroyEffectView();
        }
    }

    void SidebarVibrancyController::configure(const bool enabled, const WindowAppearance appearance, const int cornerRadius)
    {
        if (!m_impl || !m_impl->sidebarWidget)
            return;

        m_impl->enabled = enabled;
        m_impl->appearance = appearance;
        m_impl->cornerRadius = cornerRadius;

        if (!isCocoaPlatform())
            return;

        QWidget *widget = m_impl->sidebarWidget;
        if (enabled)
        {
            widget->setAttribute(Qt::WA_StyledBackground, true);
            widget->setAttribute(Qt::WA_TranslucentBackground, true);
            widget->setAttribute(Qt::WA_NativeWindow, true);
            widget->setAutoFillBackground(false);
            m_impl->configureScrollAreaTransparency(true);
        }
        else
        {
            widget->setAttribute(Qt::WA_TranslucentBackground, false);
            widget->setAutoFillBackground(true);
            m_impl->configureScrollAreaTransparency(false);
        }

        m_impl->syncNow();
    }

    void SidebarVibrancyController::syncGeometry()
    {
        if (m_impl)
            m_impl->syncNow();
    }
}
