# qVanta Brand Identity — Finalized Concept 06 (Horizon)

This directory holds the canonical mathematical SVG masters, platform icon bundles, GitHub README hero banners, checksum manifest, and archived brand explorations for **qVanta**.

## Approved Primary Brand: `06 Horizon`

**Concept:** A geometric vessel divided by a precision teal horizon transfer bar, converging cleanly into a downward `V` apex — representing balanced download velocity, calm clarity, and modern desktop restraint.

![qVanta Horizon Light and Dark Preview](horizon/preview-light-dark.png)

### Verified Color Tokens

| Role | Horizon Light (Primary) | Horizon Dark (Dark Mode) |
| :--- | :--- | :--- |
| Squircle Surface | `#F9F7F2` to `#E7E2D8` | `#1B2220` to `#0C100F` |
| Upper Dome | `#22252A` to `#141619` | `#F9F7F2` to `#E2DED6` |
| Horizon Beam | `#1A6B62` to `#2FA396` | `#1F9D88` to `#34D399` |
| Lower V-Apex | `#525862` to `#3E434B` | `#94A3B8` to `#64748B` |
| Monochrome Tray / Menu Bar | `#232730` (Light / macOS template) | `#F8FAFC` (Dark) |

### Geometry Specification (`0 0 256 256` Canvas)

- Upper Dome: semicircular arch from `(60, 116)` to `(196, 116)` (`rx=68`, `ry=64`)
- Horizon Beam: rounded pill bar `x=60`, `y=125`, `width=136`, `height=12`, `rx=6`
- Lower V-Apex: converging chevron `(66, 147) → (190, 147) → (128, 205)` with smooth rounded tip

### Platform Packaging Targets

- **macOS:** `dist/mac/qbittorrent_mac.icns` (`Horizon Light`), `dist/mac/qVanta-Dark.icns` (`Horizon Dark`), and `dist/mac/AppIcon.icon/` (macOS Tahoe Icon Composer Light + Dark luminosity appearances).
- **Windows:** `src/icons/qbittorrent.ico` (7-frame PNG-packed RGBA `.ico`, `16 px` to `256 px`).
- **Linux:** `dist/unix/menuicons/scalable/apps/qbittorrent.svg` plus `16x16` through `192x192` apps and status PNGs.
- **Tray / Menu Bar / WebUI:** `src/icons/qbittorrent-tray.svg`, `src/icons/qbittorrent-tray-light.svg`, `src/icons/qbittorrent-tray-dark.svg`, and `src/webui/www/public/images/qbittorrent-tray.svg`.
- **GitHub README Banners:** `design/branding/github/readme-banner-dark.png` and `design/branding/github/readme-banner-light.png`.

### Regenerating Assets

```bash
python3 design/branding/build_assets.py
```

## Archived Brand Explorations

All earlier explorations are preserved in `design/archive/branding/` for future reference or alternate themes:

- `design/archive/branding/02-shard/` — Silver & Emerald Teal interlocking pieces (full Light + Dark SVG/PNG/`.icns`/`.ico` suite)
- `design/archive/branding/v2-minimalist/` — Minimalist exploration set (`01-swiss-mono.png` through `06-strata-wave.png`, including `02-bauhaus-light.png`, `05-aperture-q.png`, and `06-strata-wave.png`)
- `design/archive/branding/01-event-horizon/`, `03-meridian/`, `04-bitstream/`, `05-prism-fold/`, `07-dual-flux/`, `08-vanta-cut/` — Pure-SVG vector explorations
- `design/archive/branding/comparison.png` — Full Phase 0 eight-concept exploration board
