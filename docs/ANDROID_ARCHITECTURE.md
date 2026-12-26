# qVanta Android — Architecture & Competitive Blueprint

This document defines the architecture, technical differentiators, and FOSS distribution plan for **qVanta Android** (targeted for the upcoming `v0.2.0` release track).

## 1. Competitive Audit of Existing FOSS Android BitTorrent Clients

Before designing qVanta Android, we audited the leading open-source Android BitTorrent clients and native engine bindings on GitHub (verified December 2026):

| Client | License | Stars | UI / Stack | Engine Mode | Strengths | Key Gaps qVanta Solves |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| [LibreTorrent](https://github.com/proninyaroslav/libretorrent) (`v4.2`) | `GPL-3.0` | 4,243 | Java / XML Views (`minSdk 24`, `targetSdk 36`) | Standalone (`libtorrent4j`) | Mature `libtorrent` 2.x, BitTorrent v2, RSS, streaming, Android TV, F-Droid & IzzyOnDroid | Legacy Java/XML UI, no Jetpack Compose or live theme gallery, no Desktop WebUI Remote mode, no Enhanced Edition auto-ban peer rules |
| [qBitController](https://github.com/Bartuzen/qBitController) (`v2.3.1`) | `GPL-3.0` | 1,415 | Kotlin + Compose Multiplatform | Remote only (WebUI API v2) | Clean Material 3 Compose UI, F-Droid & IzzyOnDroid distribution | Cannot download or seed torrents standalone on the device |
| [PikaTorrent](https://github.com/G-Ray/pikatorrent) (`v0.15.0`) | `GPL-3.0` | 1,032 | Dart / Flutter + Transmission | Standalone + WebRTC remote | Modern cross-platform UI | Transmission engine lacks `libtorrent` 2.x / Enhanced peer filtering; background seeding stability issues on Android |
| [BiglyBT-Android](https://github.com/BiglySoftware/BiglyBT-Android) (`v1.3.3`) | `GPL-2.0` | 549 | Java | Standalone + Remote + TV | Dual standalone/remote & Android TV support | Last release in 2023; dated Java UI; Android 15 storage permission friction |

### Critical Native Engine Findings (`libtorrent4j`)

Auditing [`aldenml/libtorrent4j`](https://github.com/aldenml/libtorrent4j) (`v2.1.0-39`) surfaced a critical platform defect on modern Android:

- **Android 15+ MediaProvider FUSE `mmap` Crash (Issue #317):** Memory-mapped disk I/O (`mmap_disk_io`) triggers SIGABRT / fatal FUSE aborts on Android 15+ scoped storage mounts.
- **qVanta Mitigation:** qVanta Android MUST default to POSIX disk I/O (`posix_disk_io_constructor`) on Android 15+ (`API 35+`) and SAF-backed mounts, keeping downloads crash-free even under heavy multi-gigabyte sequential writes.

## 2. How qVanta Android Surpasses Existing FOSS Clients

qVanta Android is engineered to combine the engine maturity of LibreTorrent with the modern Compose polish of qBitController — while introducing desktop-grade qVanta features no existing Android client provides together:

1. **Unified Dual-Engine Workspace (Standalone + Remote):**
   - **Standalone Engine Mode:** Embedded `libtorrent` 2.x (via `libtorrent4j` / C++ NDK wrapper with POSIX disk I/O), full BitTorrent v1/v2 & hybrid torrent support, DHT/PEX/LSD, magnet links, sequential & first/last-piece prioritization, RSS auto-downloader, and creator tools.
   - **Native Desktop & Server Remote Mode:** Built-in qVanta / qBittorrent WebUI API v2 client with multi-server profiles, LAN auto-discovery, and instant switching between local device transfers and remote desktop/seedbox queues inside one app.
2. **Enhanced Edition Peer Intelligence on Mobile:**
   - Port qVanta's auto-ban leecher / bad-peer client filter rules (`Peer ID` and client-name heuristics) directly into the mobile session alert pipeline, plus customizable IP filter lists and tracker auto-update lists.
3. **Jetpack Compose + Material 3 + 15-Theme Horizon Engine:**
   - Full parity with qVanta Desktop's 15 curated themes (**Vanta Slate Dark/Light**, **Vanta OLED `#000000`**, **Vanta Noir**, **Catppuccin Mocha/Latte**, **Nord**, **Tokyo Night**, **Dracula**, **Gruvbox Dark/Light**, **Obsidian Pine**, **Warm Parchment**, **Tahoe**).
   - Zero-restart live switching, custom accent colors, Thin-Line & Filled-Pill progress indicators, anti-aliased Bezier speed graph, rounded-pill piece map, and **cross-device JSON theme profile import/export** compatible with qVanta Desktop (`QVantaThemeEngine`).
4. **Power-User UX & Network Safety:**
   - Quick Command Sheet (mobile equivalent of Desktop `Ctrl+K`) for instant fuzzy filtering across torrents, servers, actions, and themes.
   - True VPN / Interface Kill-Switch using Android `ConnectivityManager` (`TRANSPORT_VPN` / `TRANSPORT_WIFI` / metered-network guards) that automatically pauses active torrents the moment a VPN tunnel drops.
   - Battery-aware scheduling (`WorkManager` + foreground `dataSync` service with granular pause-on-low-battery, pause-on-thermal-throttle, and charging-only profiles).
5. **Sequential Media Streaming & Android TV / Google TV:**
   - Built-in local HTTP range server for sequential torrent playback, handing off directly to external FOSS players (VLC, mpv-android, Nova Video Player).
   - Dedicated Compose for TV D-pad navigation layout (`leanback` + TV banner) for living-room Android TV / Google TV devices.

## 3. Target Module & Build Architecture

```text
android/
├── app/                      # Jetpack Compose UI, Navigation, TV entry point, DI
├── core-engine/              # Standalone libtorrent 2.x service (POSIX disk I/O + Enhanced peer filter)
├── core-remote/              # qVanta / qBittorrent WebUI API v2 client (Ktor / OkHttp)
├── core-theme/               # 15 Horizon theme presets + Desktop JSON theme import/export
├── core-storage/             # Android SAF + FOSS All-Files storage adapter + stream HTTP server
└── fastlane/                 # Reproducible store metadata (repository root fastlane/metadata/android)
```

### Platform & SDK Targets

- **Language & UI:** Kotlin 2.x, Jetpack Compose, Material 3, Compose for TV, Coroutines & Flow.
- **SDK Levels:** `minSdk = 26` (Android 8.0+), `targetSdk = 36` (Android 16), `compileSdk = 36`.
- **ABI Splits:** `arm64-v8a` (primary modern phones & TV), `armeabi-v7a`, `x86_64`, plus a universal APK.
- **Zero Proprietary Blobs:** 100% FOSS Gradle dependencies — no Google Play Services, no Firebase, no proprietary analytics or crash SDKs.

## 4. FOSS Distribution Channels & Store Readiness

qVanta Android targets four open, user-respecting distribution channels from day one:

| Channel | Distribution Model | Status |
| :--- | :--- | :--- |
| **F-Droid** | Reproducible source-built APK from tagged Git commits; reads `fastlane/metadata/android/en-US/` directly | Fastlane metadata scaffolded in repository; submission queued after first Android `v0.2.0` tag |
| **IzzyOnDroid** | Fast reproducible APK mirror pulling directly from GitHub Releases + `fastlane/metadata/android/en-US/` | Fastlane metadata scaffolded in repository; submission queued after first signed APK release |
| **Obtainium** | Direct decentralized updates straight from `https://github.com/ish4ra/qVanta/releases` with ABI asset matching | Ready as soon as first `qVanta-*-android-*.apk` release asset is published |
| **GitHub Releases APK** | Direct signed `.apk` downloads with matching `.sha256` checksums and reproducible build metadata | Automated Gradle release workflow planned for Milestone 7 (`v0.2.0`) |

### Fastlane Metadata Layout (Active in Repository)

Standard F-Droid and IzzyOnDroid metadata lives at `fastlane/metadata/android/en-US/`:

- `title.txt` — App display title (`qVanta`)
- `short_description.txt` — Concise 80-character store summary
- `full_description.txt` — Complete FOSS feature overview
- `changelogs/1.txt` — Initial release notes template
- `images/icon.png` — 512×512 canonical Horizon Dark icon
- `images/featureGraphic.png` — 1024×500 Horizon store feature banner

## 5. Implementation Milestones (`v0.2.0` Track)

1. **Phase A (Core Engine & Storage):** Gradle multi-module scaffold, `libtorrent4j` wrapper with POSIX disk I/O default, foreground service notification, SAF + `MANAGE_EXTERNAL_STORAGE` FOSS storage flavor, Enhanced Edition leecher auto-ban rules.
2. **Phase B (Compose UI & 15-Theme Parity):** Transfer list with floating cards, Thin-Line / Filled-Pill progress bars, Bezier speed graph, piece map, 15 Horizon themes + Desktop JSON theme import/export, Quick Command Sheet.
3. **Phase C (Remote WebUI Mode & Android TV):** Full qVanta / qBittorrent WebUI v2 remote control, VPN/Wi-Fi kill-switch, sequential HTTP media streaming, Compose for TV layout.
4. **Phase D (Reproducible FOSS Releases):** Deterministic APK signing in GitHub Actions, SHA-256 verification, Obtainium config JSON, and F-Droid / IzzyOnDroid inclusion PRs.
