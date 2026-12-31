<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="design/branding/github/readme-banner-dark.png">
    <img alt="qVanta — Modern Cross-Platform BitTorrent Client" src="design/branding/github/readme-banner-light.png" width="840">
  </picture>
</p>

<p align="center">
  <b>A modern, dark-first cross-platform BitTorrent client for macOS, Windows, Linux, WebUI, and Android / Android TV.</b><br>
  Zero-restart 15-theme engine everywhere, floating-card UI, <code>Ctrl+K</code> / <code>⌘K</code> Command Palette, native desktop &amp; mobile polish, and full <code>libtorrent</code> 2.x power.<br>
  <sub>Free &amp; open source (<code>GPL-2.0-or-later</code>) · Desktop built on qBittorrent Enhanced Edition <code>v5.3.1.10</code> (Qt 6, <code>libtorrent</code> 2.x/1.2.x, Lua plugins) · Android built in Kotlin + Jetpack Compose + <code>libtorrent4j</code>.</sub>
</p>

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-macos-arm64.dmg"><img src="design/branding/github/btn-download-macos.svg" alt="Download for macOS" width="216"></a>&nbsp;&nbsp;<a href="#homebrew"><img src="design/branding/github/btn-install-homebrew.svg" alt="Install with Homebrew" width="216"></a><br>
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-windows-x64-setup.exe"><img src="design/branding/github/btn-download-windows.svg" alt="Download for Windows" width="216"></a>&nbsp;&nbsp;<a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-linux-x86_64.AppImage"><img src="design/branding/github/btn-download-linux.svg" alt="Download for Linux" width="216"></a><br>
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-arm64-v8a.apk"><img src="design/branding/github/btn-android-apk.svg" alt="Download for Android APK" width="216"></a>&nbsp;&nbsp;<a href="dist/android/qvanta-obtainium.json"><img src="design/branding/github/btn-android-obtainium.svg" alt="Get Updates on Obtainium" width="216"></a>
</p>

<p align="center">
  <sub>
    macOS Apple Silicon (<code>arm64</code>) · Windows 10/11 (<code>x64</code>
    <a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-windows-x64-portable.zip">portable .zip</a>) ·
    Linux (<code>x86_64</code> AppImage) ·
    Android (<a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-universal.apk">universal .apk</a> · <a href="#android-downloads">all ABIs &amp; FOSS stores</a>) ·
    <a href="https://github.com/ish4ra/qVanta/releases">all downloads &amp; SHA-256</a>
  </sub>
</p>

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases"><img src="https://img.shields.io/github/v/release/ish4ra/qVanta?include_prereleases&label=Pre-Release&color=1F766D&style=flat-square" alt="Latest Pre-Release"></a>
  <a href="https://github.com/c0re100/qBittorrent-Enhanced-Edition"><img src="https://img.shields.io/badge/Base-Enhanced%20v5.3.1.10-22252A?style=flat-square" alt="Base Enhanced Edition v5.3.1.10"></a>
  <a href="https://www.qt.io/"><img src="https://img.shields.io/badge/Qt-6.10%2B-41CD52?style=flat-square&logo=qt&logoColor=white" alt="Qt 6.10+"></a>
  <a href="#android-downloads"><img src="https://img.shields.io/badge/Android-Compose%20%2B%20libtorrent4j-3DDC84?style=flat-square&logo=android&logoColor=white" alt="Android Compose + libtorrent4j"></a>
  <a href="#built-in-live-theme-engine"><img src="https://img.shields.io/badge/Live%20Themes-15%20Presets-2FA396?style=flat-square" alt="15 Live Themes"></a>
  <a href="#support-qvanta"><img src="https://img.shields.io/badge/Support-Sponsor%20qVanta-EA4AAA?style=flat-square&logo=githubsponsors&logoColor=white" alt="Support qVanta"></a>
  <a href="COPYING"><img src="https://img.shields.io/badge/License-GPL--2.0--or--later-464B53?style=flat-square" alt="GPL-2.0-or-later"></a>
</p>

> [!NOTE]
> **Public Pre-Release (`v0.2.0-beta.3`):** Milestones 0 through 7 are complete on `main` — shipping **macOS Apple Silicon (`.dmg` & Homebrew Cask)**, **Windows `x64` (Installer & Portable `.zip`)**, **Linux `x86_64` (`.AppImage`)**, **15-Theme Live WebUI with `Ctrl+K` Command Palette**, and the first **qVanta Android & Android TV (`arm64-v8a`, `armeabi-v7a`, `x86_64`, `universal`) `.apk`** releases combining standalone `libtorrent` 2.x + Desktop WebUI Remote mode in one 100% FOSS app.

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

Install the latest verified Apple Silicon (`arm64`) `.dmg` via [`ish4ra/homebrew-tap`](https://github.com/ish4ra/homebrew-tap):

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
brew update
brew upgrade --cask ish4ra/tap/qvanta
xattr -cr /Applications/qVanta.app
brew uninstall --cask qvanta         # keep settings
brew uninstall --cask --zap qvanta   # remove app and local preferences
```

### macOS — Direct Download (Apple Silicon `arm64`)

1. Download **[`qVanta-0.2.0-beta.3-macos-arm64.dmg`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-macos-arm64.dmg)** (macOS 13 Ventura / 14 Sonoma / 15 Sequoia / 26 Tahoe+).
2. Open the `.dmg` and drag **qVanta.app** into `/Applications`.
3. Because qVanta is distributed free with ad-hoc signing (without a paid Apple Developer ID notarization certificate), clear the Gatekeeper quarantine attribute once before first launch:

   ```sh
   xattr -cr /Applications/qVanta.app
   ```

### Windows (`x64`)

- **Standard Installer:** Download and run **[`qVanta-0.2.0-beta.3-windows-x64-setup.exe`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-windows-x64-setup.exe)**.
- **Portable Bundle:** Download and extract **[`qVanta-0.2.0-beta.3-windows-x64-portable.zip`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-windows-x64-portable.zip)** — run `qbittorrent.exe` directly with zero installation.

### Linux (`x86_64` AppImage)

Download **[`qVanta-0.2.0-beta.3-linux-x86_64.AppImage`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-linux-x86_64.AppImage)**, mark it executable, and run:

```sh
chmod +x qVanta-0.2.0-beta.3-linux-x86_64.AppImage
./qVanta-0.2.0-beta.3-linux-x86_64.AppImage
```

Every release includes per-artifact `.sha256` files and a combined [`SHA256SUMS.txt`](https://github.com/ish4ra/qVanta/releases) for integrity verification.

### Additional Desktop FOSS Package Managers (Manifests Ready)

Flatpak/AppStream manifests live in [`dist/flatpak/io.github.ish4ra.qVanta.yml`](dist/flatpak/io.github.ish4ra.qVanta.yml) and [`dist/unix/io.github.ish4ra.qVanta.metainfo.xml`](dist/unix/io.github.ish4ra.qVanta.metainfo.xml); WinGet manifest generation lives in [`dist/windows/generate_winget_manifest.py`](dist/windows/generate_winget_manifest.py).

<p align="center">
  <a href="dist/flatpak/io.github.ish4ra.qVanta.yml"><img src="design/branding/github/btn-desktop-flathub.svg" alt="Flathub — Linux Flatpak Manifest" width="212"></a>&nbsp;&nbsp;<a href="dist/windows/generate_winget_manifest.py"><img src="design/branding/github/btn-desktop-winget.svg" alt="WinGet — Windows Package Manifest" width="212"></a>
</p>

---

## Android & Android TV (`v0.2.0-beta.3` — 100% FOSS)

<a id="android-downloads"></a>

<p align="center">
  <img src="fastlane/metadata/android/en-US/images/featureGraphic.png" alt="qVanta Android — Standalone libtorrent 2.x & Desktop WebUI Remote" width="760">
</p>

**qVanta Android** is built in **Kotlin + Jetpack Compose (Material 3)** with zero Google Play Services, zero ads, and zero trackers — uniting a full **Standalone `libtorrent` 2.x** engine (`libtorrent4j`, Android 15+ POSIX disk I/O crash protection, Enhanced Edition leecher auto-ban via `ip_filter`, VPN-Only Kill-Switch, local HTTP Range sequential media streaming, and Leanback Android TV / Google TV support) **and** a native **qVanta Desktop / qBittorrent WebUI API v2 Remote Mode** inside one unified app.

<p align="center">
  <a href="https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-arm64-v8a.apk"><img src="design/branding/github/btn-android-apk.svg" alt="Download Android APK (arm64-v8a)" width="212"></a>&nbsp;&nbsp;<a href="dist/android/qvanta-obtainium.json"><img src="design/branding/github/btn-android-obtainium.svg" alt="Get Updates via Obtainium" width="212"></a><br>
  <a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-fdroid.svg" alt="F-Droid — Fastlane Metadata Ready" width="212"></a>&nbsp;&nbsp;<a href="docs/ANDROID_ARCHITECTURE.md#4-foss-distribution-channels--store-readiness"><img src="design/branding/github/btn-android-izzyondroid.svg" alt="IzzyOnDroid — Fastlane Metadata Ready" width="212"></a>
</p>

- **Direct APK Downloads (`v0.2.0-beta.3`):**
  - **[`qVanta-0.2.0-beta.3-android-arm64-v8a.apk`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-arm64-v8a.apk)** *(recommended for modern Android phones & Google TV / Android TV)*
  - **[`qVanta-0.2.0-beta.3-android-universal.apk`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-universal.apk)** *(all ABIs)* · **[`armeabi-v7a`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-armeabi-v7a.apk)** · **[`x86_64`](https://github.com/ish4ra/qVanta/releases/download/v0.2.0-beta.3/qVanta-0.2.0-beta.3-android-x86_64.apk)**
- **Obtainium Auto-Updates:** Import [`dist/android/qvanta-obtainium.json`](dist/android/qvanta-obtainium.json) in Obtainium to receive automatic architecture-matched updates straight from GitHub Releases.
- **F-Droid & IzzyOnDroid:** Complete Fastlane store metadata (`title`, `short_description`, `full_description`, `changelogs`, `icon.png`, `featureGraphic.png`) is live in [`fastlane/metadata/android/en-US/`](fastlane/metadata/android/en-US/) and full competitive architecture notes are documented in [`docs/ANDROID_ARCHITECTURE.md`](docs/ANDROID_ARCHITECTURE.md).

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

Switch between **15 built-in themes** instantaneously without restarting the client — across **Qt 6 Desktop**, the **embedded WebUI**, and **qVanta Android** — pair automatic System Light/Dark presets, export/import cross-device JSON theme profiles, or load any existing `.qbtheme` / `config.json` theme pack with full backward compatibility.

![qVanta Built-in Live Theme Engine Showcase](design/branding/github/theme-showcase.png)

### Included Theme Collection

- **Signature Reference Pairs (4):** **Vanta Slate Dark & Light** (*minimal Thin-Line progress indicators, neutral charcoal & warm alabaster floating cards, teal piece maps*) and **Obsidian Pine Dark & Warm Parchment Light** (*soft-tinted Filled-Pill progress bars, deep pine & warm stone surfaces*).
- **Vanta & Native Presets (4):** **Vanta OLED** (`#000000` true black), **Vanta Noir** (stealth monochrome `#0C0D10`), and **macOS Tahoe Dark & Light**.
- **Community Classics (7):** **Catppuccin Mocha & Latte**, **Nord**, **Tokyo Night**, **Dracula**, and **Gruvbox Dark & Light**.
- **Independent UI Controls:** Switch themes instantaneously via the **Quick Toolbar Theme Switcher**, **Theme Gallery**, or **`Ctrl+K` / `⌘K` Command Palette** (Desktop, WebUI & Android); choose progress bar style (*Thin-Line*, *Filled-Pill*, or *Classic*); customize **Layout Density** (*Compact*, *Comfortable*, *Spacious*); apply **Custom Accent** overrides; export/import portable JSON theme profiles between Desktop and Android; toggle Auto System Light/Dark pairing; toggle native macOS sidebar vibrancy or Windows 11 backdrop (*Mica*, *Mica Alt*, *Acrylic*, *Solid Canvas*); and recolor HiDPI SVG icons dynamically via `QVantaIconEngine`.

## Why qVanta Over Stock Enhanced Edition

| Area | qBittorrent Enhanced Edition (`v5.3.1.10`) | qVanta |
| :--- | :--- | :--- |
| **Torrent & Peer Engine** | `libtorrent` 2.x/1.2.x, auto-ban leechers, tracker auto-update, Lua plugins | Retains **100% of Enhanced Edition capabilities** on Desktop and brings **Enhanced leecher auto-ban + `libtorrent` 2.x** to Android |
| **Dark Mode & Theming** | External `.qbtheme` picker requiring full app restart | **Built-in `QVantaThemeEngine`** with instant zero-restart switching across **Desktop, WebUI & Android**, 15 curated presets, Quick Toolbar Switcher, custom accents, Auto Light/Dark pairs, cross-device JSON profile export/import, and `.qbtheme` fallback |
| **Transfer List & Layout** | Traditional flat splitters and stock progress bars | **Floating rounded card layout**, **Compact / Comfortable / Spacious** density controls, interactive **Horizon Empty State**, custom `ProgressBarPainter` (*Thin-Line* / *Filled-Pill* / *Classic*), and **anti-aliased rounded-pill piece bars** |
| **Power-User & Telemetry** | Basic polyline graph, flat status bar, and classic WebUI styling | **`Ctrl+K` / `⌘K` Quick Command Palette** (Desktop, WebUI & Android), **floating capsule StatusBar**, **anti-aliased monotone Bezier speed graph** with hover inspector, and **15-theme live WebUI switcher** |
| **Mobile & Living Room** | Desktop / headless server only | **Native Kotlin + Jetpack Compose Android & Android TV app** uniting Standalone `libtorrent` 2.x + Desktop WebUI Remote + VPN Kill-Switch + sequential media streaming |
| **Native OS Polish & Releases** | Legacy Qt window chrome | macOS unified transparent titlebar/toolbar, `NSVisualEffectView` sidebar vibrancy, live Dark Mode Dock icon + Apple Silicon `.dmg` & Homebrew Cask; Windows 11 immersive dark titlebar & Mica/Acrylic DWM backdrop; automated cross-platform Desktop + Android Releases |

## Cross-Platform Coverage

- **macOS (Apple Silicon & Intel):** Designed for modern macOS Sequoia & Tahoe — unified transparent titlebar/toolbar (`NSWindowStyleMaskFullSizeContentView`), live `NSVisualEffectView` sidebar vibrancy, automatic live Dark Mode Dock icon switching between **Horizon Light** & **Horizon Dark** (plus `AppIcon.icon` support), crisp monochrome menu bar templates, Retina HiDPI vector icons, Dock speed badge, Homebrew Cask (`ish4ra/tap/qvanta`), and signed Apple Silicon (`arm64`) `.dmg` packaging.
- **Windows:** Native 64-bit Qt 6 client with floating-card theming, multi-resolution RGBA `.ico`, native Windows 11 immersive dark titlebar, theme-matched caption/border colors, DWM backdrop integration (*Mica*, *Mica Alt*, *Acrylic*, *Solid Canvas*), NSIS installer, portable `.zip`, and WinGet manifest tooling.
- **Linux:** Clean Qt 6 Fusion/Wayland/X11 styling, full hicolor icon set, automated `x86_64` AppImage packaging, and Flathub / AppStream manifests.
- **Android & Android TV:** Native Kotlin + Jetpack Compose app (`android/`) combining standalone `libtorrent4j` 2.x (with Android 15+ POSIX disk I/O), Enhanced Edition peer auto-ban, built-in qVanta Desktop WebUI API v2 remote control, VPN-Only Kill-Switch, local HTTP Range sequential media streaming, 15 Horizon themes, and Leanback TV support.

## Roadmap

- **Milestone 0 *(Completed)*:** Upstream sync to `qBittorrent Enhanced Edition v5.3.1.10` (`v5_3_x`) and finalized **Horizon** Light & Dark cross-platform icon suite.
- **Milestone 1 *(Completed)*:** Zero-restart `QVantaThemeEngine`, 15 built-in presets, custom Thin-Line & Filled-Pill `TransferListDelegate` progress painters, `QVantaIconEngine`, Auto System Light/Dark pairing, visual Theme Gallery dialog, and unit test suite.
- **Milestone 2 *(Completed)*:** Native modern macOS unified transparent titlebar/toolbar, `NSVisualEffectView` sidebar vibrancy, live Dark Mode Dock icon switching, and Apple Silicon `.dmg` packaging.
- **Milestone 3 *(Completed)*:** Windows 11 dark titlebar/backdrop integration, quick toolbar theme switcher, custom accent overrides, and layout density controls.
- **Milestone 4 *(Completed)*:** Upgraded anti-aliased Bezier speed graph with hover inspector, matching modern Horizon dark/light WebUI theme, Homebrew Cask tap, and automated cross-platform GitHub Releases (`.github/workflows/release_qvanta.yaml`).
- **Milestone 5 *(Completed)*:** `Ctrl+K` / `⌘K` Quick Command Palette (fuzzy search across themes, actions & active torrents), interactive Horizon Empty-State overlay, anti-aliased rounded-pill desktop `PiecesBar`, floating capsule `StatusBar`, Theme Profile JSON export/import, and complete `qVanta` UI branding polish.
- **Milestone 6 *(Completed)*:** WebUI 15-theme live switcher & `Ctrl+K` / `⌘K` Command Palette (with Vitest suite), native Desktop & WebUI Support/Donate integrations (GitHub Sponsors, Ko-fi, Patreon) + clean `.github/FUNDING.yml`, Android competitive architecture spec & F-Droid / IzzyOnDroid Fastlane metadata, and upgraded README visual showcase & FOSS store buttons.
- **Milestone 7 *(Completed)*:** Full Kotlin + Jetpack Compose **qVanta Android & Android TV** client (`android/`) uniting Standalone `libtorrent4j` 2.x (Android 15+ POSIX disk I/O + Enhanced Edition leecher auto-ban + VPN Kill-Switch + sequential HTTP streaming) and built-in Desktop WebUI API v2 Remote mode with 15-theme JSON parity, unit test suite, Android CI, Obtainium / Flatpak / WinGet manifests, and automated split-ABI APK releases.

## Building from Source

### Desktop (macOS / Windows / Linux)

Refer to [INSTALL](INSTALL) for complete dependency requirements (Qt 6.6+, `libtorrent` 2.0.10+ or 1.2.19+, Boost 1.76+, OpenSSL 3.0.2+, zlib, and CMake 3.16+).

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To build and run the internal Desktop test suite (including `testqvantathemeengine`):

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

### Android & Android TV

Requires JDK 21 and Android SDK 36 (`minSdk 26`, `targetSdk 36`):

```bash
cd android
./gradlew testDebugUnitTest lintDebug assembleRelease -PqvantaAbiSplits=true
```

## Upstream Attribution, Brand Assets, and License

- **Upstream Projects:** Built on [qBittorrent](https://www.qbittorrent.org/) and [qBittorrent Enhanced Edition](https://github.com/c0re100/qBittorrent-Enhanced-Edition) with [Qt](https://www.qt.io/), [libtorrent](https://libtorrent.org/), and [libtorrent4j](https://github.com/aldenml/libtorrent4j).
- **GeoIP Database:** Peer country resolution uses the free [IP to Country Lite database](https://db-ip.com/db/download/ip-to-country-lite) by [DB-IP](https://db-ip.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Brand Assets:** ![Horizon](design/branding/horizon/png/light/qvanta-light-22.png) Canonical **Horizon** SVG masters, Light/Dark icons, and archived explorations live in [design/branding/BRANDING.md](design/branding/BRANDING.md).
- **License:** GNU General Public License v2.0 or later (with OpenSSL linking exception). See [COPYING](COPYING) for details.
