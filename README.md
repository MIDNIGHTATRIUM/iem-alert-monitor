# IEM Alert Monitor

A simple, fast, utilitarian cross-platform weather alert tray monitor powered directly by **Iowa Environmental Mesonet (IEM)** and **IEMBot** — with **no API keys required**.

- **Linux (`iem_alert/`)**: Native **GTK4 + libadwaita** desktop app with a pure `Gio.DBus` `StatusNotifierItem` tray icon, PipeWire audio alerts, and GNOME Do Not Disturb bypass via freedesktop `CRITICAL` urgency.
- **Windows 7 – 11 (`windows/`)**: Standalone native **Win32 C99** `.exe` targeting `_WIN32_WINNT=0x0601` (Windows 7 SP1+) with zero external runtime dependencies (no Python, no .NET, no WebView2, no VC++ Redistributable), WinHTTP TLS 1.2 support, `Shell_NotifyIconW` tray icon, WinMM WAV alert playback, and Quiet Hours / Focus Assist bypass.

## Shared Features

- **Real-time IEM / IEMBot backend**
  - Incremental per-WFO JSON polling (`https://weather.im/iembot-json/room/{wfo}chat?seqnum={seq}`)
  - Silent initial room seeding (no alert storm on startup)
  - Cached full US catalog: **122 NWS WFOs**, **3,284 counties/parishes**, and **4,779 forecast zones** (`WFO.geojson` & `/api/1/nws/ugcs.json`)
  - Active Storm-Based Warning polygon sync (`geojson/sbw.geojson`)
  - Raw NWS text fetcher & UGC/IBW parser (`/api/1/nwstext/{product_id}` — expands multi-line ranges like `IAZ004>007-` / `044>046-`, extracts Tornado/Flash Flood Emergency, PDS, Observed Tornado, Damage Threat, wind/hail tags, hazard, impact, storm motion)
- **Urgent Alert Tones & Do Not Disturb Bypass**
  - Synthesizes distinct PCM WAV tones (`normal`, `watch`, `siren`, `eas`, `alarm`) with independent volume & repeat controls and instant cancellation
  - Always-on-top / high-visibility **Urgent Popup Alert Window** with one-click **Stop Alarm & Acknowledge**
  - Built-in **Test Alert Pipeline** (`Normal`, `Watch`, `70mph SVR`, `Tornado Warn`, `TOR Emergency`)
- **Simple Mode ↔ Weather Enthusiast Mode Toggle**
  - **Simple Mode**: Pick your County (auto-adds its WFO & auto-links matching forecast zone for winter/wind/fog alerts), pick WFOs, toggle broad product categories.
  - **Enthusiast Mode**: Multi-county + explicit `XXZ###` forecast zones, national center IEMBot rooms (`spcchat`, `wpcchat`, `nhcchat`, state-filtered `botstalk`), 48-product AFOS/PIL matrix (per-product Enable / Priority / Scope + quick presets), VTEC action filters, IBW auto-escalation rules, SVR significance gate, ASOS min gust threshold, custom PIL allow/denylist, custom `.wav`/audio files, Quiet Hours with urgent override, poll interval / SBW / raw text toggles, and CSV/JSON history export.

## Linux Quick Start (GTK4 + libadwaita)

Requires system Python with `PyGObject`, `GTK 4`, `libadwaita 1`, and `pw-play`/`paplay` (PipeWire or PulseAudio). On GNOME Shell, enable `appindicatorsupport` for the system tray icon.

```bash
./install.sh                  # Installs desktop launcher & icons dynamically for this path
./iem-alert-tray              # Launch GUI + tray icon
./iem-alert-tray --background # Start silently in the system tray
./uninstall.sh                # Remove desktop launcher, autostart entry, and icons
```

Config & history:
- `~/.config/iem-alert-tray/config.json`
- `~/.local/share/iem-alert-tray/alerts.db`
- `~/.local/share/iem-alert-tray/catalog.json`
- `~/.local/share/iem-alert-tray/sounds/`

## Windows 7 / 8 / 8.1 / 10 / 11 Quick Start

Download `IEMAlertMonitor-win64.exe` or `IEMAlertMonitor-win32.exe` from the [Releases](../../releases) page (built automatically by GitHub Actions on every `v*` tag), or build from source — see [windows/README.md](windows/README.md).

> **Windows 7 SP1 note:** `weather.im` and `mesonet.agron.iastate.edu` require TLS 1.2. The app explicitly requests TLS 1.2 via WinHTTP; unpatched Windows 7 SP1 systems need Microsoft update **KB3140245** installed.

## Running Tests

```bash
# Python unit tests (Linux GTK4 backend/parser/rules/storage/sounds)
python3 -m unittest discover -s tests -v

# Portable C99 core tests (Windows backend parser/JSON/UGC/IBW/rules/WAV)
gcc -std=c99 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined \
  windows/src/json_mini.c windows/src/core.c windows/src/wav_gen.c \
  windows/tests/test_core.c -lm -o test_core && ./test_core && rm -f test_core
```

## License

MIT — see [LICENSE](LICENSE).
