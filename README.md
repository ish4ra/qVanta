# qVanta

![qVanta — Modern Cross-Platform BitTorrent Client](design/branding/github/readme-banner-dark.png#gh-dark-mode-only)
![qVanta — Modern Cross-Platform BitTorrent Client](design/branding/github/readme-banner-light.png#gh-light-mode-only)

[![Base: Enhanced Edition v5.3.1.10](https://img.shields.io/badge/Base-Enhanced%20v5.3.1.10-1F766D?style=flat-square)](https://github.com/c0re100/qBittorrent-Enhanced-Edition)
[![Qt 6.10+](https://img.shields.io/badge/Qt-6.10%2B-41CD52?style=flat-square&logo=qt&logoColor=white)](https://www.qt.io/)
[![Platforms](https://img.shields.io/badge/Platforms-macOS%20%C2%B7%20Windows%20%C2%B7%20Linux-22252A?style=flat-square)](#platforms-and-macos-focus)
[![License: GPL-2.0-or-later](https://img.shields.io/badge/License-GPL--2.0--or--later-464B53?style=flat-square)](COPYING)

**qVanta** is a modern, dark-first cross-platform BitTorrent desktop client forked from [qBittorrent Enhanced Edition](https://github.com/c0re100/qBittorrent-Enhanced-Edition) (`v5.3.1.10`) and upstream [qBittorrent](https://github.com/qbittorrent/qBittorrent). It preserves the battle-tested `libtorrent` + Enhanced Edition core while introducing a cleaner floating-card desktop interface, built-in live-switchable themes, and native modern macOS craftsmanship.

> [!NOTE]
> **Active Development:** qVanta is currently synced to `qBittorrent Enhanced Edition v5.3.1.10` (`v5_3_x`) with finalized **Horizon** branding (Light & Dark icons across macOS, Windows, Linux, and WebUI). The built-in live theme engine and native macOS UI upgrades are actively in progress.

## Why qVanta

Stock qBittorrent and Enhanced Edition are fast and rock-solid under the hood, but their desktop UI still feels dated — requiring manual `.qbtheme` downloads, full app restarts to switch themes, and legacy chrome on macOS. qVanta bridges that gap without sacrificing protocol reliability or performance.

| Area | Upstream Enhanced Edition (`v5.3.1.10`) | qVanta Direction |
| :--- | :--- | :--- |
| **Torrent Core** | `libtorrent` 2.x / 1.2.x, auto-ban leechers, tracker auto-update, Lua plugins | Preserves **100% of Enhanced Edition core capabilities** with clean upstream sync |
| **Dark Mode & Themes** | Manual `.qbtheme` picker requiring a full restart | **Built-in Live Theme Engine** with zero-restart switching, Auto Light/Dark pairs, and full `.qbtheme` compatibility |
| **Desktop Interface** | Classic flat splitters and stock progress bars | **Floating rounded card layout**, Thin-Line and Filled-Pill progress renderers, and crisp color-coded vector icons |
| **macOS Experience** | Traditional Qt window chrome and opaque splitters | Unified transparent titlebar + toolbar, native sidebar vibrancy, Apple Silicon (`arm64`) support, Dock progress badge, and native Light/Dark **Horizon** icons |
| **Cross-Platform Polish** | Stock Win32 / Fusion appearance | Windows 11 immersive dark titlebar support, clean Wayland/X11 Linux styling, and unified visual hierarchy |

## Built-in Theme Collection *(Planned & In Progress)*

qVanta ships first-class dark and light presets out of the box alongside independent layout toggles (Progress Style: *Thin Line* / *Filled Pill* / *Classic*, Detail Tabs: *Top* / *Bottom*, Density: *Comfortable* / *Compact*):

| Preset | Mode | Visual Character |
| :--- | :--- | :--- |
| **Vanta Slate Dark & Light** | Dark / Light | Neutral charcoal (`#121212` / `#191919`) and warm alabaster (`#EBEAE6` / `#FBFAF8`) floating cards with minimal thin-line progress indicators and teal piece maps |
| **Obsidian Pine Dark & Warm Parchment Light** | Dark / Light | Deep pine-charcoal (`#0F1110` / `#161A19`) and warm stone parchment (`#ECE7E1` / `#F9F8F4`) cards with soft-tinted filled-pill progress bars and inline toolbar tabs |
| **Vanta OLED & Vanta Noir** | Dark | True `#000000` OLED surface and stealth monochrome `#0C0D10` with customizable accent color |
| **macOS Tahoe Dark & Light** | Auto Pair | Native translucent sidebar styling paired with Apple system accents |
| **Community Classics** | Dark / Light | Catppuccin Mocha & Latte, Tokyo Night, Nord, Dracula, and Gruvbox Dark |
| **External `.qbtheme` Packs** | Custom | Full backward compatibility with existing qBittorrent 5.x `.qbtheme` and folder themes |

## Platforms and macOS Focus

- **macOS (Apple Silicon & Intel):** Built for modern macOS desktop aesthetics with native Light and Dark **Horizon** app icons (`dist/mac/qbittorrent_mac.icns`, `dist/mac/qVanta-Dark.icns`, and `dist/mac/AppIcon.icon/`), monochrome menu bar templates, Dock progress indicators, and upcoming unified titlebar + sidebar vibrancy.
- **Windows:** Native 64-bit Qt 6 desktop client with multi-resolution RGBA `.ico` assets and planned Windows 11 dark titlebar styling.
- **Linux:** Full hicolor scalable SVG and multi-resolution icon sets (`dist/unix/menuicons/`), clean Qt 6 styling, and AppImage packaging support.

## Brand Identity (`06 Horizon`)

qVanta uses the finalized **Horizon** mark — engineered from pure mathematical SVG geometry in dedicated Light (*Parchment & Deep Pine*) and Dark (*Obsidian Pine & Seafoam*) variants.

![qVanta Horizon Light and Dark Brand Showcase](design/branding/horizon/preview-light-dark.png)

- Full brand specification, HEX tokens, geometry, and regeneration script: [design/branding/BRANDING.md](design/branding/BRANDING.md)
- Verified SHA-256 asset manifest: [design/branding/MANIFEST.json](design/branding/MANIFEST.json)
- Archived alternative explorations (`02 Shard`, `05 Prism Fold`, `v2-minimalist`, and full Phase 0 board): `design/archive/branding/`

## Roadmap

- **Milestone 0 *(Completed)*:** Upstream sync to `qBittorrent Enhanced Edition v5.3.1.10` (`v5_3_x`), finalized **Horizon** Light & Dark SVG/ICNS/ICO/AppIcon brand suite, and archived concept vault.
- **Milestone 1 *(In Progress)*:** Zero-restart `QVantaThemeEngine`, floating-card QSS architecture, Thin-Line & Filled-Pill `TransferListDelegate` progress renderers, and all 4 signature presets + curated themes.
- **Milestone 2 *(Planned)*:** Visual Theme Gallery UI, quick toolbar theme/mode switcher, custom accent overrides, and layout density controls.
- **Milestone 3 *(Planned)*:** Native modern macOS unified transparent titlebar/toolbar, `NSVisualEffectView` sidebar vibrancy, live Dark Mode Dock icon switching, and Apple Silicon `.dmg` packaging.
- **Milestone 4 *(Planned)*:** Windows 11 dark titlebar/backdrop polish, upgraded anti-aliased speed graph, matching modern WebUI theme, and automated multi-platform CI releases.

## Building from Source

Refer to [INSTALL](INSTALL) for complete platform dependency lists (Qt 6.6+, `libtorrent` 2.0.10+ or 1.2.19+, Boost 1.76+, OpenSSL 3.0.2+, zlib, and CMake 3.16+).

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Upstream Attribution and License

qVanta is built upon [qBittorrent](https://www.qbittorrent.org/) and [qBittorrent Enhanced Edition](https://github.com/c0re100/qBittorrent-Enhanced-Edition) using [Qt](https://www.qt.io/) and [libtorrent](https://libtorrent.org/).

The free [IP to Country Lite database](https://db-ip.com/db/download/ip-to-country-lite) by [DB-IP](https://db-ip.com/) is used for resolving peer countries under the [Creative Commons Attribution 4.0 International License](https://creativecommons.org/licenses/by/4.0/).

Distributed under the GNU General Public License v2.0 or later (with OpenSSL linking exception). See [COPYING](COPYING) for full license terms.
