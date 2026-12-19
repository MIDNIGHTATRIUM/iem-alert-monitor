#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
ICON_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/scalable/apps"

chmod +x "$ROOT/iem-alert-tray"
mkdir -p "$APP_DIR" "$ICON_DIR"

cp "$ROOT/data/icons/"*.svg "$ICON_DIR/"
sed "s|@EXEC@|$ROOT/iem-alert-tray|g" "$ROOT/data/io.github.iemalerttray.desktop.in" > "$APP_DIR/io.github.iemalerttray.desktop"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$APP_DIR" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q "${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor" >/dev/null 2>&1 || true
fi

echo "Installed IEM Alert Monitor desktop entry and icons."
echo "Run directly with: $ROOT/iem-alert-tray (or add --background to start in tray)."
