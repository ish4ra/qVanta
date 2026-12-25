# qVanta Brand Identity — Approved Concept 02 (Shard)

This directory holds the canonical mathematical SVG masters, platform icon bundles, checksum manifest, and archived brand explorations for **qVanta**.

## Approved Primary Brand: `02 Shard`

**Concept:** Three precision-cut interlocking geometric shards forming a unified circle — an abstract BitTorrent metaphor of distributed pieces snapping cleanly into a complete whole.

![qVanta Shard Light and Dark Preview](shard/preview-light-dark.png)

### Verified Color Tokens

| Role | Shard Light (Primary) | Shard Dark (Dark Mode) |
| :--- | :--- | :--- |
| Squircle Surface | `#F5F6F8` to `#DCDFE6` | `#1E222B` to `#0B0D12` |
| Primary Shard (Upper-Left) | `#232730` to `#111318` | `#F8FAFC` to `#CBD5E1` |
| Secondary Shard (Bottom) | `#9CA3AF` to `#6B7280` | `#566173` to `#374151` |
| Keystone Shard (Right, Offset) | `#2DD4BF` to `#0D9488` | `#34D399` to `#0D9488` |
| Monochrome Tray / Menu Bar | `#232730` (Light / macOS template) | `#F8FAFC` (Dark) |

### Geometry Specification (`0 0 256 256` Canvas)

- Center: `(124, 130)`, Radius: `67`
- Primary Shard: `154°` to `270°`, offset `3.6 px` along `212°`
- Secondary Shard: `38°` to `154°`, offset `3.6 px` along `96°`
- Keystone Shard: `270°` to `38°`, offset `11.5 px` along `334°`

### Platform Packaging Targets

- **macOS:** `dist/mac/qbittorrent_mac.icns` (`Shard Light`), `dist/mac/qVanta-Dark.icns` (`Shard Dark`), and `dist/mac/AppIcon.icon/` (macOS Tahoe Icon Composer Light + Dark appearances).
- **Windows:** `src/icons/qbittorrent.ico` (7-frame PNG-packed RGBA `.ico`, `16 px` to `256 px`).
- **Linux:** `dist/unix/menuicons/scalable/apps/qbittorrent.svg` plus `16x16` through `192x192` apps and status PNGs.
- **Tray / Menu Bar / WebUI:** `src/icons/qbittorrent-tray.svg`, `src/icons/qbittorrent-tray-light.svg`, `src/icons/qbittorrent-tray-dark.svg`, and `src/webui/www/public/images/qbittorrent-tray.svg`.

### Regenerating Assets

```bash
python3 design/branding/build_assets.py
```

## Archived Brand Explorations

Preserved in `design/archive/branding/` for potential future use or alternate themes:

- `design/archive/branding/05-prism-fold/` — OLED & Aurora Indigo faceted origami prism (`app-icon.svg`, `mark.svg`, `64/256/1024` PNGs)
- `design/archive/branding/06-horizon/` — Warm Parchment & Deep Pine editorial emblem (`app-icon.svg`, `mark.svg`, `64/256/1024` PNGs)
- `design/archive/branding/comparison.png` — Full Phase 0 eight-concept exploration board
