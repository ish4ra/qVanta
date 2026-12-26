#!/usr/bin/env python3
"""
qVanta Brand Asset Generator — Approved Concept 06 (Horizon)
------------------------------------------------------------
Generates 100% mathematical SVG master files, multi-resolution PNGs,
macOS .icns bundles (Light + Dark), macOS Tahoe AppIcon.icon layers,
Windows .ico bundles (Light + Dark), Linux hicolor icons, monochrome
tray/menu bar templates, GitHub README hero banners (Light + Dark),
and SHA-256 MANIFEST.json.
"""
import hashlib
import json
import os
import shutil
import struct
import subprocess  # nosec B404
import tempfile
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[2]
BRAND_DIR = REPO_ROOT / "design" / "branding"
HORIZON_DIR = BRAND_DIR / "horizon"
GITHUB_DIR = BRAND_DIR / "github"
_art_env = os.environ.get("QVANTA_ART_DIR", "")
ART_DIR = Path(_art_env) if _art_env else None

# Continuous squircle paths on 0..256 viewBox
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

# Apple HIG safe-area squircle (~81.25% of canvas) so Dock size matches Finder/Safari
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


def horizon_mark_group(gid: str, mode: str, scale: float = 1.0) -> str:
    """Return Horizon mark SVG elements centered at (128, 128) in 0..256 coordinates."""
    if mode in {"light", "dark"}:
        dome = f"url(#hzDome_{gid})"
        beam = f"url(#hzBeam_{gid})"
        apex = f"url(#hzApex_{gid})"
    elif mode == "mono_light":
        dome = "#232730"
        beam = "#232730"
        apex = "#232730"
    else:  # mono_dark
        dome = "#F8FAFC"
        beam = "#F8FAFC"
        apex = "#F8FAFC"

    tf = ""
    if abs(scale - 1.0) > 1e-6:
        tf = f' transform="translate(128,128) scale({scale:.4f}) translate(-128,-128)"'

    if mode in ("mono_light", "mono_dark"):
        # Slightly wider separation gaps for razor-sharp 16x16 / 18x18 menu bar clarity
        return f"""  <g{tf}>
    <path d="M 56,112 A 72,66 0 0,1 200,112 Z" fill="{dome}"/>
    <rect x="56" y="123" width="144" height="14" rx="7" fill="{beam}" fill-opacity="0.55"/>
    <path d="M 64,148 L 192,148 L 135,204 C 131,208 125,208 121,204 Z" fill="{apex}"/>
  </g>"""

    return f"""  <g{tf}>
    <path d="M 60,116 A 68,64 0 0,1 196,116 Z" fill="{dome}"/>
    <rect x="60" y="125" width="136" height="12" rx="6" fill="{beam}"/>
    <path d="M 66,147 L 190,147 L 134,202 C 131,205 125,205 122,202 Z" fill="{apex}"/>
  </g>"""


def horizon_defs(gid: str, mode: str) -> str:
    if mode == "light":
        return f"""    <linearGradient id="hzDome_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#22252A"/>
      <stop offset="100%" stop-color="#141619"/>
    </linearGradient>
    <linearGradient id="hzBeam_{gid}" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#1A6B62"/>
      <stop offset="100%" stop-color="#2FA396"/>
    </linearGradient>
    <linearGradient id="hzApex_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#525862"/>
      <stop offset="100%" stop-color="#3E434B"/>
    </linearGradient>"""
    return f"""    <linearGradient id="hzDome_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#F9F7F2"/>
      <stop offset="100%" stop-color="#E2DED6"/>
    </linearGradient>
    <linearGradient id="hzBeam_{gid}" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#1F9D88"/>
      <stop offset="100%" stop-color="#34D399"/>
    </linearGradient>
    <linearGradient id="hzApex_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#94A3B8"/>
      <stop offset="100%" stop-color="#64748B"/>
    </linearGradient>"""


def svg_horizon_app_icon(mode: str = "light", macos_hig_pad: bool = False) -> str:
    gid = f"{mode}_{'mac' if macos_hig_pad else 'std'}"
    sq = SQUIRCLE_MACOS if macos_hig_pad else SQUIRCLE_FULL
    mark_scale = 0.89 if macos_hig_pad else 1.0

    shadow_def = ""
    shadow_use = ""
    if macos_hig_pad:
        shadow_def = f"""
    <filter id="dockShadow_{gid}" x="-15%" y="-12%" width="130%" height="134%">
      <feDropShadow dx="0" dy="6" stdDeviation="6" flood-color="#000000" flood-opacity="0.28"/>
    </filter>"""
        shadow_use = f' filter="url(#dockShadow_{gid})"'

    if mode == "light":
        bg_top, bg_bot = "#F9F7F2", "#E7E2D8"
        rim_stroke = "rgba(255,255,255,0.88)"
        outer_hairline = "rgba(24,26,27,0.08)"
    else:
        bg_top, bg_bot = "#1B2220", "#0C100F"
        rim_stroke = "rgba(255,255,255,0.12)"
        outer_hairline = "rgba(0,0,0,0.48)"

    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="bg_{gid}" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="{bg_top}"/>
      <stop offset="100%" stop-color="{bg_bot}"/>
    </linearGradient>
{horizon_defs(gid, mode)}{shadow_def}
  </defs>
  <g{shadow_use}>
    <path d="{sq}" fill="url(#bg_{gid})"/>
    <path d="{sq}" fill="none" stroke="{outer_hairline}" stroke-width="1.5"/>
    <path d="{sq}" fill="none" stroke="{rim_stroke}" stroke-width="1.5" transform="translate(128,128) scale(0.992) translate(-128,-128)"/>
  </g>
{horizon_mark_group(gid, mode, scale=mark_scale)}
</svg>
"""


def svg_horizon_bare_mark(variant: str = "light") -> str:
    if variant == "light":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">
  <defs>
{horizon_defs("bm_light", "light")}
  </defs>
{horizon_mark_group("bm_light", "light", scale=1.36)}
</svg>
"""
    if variant == "dark":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">
  <defs>
{horizon_defs("bm_dark", "dark")}
  </defs>
{horizon_mark_group("bm_dark", "dark", scale=1.36)}
</svg>
"""
    if variant == "tray_color":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
  <defs>
{horizon_defs("tray_color", "light")}
  </defs>
{horizon_mark_group("tray_color", "light", scale=1.42)}
</svg>
"""
    if variant == "tray_mono_light":
        return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
{horizon_mark_group("mono_l", "mono_light", scale=1.36)}
</svg>
"""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 256 256">
{horizon_mark_group("mono_d", "mono_dark", scale=1.36)}
</svg>
"""


def render_svg_to_png(svg_path: Path, png_path: Path, size: int) -> None:
    rsvg_bin = shutil.which("rsvg-convert")
    if not rsvg_bin:
        raise FileNotFoundError("rsvg-convert not found on PATH")
    png_path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(  # nosec B603
        [rsvg_bin, "-w", str(size), "-h", str(size), "-o", str(png_path), str(svg_path)],
        check=True,
    )


def build_icns(png_by_size: dict[int, Path], out_icns: Path) -> None:
    chunk_map = [
        (b"icp4", 16),
        (b"icp5", 32),
        (b"icp6", 64),
        (b"ic07", 128),
        (b"ic08", 256),
        (b"ic09", 512),
        (b"ic10", 1024),
        (b"ic11", 32),
        (b"ic12", 64),
        (b"ic13", 256),
        (b"ic14", 512),
    ]
    chunks: list[bytes] = []
    for ostype, px in chunk_map:
        data = png_by_size[px].read_bytes()
        chunks.append(ostype + struct.pack(">I", 8 + len(data)) + data)
    body = b"".join(chunks)
    out_icns.parent.mkdir(parents=True, exist_ok=True)
    out_icns.write_bytes(b"icns" + struct.pack(">I", 8 + len(body)) + body)


def build_ico(png_by_size: dict[int, Path], out_ico: Path) -> None:
    sizes = [16, 24, 32, 48, 64, 128, 256]
    entries: list[bytes] = []
    blobs: list[bytes] = []
    offset = 6 + 16 * len(sizes)
    for sz in sizes:
        data = png_by_size[sz].read_bytes()
        dim = 0 if sz == 256 else sz
        entries.append(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(data), offset))
        blobs.append(data)
        offset += len(data)
    header = struct.pack("<HHH", 0, 1, len(sizes))
    out_ico.parent.mkdir(parents=True, exist_ok=True)
    out_ico.write_bytes(header + b"".join(entries) + b"".join(blobs))


def chrome_screenshot(html: str, out_png: Path, width: int, height: int, scale: float = 1.5) -> None:
    chrome_bin = shutil.which("google-chrome") or shutil.which("chromium") or shutil.which("chromium-browser")
    if not chrome_bin:
        return
    out_png.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="qvanta-brand-") as tmp_dir:
        tmp_html = Path(tmp_dir) / f"{out_png.stem}.html"
        tmp_html.write_text(html)
        subprocess.run(  # nosec B603
            [
                chrome_bin,
                "--headless=new",
                "--no-sandbox",
                "--disable-gpu",
                "--hide-scrollbars",
                f"--screenshot={out_png}",
                f"--window-size={width},{height}",
                f"--force-device-scale-factor={scale}",
                f"file://{tmp_html}",
            ],
            check=True,
        )


def build_readme_banners(light_svg: str, dark_svg: str) -> None:
    """Render sleek GitHub README hero banners (Dark + Light) featuring Horizon."""
    piece_pattern_dark = [
        (32, "#34D399"), (16, "#1F9D88"), (46, "#34D399"), (12, "#1E2A27"),
        (28, "#34D399"), (22, "#5291C7"), (40, "#34D399"), (14, "#1E2A27"),
        (54, "#2FA396"), (18, "#34D399"), (36, "#5291C7"), (24, "#34D399"),
        (12, "#1E2A27"), (44, "#34D399"), (26, "#1F9D88"), (64, "#34D399"),
    ]
    piece_pattern_light = [
        (32, "#1F766D"), (16, "#2FA396"), (46, "#1F766D"), (12, "#DEDAD2"),
        (28, "#1F766D"), (22, "#4D92CD"), (40, "#1F766D"), (14, "#DEDAD2"),
        (54, "#2FA396"), (18, "#1F766D"), (36, "#4D92CD"), (24, "#1F766D"),
        (12, "#DEDAD2"), (44, "#1F766D"), (26, "#2FA396"), (64, "#1F766D"),
    ]

    for theme in ("dark", "light"):
        is_dark = theme == "dark"
        page_bg = "#0D1117" if is_dark else "#FFFFFF"
        card_bg = "linear-gradient(135deg, #141918 0%, #0E1211 58%, #101A18 100%)" if is_dark else "linear-gradient(135deg, #FAF8F4 0%, #F1EDE5 58%, #EBF2F0 100%)"
        border = "#232E2B" if is_dark else "#DFDBD2"
        fg = "#F6F4EE" if is_dark else "#181A1B"
        sub = "#9AA8A4" if is_dark else "#5A6260"
        accent = "#34D399" if is_dark else "#1F766D"
        pill_bg = "rgba(52,211,153,0.11)" if is_dark else "rgba(31,118,109,0.10)"
        pill_bd = "rgba(52,211,153,0.28)" if is_dark else "rgba(31,118,109,0.26)"
        tag_bg = "#1A2220" if is_dark else "#EAE6DD"
        tag_fg = "#CBD5D1" if is_dark else "#3D4442"
        icon_svg = dark_svg if is_dark else light_svg
        icon_svg = icon_svg.replace('width="1024" height="1024"', 'width="164" height="164"')
        pieces = piece_pattern_dark if is_dark else piece_pattern_light
        pieces_html = "".join(
            f'<span style="display:inline-block;height:7px;width:{w}px;border-radius:4px;background:{col}"></span>'
            for w, col in pieces
        )

        html = f"""<!DOCTYPE html><html><head><meta charset="UTF-8"><style>
          * {{ box-sizing: border-box; margin: 0; padding: 0; }}
          body {{
            width: 1280px; height: 340px; background: {page_bg};
            font-family: 'Liberation Sans', 'DejaVu Sans', -apple-system, sans-serif;
            display: flex; align-items: center; justify-content: center; padding: 14px;
          }}
          .banner {{
            width: 100%; height: 100%; border-radius: 24px;
            background: {card_bg}; border: 1.5px solid {border};
            padding: 36px 54px; display: flex; align-items: center; justify-content: space-between;
            position: relative; overflow: hidden;
          }}
          .glow {{
            position: absolute; right: -80px; top: -80px; width: 380px; height: 380px;
            border-radius: 50%;
            background: radial-gradient(circle, {'rgba(52,211,153,0.12)' if is_dark else 'rgba(47,163,150,0.14)'} 0%, transparent 70%);
          }}
          .left {{ display: flex; align-items: center; gap: 38px; z-index: 1; }}
          .icon-wrap {{ filter: drop-shadow(0 16px 26px rgba(0,0,0,{'0.46' if is_dark else '0.18'})); }}
          .eyebrow {{
            display: inline-block; font-size: 12px; font-weight: 700; letter-spacing: 0.08em;
            text-transform: uppercase; color: {accent}; background: {pill_bg};
            border: 1px solid {pill_bd}; padding: 5px 12px; border-radius: 999px; margin-bottom: 12px;
          }}
          h1 {{ font-size: 56px; font-weight: 700; letter-spacing: -0.035em; color: {fg}; line-height: 1.05; }}
          h1 span {{ color: {accent}; }}
          .tagline {{ font-size: 19px; color: {sub}; margin-top: 10px; line-height: 1.4; max-width: 680px; }}
          .tags {{ display: flex; gap: 10px; margin-top: 18px; }}
          .tag {{
            font-size: 12.5px; font-weight: 600; color: {tag_fg}; background: {tag_bg};
            padding: 6px 12px; border-radius: 8px;
          }}
          .right {{
            display: flex; flex-direction: column; align-items: flex-end; justify-content: flex-end;
            height: 100%; z-index: 1; padding-bottom: 4px;
          }}
          .piece-label {{
            font-size: 11px; font-family: 'DejaVu Sans Mono', monospace; color: {sub};
            margin-bottom: 8px; letter-spacing: 0.04em;
          }}
          .pieces {{ display: flex; gap: 5px; max-width: 270px; flex-wrap: wrap; justify-content: flex-end; }}
        </style></head><body>
          <div class="banner">
            <div class="glow"></div>
            <div class="left">
              <div class="icon-wrap">{icon_svg}</div>
              <div>
                <div class="eyebrow">Enhanced Edition v5.3.1.10 · Qt 6 · Cross-Platform</div>
                <h1><span>q</span>Vanta</h1>
                <div class="tagline">A modern BitTorrent desktop client built for dark mode, live-switchable themes, and native macOS polish.</div>
                <div class="tags">
                  <span class="tag">macOS Apple Silicon</span>
                  <span class="tag">Windows 11</span>
                  <span class="tag">Linux</span>
                  <span class="tag">Built-in Live Themes</span>
                </div>
              </div>
            </div>
            <div class="right">
              <div class="piece-label">{'HORIZON · OBSIDIAN PINE &amp; SEAFOAM' if is_dark else 'HORIZON · PARCHMENT &amp; DEEP PINE'}</div>
              <div class="pieces">{pieces_html}</div>
            </div>
          </div>
        </body></html>"""
        chrome_screenshot(html, GITHUB_DIR / f"readme-banner-{theme}.png", 1280, 340, scale=1.5)


def build_showcase_png(light_svg: str, dark_svg: str, bare_light: str, bare_dark: str, mono_light: str, mono_dark: str) -> None:
    html = f"""<!DOCTYPE html><html><head><meta charset="UTF-8"><style>
  * {{ box-sizing: border-box; margin: 0; padding: 0; }}
  body {{
    width: 1920px; height: 1120px; background: #F1F2F4;
    font-family: 'Liberation Sans', 'DejaVu Sans', sans-serif; color: #111318;
    padding: 46px 56px; display: flex; flex-direction: column; justify-content: space-between;
  }}
  header {{ display: flex; justify-content: space-between; align-items: flex-end; }}
  h1 {{ font-size: 34px; font-weight: 700; letter-spacing: -0.025em; }}
  .sub {{ font-size: 15px; color: #64748B; margin-top: 6px; }}
  .badge {{ background: #E6F4F1; color: #1A6B62; border: 1px solid #99DCD3; padding: 6px 14px; border-radius: 999px; font-size: 13px; font-weight: 700; }}
  .cols {{ display: grid; grid-template-columns: 1fr 1fr; gap: 28px; flex: 1; margin: 26px 0; }}
  .panel {{ border-radius: 22px; padding: 30px; display: flex; flex-direction: column; justify-content: space-between; }}
  .panel-light {{ background: #FFFFFF; border: 1px solid #E2E5EB; box-shadow: 0 4px 18px rgba(15,23,42,0.05); }}
  .panel-dark  {{ background: #101413; border: 1px solid #222B28; color: #F5F3EE; box-shadow: 0 8px 28px rgba(0,0,0,0.28); }}
  .phead {{ display: flex; justify-content: space-between; align-items: center; }}
  .ptitle {{ font-size: 20px; font-weight: 700; }}
  .psub {{ font-size: 13px; opacity: 0.65; }}
  .stage {{ border-radius: 16px; height: 360px; display: flex; align-items: center; justify-content: center; margin: 20px 0; position: relative; }}
  .stage-light {{ background: linear-gradient(145deg, #ECE8DF, #E0DBD1); }}
  .stage-dark  {{ background: linear-gradient(145deg, #171E1C, #0B0E0D); border: 1px solid #202A27; }}
  .dock-bar {{
    position: absolute; bottom: 20px; padding: 10px 26px; border-radius: 20px;
    display: flex; align-items: center; gap: 18px;
  }}
  .dock-light {{ background: rgba(255,255,255,0.65); border: 1px solid rgba(255,255,255,0.85); }}
  .dock-dark  {{ background: rgba(24,32,29,0.74); border: 1px solid rgba(255,255,255,0.10); }}
  .dock-dot {{ width: 42px; height: 42px; border-radius: 10px; opacity: 0.25; }}
  .dock-light .dock-dot {{ background: #64748B; }}
  .dock-dark .dock-dot {{ background: #94A3B8; }}
  .hero-icon svg {{ width: 224px; height: 224px; filter: drop-shadow(0 20px 26px rgba(0,0,0,0.24)); }}
  .bottom-strip {{ display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 14px; }}
  .mini-card {{ border-radius: 12px; padding: 14px 16px; display: flex; align-items: center; justify-content: space-between; }}
  .panel-light .mini-card {{ background: #F6F5F1; border: 1px solid #E6E3DC; }}
  .panel-dark  .mini-card {{ background: #171D1B; border: 1px solid #25302C; }}
  .mini-label {{ font-size: 12px; font-weight: 600; opacity: 0.72; }}
  .mini-svg svg {{ width: 42px; height: 42px; display: block; }}
  .tray-row {{ display: flex; align-items: center; gap: 12px; }}
  .tray-row svg {{ width: 24px; height: 24px; }}
  .swatches {{ display: flex; gap: 8px; align-items: center; margin-top: 16px; }}
  .sw-list {{ display: flex; gap: 8px; }}
  .sw {{ display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-family: 'DejaVu Sans Mono', monospace; opacity: 0.85; }}
  .dot {{ width: 14px; height: 14px; border-radius: 50%; border: 1px solid rgba(128,128,128,0.3); }}
  footer {{ display: flex; justify-content: space-between; font-size: 13px; color: #64748B; }}
</style></head><body>
  <header>
    <div>
      <h1>qVanta — Final Brand Identity (06 Horizon)</h1>
      <div class="sub">Light &amp; Dark Mode macOS Squircle Icons · Monochrome Menu Bar Templates · Master SVG + .icns + .ico</div>
    </div>
    <div class="badge">FINALIZED · CONCEPT 06 HORIZON</div>
  </header>

  <div class="cols">
    <div class="panel panel-light">
      <div class="phead">
        <div>
          <div class="ptitle">Horizon Light — Primary</div>
          <div class="psub">Parchment &amp; Deep Pine · macOS Light / Windows / Linux</div>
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
            <span><span style="color:#1F766D">q</span>Vanta</span>
          </div>
        </div>
      </div>
      <div class="swatches">
        <div class="sw-list">
          <span class="sw"><i class="dot" style="background:#F9F7F2"></i>#F9F7F2</span>
          <span class="sw"><i class="dot" style="background:#E7E2D8"></i>#E7E2D8</span>
          <span class="sw"><i class="dot" style="background:#181A1B"></i>#181A1B</span>
          <span class="sw"><i class="dot" style="background:#464B53"></i>#464B53</span>
          <span class="sw"><i class="dot" style="background:#1F766D"></i>#1F766D</span>
        </div>
      </div>
    </div>

    <div class="panel panel-dark">
      <div class="phead">
        <div>
          <div class="ptitle">Horizon Dark — Dark Mode Variant</div>
          <div class="psub">Obsidian Pine &amp; Seafoam · macOS Dark / OLED</div>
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
          <span class="sw"><i class="dot" style="background:#0C100F"></i>#0C100F</span>
          <span class="sw"><i class="dot" style="background:#1B2220"></i>#1B2220</span>
          <span class="sw"><i class="dot" style="background:#F5F3EE"></i>#F5F3EE</span>
          <span class="sw"><i class="dot" style="background:#94A3B8"></i>#94A3B8</span>
          <span class="sw"><i class="dot" style="background:#34D399"></i>#34D399</span>
        </div>
      </div>
    </div>
  </div>

  <footer>
    <div>All exploration concepts safely archived in design/archive/branding/</div>
    <div>github.com/ish4ra/qVanta · design/branding/horizon/</div>
  </footer>
</body></html>"""
    out_png = HORIZON_DIR / "preview-light-dark.png"
    chrome_screenshot(html, out_png, 1920, 1120, scale=1.5)
    if ART_DIR and ART_DIR.exists():
        shutil.copy2(out_png, ART_DIR / "qvanta_horizon_final.png")


def sync_platform_icons(light_pngs: dict[int, Path]) -> None:
    """Install finalized 06 Horizon icons across macOS, Windows, Linux, and WebUI targets."""
    # 1. macOS .icns (Light default + Dark variant resource)
    shutil.copy2(HORIZON_DIR / "macos" / "qVanta-Light.icns", REPO_ROOT / "dist" / "mac" / "qbittorrent_mac.icns")
    shutil.copy2(HORIZON_DIR / "macos" / "qVanta-Dark.icns", REPO_ROOT / "dist" / "mac" / "qVanta-Dark.icns")

    # 2. macOS Tahoe / Sequoia Icon Composer bundle (dist/mac/AppIcon.icon)
    appicon_dir = REPO_ROOT / "dist" / "mac" / "AppIcon.icon"
    assets_dir = appicon_dir / "Assets"
    if assets_dir.exists():
        for old_svg in assets_dir.glob("*.svg"):
            old_svg.unlink()
    assets_dir.mkdir(parents=True, exist_ok=True)

    (assets_dir / "background-light.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">\n'
        '  <defs>\n'
        '    <linearGradient id="bgL" x1="0%" y1="0%" x2="0%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#F9F7F2"/>\n'
        '      <stop offset="100%" stop-color="#E7E2D8"/>\n'
        '    </linearGradient>\n'
        '  </defs>\n'
        '  <rect width="1024" height="1024" fill="url(#bgL)"/>\n'
        '</svg>\n'
    )
    (assets_dir / "background-dark.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">\n'
        '  <defs>\n'
        '    <linearGradient id="bgD" x1="0%" y1="0%" x2="0%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#1B2220"/>\n'
        '      <stop offset="100%" stop-color="#0C100F"/>\n'
        '    </linearGradient>\n'
        '  </defs>\n'
        '  <rect width="1024" height="1024" fill="url(#bgD)"/>\n'
        '</svg>\n'
    )
    (assets_dir / "horizon-light.svg").write_text(svg_horizon_bare_mark("light"))
    (assets_dir / "horizon-dark.svg").write_text(svg_horizon_bare_mark("dark"))

    icon_json = {
        "fill": "automatic",
        "groups": [
            {
                "blur-material": None,
                "layers": [
                    {
                        "hidden": False,
                        "image-name": "horizon-light.svg",
                        "name": "horizon-light",
                        "position": {"scale": 0.66, "translation-in-points": [0, 0]},
                        "appearances": [
                            {
                                "appearance": "luminosity",
                                "value": "dark",
                                "image-name": "horizon-dark.svg",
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
    shutil.copy2(HORIZON_DIR / "svg" / "app-icon-macos-light.svg", REPO_ROOT / "src" / "icons" / "qbittorrent_mac.svg")
    shutil.copy2(HORIZON_DIR / "windows" / "qVanta-Light.ico", REPO_ROOT / "src" / "icons" / "qbittorrent.ico")
    shutil.copy2(HORIZON_DIR / "svg" / "tray-color.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray.svg")
    shutil.copy2(HORIZON_DIR / "svg" / "tray-mono-light.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray-light.svg")
    shutil.copy2(HORIZON_DIR / "svg" / "tray-mono-dark.svg", REPO_ROOT / "src" / "icons" / "qbittorrent-tray-dark.svg")
    shutil.copy2(
        HORIZON_DIR / "svg" / "tray-color.svg",
        REPO_ROOT / "src" / "webui" / "www" / "public" / "images" / "qbittorrent-tray.svg",
    )

    # 4. Linux hicolor menuicons
    menu_root = REPO_ROOT / "dist" / "unix" / "menuicons"
    shutil.copy2(HORIZON_DIR / "svg" / "app-icon-light.svg", menu_root / "scalable" / "apps" / "qbittorrent.svg")
    for sz in [16, 22, 24, 32, 36, 48, 64, 72, 96, 128, 192]:
        shutil.copy2(light_pngs[sz], menu_root / f"{sz}x{sz}" / "apps" / "qbittorrent.png")
        render_svg_to_png(
            HORIZON_DIR / "svg" / "tray-color.svg",
            menu_root / f"{sz}x{sz}" / "status" / "qbittorrent-tray.png",
            sz,
        )


def main() -> None:
    (HORIZON_DIR / "svg").mkdir(parents=True, exist_ok=True)
    (HORIZON_DIR / "png" / "light").mkdir(parents=True, exist_ok=True)
    (HORIZON_DIR / "png" / "dark").mkdir(parents=True, exist_ok=True)
    (HORIZON_DIR / "macos").mkdir(parents=True, exist_ok=True)
    (HORIZON_DIR / "windows").mkdir(parents=True, exist_ok=True)
    GITHUB_DIR.mkdir(parents=True, exist_ok=True)

    light_svg = svg_horizon_app_icon("light", macos_hig_pad=False)
    dark_svg = svg_horizon_app_icon("dark", macos_hig_pad=False)
    light_mac_svg = svg_horizon_app_icon("light", macos_hig_pad=True)
    dark_mac_svg = svg_horizon_app_icon("dark", macos_hig_pad=True)
    bare_light = svg_horizon_bare_mark("light")
    bare_dark = svg_horizon_bare_mark("dark")
    tray_color = svg_horizon_bare_mark("tray_color")
    mono_light = svg_horizon_bare_mark("tray_mono_light")
    mono_dark = svg_horizon_bare_mark("tray_mono_dark")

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
        (HORIZON_DIR / "svg" / fname).write_text(content)

    all_sizes = [16, 22, 24, 32, 36, 48, 64, 72, 96, 128, 192, 256, 512, 1024]
    light_pngs: dict[int, Path] = {}
    dark_pngs: dict[int, Path] = {}
    light_mac_pngs: dict[int, Path] = {}
    dark_mac_pngs: dict[int, Path] = {}

    tmp_mac_l = HORIZON_DIR / "macos" / "_tmp_light"
    tmp_mac_d = HORIZON_DIR / "macos" / "_tmp_dark"
    tmp_mac_l.mkdir(exist_ok=True)
    tmp_mac_d.mkdir(exist_ok=True)

    for sz in all_sizes:
        lp = HORIZON_DIR / "png" / "light" / f"qvanta-light-{sz}.png"
        dp = HORIZON_DIR / "png" / "dark" / f"qvanta-dark-{sz}.png"
        render_svg_to_png(HORIZON_DIR / "svg" / "app-icon-light.svg", lp, sz)
        render_svg_to_png(HORIZON_DIR / "svg" / "app-icon-dark.svg", dp, sz)
        light_pngs[sz] = lp
        dark_pngs[sz] = dp

    for sz in [16, 32, 64, 128, 256, 512, 1024]:
        ml = tmp_mac_l / f"{sz}.png"
        md = tmp_mac_d / f"{sz}.png"
        render_svg_to_png(HORIZON_DIR / "svg" / "app-icon-macos-light.svg", ml, sz)
        render_svg_to_png(HORIZON_DIR / "svg" / "app-icon-macos-dark.svg", md, sz)
        light_mac_pngs[sz] = ml
        dark_mac_pngs[sz] = md

    build_icns(light_mac_pngs, HORIZON_DIR / "macos" / "qVanta-Light.icns")
    build_icns(dark_mac_pngs, HORIZON_DIR / "macos" / "qVanta-Dark.icns")
    shutil.rmtree(tmp_mac_l)
    shutil.rmtree(tmp_mac_d)

    build_ico(light_pngs, HORIZON_DIR / "windows" / "qVanta-Light.ico")
    build_ico(dark_pngs, HORIZON_DIR / "windows" / "qVanta-Dark.ico")

    build_showcase_png(light_svg, dark_svg, bare_light, bare_dark, mono_light, mono_dark)
    build_readme_banners(light_svg, dark_svg)
    sync_platform_icons(light_pngs)

    if ART_DIR and ART_DIR.exists():
        shutil.copy2(GITHUB_DIR / "readme-banner-dark.png", ART_DIR / "qvanta_readme_banner_dark.png")
        shutil.copy2(GITHUB_DIR / "readme-banner-light.png", ART_DIR / "qvanta_readme_banner_light.png")

    manifest_files: dict[str, dict[str, str | int]] = {}
    manifest: dict[str, Any] = {
        "brand": "qVanta",
        "approved_concept": "06-horizon",
        "archived_concepts": [
            "v2-minimalist (01-swiss-mono .. 06-strata-wave)",
            "01-event-horizon",
            "02-shard (light + dark)",
            "03-meridian",
            "04-bitstream",
            "05-prism-fold",
            "07-dual-flux",
            "08-vanta-cut",
        ],
        "palettes": {
            "horizon_light": {
                "squircle_top": "#F9F7F2",
                "squircle_bottom": "#E7E2D8",
                "dome": ["#22252A", "#141619"],
                "beam": ["#1A6B62", "#2FA396"],
                "apex": ["#525862", "#3E434B"],
            },
            "horizon_dark": {
                "squircle_top": "#1B2220",
                "squircle_bottom": "#0C100F",
                "dome": ["#F9F7F2", "#E2DED6"],
                "beam": ["#1F9D88", "#34D399"],
                "apex": ["#94A3B8", "#64748B"],
            },
        },
        "files": manifest_files,
    }
    for p in sorted((REPO_ROOT / "design").rglob("*")):
        if p.is_file() and p.name != "MANIFEST.json":
            rel = str(p.relative_to(REPO_ROOT))
            manifest_files[rel] = {
                "sha256": hashlib.sha256(p.read_bytes()).hexdigest(),
                "bytes": p.stat().st_size,
            }

    (BRAND_DIR / "MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Generated {len(manifest_files)} Horizon brand & archive assets and synced all platforms.")


if __name__ == "__main__":
    main()
