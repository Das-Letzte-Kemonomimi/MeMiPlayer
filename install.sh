#!/usr/bin/env bash
# ==============================================================================
# MeMiPlayer — Universal Linux Installer (mirrors Auralune's install.sh workflow)
# Supports dual installation channels: Stable (memiplayer) and Dev (memiplayer-dev)
# Works across all Linux distributions (Arch, Ubuntu, Debian, Fedora, openSUSE, etc.)
# ==============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" 2>/dev/null && pwd || echo "")"
REPO="Das-Letzte-Kemonomimi/MeMiPlayer"
GITHUB_API="https://api.github.com/repos/${REPO}/releases"

VERSION="1.0.1"
if [[ -n "$SCRIPT_DIR" && -f "$SCRIPT_DIR/VERSION" ]]; then
    DETECTED_VER="$(tr -d '[:space:]' < "$SCRIPT_DIR/VERSION" || true)"
    if [[ -n "$DETECTED_VER" ]]; then
        VERSION="$DETECTED_VER"
    fi
fi

# Determine channel: 'dev' or 'stable' (default: 'stable' for safe curl invocations)
CHANNEL="stable"

if [[ -n "$SCRIPT_DIR" ]] && command -v git &>/dev/null; then
    CURRENT_GIT_BRANCH="$(git -C "$SCRIPT_DIR" rev-parse --abbrev-ref HEAD 2>/dev/null || echo "")"
    if [[ "$CURRENT_GIT_BRANCH" == "dev" || "$CURRENT_GIT_BRANCH" == "develop" ]]; then
        CHANNEL="dev"
    elif [[ "$CURRENT_GIT_BRANCH" == "main" || "$CURRENT_GIT_BRANCH" == "master" ]]; then
        CHANNEL="stable"
    fi
fi

if [[ "${MEMIPLAYER_CHANNEL:-}" == "dev" || "${CHANNEL:-}" == "dev" ]]; then
    CHANNEL="dev"
elif [[ "${MEMIPLAYER_CHANNEL:-}" == "stable" || "${CHANNEL:-}" == "stable" ]]; then
    CHANNEL="stable"
fi

ACTION="install"
for arg in "$@"; do
    case "$arg" in
        --dev) CHANNEL="dev" ;;
        --stable) CHANNEL="stable" ;;
        --uninstall|-u) ACTION="uninstall" ;;
        --help|-h) ACTION="help" ;;
        *)
            echo "Unknown option: $arg" >&2
            exit 2
            ;;
    esac
done

BOLD="\033[1m"
GREEN="\033[1;32m"
BLUE="\033[1;34m"
PURPLE="\033[1;35m"
CYAN="\033[1;36m"
YELLOW="\033[1;33m"
RED="\033[1;31m"
RESET="\033[0m"

INSTALL_DIR="${HOME}/.local/bin"
APPS_DIR="${HOME}/.local/share/applications"
ICONS_SCALABLE_DIR="${HOME}/.local/share/icons/hicolor/scalable/apps"

if [[ "$CHANNEL" == "dev" ]]; then
    APP_NAME="MeMiPlayer (Dev)"
    APP_ID="memiplayer-dev"
    BIN_NAME="memiplayer-dev"
    DATA_DIR="${HOME}/.local/share/memiplayer-dev"
    APPIMAGE_DEST="${DATA_DIR}/memiplayer-dev.AppImage"
    LAUNCHER_DEST="${INSTALL_DIR}/memiplayer-dev"
    DESKTOP_DEST="${APPS_DIR}/memiplayer-dev.desktop"
    ICON_NAME="memiplayer-dev"
    GITHUB_BRANCH="dev"
else
    APP_NAME="MeMiPlayer"
    APP_ID="memiplayer"
    BIN_NAME="memiplayer"
    DATA_DIR="${HOME}/.local/share/memiplayer"
    APPIMAGE_DEST="${DATA_DIR}/memiplayer.AppImage"
    LAUNCHER_DEST="${INSTALL_DIR}/memiplayer"
    DESKTOP_DEST="${APPS_DIR}/memiplayer.desktop"
    ICON_NAME="memiplayer"
    GITHUB_BRANCH="main"
fi

show_help() {
    echo -e "${PURPLE}🎬 MeMiPlayer — Universal Linux Installer${RESET}"
    echo ""
    echo "Usage:"
    echo "  ./install.sh                Install or update MeMiPlayer (auto-selects channel)"
    echo "  ./install.sh --dev          Install Development channel side-by-side (memiplayer-dev)"
    echo "  ./install.sh --stable       Force install Stable channel (memiplayer)"
    echo "  ./install.sh --uninstall    Uninstall current channel"
    echo "  ./install.sh --uninstall --dev     Uninstall only Development channel"
    echo "  ./install.sh --uninstall --stable  Uninstall only Stable channel"
    echo "  ${BIN_NAME} --uninstall     Same, from the installed launcher"
    echo "  ./install.sh --help         Show this help"
    echo ""
    echo "One-line curl install:"
    echo "  curl -fsSL https://raw.githubusercontent.com/${REPO}/main/install.sh | bash"
    echo "  curl -fsSL https://raw.githubusercontent.com/${REPO}/dev/install.sh | bash -s -- --dev"
}

if [[ "$ACTION" == "help" ]]; then
    show_help
    exit 0
fi

if [[ "$ACTION" == "uninstall" ]]; then
    echo -e "${PURPLE}🎬 === Uninstalling ${APP_NAME} (${APP_ID}) === 🎬${RESET}"
    rm -rf "$DATA_DIR"
    rm -f "$LAUNCHER_DEST" "$DESKTOP_DEST" "${ICONS_SCALABLE_DIR}/${ICON_NAME}.svg"
    if command -v update-desktop-database &>/dev/null; then
        update-desktop-database "$APPS_DIR" 2>/dev/null || true
    fi
    if command -v gtk-update-icon-cache &>/dev/null; then
        gtk-update-icon-cache -f -t "${HOME}/.local/share/icons/hicolor" 2>/dev/null || true
    fi
    echo -e "${GREEN}✅ ${APP_NAME} has been removed from your system.${RESET}"
    exit 0
fi

echo -e ""
echo -e "${PURPLE}🎬 ========================================================== 🎬${RESET}"
echo -e "${BOLD}      ${APP_NAME} — Universal Linux Installer      ${RESET}"
echo -e "${CYAN}   Channel: ${BOLD}${CHANNEL^^}${RESET}${CYAN} • Version: ${BOLD}v${VERSION}${RESET}${CYAN} • Qt 6 + libmpv/FFmpeg   ${RESET}"
echo -e "${PURPLE}🎬 ========================================================== 🎬${RESET}"
echo -e ""

ARCH=$(uname -m)
if [[ "$ARCH" != "x86_64" && "$ARCH" != "amd64" ]]; then
    echo -e "${RED}❌ Error: CPU architecture $ARCH is not supported. Required: x86_64 / amd64.${RESET}"
    exit 1
fi

mkdir -p "$INSTALL_DIR" "$DATA_DIR" "$APPS_DIR" "$ICONS_SCALABLE_DIR"

# Locate local AppImage if running from a built tree
SOURCE_APPIMAGE=""
if [[ "$CHANNEL" == "dev" ]]; then
    for candidate in \
        "${SCRIPT_DIR:+$SCRIPT_DIR/dist/MeMiPlayer_${VERSION}_amd64.AppImage}" \
        "${SCRIPT_DIR:+$SCRIPT_DIR/dist/MeMiPlayer-dev-x86_64.AppImage}" \
        "./dist/MeMiPlayer_${VERSION}_amd64.AppImage" \
        "./dist/MeMiPlayer-dev-x86_64.AppImage" \
        "./MeMiPlayer-dev.AppImage"; do
        if [[ -n "$candidate" && -f "$candidate" ]]; then
            SOURCE_APPIMAGE="$candidate"
            break
        fi
    done
else
    for candidate in \
        "${SCRIPT_DIR:+$SCRIPT_DIR/dist/MeMiPlayer_${VERSION}_amd64.AppImage}" \
        "./dist/MeMiPlayer_${VERSION}_amd64.AppImage" \
        "./MeMiPlayer.AppImage"; do
        if [[ -n "$candidate" && -f "$candidate" ]]; then
            SOURCE_APPIMAGE="$candidate"
            break
        fi
    done
fi

if [[ -n "$SOURCE_APPIMAGE" ]]; then
    echo -e "${GREEN}📦 Found local AppImage package:${RESET} $SOURCE_APPIMAGE"
    cp "$SOURCE_APPIMAGE" "$APPIMAGE_DEST"
    chmod +x "$APPIMAGE_DEST"
else
    echo -e "${BLUE}🔍 Fetching release assets from GitHub (${REPO})...${RESET}"
    DOWNLOAD_URL=""

    if [[ "$CHANNEL" == "dev" ]]; then
        RELEASE_JSON=$(curl -sSf "${GITHUB_API}/tags/dev-build" 2>/dev/null || curl -sSf "${GITHUB_API}/tags/dev" 2>/dev/null || echo "")
        if [[ -n "$RELEASE_JSON" ]]; then
            DOWNLOAD_URL=$(echo "$RELEASE_JSON" | grep "browser_download_url" | grep -i "\.AppImage\"" | head -n 1 | cut -d '"' -f 4 || echo "")
        fi
        if [[ -z "$DOWNLOAD_URL" ]]; then
            DEV_DIRECT="https://github.com/${REPO}/releases/download/dev-build/MeMiPlayer-dev-x86_64.AppImage"
            if curl -sIf "$DEV_DIRECT" 2>/dev/null | grep -qiE 'HTTP/.* [23][0-9][0-9]'; then
                DOWNLOAD_URL="$DEV_DIRECT"
            fi
        fi
        if [[ -z "$DOWNLOAD_URL" ]]; then
            echo -e "${RED}❌ Error: No development AppImage found under tag 'dev-build'.${RESET}"
            echo -e "${YELLOW}💡 Run 'bash packaging/appimage/build-appimage.sh' or wait for CI on 'dev'.${RESET}"
            exit 1
        fi
    else
        LATEST_JSON=$(curl -sSf "${GITHUB_API}/latest" 2>/dev/null || echo "")
        if [[ -n "$LATEST_JSON" ]]; then
            TAG_NAME=$(echo "$LATEST_JSON" | grep '"tag_name":' | head -n 1 | cut -d '"' -f 4 || echo "v${VERSION}")
            DETECTED_TAG_VER="${TAG_NAME#v}"
            if [[ -n "$DETECTED_TAG_VER" ]]; then
                VERSION="$DETECTED_TAG_VER"
            fi
            DOWNLOAD_URL=$(echo "$LATEST_JSON" | grep "browser_download_url" | grep -i "\.AppImage\"" | head -n 1 | cut -d '"' -f 4 || echo "")
        fi
        if [[ -z "$DOWNLOAD_URL" ]]; then
            DOWNLOAD_URL="https://github.com/${REPO}/releases/download/v${VERSION}/MeMiPlayer_${VERSION}_amd64.AppImage"
        fi
    fi

    echo -e "${BLUE}⬇️  Downloading ${APP_NAME} AppImage...${RESET}"
    echo -e "${CYAN}   URL: ${DOWNLOAD_URL}${RESET}"

    TMP_APPIMAGE=$(mktemp "${DATA_DIR}/${APP_ID}.download.XXXXXX")
    DOWNLOAD_SUCCESS=false
    if command -v curl &>/dev/null; then
        if curl -fLC - --progress-bar -o "$TMP_APPIMAGE" "$DOWNLOAD_URL"; then
            DOWNLOAD_SUCCESS=true
        fi
    elif command -v wget &>/dev/null; then
        if wget --show-progress -q -O "$TMP_APPIMAGE" "$DOWNLOAD_URL"; then
            DOWNLOAD_SUCCESS=true
        fi
    else
        echo -e "${RED}❌ Error: 'curl' or 'wget' is required.${RESET}"
        rm -f "$TMP_APPIMAGE"
        exit 1
    fi

    if [[ "$DOWNLOAD_SUCCESS" != true || ! -s "$TMP_APPIMAGE" ]]; then
        echo -e "${RED}❌ Error: Failed to download AppImage from: ${DOWNLOAD_URL}${RESET}"
        rm -f "$TMP_APPIMAGE"
        exit 1
    fi

    mv "$TMP_APPIMAGE" "$APPIMAGE_DEST"
    chmod +x "$APPIMAGE_DEST"
fi

echo -e "${BLUE}⚙️  Configuring ${APP_NAME} launcher (${LAUNCHER_DEST})...${RESET}"
cat > "$LAUNCHER_DEST" <<EOF
#!/usr/bin/env bash
# ${APP_NAME} smart launcher with automatic FUSE 2 fallback
APPIMAGE="${APPIMAGE_DEST}"
export MEMIPLAYER_CHANNEL="${CHANNEL}"

if [ "\${1:-}" = "--uninstall" ]; then
    echo "Uninstalling ${APP_NAME}..."
    rm -rf "${DATA_DIR}"
    rm -f "${DESKTOP_DEST}" "${ICONS_SCALABLE_DIR}/${ICON_NAME}.svg"
    command -v update-desktop-database &>/dev/null && update-desktop-database "${APPS_DIR}" 2>/dev/null || true
    command -v gtk-update-icon-cache &>/dev/null && gtk-update-icon-cache -f -t "${HOME}/.local/share/icons/hicolor" 2>/dev/null || true
    rm -f "${LAUNCHER_DEST}"
    echo "${APP_NAME} has been removed. User settings in ~/.config/MeMiPlayer were kept."
    exit 0
fi

if [ ! -f "\$APPIMAGE" ]; then
    echo "Error: Could not find ${APP_NAME} AppImage at \$APPIMAGE" >&2
    exit 1
fi

HAS_FUSE=0
if command -v fusermount &>/dev/null && (ldconfig -p 2>/dev/null | grep -q "libfuse\\.so\\.2" || [ -e /usr/lib/libfuse.so.2 ] || [ -e /usr/lib64/libfuse.so.2 ] || [ -e /usr/lib/x86_64-linux-gnu/libfuse.so.2 ]); then
    HAS_FUSE=1
fi

if [ "\$HAS_FUSE" -eq 1 ]; then
    exec "\$APPIMAGE" "\$@"
else
    if "\$APPIMAGE" --appimage-version &>/dev/null 2>&1; then
        exec "\$APPIMAGE" "\$@"
    else
        exec "\$APPIMAGE" --appimage-extract-and-run "\$@"
    fi
fi
EOF
chmod +x "$LAUNCHER_DEST"

echo -e "${BLUE}🎨 Installing application icon...${RESET}"
if [[ -n "$SCRIPT_DIR" && -f "$SCRIPT_DIR/resources/icons/memiplayer.svg" ]]; then
    cp "$SCRIPT_DIR/resources/icons/memiplayer.svg" "${ICONS_SCALABLE_DIR}/${ICON_NAME}.svg"
else
    curl -sSf -o "${ICONS_SCALABLE_DIR}/${ICON_NAME}.svg" \
        "https://raw.githubusercontent.com/${REPO}/${GITHUB_BRANCH}/resources/icons/memiplayer.svg" 2>/dev/null || true
fi

echo -e "${BLUE}📑 Creating desktop entry (${DESKTOP_DEST})...${RESET}"
cat > "$DESKTOP_DEST" <<EOF
[Desktop Entry]
Type=Application
Name=${APP_NAME}
GenericName=Universal Media Player
GenericName[pl]=Uniwersalny Odtwarzacz Multimediów
Comment=Lightweight universal media player powered by Qt 6 and libmpv/FFmpeg [${CHANNEL^^}]
Comment[pl]=Lekki uniwersalny odtwarzacz multimedialny oparty o Qt 6 i libmpv/FFmpeg [${CHANNEL^^}]
Exec=${LAUNCHER_DEST} %U
Icon=${ICON_NAME}
Terminal=false
StartupWMClass=MeMiPlayer
Categories=AudioVideo;Video;Audio;Player;Qt;
MimeType=video/mp4;video/x-matroska;video/webm;video/x-msvideo;video/quicktime;video/x-flv;video/mpeg;video/mp2t;audio/mpeg;audio/flac;audio/ogg;audio/opus;audio/wav;audio/aac;audio/x-m4a;audio/x-scpls;application/xspf+xml;
EOF
chmod +x "$DESKTOP_DEST"

if command -v update-desktop-database &>/dev/null; then
    update-desktop-database "$APPS_DIR" 2>/dev/null || true
fi
if command -v gtk-update-icon-cache &>/dev/null; then
    gtk-update-icon-cache -f -t "${HOME}/.local/share/icons/hicolor" 2>/dev/null || true
fi

echo -e ""
echo -e "${GREEN}✨ ========================================================== ✨${RESET}"
echo -e "${BOLD}${GREEN}🎉 ${APP_NAME} v${VERSION} installed successfully!${RESET}"
echo -e "${CYAN}🎬 Launch from your application menu (${APP_NAME}) or terminal:${RESET} ${BOLD}${BIN_NAME}${RESET}"

if [[ ":$PATH:" != *":$HOME/.local/bin:"* && ":$PATH:" != *":$HOME/.local/bin"* ]]; then
    echo -e ""
    echo -e "${YELLOW}💡 Note: ~/.local/bin is not in your PATH.${RESET}"
    echo -e "${YELLOW}   Add this to ~/.bashrc or ~/.zshrc:${RESET}"
    echo -e "   ${BOLD}export PATH=\"\$HOME/.local/bin:\$PATH\"${RESET}"
fi
echo -e "${GREEN}✨ ========================================================== ✨${RESET}"
echo -e ""
