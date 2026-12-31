#!/usr/bin/env python3
"""Sync README.md download buttons and Obtainium manifest to the latest GitHub Releases."""

import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
from typing import Dict, List, Optional, Tuple, cast


PRE_RANK: Dict[str, int] = {"alpha": 1, "beta": 2, "pre": 2, "rc": 3}
VERSION_RE = re.compile(
    r"^v?(\d+)\.(\d+)\.(\d+)(?:-(alpha|beta|pre|rc)\.(\d+))?$",
    re.IGNORECASE,
)

ASSET_SUFFIXES: Dict[str, str] = {
    "macos_dmg": "-macos-arm64.dmg",
    "win_setup": "-windows-x64-setup.exe",
    "win_portable": "-windows-x64-portable.zip",
    "linux_appimage": "-linux-x86_64.AppImage",
    "android_arm64": "-android-arm64-v8a.apk",
    "android_universal": "-android-universal.apk",
    "android_armv7": "-android-armeabi-v7a.apk",
    "android_x86_64": "-android-x86_64.apk",
}


@dataclass(frozen=True)
class AssetRecord:
    name: str
    url: str


@dataclass(frozen=True)
class ReleaseRecord:
    tag: str
    version: str
    prerelease: bool
    published_at: str
    assets: Tuple[AssetRecord, ...]


def semver_key(tag: str) -> Tuple[int, int, int, int, int, int]:
    match = VERSION_RE.match(tag.strip())
    if not match:
        return (0, 0, 0, 0, 0, 0)
    major = int(match.group(1))
    minor = int(match.group(2))
    patch = int(match.group(3))
    pre_kind = (match.group(4) or "").lower()
    pre_num = int(match.group(5)) if match.group(5) else 0
    is_stable = 1 if not pre_kind else 0
    return (major, minor, patch, is_stable, PRE_RANK.get(pre_kind, 0), pre_num)


def parse_releases(raw_json: object) -> List[ReleaseRecord]:
    if not isinstance(raw_json, list):
        return []

    records: List[ReleaseRecord] = []
    for raw_item in cast(List[object], raw_json):
        if not isinstance(raw_item, dict):
            continue
        item = cast(Dict[str, object], raw_item)
        if bool(item.get("draft", False)):
            continue
        tag_obj = item.get("tag_name")
        if not isinstance(tag_obj, str) or not VERSION_RE.match(tag_obj.strip()):
            continue
        tag = tag_obj.strip()
        version = tag[1:] if tag.startswith("v") else tag
        prerelease = bool(item.get("prerelease", False))
        published_obj = item.get("published_at")
        published_at = published_obj if isinstance(published_obj, str) else ""

        assets_list: List[AssetRecord] = []
        raw_assets = item.get("assets")
        if isinstance(raw_assets, list):
            for raw_asset_obj in cast(List[object], raw_assets):
                if not isinstance(raw_asset_obj, dict):
                    continue
                raw_asset = cast(Dict[str, object], raw_asset_obj)
                name_obj = raw_asset.get("name")
                url_obj = raw_asset.get("browser_download_url")
                if isinstance(name_obj, str) and isinstance(url_obj, str):
                    assets_list.append(AssetRecord(name=name_obj, url=url_obj))

        records.append(
            ReleaseRecord(
                tag=tag,
                version=version,
                prerelease=prerelease,
                published_at=published_at,
                assets=tuple(assets_list),
            )
        )

    records.sort(key=lambda r: (semver_key(r.tag), r.published_at), reverse=True)
    return records


def find_latest_asset(releases: List[ReleaseRecord], suffix: str) -> Optional[Tuple[ReleaseRecord, AssetRecord]]:
    for release in releases:
        expected_name = f"qVanta-{release.version}{suffix}"
        for asset in release.assets:
            if asset.name == expected_name:
                return (release, asset)
    return None


def replace_asset_references(text: str, suffix: str, asset: AssetRecord) -> str:
    escaped_suffix = re.escape(suffix)
    url_pattern = re.compile(
        rf"https://github\.com/ish4ra/qVanta/releases/download/v[^/\"'\s)]+/qVanta-[^/\"'\s)]+{escaped_suffix}"
    )
    text = url_pattern.sub(asset.url, text)

    filename_pattern = re.compile(rf"qVanta-[0-9A-Za-z._-]+{escaped_suffix}")
    text = filename_pattern.sub(asset.name, text)
    return text


def sync_readme_text(readme_text: str, releases: List[ReleaseRecord]) -> str:
    if not releases:
        return readme_text

    latest = releases[0]
    updated = readme_text

    for suffix in ASSET_SUFFIXES.values():
        resolved = find_latest_asset(releases, suffix)
        if resolved is not None:
            _, asset = resolved
            updated = replace_asset_references(updated, suffix, asset)

    # Update top release shield badge (Pre-Release vs Release)
    if latest.prerelease:
        badge_url = "https://img.shields.io/github/v/release/ish4ra/qVanta?include_prereleases&label=Pre-Release&color=1F766D&style=flat-square"
        badge_alt = "Latest Pre-Release"
        banner_prefix = f"**Public Pre-Release (`{latest.tag}`):**"
    else:
        badge_url = "https://img.shields.io/github/v/release/ish4ra/qVanta?label=Release&color=1F766D&style=flat-square"
        badge_alt = "Latest Release"
        banner_prefix = f"**Latest Release (`{latest.tag}`):**"

    updated = re.sub(
        r'<img src="https://img\.shields\.io/github/v/release/ish4ra/qVanta\?[^"]*" alt="Latest (?:Pre-)?Release">',
        f'<img src="{badge_url}" alt="{badge_alt}">',
        updated,
    )

    updated = re.sub(
        r"\*\*(?:Public Pre-Release|Latest Release) \(`v[^`]+`\):\*\*",
        banner_prefix,
        updated,
    )

    # Update Android section tag labels to the newest release containing Android APKs (or latest overall)
    android_resolved = find_latest_asset(releases, ASSET_SUFFIXES["android_arm64"])
    android_tag = android_resolved[0].tag if android_resolved is not None else latest.tag
    updated = re.sub(
        r"## Android & Android TV \(`v[^`]+` — 100% FOSS\)",
        f"## Android & Android TV (`{android_tag}` — 100% FOSS)",
        updated,
    )
    updated = re.sub(
        r"- \*\*Direct APK Downloads \(`v[^`]+`\):\*\*",
        f"- **Direct APK Downloads (`{android_tag}`):**",
        updated,
    )

    return updated


def sync_obtainium_text(obtainium_text: str, releases: List[ReleaseRecord]) -> str:
    if not releases:
        return obtainium_text

    has_stable_android = any(
        (not rel.prerelease)
        and any(asset.name.endswith(".apk") for asset in rel.assets)
        for rel in releases
    )
    include_prereleases = not has_stable_android

    raw_parsed: object = json.loads(obtainium_text)
    if not isinstance(raw_parsed, dict):
        return obtainium_text
    parsed = cast(Dict[str, object], raw_parsed)
    raw_settings = parsed.get("additionalSettings")
    if not isinstance(raw_settings, str):
        return obtainium_text
    raw_settings_obj: object = json.loads(raw_settings)
    if not isinstance(raw_settings_obj, dict):
        return obtainium_text
    settings_obj = cast(Dict[str, object], raw_settings_obj)

    if settings_obj.get("includePrereleases") == include_prereleases:
        return obtainium_text

    settings_obj["includePrereleases"] = include_prereleases
    parsed["additionalSettings"] = json.dumps(settings_obj, separators=(",", ":"))
    return json.dumps(parsed, indent=2) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description="Sync qVanta README download buttons to the latest GitHub Releases.")
    parser.add_argument("--releases-json", required=True, help="Path to GitHub Releases API JSON file")
    parser.add_argument("--readme", default="README.md", help="Path to README.md")
    parser.add_argument("--obtainium", default="dist/android/qvanta-obtainium.json", help="Path to Obtainium JSON")
    args = parser.parse_args()

    releases_path = Path(str(args.releases_json))
    readme_path = Path(str(args.readme))
    obtainium_path = Path(str(args.obtainium))

    raw_json: object = json.loads(releases_path.read_text(encoding="utf-8"))
    releases = parse_releases(raw_json)
    if not releases:
        return

    if readme_path.exists():
        original_readme = readme_path.read_text(encoding="utf-8")
        new_readme = sync_readme_text(original_readme, releases)
        if new_readme != original_readme:
            readme_path.write_text(new_readme, encoding="utf-8")

    if obtainium_path.exists():
        original_obt = obtainium_path.read_text(encoding="utf-8")
        new_obt = sync_obtainium_text(original_obt, releases)
        if new_obt != original_obt:
            obtainium_path.write_text(new_obt, encoding="utf-8")


if __name__ == "__main__":
    main()
