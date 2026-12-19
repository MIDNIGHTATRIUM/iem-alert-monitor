#!/usr/bin/env bash
set -euo pipefail

# Cross-compile standalone Windows 7+ EXE from Linux using MinGW-w64
# Requires: mingw-w64-gcc (x86_64-w64-mingw32-gcc and/or i686-w64-mingw32-gcc)
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ARCH="${1:-x64}"

if [[ "$ARCH" == "x86" ]]; then
    PREFIX="i686-w64-mingw32"
    OUT="$ROOT/build-x86/IEMAlertMonitor-win32.exe"
else
    PREFIX="x86_64-w64-mingw32"
    OUT="$ROOT/build-x64/IEMAlertMonitor-win64.exe"
fi

mkdir -p "$(dirname "$OUT")"
"${PREFIX}-windres" "$ROOT/res/app.rc" -O coff -o "$(dirname "$OUT")/app.res"
"${PREFIX}-gcc" -std=c99 -O2 -Wall -Wextra \
    -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DUNICODE -D_UNICODE \
    "$ROOT/src/json_mini.c" \
    "$ROOT/src/core.c" \
    "$ROOT/src/wav_gen.c" \
    "$ROOT/src/win_http.c" \
    "$ROOT/src/win_audio.c" \
    "$ROOT/src/win_app.c" \
    "$(dirname "$OUT")/app.res" \
    -municode -mwindows -static -static-libgcc \
    -lcomctl32 -lcomdlg32 -lshell32 -ladvapi32 -lwinhttp -lwinmm -luser32 -lgdi32 -lole32 -lm \
    -o "$OUT"

echo "Built $OUT"
