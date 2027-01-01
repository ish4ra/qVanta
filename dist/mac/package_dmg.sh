#!/usr/bin/env bash
# Package qVanta.app into a signed, compressed Apple Silicon (arm64) macOS .dmg
# Usage:
#   dist/mac/package_dmg.sh --app build/qbittorrent.app --output dist/qVanta-5.3.1.10-macos-arm64.dmg

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

APP_INPUT=""
OUTPUT_DMG=""
APP_NAME="qVanta"
VOLUME_NAME="qVanta"
APP_VERSION=""
MACDEPLOYQT_BIN=""
VOLUME_ICON="${SCRIPT_DIR}/qVanta-Dark.icns"
TAHOE_ICON_DIR="${SCRIPT_DIR}/AppIcon.icon"
SIGN_IDENTITY="-"
EXPECTED_ARCH="arm64"
SKIP_DEPLOY=0

usage() {
    cat <<EOF
Usage: $(basename "$0") --app <path/to/qbittorrent.app> [options]

Options:
  --app <path>            Path to built .app bundle (required)
  --output <path>         Output .dmg file path (default: ./qVanta-<version>-macos-<arch>.dmg)
  --app-name <name>       Packaged app bundle display name without .app (default: qVanta)
  --volume-name <name>    Mounted DMG volume name (default: qVanta)
  --version <ver>         Version string for output filename (default: read from Info.plist)
  --macdeployqt <path>    Path to macdeployqt binary (default: auto-detect on PATH)
  --icon <path>           Path to .icns file for DMG volume icon
  --tahoe-icon <path>     Path to macOS Tahoe AppIcon.icon bundle (compiled when actool supports it)
  --sign-identity <id>    codesign identity (default: "-" for ad-hoc Apple Silicon signing)
  --arch <arch>           Expected binary architecture slice (default: arm64; pass "any" to skip)
  --skip-deploy           Skip macdeployqt (assume bundle is already self-contained)
  -h, --help              Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --app)
            APP_INPUT="$2"
            shift 2
            ;;
        --output)
            OUTPUT_DMG="$2"
            shift 2
            ;;
        --app-name)
            APP_NAME="$2"
            shift 2
            ;;
        --volume-name)
            VOLUME_NAME="$2"
            shift 2
            ;;
        --version)
            APP_VERSION="$2"
            shift 2
            ;;
        --macdeployqt)
            MACDEPLOYQT_BIN="$2"
            shift 2
            ;;
        --icon)
            VOLUME_ICON="$2"
            shift 2
            ;;
        --tahoe-icon)
            TAHOE_ICON_DIR="$2"
            shift 2
            ;;
        --sign-identity)
            SIGN_IDENTITY="$2"
            shift 2
            ;;
        --arch)
            EXPECTED_ARCH="$2"
            shift 2
            ;;
        --skip-deploy)
            SKIP_DEPLOY=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Error: Unknown argument: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

if [[ "$(uname -s)" != "Darwin" ]]; then
    echo "Error: package_dmg.sh must be run on macOS." >&2
    exit 1
fi

if [[ -z "${APP_INPUT}" || ! -d "${APP_INPUT}" ]]; then
    echo "Error: Valid --app bundle directory is required (got: '${APP_INPUT}')." >&2
    exit 1
fi

INFO_PLIST_SRC="${APP_INPUT}/Contents/Info.plist"
if [[ ! -f "${INFO_PLIST_SRC}" ]]; then
    echo "Error: Missing Info.plist inside '${APP_INPUT}'." >&2
    exit 1
fi

if [[ -z "${APP_VERSION}" ]]; then
    APP_VERSION="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "${INFO_PLIST_SRC}" 2>/dev/null || echo "0.0.0")"
fi

if [[ -z "${OUTPUT_DMG}" ]]; then
    OUTPUT_DMG="${PWD}/${APP_NAME}-${APP_VERSION}-macos-${EXPECTED_ARCH}.dmg"
fi

OUTPUT_DIR="$(cd "$(dirname "${OUTPUT_DMG}")" 2>/dev/null && pwd || true)"
if [[ -z "${OUTPUT_DIR}" ]]; then
    mkdir -p "$(dirname "${OUTPUT_DMG}")"
    OUTPUT_DIR="$(cd "$(dirname "${OUTPUT_DMG}")" && pwd)"
fi
OUTPUT_DMG="${OUTPUT_DIR}/$(basename "${OUTPUT_DMG}")"

WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/qvanta-dmg.XXXXXX")"
cleanup() {
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

DMG_STAGE="${WORK_DIR}/dmg-stage"
STAGED_APP="${DMG_STAGE}/${APP_NAME}.app"
mkdir -p "${DMG_STAGE}"

echo "==> Staging ${APP_INPUT} -> ${STAGED_APP}"
ditto "${APP_INPUT}" "${STAGED_APP}"

RESOURCES_DIR="${STAGED_APP}/Contents/Resources"
mkdir -p "${RESOURCES_DIR}"

# Ensure both finalized Horizon Light and Dark .icns resources exist in the bundle
if [[ ! -f "${RESOURCES_DIR}/qbittorrent_mac.icns" && -f "${SCRIPT_DIR}/qbittorrent_mac.icns" ]]; then
    cp "${SCRIPT_DIR}/qbittorrent_mac.icns" "${RESOURCES_DIR}/qbittorrent_mac.icns"
fi
if [[ ! -f "${RESOURCES_DIR}/qVanta-Dark.icns" && -f "${SCRIPT_DIR}/qVanta-Dark.icns" ]]; then
    cp "${SCRIPT_DIR}/qVanta-Dark.icns" "${RESOURCES_DIR}/qVanta-Dark.icns"
fi

# Deploy Qt frameworks and plugins
if [[ "${SKIP_DEPLOY}" -eq 0 ]]; then
    if [[ -z "${MACDEPLOYQT_BIN}" ]]; then
        MACDEPLOYQT_BIN="$(command -v macdeployqt || true)"
    fi
    if [[ -z "${MACDEPLOYQT_BIN}" || ! -x "${MACDEPLOYQT_BIN}" ]]; then
        echo "Error: macdeployqt not found. Pass --macdeployqt or add Qt bin/ to PATH." >&2
        exit 1
    fi
    echo "==> Running macdeployqt (${MACDEPLOYQT_BIN})"
    "${MACDEPLOYQT_BIN}" "${STAGED_APP}" -no-strip -always-overwrite
fi

# macOS Tahoe Icon Composer (.icon) compilation when supported by host Xcode actool
if [[ -d "${TAHOE_ICON_DIR}" ]] && command -v xcrun >/dev/null 2>&1; then
    ACTOOL_OUT="${WORK_DIR}/actool-out"
    mkdir -p "${ACTOOL_OUT}"
    ACTOOL_DEV_DIR="${DEVELOPER_DIR:-}"
    if [[ -z "${ACTOOL_DEV_DIR}" ]]; then
        ACTOOL_DEV_DIR="$(xcode-select -p 2>/dev/null || true)"
    fi
    XCODE_MAJOR=0
    if command -v xcodebuild >/dev/null 2>&1; then
        XCODE_MAJOR="$(DEVELOPER_DIR="${ACTOOL_DEV_DIR}" xcodebuild -version 2>/dev/null | awk '/^Xcode / {split($2, v, "."); print v[1]; exit}' || echo 0)"
        XCODE_MAJOR="${XCODE_MAJOR:-0}"
    fi
    if [[ "${XCODE_MAJOR}" -lt 26 ]]; then
        while IFS= read -r candidate; do
            [[ -d "${candidate}" ]] || continue
            cand_major="$(DEVELOPER_DIR="${candidate}" xcodebuild -version 2>/dev/null | awk '/^Xcode / {split($2, v, "."); print v[1]; exit}' || echo 0)"
            if [[ "${cand_major:-0}" -ge 26 ]]; then
                ACTOOL_DEV_DIR="${candidate}"
                XCODE_MAJOR="${cand_major}"
                echo "==> Selected Xcode ${XCODE_MAJOR} for .icon compilation: ${ACTOOL_DEV_DIR}"
                break
            fi
        done < <(find /Applications -maxdepth 1 \( -type d -o -type l \) -name 'Xcode_2[6-9]*.app' -print 2>/dev/null | sort -V -r | sed 's|$|/Contents/Developer|')
    fi
    echo "==> Compiling macOS Tahoe Icon Composer bundle (${TAHOE_ICON_DIR}, Xcode major: ${XCODE_MAJOR})"
    ACTOOL_LOG="${ACTOOL_OUT}/actool.log"
    if DEVELOPER_DIR="${ACTOOL_DEV_DIR}" xcrun actool "${TAHOE_ICON_DIR}" \
        --compile "${ACTOOL_OUT}" \
        --output-format human-readable-text \
        --notices --warnings --errors \
        --output-partial-info-plist "${ACTOOL_OUT}/assetcatalog_generated_info.plist" \
        --app-icon AppIcon \
        --include-all-app-icons \
        --enable-on-demand-resources NO \
        --development-region en \
        --target-device mac \
        --minimum-deployment-target 13.0 \
        --platform macosx < /dev/null > "${ACTOOL_LOG}" 2>&1; then
        cat "${ACTOOL_LOG}"
        if [[ -f "${ACTOOL_OUT}/Assets.car" ]]; then
            echo "==> Bundling compiled macOS Tahoe Assets.car from AppIcon.icon"
            cp "${ACTOOL_OUT}/Assets.car" "${RESOURCES_DIR}/Assets.car"
            /usr/libexec/PlistBuddy -c 'Delete :CFBundleIconName' "${STAGED_APP}/Contents/Info.plist" 2>/dev/null || true
            /usr/libexec/PlistBuddy -c 'Add :CFBundleIconName string AppIcon' "${STAGED_APP}/Contents/Info.plist"
            if DEVELOPER_DIR="${ACTOOL_DEV_DIR}" xcrun --find assetutil >/dev/null 2>&1; then
                echo "==> Verifying Assets.car entries"
                DEVELOPER_DIR="${ACTOOL_DEV_DIR}" xcrun assetutil --info "${RESOURCES_DIR}/Assets.car" | head -n 50 || true
            fi
        elif [[ "${XCODE_MAJOR}" -ge 26 ]]; then
            echo "Error: Xcode ${XCODE_MAJOR} actool exited 0 but did not produce Assets.car from ${TAHOE_ICON_DIR}." >&2
            exit 1
        else
            echo "==> Host actool (Xcode ${XCODE_MAJOR}) did not emit Assets.car; using bundled Horizon Light/Dark .icns assets"
        fi
    else
        cat "${ACTOOL_LOG}" >&2 || true
        if [[ "${XCODE_MAJOR}" -ge 26 ]]; then
            echo "Error: Xcode ${XCODE_MAJOR} actool failed to compile ${TAHOE_ICON_DIR}." >&2
            exit 1
        fi
        echo "==> Host actool (Xcode ${XCODE_MAJOR}) does not compile .icon bundles; using bundled Horizon Light/Dark .icns assets"
    fi
fi

# Verify executable and architecture slice
EXEC_NAME="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "${STAGED_APP}/Contents/Info.plist")"
EXEC_PATH="${STAGED_APP}/Contents/MacOS/${EXEC_NAME}"
if [[ ! -x "${EXEC_PATH}" ]]; then
    echo "Error: Main executable not found or not executable: ${EXEC_PATH}" >&2
    exit 1
fi

ARCHS="$(lipo -archs "${EXEC_PATH}")"
echo "==> Detected binary architectures: ${ARCHS}"
if [[ "${EXPECTED_ARCH}" != "any" ]] && ! grep -qw "${EXPECTED_ARCH}" <<<"${ARCHS}"; then
    echo "Error: Expected architecture '${EXPECTED_ARCH}' not found in '${ARCHS}'." >&2
    exit 1
fi

# Clean extended attributes and perform inside-out ad-hoc (or identity) code signing
echo "==> Signing ${STAGED_APP} (identity: ${SIGN_IDENTITY})"
xattr -cr "${STAGED_APP}"

# 1. Sign all nested dylibs and shared objects
while IFS= read -r -d '' bin_file; do
    codesign --force --sign "${SIGN_IDENTITY}" "${bin_file}"
done < <(find "${STAGED_APP}/Contents" -type f \( -name '*.dylib' -o -name '*.so' \) -print0)

# 2. Sign nested frameworks
if [[ -d "${STAGED_APP}/Contents/Frameworks" ]]; then
    while IFS= read -r -d '' fw_dir; do
        codesign --force --sign "${SIGN_IDENTITY}" "${fw_dir}"
    done < <(find "${STAGED_APP}/Contents/Frameworks" -maxdepth 2 -type d -name '*.framework' -print0)
fi

# 3. Sign main executable and app bundle
codesign --force --sign "${SIGN_IDENTITY}" "${EXEC_PATH}"
codesign --force --sign "${SIGN_IDENTITY}" "${STAGED_APP}"

echo "==> Verifying code signature"
codesign --verify --deep --strict --verbose=2 "${STAGED_APP}"

# Prepare DMG contents: qVanta.app + Applications symlink + optional custom volume icon
ln -s /Applications "${DMG_STAGE}/Applications"

if [[ -f "${VOLUME_ICON}" ]]; then
    cp "${VOLUME_ICON}" "${DMG_STAGE}/.VolumeIcon.icns"
    if command -v SetFile >/dev/null 2>&1; then
        SetFile -a C "${DMG_STAGE}" || true
    fi
fi

# Build compressed UDZO DMG with retry logic for transient macOS disk image lockouts
rm -f "${OUTPUT_DMG}" "${OUTPUT_DMG}.sha256"
echo "==> Creating compressed DMG: ${OUTPUT_DMG}"
PACKAGE_RETRY=0
MAX_RETRIES=4
while true; do
    if hdiutil create \
        -volname "${VOLUME_NAME}" \
        -srcfolder "${DMG_STAGE}" \
        -ov \
        -fs HFS+ \
        -format UDZO \
        -imagekey zlib-level=9 \
        "${OUTPUT_DMG}"; then
        break
    fi
    PACKAGE_RETRY=$((PACKAGE_RETRY + 1))
    if [[ "${PACKAGE_RETRY}" -ge "${MAX_RETRIES}" ]]; then
        echo "Error: hdiutil create failed after ${MAX_RETRIES} attempts." >&2
        exit 1
    fi
    echo "Retrying hdiutil create (${PACKAGE_RETRY}/${MAX_RETRIES})..."
    sleep 5
done

echo "==> Verifying DMG integrity"
hdiutil verify "${OUTPUT_DMG}"

SHA_FILE="${OUTPUT_DMG}.sha256"
(
    cd "$(dirname "${OUTPUT_DMG}")"
    shasum -a 256 "$(basename "${OUTPUT_DMG}")" > "$(basename "${SHA_FILE}")"
)

DMG_SIZE="$(du -h "${OUTPUT_DMG}" | awk '{print $1}')"
echo ""
echo "========================================================================"
echo " qVanta macOS DMG Packaging Complete"
echo "========================================================================"
echo " Output:       ${OUTPUT_DMG} (${DMG_SIZE})"
echo " SHA-256:      $(cat "${SHA_FILE}")"
echo " Architecture: ${ARCHS}"
echo " Signing:      ${SIGN_IDENTITY} (verified --deep --strict)"
echo " Repo root:    ${REPO_ROOT}"
if [[ "${SIGN_IDENTITY}" == "-" ]]; then
    echo ""
    echo " Note (ad-hoc signed build without paid Apple Developer ID):"
    echo " If macOS Gatekeeper blocks first launch after dragging to /Applications:"
    echo "   xattr -dr com.apple.quarantine /Applications/${APP_NAME}.app"
fi
echo "========================================================================"
