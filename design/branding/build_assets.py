#!/usr/bin/env python3
"""
qVanta Brand Asset Generator
----------------------------
Generates 100% mathematical SVG master files, multi-resolution PNGs,
macOS .icns bundles (Light + Dark), Windows .ico bundles (Light + Dark),
Linux hicolor icons, macOS Tahoe AppIcon.icon assets, archived concepts
(05 Prism Fold & 06 Horizon), and SHA-256 MANIFEST.json.
"""
import hashlib
import json
import math
import os
import shutil
import struct
import subprocess
from pathlib import Path
from PIL import Image

REPO_ROOT = Path(__file__).resolve().parents[2]
BRAND_DIR = REPO_ROOT / "design" / "branding"
SHARD_DIR = BRAND_DIR / "shard"
ARCHIVE_DIR = REPO_ROOT / "design" / "archive" / "branding"
_art_env = os.environ.get("QVANTA_ART_DIR", "")
ART_DIR = Path(_art_env) if _art_env else None

# Apple macOS continuous squircle in 0..256 viewBox (matches macOS icon safe padding ~10%)
# Note: macOS app icons use ~824/1024 (~80.5%) squircle inside 1024 canvas for visual alignment with native Dock icons.
# On 256 grid: 206x206 squircle centered -> margin 25..231!
# Wait: for full-bleed square/Linux/Windows icons we use tight margin 12..244 (232x232),
# and for macOS .icns we use proper Apple HIG Dock safe-area margin (25..231, 80.5% width) so qVanta matches Finder/Safari size in the Dock!
SQUIRCLE_FULL = (
    "M 68,12 L 188,12 "
    "C 228,12 244,28 244,68 "
    "L 244,188 "
    "C 244,228 228,244 188,244 "
    "L 68,244 "
    "C 28,244 12,228 12,188 "
    "L 12,68 "
    "C 12,28 28,12 68,12 Z"
)

SQUIRCLE_MACOS = (
    "M 76,24 L 180,24 "
    "C 216,24 232,40 232,76 "
    "L 232,180 "
    "C 232,216 216,232 180,232 "
    "L 76,232 "
    "C 40,232 24,216 24,180 "
    "L 24,76 "
    "C 24,40 40,24 76,24 Z"
)


def pt(cx: float, cy: float, r: float, deg: float) -> tuple[float, float]:
    rad = math.radians(deg)
    return (cx + r * math.cos(rad), cy + r * math.sin(rad))


def offset_along(deg: float, dist: float) -> tuple[float, float]:
    rad = math.radians(deg)
    return (dist * math.cos(rad), dist * math.sin(rad))


def pie_wedge(cx: float, cy: float, r: float, a_start: float, a_end: float, gap_offset=(0.0, 0.0)) -> str:
    dx, dy = gap_offset
    x1, y1 = pt(cx, cy, r, a_start)
    x2, y2 = pt(cx, cy, r, a_end)
    sweep = (a_end - a_start) % 360
    large = 1 if sweep > 180 else 0
    return (
        f"M {cx+dx:.2f},{cy+dy:.2f} "
        f"L {x1+dx:.2f},{y1+dy:.2f} "
        f"A {r:.2f},{r:.2f} 0 {large},1 {x2+dx:.2f},{y2+dy:.2f} Z"
    )


def shard_paths(scale: float = 1.0, cx: float = 124.0, cy: float = 130.0) -> tuple[str, str, str]:
    r = 67.0 * scale
    sh_a = pie_wedge(cx, cy, r, 154, 270, offset_along(212, 3.6 * scale))
    sh_b = pie_wedge(cx, cy, r, 38, 154, offset_along(96, 3.6 * scale))
    sh_c = pie_wedge(cx, cy, r, 270, 38, offset_along(334, 11.5 * scale))
    return sh_a, sh_b, sh_c


def svg_shard_app_icon(mode: str = "light", macos_hig_pad: bool = False) -> str:
    scale = 0.89 if macos_hig_pad else 1.0
    cx = 124.5 if macos_hig_pad else 124.0
    cy = 130.0
    sh_a, sh_b, sh_c = shard_paths(scale=scale, cx=cx, cy=cy)
    sq = SQUIRCLE_MACOS if macos_hig_pad else SQUIRCLE_FULL

    shadow_def = ""
    shadow_use = ""
    if macos_hig_pad:
        shadow_def = """
    <filter id="dockShadow" x="-15%" y="-12%" width="130%" height="134%">
      <feDropShadow dx="0" dy="6" stdDeviation="6" flood-color="#000000" flood-opacity="0.28"/>
    </filter>"""
        shadow_use = ' filter="url(#dockShadow)"'

    if mode == "light":
        bg_top, bg_bot = "#F5F6F8", "#DCDFE6"
        rim_stroke = "rgba(255,255,255,0.88)"
        outer_hairline = "rgba(17,19,24,0.08)"
        a0, a1 = "#232730", "#111318"
        b0, b1 = "#9CA3AF", "#6B7280"
        c0, c1 = "#2DD4BF", "#0D9488"
    else:  # dark
        bg_top, bg_bot = "#1E222B", "#0B0D12"
        rim_stroke = "rgba(255,255,255,0.12)"
        outer_hairline = "rgba(0,0,0,0.45)"
        a0, a1 = "#F8FAFC", "#CBD5E1"
        b0, b1 = "#566173", "#374151"
        c0, c1 = "#34D399", "#0D9488"

    gid = f"{mode}_{'mac' if macos_hig_pad else 'std'}"
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="bg_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="{bg_top}"/>
      <stop offset="100%" stop-color="{bg_bot}"/>
    </linearGradient>
    <linearGradient id="shardA_{gid}" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="{a0}"/>
      <stop offset="100%" stop-color="{a1}"/>
    </linearGradient>
    <linearGradient id="shardB_{gid}" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="{b0}"/>
      <stop offset="100%" stop-color="{b1}"/>
    </linearGradient>
    <linearGradient id="shardC_{gid}" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="{c0}"/>
      <stop offset="100%" stop-color="{c1}"/>
    </linearGradient>{shadow_def}
  </defs>
  <g{shadow_use}>
    <path d="{sq}" fill="url(#bg_{gid})"/>
    <path d="{sq}" fill="none" stroke="{outer_hairline}" stroke-width="1.5"/>
    <path d="{sq}" fill="none" stroke="{rim_stroke}" stroke-width="1.5" transform="translate(128,128) scale(0.992) translate(-128,-128)"/>
  </g>
  <g>
    <path d="{sh_a}" fill="url(#shardA_{gid})"/>
    <path d="{sh_b}" fill="url(#shardB_{gid})"/>
    <path d="{sh_c}" fill="url(#shardC_{gid})"/>
  </g>
</svg>
"""


def svg_shard_bare_mark(variant: str = "light") -> str:
    # Tightly framed bare emblem in 0..256 viewBox (centered cleanly with generous breathing room)
    sh_a, sh_b, sh_c = shard_paths(scale=1.35, cx=122.0, cy=131.0)
    if variant == "light":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="bmA_light" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#232730"/>
      <stop offset="100%" stop-color="#111318"/>
    </linearGradient>
    <linearGradient id="bmB_light" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#9CA3AF"/>
      <stop offset="100%" stop-color="#6B7280"/>
    </linearGradient>
    <linearGradient id="bmC_light" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#2DD4BF"/>
      <stop offset="100%" stop-color="#0D9488"/>
    </linearGradient>
  </defs>
  <path d="{sh_a}" fill="url(#bmA_light)"/>
  <path d="{sh_b}" fill="url(#bmB_light)"/>
  <path d="{sh_c}" fill="url(#bmC_light)"/>
</svg>
"""
    elif variant == "dark":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="bmA_dark" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#F8FAFC"/>
      <stop offset="100%" stop-color="#CBD5E1"/>
    </linearGradient>
    <linearGradient id="bmB_dark" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#566173"/>
      <stop offset="100%" stop-color="#374151"/>
    </linearGradient>
    <linearGradient id="bmC_dark" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#34D399"/>
      <stop offset="100%" stop-color="#0D9488"/>
    </linearGradient>
  </defs>
  <path d="{sh_a}" fill="url(#bmA_dark)"/>
  <path d="{sh_b}" fill="url(#bmB_dark)"/>
  <path d="{sh_c}" fill="url(#bmC_dark)"/>
</svg>
"""
    elif variant == "tray_color":
        # High-contrast small-size color tray icon (32x32 viewBox mapped cleanly)
        sh_a, sh_b, sh_c = shard_paths(scale=1.42, cx=121.0, cy=131.0)
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="tcA" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#232730"/>
      <stop offset="100%" stop-color="#111318"/>
    </linearGradient>
    <linearGradient id="tcB" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#9CA3AF"/>
      <stop offset="100%" stop-color="#6B7280"/>
    </linearGradient>
    <linearGradient id="tcC" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#2DD4BF"/>
      <stop offset="100%" stop-color="#0D9488"/>
    </linearGradient>
  </defs>
  <path d="{sh_a}" fill="url(#tcA)"/>
  <path d="{sh_b}" fill="url(#tcB)"/>
  <path d="{sh_c}" fill="url(#tcC)"/>
</svg>
"""
    elif variant == "tray_mono_light":
        # Dark ink monochrome icon for Light mode trays AND macOS template image
        # Slightly wider gaps so it stays razor-sharp at 16x16 / 18x18 menu bar!
        r = 92.0
        cx, cy = 120.0, 131.0
        a = pie_wedge(cx, cy, r, 154, 270, offset_along(212, 6.5))
        b = pie_wedge(cx, cy, r, 38, 154, offset_along(96, 6.5))
        c = pie_wedge(cx, cy, r, 270, 38, offset_along(334, 18.0))
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
  <path d="{a}" fill="#232730"/>
  <path d="{b}" fill="#232730" fill-opacity="0.58"/>
  <path d="{c}" fill="#232730"/>
</svg>
"""
    else:  # tray_mono_dark (white ink for Dark mode trays)
        r = 92.0
        cx, cy = 120.0, 131.0
        a = pie_wedge(cx, cy, r, 154, 270, offset_along(212, 6.5))
        b = pie_wedge(cx, cy, r, 38, 154, offset_along(96, 6.5))
        c = pie_wedge(cx, cy, r, 270, 38, offset_along(334, 18.0))
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
  <path d="{a}" fill="#F8FAFC"/>
  <path d="{b}" fill="#F8FAFC" fill-opacity="0.58"/>
  <path d="{c}" fill="#F8FAFC"/>
</svg>
"""


def svg_prism_fold(mode: str = "icon") -> str:
    defs = """
    <linearGradient id="bg" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#10111A"/>
      <stop offset="100%" stop-color="#06070A"/>
    </linearGradient>
    <linearGradient id="pf_left" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#F1F5FF"/>
      <stop offset="100%" stop-color="#A5B4FC"/>
    </linearGradient>
    <linearGradient id="pf_top" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#4338CA"/>
      <stop offset="100%" stop-color="#6366F1"/>
    </linearGradient>
    <linearGradient id="pf_right" x1="0%" y1="100%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#0D9488"/>
      <stop offset="100%" stop-color="#2DD4BF"/>
    </linearGradient>"""
    mark = """
    <polygon points="86,66 170,66 196,104 60,104" fill="url(#pf_top)"/>
    <polygon points="86,66 112,104 60,104" fill="#818CF8"/>
    <polygon points="60,104 96,104 146,196 110,196" fill="url(#pf_left)"/>
    <polygon points="160,104 196,104 146,196 110,196" fill="url(#pf_right)"/>
    <polygon points="128,162 146,196 110,196" fill="#0B1120" opacity="0.22"/>"""
    if mode == "icon":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 256 256">
  <defs>{defs}
  </defs>
  <path d="{SQUIRCLE_FULL}" fill="url(#bg)"/>
  <path d="{SQUIRCLE_FULL}" fill="none" stroke="rgba(165,180,252,0.12)" stroke-width="2"/>
  {mark}
</svg>
"""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="44 44 168 168">
  <defs>{defs}
  </defs>
  {mark}
</svg>
"""


def svg_horizon(mode: str = "icon") -> str:
    defs = """
    <linearGradient id="bg" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#F9F7F2"/>
      <stop offset="100%" stop-color="#E7E2D8"/>
    </linearGradient>
    <linearGradient id="hz_pine" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#1A6B62"/>
      <stop offset="100%" stop-color="#2FA396"/>
    </linearGradient>"""
    mark = """
    <path d="M 60,116 A 68,64 0 0,1 196,116 Z" fill="#181A1B"/>
    <rect x="60" y="125" width="136" height="12" rx="6" fill="url(#hz_pine)"/>
    <path d="M 66,147 L 190,147 L 134,202 C 131,205 125,205 122,202 Z" fill="#464B53"/>"""
    if mode == "icon":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 256 256">
  <defs>{defs}
  </defs>
  <path d="{SQUIRCLE_FULL}" fill="url(#bg)"/>
  <path d="{SQUIRCLE_FULL}" fill="none" stroke="rgba(255,255,255,0.88)" stroke-width="2"/>
  {mark}
</svg>
"""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="44 44 168 168">
  <defs>{defs}
  </defs>
  {mark}
</svg>
"""


def render_svg_to_png(svg_path: Path, png_path: Path, size: int) -> None:
    png_path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(png_path), str(svg_path)],
        check=True,
    )


def build_icns(png_by_size: dict[int, Path], out_icns: Path) -> None:
    """Pack a modern spec-compliant macOS .icns file with PNG icon chunks (macOS 10.7 -> macOS 26 Tahoe)."""
    # Mapping of ICNS OSType chunks to exact pixel dimensions
    chunk_map = [
        (b"icp4", 16),
        (b"icp5", 32),
        (b"icp6", 64),
        (b"ic07", 128),
        (b"ic08", 256),
        (b"ic09", 512),
        (b"ic10", 1024),
        (b"ic11", 32),    # 16@2x
        (b"ic12", 64),    # 32@2x
        (b"ic13", 256),   # 128@2x
        (b"ic14", 512),   # 256@2x
    ]
    chunks = []
    for ostype, px in chunk_map:
        data = png_by_size[px].read_bytes()
        chunks.append(ostype + struct.pack(">I", 8 + len(data)) + data)
    body = b"".join(chunks)
    total_len = 8 + len(body)
    out_icns.parent.mkdir(parents=True, exist_ok=True)
    out_icns.write_bytes(b"icns" + struct.pack(">I", total_len) + body)


def build_ico(png_by_size: dict[int, Path], out_ico: Path) -> None:
    """Pack a crisp multi-resolution Windows .ico with PNG-compressed RGBA frames."""
    sizes = [16, 24, 32, 48, 64, 128, 256]
    entries = []
    blobs = []
    offset = 6 + 16 * len(sizes)
    for sz in sizes:
        data = png_by_size[sz].read_bytes()
        w_byte = 0 if sz == 256 else sz
        h_byte = 0 if sz == 256 else sz
        # ICONDIRENTRY: width, height, colorCount, reserved, planes, bitCount, bytesInRes, imageOffset
        entries.append(struct.pack("<BBBBHHII", w_byte, h_byte, 0, 0, 1, 32, len(data), offset))
        blobs.append(data)
        offset += len(data)
    header = struct.pack("<HHH", 0, 1, len(sizes))
    out_ico.parent.mkdir(parents=True, exist_ok=True)
    out_ico.write_bytes(header + b"".join(entries) + b"".join(blobs))


def build_showcase_png(light_svg: str, dark_svg: str, bare_light: str, bare_dark: str, mono_light: str, mono_dark: str) -> None:
    """Render a studio Light + Dark final showcase image for owner review."""
    html = f"""<!DOCTYPE html>
<html><head><meta charset="UTF-8"><style>
  * {{ box-sizing: border-box; margin: 0; padding: 0; }}
  body {{
    width: 1920px; height: 1120px; background: #F1F2F4;
    font-family: 'Liberation Sans', 'DejaVu Sans', sans-serif; color: #111318;
    padding: 46px 56px; display: flex; flex-direction: column; justify-content: space-between;
  }}
  header {{ display: flex; justify-content: space-between; align-items: flex-end; }}
  h1 {{ font-size: 34px; font-weight: 700; letter-spacing: -0.025em; }}
  .sub {{ font-size: 15px; color: #64748B; margin-top: 6px; }}
  .badge {{ background: #E6F7F5; color: #0F766E; border: 1px solid #99F6E4; padding: 6px 14px; border-radius: 999px; font-size: 13px; font-weight: 700; }}
  .cols {{ display: grid; grid-template-columns: 1fr 1fr; gap: 28px; flex: 1; margin: 26px 0; }}
  .panel {{ border-radius: 22px; padding: 30px; display: flex; flex-direction: column; justify-content: space-between; }}
  .panel-light {{ background: #FFFFFF; border: 1px solid #E2E5EB; box-shadow: 0 4px 18px rgba(15,23,42,0.05); }}
  .panel-dark  {{ background: #101217; border: 1px solid #222632; color: #F1F5F9; box-shadow: 0 8px 28px rgba(0,0,0,0.28); }}
  .phead {{ display: flex; justify-content: space-between; align-items: center; }}
  .ptitle {{ font-size: 20px; font-weight: 700; }}
  .psub {{ font-size: 13px; opacity: 0.65; }}
  .stage {{ border-radius: 16px; height: 360px; display: flex; align-items: center; justify-content: center; margin: 20px 0; position: relative; }}
  .stage-light {{ background: linear-gradient(145deg, #E8EBF0, #DCE0E8); }}
  .stage-dark  {{ background: linear-gradient(145deg, #171A22, #0A0C10); border: 1px solid #1E2330; }}
  .dock-bar {{
    position: absolute; bottom: 20px; padding: 10px 26px; border-radius: 20px;
    display: flex; align-items: center; gap: 18px;
  }}
  .dock-light {{ background: rgba(255,255,255,0.62); border: 1px solid rgba(255,255,255,0.85); }}
  .dock-dark  {{ background: rgba(28,31,40,0.72); border: 1px solid rgba(255,255,255,0.10); }}
  .dock-dot {{ width: 42px; height: 42px; border-radius: 10px; opacity: 0.25; }}
  .dock-light .dock-dot {{ background: #64748B; }}
  .dock-dark .dock-dot {{ background: #94A3B8; }}
  .hero-icon svg {{ width: 224px; height: 224px; filter: drop-shadow(0 20px 26px rgba(0,0,0,0.24)); }}
  .bottom-strip {{ display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 14px; }}
  .mini-card {{ border-radius: 12px; padding: 14px 16px; display: flex; align-items: center; justify-content: space-between; }}
  .panel-light .mini-card {{ background: #F5F6F8; border: 1px solid #E6E8EC; }}
  .panel-dark  .mini-card {{ background: #181C24; border: 1px solid #262C3A; }}
  .mini-label {{ font-size: 12px; font-weight: 600; opacity: 0.72; }}
  .mini-svg svg {{ width: 42px; height: 42px; display: block; }}
  .tray-row {{ display: flex; align-items: center; gap: 12px; }}
  .tray-row svg {{ width: 24px; height: 24px; }}
  .swatches {{ display: flex; gap: 8px; align-items: center; margin-top: 16px; justify-content: space-between; }}
  .sw-list {{ display: flex; gap: 8px; }}
  .sw {{ display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-family: 'DejaVu Sans Mono', monospace; opacity: 0.85; }}
  .dot {{ width: 14px; height: 14px; border-radius: 50%; border: 1px solid rgba(128,128,128,0.3); }}
  footer {{ display: flex; justify-content: space-between; font-size: 13px; color: #64748B; }}
</style></head>
<body>
  <header>
    <div>
      <h1>qVanta — Final Brand Identity (02 Shard)</h1>
      <div class="sub">Light &amp; Dark Mode macOS Squircle Icons · Monochrome Menu Bar Templates · Master SVG + .icns + .ico</div>
    </div>
    <div class="badge">APPROVED · CONCEPT 02 SHARD</div>
  </header>

  <div class="cols">
    <!-- LIGHT -->
    <div class="panel panel-light">
      <div class="phead">
        <div>
          <div class="ptitle">Shard Light — Primary</div>
          <div class="psub">Silver &amp; Emerald Teal · macOS Light / Windows / Linux</div>
        </div>
        <div class="psub">1024px SVG Master</div>
      </div>
      <div class="stage stage-light">
        <div class="hero-icon" style="margin-bottom:46px">{light_svg}</div>
        <div class="dock-bar dock-light">
          <div class="dock-dot"></div>
          <div style="width:46px;height:46px">{light_svg.replace('width="1024" height="1024"', 'width="46" height="46"')}</div>
          <div class="dock-dot"></div>
          <div class="dock-dot"></div>
        </div>
      </div>
      <div class="bottom-strip">
        <div class="mini-card">
          <span class="mini-label">Bare Mark</span>
          <div class="mini-svg">{bare_light}</div>
        </div>
        <div class="mini-card">
          <span class="mini-label">Menu Bar</span>
          <div class="tray-row">{mono_light}<span style="font-size:12px;font-weight:600;color:#232730">1.6 MiB/s</span></div>
        </div>
        <div class="mini-card">
          <span class="mini-label">Wordmark</span>
          <div style="display:flex;align-items:center;gap:6px;font-weight:700;font-size:16px">
            <div style="width:20px;height:20px">{bare_light.replace('width="256" height="256"', 'width="20" height="20"')}</div>
            <span><span style="color:#0D9488">q</span>Vanta</span>
          </div>
        </div>
      </div>
      <div class="swatches">
        <div class="sw-list">
          <span class="sw"><i class="dot" style="background:#F5F6F8"></i>#F5F6F8</span>
          <span class="sw"><i class="dot" style="background:#DCDFE6"></i>#DCDFE6</span>
          <span class="sw"><i class="dot" style="background:#14161B"></i>#14161B</span>
          <span class="sw"><i class="dot" style="background:#7B8392"></i>#7B8392</span>
          <span class="sw"><i class="dot" style="background:#14B8A6"></i>#14B8A6</span>
        </div>
      </div>
    </div>

    <!-- DARK -->
    <div class="panel panel-dark">
      <div class="phead">
        <div>
          <div class="ptitle">Shard Dark — Dark Mode Variant</div>
          <div class="psub">Vanta Obsidian &amp; Seafoam Teal · macOS Dark / OLED</div>
        </div>
        <div class="psub">macOS Tahoe / Sequoia Native</div>
      </div>
      <div class="stage stage-dark">
        <div class="hero-icon" style="margin-bottom:46px">{dark_svg}</div>
        <div class="dock-bar dock-dark">
          <div class="dock-dot"></div>
          <div style="width:46px;height:46px">{dark_svg.replace('width="1024" height="1024"', 'width="46" height="46"')}</div>
          <div class="dock-dot"></div>
          <div class="dock-dot"></div>
        </div>
      </div>
      <div class="bottom-strip">
        <div class="mini-card">
          <span class="mini-label">Bare Mark</span>
          <div class="mini-svg">{bare_dark}</div>
        </div>
        <div class="mini-card">
          <span class="mini-label">Menu Bar</span>
          <div class="tray-row">{mono_dark}<span style="font-size:12px;font-weight:600;color:#F8FAFC">1.6 MiB/s</span></div>
        </div>
        <div class="mini-card">
          <span class="mini-label">Wordmark</span>
          <div style="display:flex;align-items:center;gap:6px;font-weight:700;font-size:16px">
            <div style="width:20px;height:20px">{bare_dark.replace('width="256" height="256"', 'width="20" height="20"')}</div>
            <span><span style="color:#34D399">q</span>Vanta</span>
          </div>
        </div>
      </div>
      <div class="swatches">
        <div class="sw-list">
          <span class="sw"><i class="dot" style="background:#0B0D12"></i>#0B0D12</span>
          <span class="sw"><i class="dot" style="background:#1E222B"></i>#1E222B</span>
          <span class="sw"><i class="dot" style="background:#F8FAFC"></i>#F8FAFC</span>
          <span class="sw"><i class="dot" style="background:#566173"></i>#566173</span>
          <span class="sw"><i class="dot" style="background:#34D399"></i>#34D399</span>
        </div>
      </div>
    </div>
  </div>

  <footer>
    <div>Archived alongside in repo: 05 Prism Fold &amp; 06 Horizon (design/archive/branding/)</div>
    <div>github.com/ish4ra/qVanta · design/branding/shard/</div>
  </footer>
</body></html>
"""
    html_path = Path("/tmp/qvanta_shard_final.html")
    out_png = SHARD_DIR / "preview-light-dark.png"
    html_path.write_text(html)
    chrome_bin = shutil.which("google-chrome") or shutil.which("chromium") or shutil.which("chromium-browser")
    if chrome_bin:
        subprocess.run(
            [
                chrome_bin,
                "--headless=new",
                "--no-sandbox",
                "--disable-gpu",
                "--hide-scrollbars",
                f"--screenshot={out_png}",
                "--window-size=1920,1120",
                "--force-device-scale-factor=1.5",
                f"file://{html_path}",
            ],
            check=True,
        )
        if ART_DIR and ART_DIR.exists():
            shutil.copy2(out_png, ART_DIR / "qvanta_shard_final.png")


def sync_platform_icons(light_pngs: dict[int, Path]) -> None:
    """Install finalized 02 Shard icons across macOS, Windows, Linux, and WebUI targets."""
    # 1. macOS .icns (Light default + Dark variant resource)
    shutil.copy2(SHARD_DIR / "macos" / "qVanta-Light.icns", REPO_ROOT / "dist" / "mac" / "qbittorrent_mac.icns")
    shutil.copy2(SHARD_DIR / "macos" / "qVanta-Dark.icns", REPO_ROOT / "dist" / "mac" / "qVanta-Dark.icns")

    # 2. macOS Tahoe / Sequoia Icon Composer bundle (dist/mac/AppIcon.icon)
    appicon_dir = REPO_ROOT / "dist" / "mac" / "AppIcon.icon"
    assets_dir = appicon_dir / "Assets"
    if assets_dir.exists():
        for old_svg in assets_dir.glob("*.svg"):
            old_svg.unlink()
    assets_dir.mkdir(parents=True, exist_ok=True)

    # Full-bleed background SVGs (Icon Composer applies Apple's native squircle mask)
    (assets_dir / "background-light.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">\n'
        '  <defs>\n'
        '    <linearGradient id="bgL" x1="0%" y1="0%" x2="0%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#F5F6F8"/>\n'
        '      <stop offset="100%" stop-color="#DCDFE6"/>\n'
        '    </linearGradient>\n'
        '  </defs>\n'
        '  <rect width="1024" height="1024" fill="url(#bgL)"/>\n'
        '</svg>\n'
    )
    (assets_dir / "background-dark.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">\n'
        '  <defs>\n'
        '    <linearGradient id="bgD" x1="0%" y1="0%" x2="0%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#1E222B"/>\n'
        '      <stop offset="100%" stop-color="#0B0D12"/>\n'
        '    </linearGradient>\n'
        '  </defs>\n'
        '  <rect width="1024" height="1024" fill="url(#bgD)"/>\n'
        '</svg>\n'
    )
    (assets_dir / "shard-light.svg").write_text(svg_shard_bare_mark("light"))
    (assets_dir / "shard-dark.svg").write_text(svg_shard_bare_mark("dark"))

    icon_json = {
        "fill": "automatic",
        "groups": [
            {
                "blur-material": None,
                "layers": [
                    {
                        "hidden": False,
                        "image-name": "shard-light.svg",
                        "name": "shard-light",
                        "position": {"scale": 0.66, "translation-in-points": [0, 0]},
                        "appearances": [
                            {
                                "appearance": "luminosity",
                                "value": "dark",
                                "image-name": "shard-dark.svg",
                            }
                        ],
                    }
                ],
                "shadow": {"kind": "layer-color", "opacity": 0.35},
                "specular": True,
                "translucency": {"enabled": True, "value": 0.25},
            },
            {
                "hidden": False,
                "layers": [
                    {
                        "glass": False,
                        "image-name": "background-light.svg",
                        "name": "background",
                        "appearances": [
                            {
                                "appearance": "luminosity",
                                "value": "dark",
                                "image-name": "background-dark.svg",
                            }
                        ],
                    }
                ],
                "lighting": "individual",
                "shadow": {"kind": "none", "opacity": 0.5},
                "specular": False,
                "translucency": {"enabled": False, "value": 0.5},
            },
        ],
        "supported-platforms": {"circles": ["watchOS"], "squares": "shared"},
    }
    (appicon_dir / "icon.json").write_text(json.dumps(icon_json, indent=2) + "\n")

    # 3. Core app/tray/Windows/WebUI icons
    shutil.copy2(SHARD_DIR / "svg" / "app-icon-macos-light.svg", REPO_ROOT / "src" / "icons" / "qbittorrent_mac.svg")
    shutil.copy2(SHARD_DIR / "windows" / "qVanta-Light.ico", REPO_ROOT / "src" / "icons" / "qbittorrent.ico")
    shutil.copy2(SHARD_DIR / "svg" / "tray-color.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray.svg")
    shutil.copy2(SHARD_DIR / "svg" / "tray-mono-light.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray-light.svg")
    shutil.copy2(SHARD_DIR / "svg" / "tray-mono-dark.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray-dark.svg")
    shutil.copy2(
        SHARD_DIR / "svg" / "tray-color.svg",
        REPO_ROOT / "src" / "webui" / "www" / "public" / "images" / "qbittorrent-tray.svg",
    )

    # 4. Linux hicolor menuicons
    menu_root = REPO_ROOT / "dist" / "unix" / "menuicons"
    shutil.copy2(SHARD_DIR / "svg" / "app-icon-light.svg", menu_root / "scalable" / "apps" / "qbittorrent.svg")
    for sz in [16, 22, 24, 32, 36, 48, 64, 72, 96, 128, 192]:
        shutil.copy2(light_pngs[sz], menu_root / f"{sz}x{sz}" / "apps" / "qbittorrent.png")
        render_svg_to_png(
            SHARD_DIR / "svg" / "tray-color.svg",
            menu_root / f"{sz}x{sz}" / "status" / "qbittorrent-tray.png",
            sz,
        )


def main() -> None:
    SHARD_DIR.mkdir(parents=True, exist_ok=True)
    (SHARD_DIR / "svg").mkdir(exist_ok=True)
    (SHARD_DIR / "png" / "light").mkdir(parents=True, exist_ok=True)
    (SHARD_DIR / "png" / "dark").mkdir(parents=True, exist_ok=True)
    (SHARD_DIR / "macos").mkdir(exist_ok=True)
    (SHARD_DIR / "windows").mkdir(exist_ok=True)

    # 1. Write master Shard SVGs
    light_svg = svg_shard_app_icon("light", macos_hig_pad=False)
    dark_svg = svg_shard_app_icon("dark", macos_hig_pad=False)
    light_mac_svg = svg_shard_app_icon("light", macos_hig_pad=True)
    dark_mac_svg = svg_shard_app_icon("dark", macos_hig_pad=True)
    bare_light = svg_shard_bare_mark("light")
    bare_dark = svg_shard_bare_mark("dark")
    tray_color = svg_shard_bare_mark("tray_color")
    mono_light = svg_shard_bare_mark("tray_mono_light")
    mono_dark = svg_shard_bare_mark("tray_mono_dark")

    svg_files = {
        "app-icon-light.svg": light_svg,
        "app-icon-dark.svg": dark_svg,
        "app-icon-macos-light.svg": light_mac_svg,
        "app-icon-macos-dark.svg": dark_mac_svg,
        "mark-light.svg": bare_light,
        "mark-dark.svg": bare_dark,
        "tray-color.svg": tray_color,
        "tray-mono-light.svg": mono_light,
        "tray-mono-dark.svg": mono_dark,
    }
    for fname, content in svg_files.items():
        (SHARD_DIR / "svg" / fname).write_text(content)

    # 2. Render multi-resolution PNGs for Light and Dark
    all_sizes = [16, 22, 24, 32, 36, 48, 64, 72, 96, 128, 192, 256, 512, 1024]
    light_pngs: dict[int, Path] = {}
    dark_pngs: dict[int, Path] = {}
    light_mac_pngs: dict[int, Path] = {}
    dark_mac_pngs: dict[int, Path] = {}

    tmp_mac_l = SHARD_DIR / "macos" / "_tmp_light"
    tmp_mac_d = SHARD_DIR / "macos" / "_tmp_dark"
    tmp_mac_l.mkdir(exist_ok=True)
    tmp_mac_d.mkdir(exist_ok=True)

    for sz in all_sizes:
        lp = SHARD_DIR / "png" / "light" / f"qvanta-light-{sz}.png"
        dp = SHARD_DIR / "png" / "dark" / f"qvanta-dark-{sz}.png"
        render_svg_to_png(SHARD_DIR / "svg" / "app-icon-light.svg", lp, sz)
        render_svg_to_png(SHARD_DIR / "svg" / "app-icon-dark.svg", dp, sz)
        light_pngs[sz] = lp
        dark_pngs[sz] = dp

    for sz in [16, 32, 64, 128, 256, 512, 1024]:
        ml = tmp_mac_l / f"{sz}.png"
        md = tmp_mac_d / f"{sz}.png"
        render_svg_to_png(SHARD_DIR / "svg" / "app-icon-macos-light.svg", ml, sz)
        render_svg_to_png(SHARD_DIR / "svg" / "app-icon-macos-dark.svg", md, sz)
        light_mac_pngs[sz] = ml
        dark_mac_pngs[sz] = md

    # 3. Build macOS .icns (Light & Dark with proper macOS Dock safe-padding)
    build_icns(light_mac_pngs, SHARD_DIR / "macos" / "qVanta-Light.icns")
    build_icns(dark_mac_pngs, SHARD_DIR / "macos" / "qVanta-Dark.icns")
    shutil.rmtree(tmp_mac_l)
    shutil.rmtree(tmp_mac_d)

    # 4. Build Windows .ico (Light & Dark)
    build_ico(light_pngs, SHARD_DIR / "windows" / "qVanta-Light.ico")
    build_ico(dark_pngs, SHARD_DIR / "windows" / "qVanta-Dark.ico")

    # 5. Archive 05 Prism Fold and 06 Horizon + full brand sheet
    p5_dir = ARCHIVE_DIR / "05-prism-fold"
    p6_dir = ARCHIVE_DIR / "06-horizon"
    p5_dir.mkdir(parents=True, exist_ok=True)
    p6_dir.mkdir(parents=True, exist_ok=True)

    (p5_dir / "app-icon.svg").write_text(svg_prism_fold("icon"))
    (p5_dir / "mark.svg").write_text(svg_prism_fold("mark"))
    for sz in [64, 256, 1024]:
        render_svg_to_png(p5_dir / "app-icon.svg", p5_dir / f"app-icon-{sz}.png", sz)

    (p6_dir / "app-icon.svg").write_text(svg_horizon("icon"))
    (p6_dir / "mark.svg").write_text(svg_horizon("mark"))
    for sz in [64, 256, 1024]:
        render_svg_to_png(p6_dir / "app-icon.svg", p6_dir / f"app-icon-{sz}.png", sz)

    if ART_DIR:
        comp_src = ART_DIR / "qvanta_brand_concepts.png"
        if comp_src.exists():
            shutil.copy2(comp_src, ARCHIVE_DIR / "comparison.png")

    # 6. Render Light + Dark Showcase PNG for owner visual check
    build_showcase_png(light_svg, dark_svg, bare_light, bare_dark, mono_light, mono_dark)

    # 7. Sync into platform app targets (macOS, Windows, Linux, WebUI)
    sync_platform_icons(light_pngs)

    # 8. Write SHA-256 MANIFEST.json for design/branding/
    manifest = {
        "brand": "qVanta",
        "approved_concept": "02-shard",
        "archived_concepts": ["05-prism-fold", "06-horizon"],
        "palettes": {
            "shard_light": {
                "squircle_top": "#F5F6F8",
                "squircle_bottom": "#DCDFE6",
                "shard_primary": ["#232730", "#111318"],
                "shard_secondary": ["#9CA3AF", "#6B7280"],
                "shard_keystone": ["#2DD4BF", "#0D9488"],
            },
            "shard_dark": {
                "squircle_top": "#1E222B",
                "squircle_bottom": "#0B0D12",
                "shard_primary": ["#F8FAFC", "#CBD5E1"],
                "shard_secondary": ["#566173", "#374151"],
                "shard_keystone": ["#34D399", "#0D9488"],
            },
        },
        "files": {},
    }
    for p in sorted((REPO_ROOT / "design").rglob("*")):
        if p.is_file() and p.name != "MANIFEST.json":
            rel = str(p.relative_to(REPO_ROOT))
            h = hashlib.sha256(p.read_bytes()).hexdigest()
            manifest["files"][rel] = {"sha256": h, "bytes": p.stat().st_size}

    (BRAND_DIR / "MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Generated {len(manifest['files'])} brand & archive assets and synced all platform icons.")


if __name__ == "__main__":
    main()
