#!/usr/bin/env bash
# Removes LiteWeb from ~/.local (or PREFIX, as it was installed). Your settings, tabs, bookmarks,
# history and saved passwords stay unless you answer yes when asked.
#   ./uninstall.sh
#   PREFIX=/usr/local ./uninstall.sh      for an install for every user (uses sudo to remove the files)
set -e

if [ "$EUID" -eq 0 ] && [ -z "$PREFIX" ]; then
  echo "Please run without sudo (./uninstall.sh)."
  exit 1
fi

PREFIX="${PREFIX:-$HOME/.local}"
FILES=("$PREFIX/bin/liteweb" "$PREFIX/share/applications/LiteWeb.desktop"
       "$PREFIX/share/icons/hicolor/scalable/apps/LiteWeb.svg")

echo "Uninstalling LiteWeb..."
if [ -w "$PREFIX/bin" ] || [ ! -e "$PREFIX/bin" ]; then
  rm -f "${FILES[@]}"
elif [ "$EUID" -eq 0 ]; then
  rm -f "${FILES[@]}"
else
  sudo rm -f "${FILES[@]}"
fi

if command -v update-desktop-database &> /dev/null; then
  update-desktop-database "$PREFIX/share/applications" 2> /dev/null || true
fi
if command -v gtk-update-icon-cache &> /dev/null; then
  gtk-update-icon-cache -f -t "$PREFIX/share/icons/hicolor" 2> /dev/null || true
fi

# ---- your own data ----
CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}/LiteWeb"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}/LiteWeb"
CACHE="${XDG_CACHE_HOME:-$HOME/.cache}/LiteWeb"
if [ -e "$CONFIG" ] || [ -e "$DATA" ] || [ -e "$CACHE" ]; then
  read -r -p "Also delete your LiteWeb settings, tabs, bookmarks, history and saved passwords? [y/N] " answer
  if [ "$answer" = "y" ] || [ "$answer" = "Y" ]; then
    rm -rf "$CONFIG" "$DATA" "$CACHE"
    # The saved passwords' key in the system keyring.
    if command -v secret-tool &> /dev/null; then
      secret-tool clear application LiteWeb 2> /dev/null || true
    fi
    echo "Your LiteWeb data was deleted."
  else
    echo "Your LiteWeb data was kept."
  fi
fi

echo "LiteWeb uninstalled successfully."
