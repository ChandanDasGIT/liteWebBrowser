#!/usr/bin/env bash
# Installs LiteWeb for you: the packages it needs (Arch: pacman, Fedora: dnf; only the missing ones,
# with sudo), then a release build of it, its menu entry and its icon under ~/.local.
#   ./install.sh                          everything (asks for your password only if packages are missing)
#   ./install.sh --skip-deps              without checking packages
#   PREFIX=/usr/local ./install.sh        for every user (uses sudo to copy the files)
set -e
cd "$(dirname "$(readlink -f "$0")")"

if [ "$EUID" -eq 0 ] && [ -z "$PREFIX" ]; then
  echo "Please run without sudo (./install.sh). It asks for your password only to install missing packages."
  exit 1
fi

PREFIX="${PREFIX:-$HOME/.local}"
BUILD_DIR="build-install"
SKIP_DEPS=0
[ "$1" = "--skip-deps" ] && SKIP_DEPS=1

as_root() {
  if [ "$EUID" -eq 0 ]; then "$@"; else sudo "$@"; fi
}

# ---- packages: only the missing ones ----
if [ "$SKIP_DEPS" -eq 0 ]; then
  if command -v pacman &> /dev/null; then
    PACKAGES=(qt6-webengine qt6-declarative nlohmann-json cmake ninja rust mpv yt-dlp)
    MISSING=($(pacman -T "${PACKAGES[@]}" || true))
    if [ "${#MISSING[@]}" -gt 0 ]; then
      echo "Installing missing packages: ${MISSING[*]}"
      as_root pacman -S --needed --noconfirm "${MISSING[@]}"
    fi
  elif command -v dnf &> /dev/null; then
    PACKAGES=(qt6-qtwebengine-devel qt6-qtdeclarative-devel qt6-qtbase-devel json-devel cmake ninja-build gcc-c++
              rust cargo mpv yt-dlp)
    MISSING=()
    for package in "${PACKAGES[@]}"; do
      rpm -q "$package" &> /dev/null || MISSING+=("$package")
    done
    if [ "${#MISSING[@]}" -gt 0 ]; then
      echo "Installing missing packages: ${MISSING[*]}"
      as_root dnf install -y "${MISSING[@]}"
    fi
  else
    echo "This script knows pacman (Arch) and dnf (Fedora). Please install these yourself, then run"
    echo "./install.sh --skip-deps:"
    echo "  Qt 6.8+ (Quick, Quick Controls, WebEngine, Network, D-Bus), nlohmann-json, CMake, Ninja,"
    echo "  a C++20 compiler, Rust with cargo, mpv and yt-dlp."
    exit 1
  fi
fi

# ---- build ----
cmake -B "$BUILD_DIR" -S . -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build "$BUILD_DIR" --parallel

# ---- install: sudo only when the folder is not yours ----
mkdir -p "$PREFIX" 2> /dev/null || true
if [ -w "$PREFIX" ]; then
  cmake --install "$BUILD_DIR"
else
  as_root cmake --install "$BUILD_DIR"
fi

# Update the desktop and icon caches
if command -v update-desktop-database &> /dev/null; then
  update-desktop-database "$PREFIX/share/applications" 2> /dev/null || true
fi
if command -v gtk-update-icon-cache &> /dev/null; then
  gtk-update-icon-cache -f -t "$PREFIX/share/icons/hicolor" 2> /dev/null || true
fi

echo "LiteWeb installed successfully! Start it from your app menu or with: liteweb"
case ":$PATH:" in
  *":$PREFIX/bin:"*) ;;
  *) echo "Note: $PREFIX/bin is not in your PATH, so typing 'liteweb' will not find it (the app menu works)." ;;
esac
