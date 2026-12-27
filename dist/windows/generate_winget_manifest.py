#!/usr/bin/env python3
"""Generate WinGet package manifests for a qVanta Windows x64 GitHub Release."""

import argparse
from pathlib import Path


def render_version_manifest(version: str) -> str:
    return (
        "# yaml-language-server: $schema=https://aka.ms/winget-manifest.version.1.9.0.schema.json\n"
        "PackageIdentifier: ish4ra.qVanta\n"
        f"PackageVersion: {version}\n"
        "DefaultLocale: en-US\n"
        "ManifestType: version\n"
        "ManifestVersion: 1.9.0\n"
    )


def render_locale_manifest(version: str) -> str:
    return (
        "# yaml-language-server: $schema=https://aka.ms/winget-manifest.defaultLocale.1.9.0.schema.json\n"
        "PackageIdentifier: ish4ra.qVanta\n"
        f"PackageVersion: {version}\n"
        "PackageLocale: en-US\n"
        "Publisher: Ishara Lakshan\n"
        "PublisherUrl: https://github.com/ish4ra\n"
        "PublisherSupportUrl: https://github.com/ish4ra/qVanta/issues\n"
        "PackageName: qVanta\n"
        "PackageUrl: https://github.com/ish4ra/qVanta\n"
        "License: GPL-2.0-or-later\n"
        "LicenseUrl: https://github.com/ish4ra/qVanta/blob/main/COPYING\n"
        "ShortDescription: Modern dark-first BitTorrent client with 15 zero-restart live themes.\n"
        "Description: >-\n"
        "  qVanta is a modern, dark-first cross-platform BitTorrent client built on\n"
        "  qBittorrent Enhanced Edition, Qt 6, and libtorrent-rasterbar featuring\n"
        "  15 built-in live themes, Ctrl+K Command Palette, Windows 11 Mica/Acrylic\n"
        "  DWM backdrop integration, and a matching 15-theme WebUI.\n"
        "Tags:\n"
        "  - bittorrent\n"
        "  - p2p\n"
        "  - torrent\n"
        "  - qbittorrent\n"
        "  - foss\n"
        f"ReleaseNotesUrl: https://github.com/ish4ra/qVanta/releases/tag/v{version}\n"
        "ManifestType: defaultLocale\n"
        "ManifestVersion: 1.9.0\n"
    )


def render_installer_manifest(version: str, installer_sha256: str) -> str:
    url = (
        f"https://github.com/ish4ra/qVanta/releases/download/v{version}/"
        f"qVanta-{version}-windows-x64-setup.exe"
    )
    return (
        "# yaml-language-server: $schema=https://aka.ms/winget-manifest.installer.1.9.0.schema.json\n"
        "PackageIdentifier: ish4ra.qVanta\n"
        f"PackageVersion: {version}\n"
        "InstallerType: nullsoft\n"
        "Scope: machine\n"
        "UpgradeBehavior: install\n"
        "FileExtensions:\n"
        "  - torrent\n"
        "Protocols:\n"
        "  - magnet\n"
        "Installers:\n"
        "  - Architecture: x64\n"
        f"    InstallerUrl: {url}\n"
        f"    InstallerSha256: {installer_sha256.upper()}\n"
        "ManifestType: installer\n"
        "ManifestVersion: 1.9.0\n"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate WinGet manifests for qVanta.")
    parser.add_argument("--version", required=True, help="Release version without leading v (e.g. 0.2.0-beta.1)")
    parser.add_argument("--sha256", required=True, help="SHA-256 hex digest of qVanta-<version>-windows-x64-setup.exe")
    parser.add_argument("--out-dir", required=True, help="Output directory for generated YAML files")
    args = parser.parse_args()

    version = str(args.version)
    sha256 = str(args.sha256)
    out = Path(str(args.out_dir))
    out.mkdir(parents=True, exist_ok=True)
    (out / "ish4ra.qVanta.yaml").write_text(render_version_manifest(version), encoding="utf-8")
    (out / "ish4ra.qVanta.locale.en-US.yaml").write_text(render_locale_manifest(version), encoding="utf-8")
    (out / "ish4ra.qVanta.installer.yaml").write_text(
        render_installer_manifest(version, sha256), encoding="utf-8"
    )


if __name__ == "__main__":
    main()
