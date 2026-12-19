# IEM Alert Monitor — Windows 7 / 8 / 8.1 / 10 / 11 Edition

A standalone native **Win32 C99** executable built with **zero external runtime dependencies** (no Python, no .NET, no WebView2, no VC++ Redistributable required). It targets **`_WIN32_WINNT=0x0601` (Windows 7 SP1)** and runs cleanly on Windows 7, 8, 8.1, 10, and 11 (both 32-bit `x86` and 64-bit `x64` builds).

## Features

- Direct **IEM & IEMBot** HTTPS polling via WinHTTP (with explicit TLS 1.2 enabled for Windows 7 SP1!)
- Full US catalog downloaded & cached in `%APPDATA%\IEMAlertMonitor\` (122 WFOs, 3,284 counties/parishes, 4,779 forecast zones)
- Native **System Tray** (`Shell_NotifyIconW`) with 4 custom multi-size icons (`normal`, `advisory`, `urgent`, `paused`) and automatic `TaskbarCreated` recovery
- **Do Not Disturb / Quiet Hours / Focus Assist bypass** for urgent warnings:
  - Uses `NIIF_ERROR` and omits `NIIF_RESPECT_QUIET_TIME`
  - Plays synthesized PCM WAV sirens directly through WinMM (`PlaySoundW` with instant stop)
  - Opens an optional always-on-top flashing **Urgent Alert Popup Window** with one-click **Stop Alarm & Acknowledge**
- **Weather Enthusiast Mode** checkbox in the header unlocks:
  - Additional watched counties & explicit forecast zones (`XXZ###`)
  - National Center rooms (`spcchat`, `wpcchat`, `nhcchat`, state-filtered `botstalk`)
  - Granular 48-product AFOS/PIL table (`Enable`, `Priority`, `Scope` + `Severe Only` / `Defaults` presets)
  - VTEC action filters (`NEW`, `UPG`, `EXA`, `EXB`, `EXT`, `CON`, `COR`, `CAN`, `EXP`, `ROU`)
  - IBW escalation rules (Emergency, PDS, Observed Tornado, Destructive/Catastrophic, Considerable, Wind/Hail thresholds), SVR significance gate, ASOS min gust
  - Custom PIL allowlist/denylist, custom `.wav` tone picker, poll interval, SBW sync, raw NWS text auto-fetch, Quiet Hours with urgent override, CSV history export
- Single-instance protection and optional login autostart (`HKCU\Software\Microsoft\Windows\CurrentVersion\Run`)

## Windows 7 SP1 TLS 1.2 Note

`weather.im` and `mesonet.agron.iastate.edu` require TLS 1.2. This app explicitly enables `WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2`. On a fresh/unpatched Windows 7 SP1 install, ensure Microsoft update **KB3140245** (TLS 1.2 default protocol update / EasyFix 51044) is installed so Windows Schannel supports TLS 1.2.

## Building

### With MSVC + CMake (Windows)

```bat
cmake -S windows -B windows\build-x64 -A x64
cmake --build windows\build-x64 --config Release
ctest --test-dir windows\build-x64 -C Release --output-on-failure
```

For 32-bit Windows 7 (`x86`):
```bat
cmake -S windows -B windows\build-x86 -A Win32
cmake --build windows\build-x86 --config Release
```

### Cross-compiling from Linux with MinGW-w64

```bash
./windows/build_mingw.sh x64
./windows/build_mingw.sh x86
```

Prebuilt `IEMAlertMonitor-win64.exe` and `IEMAlertMonitor-win32.exe` binaries are automatically produced by GitHub Actions on every push and release tag.
