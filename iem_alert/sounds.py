"""Synthesized alert tones and cancellable PipeWire/PulseAudio playback."""

from __future__ import annotations

import math
import shutil
import struct
import subprocess
import threading
import wave
from pathlib import Path
from typing import Any

from .constants import SOUNDS_DIR

SAMPLE_RATE = 44100


def _envelope(t: float, dur: float, attack: float = 0.015, release: float = 0.035) -> float:
    if t < attack:
        return t / max(attack, 1e-6)
    if t > dur - release:
        return max(0.0, (dur - t) / max(release, 1e-6))
    return 1.0


def _write_wav(path: Path, samples: list[float]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            clamped = max(-0.98, min(0.98, s))
            frames.extend(struct.pack("<h", int(clamped * 32767)))
        wf.writeframes(bytes(frames))


def _tone(freq: float, dur: float, amp: float = 0.45, attack: float = 0.015, release: float = 0.04) -> list[float]:
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        env = _envelope(t, dur, attack, release)
        val = math.sin(2.0 * math.pi * freq * t)
        out.append(val * amp * env)
    return out


def _silence(dur: float) -> list[float]:
    return [0.0] * int(SAMPLE_RATE * dur)


def _dual_tone(f1: float, f2: float, dur: float, amp: float = 0.55) -> list[float]:
    """Dual-frequency tone with subtle odd-harmonic punch so it cuts through ambient noise."""
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        env = _envelope(t, dur, 0.008, 0.025)
        raw = (
            0.46 * math.sin(2.0 * math.pi * f1 * t)
            + 0.46 * math.sin(2.0 * math.pi * f2 * t)
            + 0.08 * math.sin(2.0 * math.pi * f1 * 3.0 * t)
        )
        out.append(raw * amp * env)
    return out


def _synthesize_normal() -> list[float]:
    # Gentle two-note chime (C5 -> G5)
    out: list[float] = []
    s1 = _tone(523.25, 0.14, 0.36, 0.01, 0.06)
    s2 = _tone(783.99, 0.24, 0.34, 0.01, 0.12)
    out.extend(s1)
    out.extend(_silence(0.03))
    out.extend(s2)
    return out


def _synthesize_watch() -> list[float]:
    # Clear 3-note attention pulse (F5 -> A5 -> C6)
    out: list[float] = []
    for f, d in [(698.46, 0.14), (880.0, 0.14), (1046.5, 0.28)]:
        out.extend(_tone(f, d, 0.46, 0.01, 0.06))
        out.extend(_silence(0.04))
    return out


def _synthesize_urgent_siren() -> list[float]:
    # Punchy sweeping alternating warning siren (~2.2s cycle)
    out: list[float] = []
    for _ in range(3):
        n = int(SAMPLE_RATE * 0.32)
        for i in range(n):
            t = i / SAMPLE_RATE
            phase = t / 0.32
            freq = 640.0 + 460.0 * math.sin(math.pi * phase)
            env = _envelope(t, 0.32, 0.008, 0.018)
            val = (
                0.70 * math.sin(2.0 * math.pi * freq * t)
                + 0.22 * math.sin(2.0 * math.pi * (freq * 1.5) * t)
                + 0.08 * math.sin(2.0 * math.pi * (freq * 2.0) * t)
            )
            out.append(val * 0.80 * env)
        n2 = int(SAMPLE_RATE * 0.22)
        for i in range(n2):
            t = i / SAMPLE_RATE
            env = _envelope(t, 0.22, 0.005, 0.015)
            val = 0.5 * math.sin(2.0 * math.pi * 960.0 * t) + 0.5 * math.sin(2.0 * math.pi * 853.0 * t)
            out.append(val * 0.82 * env)
        out.extend(_silence(0.08))
    return out


def _synthesize_urgent_eas() -> list[float]:
    # Classic NOAA/EAS-inspired 853 Hz + 960 Hz dual attention tone bursts (~2.4s)
    out: list[float] = []
    out.extend(_dual_tone(853.0, 960.0, 0.70, 0.82))
    out.extend(_silence(0.10))
    out.extend(_dual_tone(853.0, 960.0, 0.70, 0.82))
    out.extend(_silence(0.10))
    out.extend(_dual_tone(853.0, 960.0, 0.70, 0.82))
    return out


def _synthesize_emergency_alarm() -> list[float]:
    # Rapid unmistakable high-priority klaxon for Tornado/Flash Flood Emergency & PDS
    out: list[float] = []
    for _ in range(4):
        out.extend(_dual_tone(853.0, 960.0, 0.20, 0.90))
        out.extend(_silence(0.04))
        out.extend(_dual_tone(1120.0, 1480.0, 0.20, 0.90))
        out.extend(_silence(0.05))
    return out


def ensure_default_sounds(sounds_dir: Path = SOUNDS_DIR) -> dict[str, Path]:
    paths = {
        "normal": sounds_dir / "normal.wav",
        "watch": sounds_dir / "watch.wav",
        "siren": sounds_dir / "urgent_siren.wav",
        "eas": sounds_dir / "urgent_eas.wav",
        "alarm": sounds_dir / "emergency_alarm.wav",
    }
    generators = {
        "normal": _synthesize_normal,
        "watch": _synthesize_watch,
        "siren": _synthesize_urgent_siren,
        "eas": _synthesize_urgent_eas,
        "alarm": _synthesize_emergency_alarm,
    }
    sounds_dir.mkdir(parents=True, exist_ok=True)
    for key, p in paths.items():
        if not p.exists() or p.stat().st_size < 100:
            _write_wav(p, generators[key]())
    return paths


class SoundPlayer:
    """Thread-safe cancellable audio player preferring PipeWire pw-play."""

    def __init__(self) -> None:
        self.paths = ensure_default_sounds()
        self._lock = threading.Lock()
        self._cancel_event = threading.Event()
        self._proc: subprocess.Popen[bytes] | None = None
        self._thread: threading.Thread | None = None
        self._pw_play = shutil.which("pw-play")
        self._paplay = shutil.which("paplay")
        self._aplay = shutil.which("aplay")
        self._ffmpeg = shutil.which("ffmpeg")
        self.is_playing = False

    def stop(self) -> None:
        self._cancel_event.set()
        with self._lock:
            proc = self._proc
            self._proc = None
        if proc and proc.poll() is None:
            try:
                proc.terminate()
                proc.wait(timeout=0.5)
            except Exception:
                try:
                    proc.kill()
                except Exception:
                    pass
        self.is_playing = False

    def _build_cmd(self, file_path: Path, volume: float) -> list[str] | None:
        vol = max(0.0, min(1.0, float(volume)))
        if self._pw_play:
            return [
                self._pw_play,
                "--media-role", "Notification",
                f"--volume={vol:.3f}",
                str(file_path),
            ]
        if self._paplay:
            pa_vol = int(vol * 65536)
            return [self._paplay, f"--volume={pa_vol}", str(file_path)]
        if self._aplay and file_path.suffix.lower() == ".wav":
            return [self._aplay, "-q", str(file_path)]
        return None

    def play_file(self, file_path: Path, volume: float = 0.85, repeats: int = 1, gap_sec: float = 0.35) -> None:
        if not file_path.exists():
            return
        self.stop()
        self._cancel_event.clear()
        self.is_playing = True
        repeats = max(1, min(8, int(repeats)))

        def _worker() -> None:
            try:
                for idx in range(repeats):
                    if self._cancel_event.is_set():
                        break
                    cmd = self._build_cmd(file_path, volume)
                    if not cmd:
                        break
                    try:
                        proc = subprocess.Popen(
                            cmd,
                            stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL,
                        )
                        with self._lock:
                            self._proc = proc
                        while proc.poll() is None:
                            if self._cancel_event.wait(0.08):
                                proc.terminate()
                                break
                    except OSError:
                        break
                    if idx + 1 < repeats and self._cancel_event.wait(gap_sec):
                        break
            finally:
                with self._lock:
                    self._proc = None
                self.is_playing = False

        t = threading.Thread(target=_worker, daemon=True)
        self._thread = t
        t.start()

    def play_tier(self, tier: str, audio_cfg: dict[str, Any], is_emergency: bool = False) -> None:
        """Play the configured tone for 'normal', 'high' (watch), or 'urgent'."""
        if tier == "urgent":
            if not audio_cfg.get("urgent_enabled", True):
                return
            custom = (audio_cfg.get("emergency_sound") if is_emergency else "") or audio_cfg.get("urgent_sound") or ""
            if custom and Path(custom).exists():
                path = Path(custom)
            elif is_emergency:
                path = self.paths["alarm"]
            else:
                style = audio_cfg.get("urgent_tone_style", "siren")
                path = self.paths.get(style, self.paths["siren"])
            self.play_file(
                path,
                volume=float(audio_cfg.get("urgent_volume", 0.95)),
                repeats=int(audio_cfg.get("urgent_repeats", 3)) + (1 if is_emergency else 0),
                gap_sec=0.25 if is_emergency else 0.40,
            )
        elif tier == "high":
            if not audio_cfg.get("watch_enabled", True):
                return
            custom = audio_cfg.get("watch_sound") or ""
            path = Path(custom) if custom and Path(custom).exists() else self.paths["watch"]
            self.play_file(path, volume=float(audio_cfg.get("watch_volume", 0.80)), repeats=1)
        elif tier == "normal":
            if not audio_cfg.get("normal_enabled", True):
                return
            custom = audio_cfg.get("normal_sound") or ""
            path = Path(custom) if custom and Path(custom).exists() else self.paths["normal"]
            self.play_file(path, volume=float(audio_cfg.get("normal_volume", 0.70)), repeats=1)
