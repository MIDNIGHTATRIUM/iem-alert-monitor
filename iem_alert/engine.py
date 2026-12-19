"""Core monitoring engine: polls IEMBot + IEM SBW, evaluates rules, dispatches notifications & audio."""

from __future__ import annotations

import datetime
import html as html_lib
import threading
import time
from typing import Any, Callable

import gi

gi.require_version("GLib", "2.0")
from gi.repository import GLib

from .config import ConfigStore
from .constants import NATIONAL_CENTERS
from .iem_client import IEMClient
from .notifications import DesktopNotifier
from .parser import (
    enrich_alert_with_raw_text,
    evaluate_alert,
    needs_raw_text_for_area,
    parse_iembot_message,
)
from .sounds import SoundPlayer
from .storage import AlertStorage, CatalogCache


def _in_quiet_hours(cfg: dict[str, Any]) -> bool:
    ncfg = cfg.get("notifications", {})
    if not ncfg.get("quiet_hours_enabled", False):
        return False
    try:
        now = datetime.datetime.now().time()
        sh, sm = [int(x) for x in str(ncfg.get("quiet_start", "22:30")).split(":")]
        eh, em = [int(x) for x in str(ncfg.get("quiet_end", "07:00")).split(":")]
        start = datetime.time(sh, sm)
        end = datetime.time(eh, em)
        if start <= end:
            return start <= now <= end
        return now >= start or now <= end
    except Exception:
        return False


class AlertEngine:
    def __init__(
        self,
        config: ConfigStore,
        storage: AlertStorage,
        catalog: CatalogCache,
        notifier: DesktopNotifier,
        sounds: SoundPlayer,
        on_state_change: Callable[[], None] | None = None,
        on_alert: Callable[[dict[str, Any]], None] | None = None,
        on_urgent_popup: Callable[[dict[str, Any]], None] | None = None,
    ) -> None:
        self.config = config
        self.storage = storage
        self.catalog = catalog
        self.notifier = notifier
        self.sounds = sounds
        self.client = IEMClient()
        self.on_state_change = on_state_change
        self.on_alert = on_alert
        self.on_urgent_popup = on_urgent_popup

        self._stop_event = threading.Event()
        self._wake_event = threading.Event()
        self._thread: threading.Thread | None = None
        self._lock = threading.Lock()
        self._dedupe: dict[str, tuple[float, str, bool]] = {}  # key -> (ts, priority, is_emergency)
        self._sbw_by_key: dict[str, dict[str, Any]] = {}
        self.active_warnings: list[dict[str, Any]] = []
        self.last_poll_time: float = 0.0
        self.last_sbw_poll: float = 0.0
        self.last_error: str = ""
        self.status: str = "Starting…"
        self.polling_now: bool = False
        self._seeded_rooms: set[str] = set()
        self._seq_save_pending = False

    def active_rooms(self) -> list[str]:
        rooms: list[str] = []
        for wfo in self.config.get("wfos", default=[]):
            r = f"{str(wfo).strip().lower()}chat"
            if len(r) == 7 and r not in rooms:
                rooms.append(r)
        if self.config.get("enthusiast_mode", default=False):
            nat = self.config.get("national_rooms", default={})
            for key, _code, _label, room, _desc in NATIONAL_CENTERS:
                if nat.get(key, False) and room not in rooms:
                    rooms.append(room)
        return rooms

    def start(self) -> None:
        if self._thread and self._thread.is_alive():
            return
        self._stop_event.clear()
        self._thread = threading.Thread(target=self._run_loop, name="iem-poller", daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop_event.set()
        self._wake_event.set()
        self.sounds.stop()

    def trigger_poll(self) -> None:
        self._wake_event.set()

    def reset_room_seed_hint(self) -> None:
        self._wake_event.set()

    def refresh_catalog_async(self, on_done: Callable[[bool, str], None] | None = None) -> None:
        def _worker() -> None:
            try:
                wfos = self.client.fetch_wfos()
                counties, zones = self.client.fetch_ugcs()
                self.catalog.save(wfos, counties, zones)
                msg = f"Loaded {len(wfos)} WFOs, {len(counties)} counties, {len(zones)} zones"
                if on_done:
                    GLib.idle_add(on_done, True, msg)
                GLib.idle_add(self._emit_state)
            except Exception as exc:
                if on_done:
                    GLib.idle_add(on_done, False, f"Catalog refresh failed: {exc}")

        threading.Thread(target=_worker, name="iem-catalog", daemon=True).start()

    def fetch_nwstext_async(self, alert: dict[str, Any], on_done: Callable[[dict[str, Any], str], None]) -> None:
        pid = alert.get("product_id") or ""
        if not pid:
            on_done(alert, alert.get("raw_text") or "No raw NWS text product ID associated with this message.")
            return

        def _worker() -> None:
            text = self.client.fetch_nwstext(pid)
            if text:
                extra = dict(enrich_alert_with_raw_text(dict(alert), text))
                self.storage.update_raw_text(alert["uid"], text, extra=extra)
                alert.update(extra)
                GLib.idle_add(on_done, alert, text)
            else:
                GLib.idle_add(on_done, alert, "Could not retrieve raw text from IEM (may have expired or server unavailable).")

        threading.Thread(target=_worker, name="iem-nwstext", daemon=True).start()

    def _emit_state(self) -> None:
        if self.on_state_change:
            self.on_state_change()

    def _emit_alert(self, alert: dict[str, Any]) -> None:
        if self.on_alert:
            self.on_alert(alert)

    def _run_loop(self) -> None:
        # Refresh catalog automatically on first run if counties are empty
        if not self.catalog.counties:
            try:
                wfos = self.client.fetch_wfos()
                counties, zones = self.client.fetch_ugcs()
                self.catalog.save(wfos, counties, zones)
                GLib.idle_add(self._emit_state)
            except Exception:
                pass

        while not self._stop_event.is_set():
            self._poll_once()
            interval = max(5, min(300, int(self.config.get("app", "poll_interval_sec", default=15))))
            self._wake_event.wait(timeout=interval)
            self._wake_event.clear()

    def _poll_once(self) -> None:
        rooms = self.active_rooms()
        self.polling_now = True
        GLib.idle_add(self._emit_state)
        errors: list[str] = []

        # 1. Sync active SBW warning polygons periodically
        sbw_interval = max(15, int(self.config.get("app", "sbw_poll_interval_sec", default=30)))
        if self.config.get("app", "enable_sbw_sync", default=True) and (time.time() - self.last_sbw_poll >= sbw_interval):
            try:
                sbws = self.client.fetch_active_sbw()
                watched_wfos = {str(w).upper() for w in self.config.get("wfos", default=[])}
                sbw_map: dict[str, dict[str, Any]] = {}
                filtered_active: list[dict[str, Any]] = []
                for p in sbws:
                    wfo = str(p.get("wfo") or "").upper()
                    year = int(p.get("year") or 0)
                    phen = str(p.get("phenomena") or "").upper()
                    sig = str(p.get("significance") or "").upper()
                    etn = int(p.get("eventid") or 0)
                    k = f"{year}-K{wfo}-{phen}-{sig}-{etn:04d}"
                    sbw_map[k] = p
                    sbw_map[f"{wfo}-{phen}-{sig}-{etn:04d}"] = p
                    if watched_wfos and wfo in watched_wfos:
                        filtered_active.append(p)
                with self._lock:
                    self._sbw_by_key = sbw_map
                    self.active_warnings = filtered_active
                self.last_sbw_poll = time.time()
            except Exception as exc:
                errors.append(f"SBW: {exc}")

        if not rooms:
            self.polling_now = False
            self.status = "Select a County or WFO to begin monitoring"
            self.last_error = ""
            GLib.idle_add(self._emit_state)
            return

        # 2. Poll each active IEMBot room
        room_seqnums: dict[str, int] = dict(self.config.get("room_seqnums", default={}))
        seq_changed = False
        max_hist = int(self.config.get("app", "max_history", default=2000))
        watched_ugcs, watched_names = self.config.watched_ugcs(self.catalog.zones)
        watched_states = self.config.watched_states()

        for room in rooms:
            if self._stop_event.is_set():
                break
            is_first_seed = room not in self._seeded_rooms
            saved_seq = int(room_seqnums.get(room, 0))
            fetch_seq = saved_seq if saved_seq > 0 else 0
            try:
                msgs = self.client.fetch_iembot_room(room, seqnum=fetch_seq)
            except Exception as exc:
                errors.append(f"{room}: {exc}")
                continue

            if not msgs:
                self._seeded_rooms.add(room)
                continue

            highest_seq = saved_seq
            # On very first poll of a room that had no persisted seqnum, seed silently!
            seed_only = saved_seq == 0 and is_first_seed
            # Even if persisted seqnum existed, cap catch-up alerts to avoid blasting if offline for days
            if is_first_seed and saved_seq > 0 and len(msgs) > 15:
                seed_only = True

            for raw_msg in msgs:
                seq = int(raw_msg.get("seqnum") or 0)
                if seq > highest_seq:
                    highest_seq = seq
                if seq and saved_seq and seq <= saved_seq:
                    continue

                alert = parse_iembot_message(room, raw_msg)
                self._attach_sbw_enrichment(alert)

                # Optionally fetch raw NWS text to verify county/zone UGC + IBW tags
                if not seed_only and self.config.get("app", "auto_fetch_nwstext", default=True):
                    if alert.get("product_id") and (
                        needs_raw_text_for_area(alert)
                        or alert.get("pil3") in ("TOR", "SVR", "FFW", "SQW", "EWW", "DSW")
                    ):
                        raw_txt = self.client.fetch_nwstext(alert["product_id"])
                        if raw_txt:
                            sbw = self._lookup_sbw(alert)
                            enrich_alert_with_raw_text(alert, raw_txt, sbw_props=sbw)

                should_notify, tier, reason = evaluate_alert(
                    alert, self.config.data, watched_ugcs, watched_names, watched_states
                )
                alert["priority"] = tier
                alert["match_reason"] = reason
                alert["notified"] = False

                row_id = self.storage.insert_alert(alert, max_history=max_hist)
                if row_id is None:
                    continue

                if not seed_only and should_notify:
                    self._dispatch_alert(alert, tier)
                GLib.idle_add(self._emit_alert, alert)

            if highest_seq > saved_seq:
                room_seqnums[room] = highest_seq
                seq_changed = True
            self._seeded_rooms.add(room)

        if seq_changed:
            self.config.set("room_seqnums", room_seqnums)

        self.last_poll_time = time.time()
        self.polling_now = False
        if errors:
            self.last_error = errors[0]
            self.status = f"Error: {errors[0][:60]}"
        else:
            self.last_error = ""
            n_rooms = len(rooms)
            self.status = f"Live · {n_rooms} room{'s' if n_rooms != 1 else ''}"
        GLib.idle_add(self._emit_state)

    def _lookup_sbw(self, alert: dict[str, Any]) -> dict[str, Any] | None:
        with self._lock:
            if alert.get("vtec_key") and alert["vtec_key"] in self._sbw_by_key:
                return self._sbw_by_key[alert["vtec_key"]]
            wfo = (alert.get("wfo") or "").upper()
            phen = (alert.get("phenomena") or "").upper()
            sig = (alert.get("significance") or "").upper()
            etn = int(alert.get("eventid") or 0)
            if wfo and phen and sig and etn:
                return self._sbw_by_key.get(f"{wfo}-{phen}-{sig}-{etn:04d}")
        return None

    def _attach_sbw_enrichment(self, alert: dict[str, Any]) -> None:
        sbw = self._lookup_sbw(alert)
        if sbw:
            enrich_alert_with_raw_text(alert, "", sbw_props=sbw)

    def _should_dedupe(self, alert: dict[str, Any], tier: str) -> bool:
        window = int(self.config.get("notifications", "dedupe_window_sec", default=90))
        if window <= 0 or alert.get("simulated"):
            return False
        key = alert.get("vtec_key") or alert.get("product_id") or alert.get("summary", "")[:80]
        now = time.time()
        # Prune stale keys
        stale = [k for k, (t, _p, _e) in self._dedupe.items() if now - t > max(window, 600)]
        for k in stale:
            self._dedupe.pop(k, None)
        prev = self._dedupe.get(key)
        is_emerg = bool(alert.get("is_emergency"))
        if prev:
            prev_t, prev_tier, prev_emerg = prev
            order = {"silent": 0, "normal": 1, "high": 2, "urgent": 3}
            # Allow escalation through dedupe window!
            if (is_emerg and not prev_emerg) or order.get(tier, 1) > order.get(prev_tier, 1):
                self._dedupe[key] = (now, tier, is_emerg)
                return False
            if now - prev_t < window:
                return True
        self._dedupe[key] = (now, tier, is_emerg)
        return False

    def _dispatch_alert(self, alert: dict[str, Any], tier: str) -> None:
        if self.config.get("paused", default=False):
            return
        if self._should_dedupe(alert, tier):
            return
        ncfg = self.config.get("notifications", default={})
        if not ncfg.get("enabled", True):
            return

        is_emergency = bool(alert.get("is_emergency"))
        if _in_quiet_hours(self.config.data):
            if tier != "urgent" or not ncfg.get("quiet_allow_urgent", True):
                return

        alert["notified"] = True
        self.storage.mark_notified(alert["uid"])

        # Build crisp notification summary & body
        prefix = ""
        if is_emergency:
            prefix = "EMERGENCY: "
        elif tier == "urgent":
            prefix = "URGENT: "
        summary = f"{prefix}{alert.get('title', 'Weather Alert')}"
        if alert.get("wfo") and alert["wfo"] not in summary:
            summary += f" [{alert['wfo']}]"

        lines: list[str] = []
        body_main = (alert.get("summary") or "").strip()
        if len(body_main) > 260:
            body_main = body_main[:257] + "…"
        if body_main:
            lines.append(body_main)

        tag_bits: list[str] = []
        if alert.get("tornado_tag"):
            tag_bits.append(f"Tornado: {alert['tornado_tag']}")
        if alert.get("damage_threat"):
            tag_bits.append(f"Threat: {alert['damage_threat']}")
        if alert.get("wind_mph"):
            tag_bits.append(f"Wind: {alert['wind_mph']} mph")
        if alert.get("hail_in"):
            tag_bits.append(f"Hail: {alert['hail_in']:.2f} in")
        if tag_bits:
            lines.append(" · ".join(tag_bits))

        if ncfg.get("show_vtec_in_body", True) and alert.get("vtec_key"):
            lines.append(f"VTEC: {alert['vtec_key']} ({alert.get('vtec_action', '')})")
        if ncfg.get("include_wmo_headers", False) and alert.get("product_id"):
            lines.append(f"ID: {alert['product_id']}")

        body_text = "\n".join(lines)
        # GNOME Shell supports body-markup — escape literal &, <, > safely!
        body_escaped = html_lib.escape(body_text)

        audio_cfg = self.config.get("audio", default={})
        will_play = (
            (tier == "urgent" and audio_cfg.get("urgent_enabled", True))
            or (tier == "high" and audio_cfg.get("watch_enabled", True))
            or (tier == "normal" and audio_cfg.get("normal_enabled", True))
        )

        # Play sound immediately so audio hits with zero delay
        if will_play:
            self.sounds.play_tier(tier, audio_cfg, is_emergency=is_emergency)

        def _send_ui() -> None:
            self.notifier.send(
                alert_uid=alert["uid"],
                summary=summary,
                body=body_escaped,
                tier=tier,
                bypass_dnd=bool(ncfg.get("bypass_dnd", True)),
                persistent_urgent=bool(ncfg.get("persistent_urgent", True)),
                suppress_server_sound=bool(will_play),
                is_emergency=is_emergency,
            )
            if tier == "urgent" and ncfg.get("urgent_popup_window", True) and self.on_urgent_popup:
                self.on_urgent_popup(alert)

        GLib.idle_add(_send_ui)

    def simulate_alert(self, preset: str) -> dict[str, Any]:
        """Run a realistic synthetic alert through the exact notification, audio, and popup pipeline."""
        primary = self.config.get("primary_county")
        cname = primary["name"] if primary else "Polk"
        st = primary["state"] if primary else "IA"
        ugc = primary["ugc"] if primary else "IAC153"
        wfo = (primary["wfo"] if primary else None) or (self.config.get("wfos") or ["DMX"])[0]
        now_utc = datetime.datetime.now(datetime.timezone.utc)
        ts_str = now_utc.strftime("%Y-%m-%d %H:%M:%S")
        pid_ts = now_utc.strftime("%Y%m%d%H%M")
        uniq = int(time.time() * 1000) % 100000

        presets = {
            "normal": {
                "pil": f"SPS{wfo}",
                "ttaaii": "WWUS83",
                "msg": f"<p>{wfo} issues <a href='https://mesonet.agron.iastate.edu/p.php?pid={pid_ts}-K{wfo}-WWUS83-SPS{wfo}'>Special Weather Statement</a> for {cname} [{st}] till next hour (TEST)</p>",
                "raw": f"WWUS83 K{wfo}\nSPS{wfo}\n\n{ugc}-235959-\nSpecial Weather Statement [TEST]\nGusty winds to 45 mph and pea-sized hail expected.\n$$",
                "tier": "normal",
            },
            "watch": {
                "pil": f"WCN{wfo}",
                "ttaaii": "WWUS63",
                "msg": f"<p>{wfo} <a href='https://mesonet.agron.iastate.edu/vtec/f/{now_utc.year}-O-NEW-K{wfo}-TO-A-0999_{now_utc.strftime('%Y-%m-%dT%H:%MZ')}'>issues Tornado Watch</a> valid for {cname} [{st}] (TEST)</p>",
                "raw": f"WWUS63 K{wfo}\nWCN{wfo}\n\n{ugc}-235959-\n/O.NEW.K{wfo}.TO.A.0999.261219T1700Z-261220T0100Z/\nTornado Watch issued in test simulation.\n$$",
                "tier": "high",
            },
            "svr": {
                "pil": f"SVR{wfo}",
                "ttaaii": "WUUS53",
                "msg": f"<p>{wfo} <a href='https://mesonet.agron.iastate.edu/vtec/f/{now_utc.year}-O-NEW-K{wfo}-SV-W-0998_{now_utc.strftime('%Y-%m-%dT%H:%MZ')}'>issues Severe Thunderstorm Warning</a> for {cname} [{st}] (TEST)</p>",
                "raw": f"WUUS53 K{wfo}\nSVR{wfo}\n\n{ugc}-235959-\n/O.NEW.K{wfo}.SV.W.0998.261219T1700Z-261219T1800Z/\nHAZARD...70 mph wind gusts and quarter size hail.\nSOURCE...Radar indicated.\nIMPACT...Expect considerable tree damage.\nWIND...70MPH\nHAIL...1.00IN\nTHUNDERSTORM DAMAGE THREAT...CONSIDERABLE\nTIME...MOT...LOC 245DEG 40KT\n$$",
                "tier": "urgent",
            },
            "tor": {
                "pil": f"TOR{wfo}",
                "ttaaii": "WFUS53",
                "msg": f"<p>{wfo} <a href='https://mesonet.agron.iastate.edu/vtec/f/{now_utc.year}-O-NEW-K{wfo}-TO-W-0999_{now_utc.strftime('%Y-%m-%dT%H:%MZ')}'>issues Tornado Warning</a> for {cname} [{st}] (TEST)</p>",
                "raw": f"WFUS53 K{wfo}\nTOR{wfo}\n\n{ugc}-235959-\n/O.NEW.K{wfo}.TO.W.0999.261219T1700Z-261219T1745Z/\nTornado Warning [TEST SIMULATION]\nHAZARD...Tornado.\nSOURCE...Radar indicated rotation.\nIMPACT...Flying debris will be dangerous to those caught without shelter.\nTORNADO...RADAR INDICATED\nTIME...MOT...LOC 240DEG 35KT\n$$",
                "tier": "urgent",
            },
            "tor_emergency": {
                "pil": f"TOR{wfo}",
                "ttaaii": "WFUS53",
                "msg": f"<p>{wfo} <a href='https://mesonet.agron.iastate.edu/vtec/f/{now_utc.year}-O-NEW-K{wfo}-TO-W-0997_{now_utc.strftime('%Y-%m-%dT%H:%MZ')}'>issues Tornado Warning</a> (TORNADO EMERGENCY) for {cname} [{st}] (TEST)</p>",
                "raw": f"WFUS53 K{wfo}\nTOR{wfo}\n\n{ugc}-235959-\n/O.NEW.K{wfo}.TO.W.0997.261219T1700Z-261219T1745Z/\nTORNADO EMERGENCY FOR {cname.upper()} COUNTY [TEST SIMULATION]\nTHIS IS A PARTICULARLY DANGEROUS SITUATION.\nHAZARD...Deadly tornado.\nSOURCE...Weather spotters confirmed tornado.\nIMPACT...You are in a life-threatening situation.\nTORNADO...OBSERVED\nTORNADO DAMAGE THREAT...CATASTROPHIC\nTIME...MOT...LOC 245DEG 42KT\n$$",
                "tier": "urgent",
            },
            "lsr": {
                "pil": f"LSR{wfo}",
                "ttaaii": "NWUS53",
                "msg": f"<p>2 N {cname} [{cname} Co, {st}] TRAINED SPOTTER reports HAIL of 1.75 INCH (TEST)</p>",
                "raw": f"NWUS53 K{wfo}\nLSR{wfo}\n\nLocal Storm Report [TEST]\n1.75 inch golfball hail reported by trained spotter.\n$$",
                "tier": "normal",
            },
            "afd": {
                "pil": f"AFD{wfo}",
                "ttaaii": "FXUS63",
                "msg": f"<p>{wfo} issues <a href='https://mesonet.agron.iastate.edu/p.php?pid={pid_ts}-K{wfo}-FXUS63-AFD{wfo}'>Area Forecast Discussion (AFD)</a> (TEST)</p>",
                "raw": f"FXUS63 K{wfo}\nAFD{wfo}\n\nArea Forecast Discussion [TEST]\nStrong low-level shear and instability support organized convection later today.\n$$",
                "tier": "normal",
            },
        }
        p = presets.get(preset, presets["normal"])
        raw_msg = {
            "seqnum": 90000000 + uniq,
            "ts": ts_str,
            "author": "simulator",
            "product_id": f"{pid_ts}-K{wfo}-{p['ttaaii']}-{p['pil']}",
            "message": p["msg"],
        }
        alert = parse_iembot_message(f"{wfo.lower()}chat", raw_msg)
        enrich_alert_with_raw_text(alert, p["raw"])
        alert["simulated"] = True
        alert["matched_area"] = True
        alert["priority"] = p["tier"]
        alert["match_reason"] = f"Simulated {preset}"
        alert["title"] = f"[TEST] {alert['title']}"

        self.storage.insert_alert(alert, max_history=int(self.config.get("app", "max_history", default=2000)))
        self._dispatch_alert(alert, p["tier"])
        GLib.idle_add(self._emit_alert, alert)
        GLib.idle_add(self._emit_state)
        return alert
