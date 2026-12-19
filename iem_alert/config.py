"""Configuration persistence with deep defaults and autostart management."""

from __future__ import annotations

import copy
import json
import os
import re
import tempfile
from pathlib import Path
from typing import Any

from .constants import (
    APP_ID,
    APP_NAME,
    AUTOSTART_DIR,
    AUTOSTART_FILE,
    CONFIG_DIR,
    CONFIG_FILE,
    ENTHUSIAST_PRODUCTS,
    LAUNCHER_PATH,
    SIMPLE_GROUPS,
    VTEC_ACTIONS,
)


def default_config() -> dict[str, Any]:
    simple_products = {g["id"]: bool(g["default"]) for g in SIMPLE_GROUPS}
    enthusiast_rules = {
        key: {
            "enabled": bool(default_en),
            "priority": default_prio,
            "scope": default_scope,
        }
        for key, _label, _cat, default_en, default_prio, default_scope in ENTHUSIAST_PRODUCTS
    }
    vtec_actions = {code: bool(default_on) for code, _desc, default_on in VTEC_ACTIONS}

    return {
        "enthusiast_mode": False,
        "paused": False,
        # Location
        "primary_county": None,  # {"ugc": "IAC153", "name": "Polk", "state": "IA", "wfo": "DMX"}
        "auto_link_zone": True,  # Match same-name forecast zone in Simple Mode
        "watched_counties": [],  # Extra {"ugc", "name", "state", "wfo"} for Enthusiast Mode
        "watched_zones": [],     # Explicit forecast zones XXZ### for Enthusiast Mode
        "wfos": [],              # ["DMX", ...]
        "simple_scope": "county",  # "county" | "county_plus_urgent_wfo" | "wfo"
        # National center rooms (Enthusiast Mode)
        "national_rooms": {
            "spc": False,
            "wpc": False,
            "nhc": False,
            "botstalk": False,
        },
        # Simple product toggles
        "simple_products": simple_products,
        # Enthusiast granular product rules
        "enthusiast_products": enthusiast_rules,
        "vtec_actions": vtec_actions,
        "custom_pil_allow": "",  # Comma-separated regex/prefixes
        "custom_pil_block": "",  # Comma-separated regex/prefixes
        # IBW / Escalation & Threshold rules (Enthusiast Mode)
        "ibw": {
            "escalate_emergency": True,
            "escalate_pds": True,
            "escalate_observed_tornado": True,
            "escalate_considerable": False,
            "escalate_destructive": True,
            "escalate_wind_mph": 70,
            "escalate_hail_in": 1.75,
            "svr_only_significant": False,
            "svr_min_wind_mph": 58,
            "svr_min_hail_in": 1.0,
            "asos_min_gust_mph": 50,
            "filter_national_by_state": True,
        },
        # Notifications & DND
        "notifications": {
            "enabled": True,
            "bypass_dnd": True,
            "urgent_popup_window": True,
            "persistent_urgent": True,
            "show_vtec_in_body": True,
            "include_wmo_headers": False,
            "dedupe_window_sec": 90,
            "quiet_hours_enabled": False,
            "quiet_start": "22:30",
            "quiet_end": "07:00",
            "quiet_allow_urgent": True,
        },
        # Audio settings
        "audio": {
            "normal_enabled": True,
            "normal_volume": 0.70,
            "normal_sound": "",  # Empty -> built-in synthesized normal.wav
            "watch_enabled": True,
            "watch_volume": 0.80,
            "watch_sound": "",   # Empty -> built-in watch.wav
            "urgent_enabled": True,
            "urgent_volume": 0.95,
            "urgent_repeats": 3,
            "urgent_sound": "",  # Empty -> built-in urgent_siren.wav
            "emergency_sound": "",  # Empty -> built-in emergency_alarm.wav
            "urgent_tone_style": "siren",  # "siren" | "eas" | "alarm"
        },
        # Tray & App behavior
        "app": {
            "close_to_tray": True,
            "start_hidden": False,
            "autostart": False,
            "poll_interval_sec": 15,
            "sbw_poll_interval_sec": 30,
            "enable_sbw_sync": True,
            "auto_fetch_nwstext": True,
            "max_history": 2000,
            "window_width": 980,
            "window_height": 680,
        },
        # Per-room seqnum cache persisted across restarts (avoid re-notifying)
        "room_seqnums": {},
    }


def _deep_merge(base: dict[str, Any], override: dict[str, Any]) -> dict[str, Any]:
    out = copy.deepcopy(base)
    for k, v in override.items():
        if k in out and isinstance(out[k], dict) and isinstance(v, dict):
            out[k] = _deep_merge(out[k], v)
        else:
            out[k] = v
    return out


class ConfigStore:
    def __init__(self, path: Path = CONFIG_FILE):
        self.path = path
        self.data: dict[str, Any] = default_config()
        self.load()

    def load(self) -> dict[str, Any]:
        defaults = default_config()
        if self.path.exists():
            try:
                raw = json.loads(self.path.read_text(encoding="utf-8"))
                if isinstance(raw, dict):
                    self.data = _deep_merge(defaults, raw)
                    return self.data
            except (OSError, json.JSONDecodeError):
                pass
        self.data = defaults
        return self.data

    def save(self) -> None:
        self.path.parent.mkdir(parents=True, exist_ok=True)
        payload = json.dumps(self.data, indent=2, sort_keys=False)
        fd, tmp = tempfile.mkstemp(prefix=".config-", suffix=".json", dir=str(self.path.parent))
        try:
            with os.fdopen(fd, "w", encoding="utf-8") as fh:
                fh.write(payload)
                fh.flush()
                os.fsync(fh.fileno())
            os.replace(tmp, self.path)
        except Exception:
            try:
                os.unlink(tmp)
            except OSError:
                pass
            raise

    def get(self, *keys: str, default: Any = None) -> Any:
        cur: Any = self.data
        for k in keys:
            if not isinstance(cur, dict) or k not in cur:
                return default
            cur = cur[k]
        return cur

    def set(self, *keys_and_value: Any) -> None:
        *keys, value = keys_and_value
        cur = self.data
        for k in keys[:-1]:
            if k not in cur or not isinstance(cur[k], dict):
                cur[k] = {}
            cur = cur[k]
        cur[keys[-1]] = value
        self.save()

    def sync_autostart(self, enabled: bool) -> None:
        self.set("app", "autostart", bool(enabled))
        if enabled:
            AUTOSTART_DIR.mkdir(parents=True, exist_ok=True)
            content = (
                "[Desktop Entry]\n"
                "Type=Application\n"
                f"Name={APP_NAME}\n"
                "Comment=Background NWS weather alert monitor powered by IEM & IEMBot\n"
                f"Exec={LAUNCHER_PATH} --background\n"
                "Icon=iem-alert-tray\n"
                "Terminal=false\n"
                "X-GNOME-Autostart-enabled=true\n"
                f"StartupWMClass={APP_ID}\n"
            )
            AUTOSTART_FILE.write_text(content, encoding="utf-8")
        else:
            try:
                AUTOSTART_FILE.unlink()
            except FileNotFoundError:
                pass

    def watched_ugcs(
        self, catalog_zones: list[dict[str, Any]] | None = None
    ) -> tuple[set[str], set[tuple[str, str]]]:
        """Return (ugc_codes, county_name_state_pairs) matching user's configured areas."""
        ugcs: set[str] = set()
        name_states: set[tuple[str, str]] = set()
        items = []
        if self.data.get("primary_county"):
            items.append(self.data["primary_county"])
        if self.data.get("enthusiast_mode"):
            items.extend(self.data.get("watched_counties", []))
            items.extend(self.data.get("watched_zones", []))

        for item in items:
            ugc = (item.get("ugc") or "").upper()
            name = (item.get("name") or "").strip().lower()
            state = (item.get("state") or "").strip().upper()
            if ugc:
                ugcs.add(ugc)
            if name and state:
                name_states.add((name, state))

        # Auto-link matching same-name forecast zone for county entries (critical for WSW/NPW/SPS!)
        if self.data.get("auto_link_zone", True) and catalog_zones:
            base_items = [self.data["primary_county"]] if self.data.get("primary_county") else []
            if self.data.get("enthusiast_mode"):
                base_items.extend(self.data.get("watched_counties", []))
            target_names = {
                (it.get("name", "").strip().lower(), it.get("state", "").strip().upper())
                for it in base_items
                if it and (it.get("ugc") or "")[2:3].upper() == "C"
            }
            patterns = [
                (re.compile(rf"\b{re.escape(cn)}\b"), cs)
                for cn, cs in target_names
                if cn and len(cn) >= 3
            ]
            for z in catalog_zones:
                zn = (z.get("name") or "").strip().lower()
                zs = (z.get("state") or "").strip().upper()
                if (zn, zs) in target_names:
                    ugcs.add(z["ugc"].upper())
                else:
                    for pat, cs in patterns:
                        if zs == cs and pat.search(zn):
                            ugcs.add(z["ugc"].upper())
                            break

        return ugcs, name_states

    def watched_states(self) -> set[str]:
        states: set[str] = set()
        if self.data.get("primary_county", None):
            st = (self.data["primary_county"].get("state") or "").upper()
            if st:
                states.add(st)
        for item in self.data.get("watched_counties", []):
            st = (item.get("state") or "").upper()
            if st:
                states.add(st)
        for item in self.data.get("watched_zones", []):
            st = (item.get("state") or "").upper()
            if st:
                states.add(st)
        return states
