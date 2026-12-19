#!/usr/bin/env bash
set -euo pipefail

APP_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
ICON_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/scalable/apps"
AUTOSTART_FILE="${XDG_CONFIG_HOME:-$HOME/.config}/autostart/io.github.iemalerttray.desktop"

rm -f "$APP_DIR/io.github.iemalerttray.desktop" "$AUTOSTART_FILE"
rm -f "$ICON_DIR/iem-alert-tray"*.svg

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$APP_DIR" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q "${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor" >/dev/null 2>&1 || true
fi

echo "Removed desktop entry, autostart entry, and icons."
echo "User data (if you want to remove it too): ~/.config/iem-alert-tray and ~/.local/share/iem-alert-tray"
