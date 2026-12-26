<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="design/branding/github/readme-banner-dark.png">
    <img alt="qVanta — Modern Cross-Platform BitTorrent Client" src="design/branding/github/readme-banner-light.png" width="840">
  </picture>
</p>

<p align="center">
  <b>A modern, dark-first cross-platform BitTorrent client built on qBittorrent Enhanced Edition.</b><br>
  Zero-restart 15-theme engine (Desktop &amp; WebUI), floating-card UI, <code>Ctrl+K</code> / <code>⌘K</code> Command Palette, native macOS &amp; Windows 11 polish, and full <code>libtorrent</code> power.<br>
  <sub>Free &amp; open source (<code>GPL-2.0-or-later</code>) · Based on qBittorrent Enhanced Edition <code>v5.3.1.10</code> (Qt 6, <code>libtorrent</code> 2.x/1.2.x, Lua plugins).</sub>
</p>

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-macos-arm64.dmg"><img src="design/branding/github/btn-download-macos.svg" alt="Download for macOS" width="216"></a>&nbsp;&nbsp;<a href="#homebrew"><img src="design/branding/github/btn-install-homebrew.svg" alt="Install with Homebrew" width="216"></a><br>
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-windows-x64-setup.exe"><img src="design/branding/github/btn-download-windows.svg" alt="Download for Windows" width="216"></a>&nbsp;&nbsp;<a href="https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-linux-x86_64.AppImage"><img src="design/branding/github/btn-download-linux.svg" alt="Download for Linux" width="216"></a>
</p>

<p align="center">
  <sub>
    macOS Apple Silicon (<code>arm64</code>) · Windows 10/11 (<code>x64</code>
    <a href="https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-windows-x64-portable.zip">portable .zip</a>) ·
    Linux (<code>x86_64</code> AppImage) ·
    <a href="#android-next-release">Android (Next Release)</a> ·
    <a href="https://github.com/ish4ra/qVanta/releases">all downloads &amp; SHA-256</a>
  </sub>
</p>

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases"><img src="https://img.shields.io/github/v/release/ish4ra/qVanta?include_prereleases&label=Pre-Release&color=1F766D&style=flat-square" alt="Latest Pre-Release"></a>
  <a href="https://github.com/c0re100/qBittorrent-Enhanced-Edition"><img src="https://img.shields.io/badge/Base-Enhanced%20v5.3.1.10-22252A?style=flat-square" alt="Base Enhanced Edition v5.3.1.10"></a>
  <a href="https://www.qt.io/"><img src="https://img.shields.io/badge/Qt-6.10%2B-41CD52?style=flat-square&logo=qt&logoColor=white" alt="Qt 6.10+"></a>
  <a href="#built-in-live-theme-engine"><img src="https://img.shields.io/badge/Live%20Themes-15%20Presets-2FA396?style=flat-square" alt="15 Live Themes"></a>
  <a href="#support-qvanta"><img src="https://img.shields.io/badge/Support-Sponsor%20qVanta-EA4AAA?style=flat-square&logo=githubsponsors&logoColor=white" alt="Support qVanta"></a>
  <a href="COPYING"><img src="https://img.shields.io/badge/License-GPL--2.0--or--later-464B53?style=flat-square" alt="GPL-2.0-or-later"></a>
</p>

> [!NOTE]
> **Public Pre-Release (`v0.1.0-beta.2`):** Milestones 0 through 6 are complete on `main` — including the zero-restart `QVantaThemeEngine` (15 built-in presets across both Desktop and WebUI), `Ctrl+K` / `⌘K` Quick Command Palette (Desktop & WebUI), interactive Horizon Empty State, anti-aliased Bezier speed graph & rounded-pill `PiecesBar`, floating capsule `StatusBar`, JSON theme export/import, in-app Support dialog, native macOS & Windows 11 polish, and F-Droid / IzzyOnDroid Fastlane prep for the upcoming Android release.

---

## Support qVanta

qVanta is 100% free, open source, ad-free, and developed independently. If qVanta improves your daily workflow and you would like to support ongoing Desktop, WebUI, and Android development, you can back the project via any of the official channels below:

<p align="center">
  <a href="https://github.com/sponsors/ish4ra"><img src="design/branding/github/btn-support-github.svg" alt="Sponsor on GitHub Sponsors" width="212"></a>&nbsp;&nbsp;<a href="https://ko-fi.com/ish4ra"><img src="design/branding/github/btn-support-kofi.svg" alt="Support on Ko-fi" width="212"></a>&nbsp;&nbsp;<a href="https://www.patreon.com/c/ish4ra"><img src="design/branding/github/btn-support-patreon.svg" alt="Back us on Patreon" width="212"></a>
</p>

---

## Download & Installation

<a id="homebrew"></a>

### macOS — Homebrew (Recommended)

Install the latest verified Apple Silicon (`arm64`) `.dmg` via [`ish4ra/homebrew-tap`](https://github.com/ish4ra/homebrew-tap) *(auto-synced with verified SHA-256 whenever a macOS `.dmg` is published to GitHub Releases)*:

```sh
brew install --cask ish4ra/tap/qvanta
xattr -cr /Applications/qVanta.app
```

Or tap once and install:

```sh
brew tap ish4ra/tap
brew install --cask qvanta
xattr -cr /Applications/qVanta.app
```

To upgrade or uninstall later:

```sh
brew upgrade --cask qvanta
brew uninstall --cask qvanta         # keep settings
brew uninstall --cask --zap qvanta   # remove app and local preferences
```

### macOS — Direct Download (Apple Silicon `arm64`)

1. Download **[`qVanta-0.1.0-beta.2-macos-arm64.dmg`](https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-macos-arm64.dmg)** (macOS 13 Ventura / 14 Sonoma / 15 Sequoia+; check [Releases](https://github.com/ish4ra/qVanta/releases) for latest asset availability).
2. Open the `.dmg` and drag **qVanta.app** into `/Applications`.
3. Because qVanta is distributed free with ad-hoc signing (without a paid Apple Developer ID notarization certificate), clear the Gatekeeper quarantine attribute once before first launch:

   ```sh
   xattr -cr /Applications/qVanta.app
   ```

### Windows (`x64`)

- **Standard Installer:** Download and run **[`qVanta-0.1.0-beta.2-windows-x64-setup.exe`](https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-windows-x64-setup.exe)**.
- **Portable Bundle:** Download and extract **[`qVanta-0.1.0-beta.2-windows-x64-portable.zip`](https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-windows-x64-portable.zip)** — run `qbittorrent.exe` directly with zero installation.

### Linux (`x86_64` AppImage)

Download **[`qVanta-0.1.0-beta.2-linux-x86_64.AppImage`](https://github.com/ish4ra/qVanta/releases/download/v0.1.0-beta.2/qVanta-0.1.0-beta.2-linux-x86_64.AppImage)**, mark it executable, and run:

```sh
chmod +x qVanta-0.1.0-beta.2-linux-x86_64.AppImage
./qVanta-0.1.0-beta.2-linux-x86_64.AppImage
```

Every release includes per-artifact `.sha256` files and a combined [`SHA256SUMS.txt`](https://github.com/ish4ra/qVanta/releases) for integrity verification.

### Additional FOSS Package Managers (Planned)

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases"><img src="design/branding/github/btn-desktop-flathub.svg" alt="Flathub — Planned Linux Channel" width="212"></a>&nbsp;&nbsp;<a href="https://github.com/ish4ra/qVanta/releases"><img src="design/branding/github/btn-desktop-winget.svg" alt="WinGet — Planned Windows Package Manager" width="212"></a>
</p>

---

## Android & FOSS App Stores (`v0.2.0` Next Release)

<a id="android-next-release"></a>

<p align="center">
  <img src="fastlane/metadata/android/en-US/images/featureGraphic.png" alt="qVanta Android — Standalone libtorrent 2.x & Desktop WebUI Remote" width="760">
</p>

**qVanta Android** is next on the release track — architected in **Kotlin + Jetpack Compose (Material 3)** to surpass existing FOSS Android BitTorrent clients by uniting a full **Standalone `libtorrent` 2.x** engine (with crash-free Android 15+ POSIX disk I/O and Enhanced Edition leecher auto-ban rules) **and** a native **qVanta Desktop / qBittorrent WebUI v2 Remote Mode** inside one zero-ad, 100% FOSS app (with Android TV / Google TV D-pad support and Desktop JSON theme parity).

Standard store metadata for **F-Droid** and **IzzyOnDroid** is already configured in [`fastlane/metadata/android/en-US/`](fastlane/metadata/android/en-US/), and the complete competitive benchmark and engineering spec lives in [`docs/ANDROID_ARCHITECTURE.md`](docs/ANDROID_ARCHITECTURE.md).

<p align="center">
  <a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-fdroid.svg" alt="F-Droid — Upcoming Android Release" width="212"></a>&nbsp;&nbsp;<a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-izzyondroid.svg" alt="IzzyOnDroid — Upcoming Android Release" width="212"></a><br>
  <a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-obtainium.svg" alt="Obtainium — Upcoming Android Release" width="212"></a>&nbsp;&nbsp;<a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-apk.svg" alt="Direct APK — Upcoming Android Release" width="212"></a>
</p>

<p align="center">
  <sub>Store listings activate upon the first signed Android <code>v0.2.0</code> release · Reproducible FOSS builds · Zero Google Play Services or telemetry.</sub>
</p>

---

## Visual Showcase

<p align="center">
  <img src="design/branding/github/showcase-command-palette.png" alt="qVanta Ctrl+K Quick Command Palette" width="410">&nbsp;&nbsp;<img src="design/branding/github/showcase-speed-graph.png" alt="qVanta Anti-Aliased Bezier Speed Graph with Hover Inspector" width="410"><br>
  <sub><b>Left:</b> <code>Ctrl+K</code> / <code>⌘K</code> Quick Command Palette (fuzzy search actions, 15 live themes &amp; active torrents) · <b>Right:</b> Monotone Bezier Speed Graph with hover telemetry</sub>
</p>

<p align="center">
  <img src="design/branding/github/showcase-empty-state.png" alt="qVanta Interactive Horizon Empty State" width="520"><br>
  <sub>Interactive <b>Horizon Empty State</b> with one-click Add Torrent, Paste Magnet Link, and Theme Gallery actions</sub>
</p>

---

## Built-in Live Theme Engine

Switch between **15 built-in themes** instantaneously without restarting the client — across both the **native Qt 6 Desktop UI** and the **embedded WebUI** — pair automatic System Light/Dark presets, export/import JSON theme profiles, or load any existing `.qbtheme` / `config.json` theme pack with full backward compatibility.

![qVanta Built-in Live Theme Engine Showcase](design/branding/github/theme-showcase.png)

### Included Theme Collection

- **Signature Reference Pairs (4):** **Vanta Slate Dark & Light** (*minimal Thin-Line progress indicators, neutral charcoal & warm alabaster floating cards, teal piece maps*) and **Obsidian Pine Dark & Warm Parchment Light** (*soft-tinted Filled-Pill progress bars, deep pine & warm stone surfaces*).
- **Vanta & Native Presets (4):** **Vanta OLED** (`#000000` true black), **Vanta Noir** (stealth monochrome `#0C0D10`), and **macOS Tahoe Dark & Light**.
- **Community Classics (7):** **Catppuccin Mocha & Latte**, **Nord**, **Tokyo Night**, **Dracula**, and **Gruvbox Dark & Light**.
- **Independent UI Controls:** Switch themes instantaneously via the **Quick Toolbar Theme Switcher**, **Theme Gallery**, or **`Ctrl+K` / `⌘K` Command Palette** (Desktop & WebUI); choose progress bar style (*Thin-Line*, *Filled-Pill*, or *Classic*); customize **Layout Density** (*Compact*, *Comfortable*, *Spacious*); apply **Custom Accent** overrides; export/import portable JSON theme profiles; toggle Auto System Light/Dark pairing; toggle native macOS sidebar vibrancy or Windows 11 backdrop (*Mica*, *Mica Alt*, *Acrylic*, *Solid Canvas*); and recolor HiDPI SVG icons dynamically via `QVantaIconEngine`.

## Why qVanta Over Stock Enhanced Edition

| Area | qBittorrent Enhanced Edition (`v5.3.1.10`) | qVanta |
| :--- | :--- | :--- |
| **Torrent & Peer Engine** | `libtorrent` 2.x/1.2.x, auto-ban leechers, tracker auto-update, Lua plugins | Retains **100% of Enhanced Edition capabilities** and clean upstream sync |
| **Dark Mode & Theming** | External `.qbtheme` picker requiring full app restart | **Built-in `QVantaThemeEngine`** with instant zero-restart switching across **Desktop & WebUI**, 15 curated presets, Quick Toolbar Switcher, custom accents, Auto Light/Dark pairs, JSON profile export/import, and `.qbtheme` fallback |
| **Transfer List & Layout** | Traditional flat splitters and stock progress bars | **Floating rounded card layout**, **Compact / Comfortable / Spacious** density controls, interactive **Horizon Empty State**, custom `ProgressBarPainter` (*Thin-Line* / *Filled-Pill* / *Classic*), and **anti-aliased rounded-pill piece bars** |
| **Power-User & Telemetry** | Basic polyline graph, flat status bar, and classic WebUI styling | **`Ctrl+K` / `⌘K` Quick Command Palette** (Desktop & WebUI), **floating capsule StatusBar**, **anti-aliased monotone Bezier speed graph** with hover inspector, and **15-theme live WebUI switcher** |
| **Iconography** | Static bundled icon set | **Dynamic HiDPI SVG recoloring** (`QVantaIconEngine`) tuned to each theme's surface contrast |
| **Native OS Polish & Releases** | Legacy Qt window chrome | macOS unified transparent titlebar/toolbar, `NSVisualEffectView` sidebar vibrancy, live Dark Mode Dock icon + Apple Silicon `.dmg` & Homebrew Cask; Windows 11 immersive dark titlebar & Mica/Acrylic DWM backdrop; automated cross-platform Releases; Android `v0.2.0` FOSS track |

## Cross-Platform and macOS Focus

- **macOS (Apple Silicon & Intel):** Designed to feel right at home on modern macOS Sequoia & Tahoe — unified transparent titlebar/toolbar (`NSWindowStyleMaskFullSizeContentView`), live `NSVisualEffectView` sidebar vibrancy, automatic live Dark Mode Dock icon switching between **Horizon Light** & **Horizon Dark** (plus `AppIcon.icon` support), crisp monochrome menu bar templates, Retina HiDPI vector icons, Dock speed badge, Homebrew Cask (`ish4ra/tap/qvanta`), and signed Apple Silicon (`arm64`) `.dmg` packaging.
- **Windows:** Native 64-bit Qt 6 client with floating-card theming, multi-resolution RGBA `.ico`, native Windows 11 immersive dark titlebar, theme-matched caption/border colors, DWM backdrop integration (*Mica*, *Mica Alt*, *Acrylic*, *Solid Canvas*), NSIS installer, and portable `.zip` releases.
- **Linux:** Clean Qt 6 Fusion/Wayland/X11 styling, full hicolor icon set, and automated `x86_64` AppImage packaging.
- **Android & Android TV *(Next Release `v0.2.0`)*:** Unified Standalone `libtorrent` 2.x + Desktop WebUI Remote client built in Kotlin + Jetpack Compose with 15-theme parity and F-Droid / IzzyOnDroid / Obtainium distribution.

## Roadmap

- **Milestone 0 *(Completed)*:** Upstream sync to `qBittorrent Enhanced Edition v5.3.1.10` (`v5_3_x`) and finalized **Horizon** Light & Dark cross-platform icon suite.
- **Milestone 1 *(Completed)*:** Zero-restart `QVantaThemeEngine`, 15 built-in presets, custom Thin-Line & Filled-Pill `TransferListDelegate` progress painters, `QVantaIconEngine`, Auto System Light/Dark pairing, visual Theme Gallery dialog, and unit test suite.
- **Milestone 2 *(Completed)*:** Native modern macOS unified transparent titlebar/toolbar, `NSVisualEffectView` sidebar vibrancy, live Dark Mode Dock icon switching, and Apple Silicon `.dmg` packaging.
- **Milestone 3 *(Completed)*:** Windows 11 dark titlebar/backdrop integration, quick toolbar theme switcher, custom accent overrides, and layout density controls.
- **Milestone 4 *(Completed)*:** Upgraded anti-aliased Bezier speed graph with hover inspector, matching modern Horizon dark/light WebUI theme, Homebrew Cask tap, and automated cross-platform GitHub Releases (`.github/workflows/release_qvanta.yaml`).
- **Milestone 5 *(Completed)*:** `Ctrl+K` / `⌘K` Quick Command Palette (fuzzy search across themes, actions & active torrents), interactive Horizon Empty-State overlay, anti-aliased rounded-pill desktop `PiecesBar`, floating capsule `StatusBar`, Theme Profile JSON export/import, and complete `qVanta` UI branding polish.
- **Milestone 6 *(Completed)*:** WebUI 15-theme live switcher & `Ctrl+K` / `⌘K` Command Palette (with Vitest suite), native Desktop & WebUI Support/Donate integrations (GitHub Sponsors, Ko-fi, Patreon) + clean `.github/FUNDING.yml`, Android competitive architecture spec & F-Droid / IzzyOnDroid Fastlane metadata, and upgraded README visual showcase & FOSS store buttons.
- **Milestone 7 *(Next — `v0.2.0` Android)*:** Kotlin + Jetpack Compose Android & Android TV client (Standalone `libtorrent` 2.x with Android 15 POSIX disk I/O + built-in WebUI Remote + Enhanced peer filter + 15-theme parity) published to GitHub Releases APK, Obtainium, IzzyOnDroid, and F-Droid.

## Building from Source

Refer to [INSTALL](INSTALL) for complete dependency requirements (Qt 6.6+, `libtorrent` 2.0.10+ or 1.2.19+, Boost 1.76+, OpenSSL 3.0.2+, zlib, and CMake 3.16+).

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To build and run the internal test suite (including `testqvantathemeengine`):

```bash
cmake -B build -G Ninja -DTESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

To build and package a signed Apple Silicon (`arm64`) `.dmg` on macOS:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 -DGUI=ON
cmake --build build
dist/mac/package_dmg.sh --app build/qbittorrent.app
```

## Upstream Attribution, Brand Assets, and License

- **Upstream Projects:** Built on [qBittorrent](https://www.qbittorrent.org/) and [qBittorrent Enhanced Edition](https://github.com/c0re100/qBittorrent-Enhanced-Edition) with [Qt](https://www.qt.io/) and [libtorrent](https://libtorrent.org/).
- **GeoIP Database:** Peer country resolution uses the free [IP to Country Lite database](https://db-ip.com/db/download/ip-to-country-lite) by [DB-IP](https://db-ip.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Brand Assets:** ![Horizon](design/branding/horizon/png/light/qvanta-light-22.png) Canonical **Horizon** SVG masters, Light/Dark icons, and archived explorations live in [design/branding/BRANDING.md](design/branding/BRANDING.md).
- **License:** GNU General Public License v2.0 or later (with OpenSSL linking exception). See [COPYING](COPYING) for details.
