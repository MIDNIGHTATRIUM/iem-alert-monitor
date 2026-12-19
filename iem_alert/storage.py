"""SQLite alert history storage, JSON/CSV export, and IEM catalog cache."""

from __future__ import annotations

import csv
import json
import sqlite3
import threading
import time
from pathlib import Path
from typing import Any

from .constants import CATALOG_FILE, DB_FILE, FALLBACK_WFOS


class AlertStorage:
    def __init__(self, db_path: Path = DB_FILE):
        self.db_path = db_path
        self.db_path.parent.mkdir(parents=True, exist_ok=True)
        self._lock = threading.Lock()
        self._conn = sqlite3.connect(str(self.db_path), check_same_thread=False)
        self._conn.row_factory = sqlite3.Row
        self._init_schema()

    def _init_schema(self) -> None:
        with self._lock:
            self._conn.execute(
                """
                CREATE TABLE IF NOT EXISTS alerts (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    uid TEXT UNIQUE,
                    room TEXT,
                    seqnum INTEGER,
                    ts_utc TEXT,
                    received_at REAL,
                    product_id TEXT,
                    pil TEXT,
                    pil3 TEXT,
                    wfo TEXT,
                    title TEXT,
                    summary TEXT,
                    url TEXT,
                    vtec_key TEXT,
                    vtec_action TEXT,
                    phenomena TEXT,
                    significance TEXT,
                    eventid INTEGER,
                    priority TEXT,
                    matched_area INTEGER,
                    is_emergency INTEGER,
                    is_pds INTEGER,
                    notified INTEGER,
                    raw_text TEXT,
                    payload_json TEXT
                )
                """
            )
            self._conn.execute("CREATE INDEX IF NOT EXISTS idx_alerts_ts ON alerts(ts_utc DESC)")
            self._conn.execute("CREATE INDEX IF NOT EXISTS idx_alerts_prio ON alerts(priority)")
            self._conn.execute("CREATE INDEX IF NOT EXISTS idx_alerts_wfo ON alerts(wfo)")
            self._conn.commit()

    def insert_alert(self, alert: dict[str, Any], max_history: int = 2000) -> int | None:
        with self._lock:
            cur = self._conn.execute(
                """
                INSERT OR IGNORE INTO alerts (
                    uid, room, seqnum, ts_utc, received_at, product_id, pil, pil3, wfo,
                    title, summary, url, vtec_key, vtec_action, phenomena, significance,
                    eventid, priority, matched_area, is_emergency, is_pds, notified,
                    raw_text, payload_json
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                """,
                (
                    alert.get("uid"),
                    alert.get("room", ""),
                    alert.get("seqnum", 0),
                    alert.get("ts_utc", ""),
                    float(alert.get("received_at") or time.time()),
                    alert.get("product_id", ""),
                    alert.get("pil", ""),
                    alert.get("pil3", ""),
                    alert.get("wfo", ""),
                    alert.get("title", ""),
                    alert.get("summary", ""),
                    alert.get("url", ""),
                    alert.get("vtec_key", ""),
                    alert.get("vtec_action", ""),
                    alert.get("phenomena", ""),
                    alert.get("significance", ""),
                    alert.get("eventid") or 0,
                    alert.get("priority", "normal"),
                    1 if alert.get("matched_area") else 0,
                    1 if alert.get("is_emergency") else 0,
                    1 if alert.get("is_pds") else 0,
                    1 if alert.get("notified") else 0,
                    alert.get("raw_text", ""),
                    json.dumps(alert, ensure_ascii=False),
                ),
            )
            if cur.rowcount == 0:
                return None
            row_id = int(cur.lastrowid)
            if max_history > 0:
                self._conn.execute(
                    """
                    DELETE FROM alerts WHERE id NOT IN (
                        SELECT id FROM alerts ORDER BY id DESC LIMIT ?
                    )
                    """,
                    (max_history,),
                )
            self._conn.commit()
            return row_id

    def update_raw_text(self, uid: str, raw_text: str, extra: dict[str, Any] | None = None) -> None:
        with self._lock:
            row = self._conn.execute(
                "SELECT payload_json FROM alerts WHERE uid = ?", (uid,)
            ).fetchone()
            if row and extra:
                try:
                    data = json.loads(row["payload_json"])
                except json.JSONDecodeError:
                    data = {}
                data.update(extra)
                data["raw_text"] = raw_text
                self._conn.execute(
                    "UPDATE alerts SET raw_text = ?, payload_json = ? WHERE uid = ?",
                    (raw_text, json.dumps(data, ensure_ascii=False), uid),
                )
            else:
                self._conn.execute(
                    "UPDATE alerts SET raw_text = ? WHERE uid = ?", (raw_text, uid)
                )
            self._conn.commit()

    def mark_notified(self, uid: str) -> None:
        with self._lock:
            row = self._conn.execute(
                "SELECT payload_json FROM alerts WHERE uid = ?", (uid,)
            ).fetchone()
            if row:
                try:
                    data = json.loads(row["payload_json"])
                except json.JSONDecodeError:
                    data = {}
                data["notified"] = True
                self._conn.execute(
                    "UPDATE alerts SET notified = 1, payload_json = ? WHERE uid = ?",
                    (json.dumps(data, ensure_ascii=False), uid),
                )
            else:
                self._conn.execute("UPDATE alerts SET notified = 1 WHERE uid = ?", (uid,))
            self._conn.commit()

    def recent_alerts(
        self,
        limit: int = 200,
        filter_mode: str = "all",
        search: str = "",
    ) -> list[dict[str, Any]]:
        query = "SELECT payload_json, raw_text, notified FROM alerts"
        clauses: list[str] = []
        params: list[Any] = []
        if filter_mode == "urgent":
            clauses.append("(priority = 'urgent' OR is_emergency = 1 OR is_pds = 1)")
        elif filter_mode == "county":
            clauses.append("matched_area = 1")
        elif filter_mode == "notified":
            clauses.append("notified = 1")
        if search.strip():
            like = f"%{search.strip()}%"
            clauses.append("(title LIKE ? OR summary LIKE ? OR wfo LIKE ? OR pil LIKE ? OR product_id LIKE ?)")
            params.extend([like, like, like, like, like])
        if clauses:
            query += " WHERE " + " AND ".join(clauses)
        query += " ORDER BY received_at DESC, id DESC LIMIT ?"
        params.append(limit)
        with self._lock:
            rows = self._conn.execute(query, params).fetchall()
        out: list[dict[str, Any]] = []
        for r in rows:
            try:
                d = json.loads(r["payload_json"])
            except json.JSONDecodeError:
                continue
            if r["raw_text"] and not d.get("raw_text"):
                d["raw_text"] = r["raw_text"]
            d["notified"] = bool(r["notified"])
            out.append(d)
        return out

    def clear_history(self) -> None:
        with self._lock:
            self._conn.execute("DELETE FROM alerts")
            self._conn.commit()

    def export_json(self, path: Path) -> int:
        rows = self.recent_alerts(limit=5000)
        path.write_text(json.dumps(rows, indent=2, ensure_ascii=False), encoding="utf-8")
        return len(rows)

    def export_csv(self, path: Path) -> int:
        rows = self.recent_alerts(limit=5000)
        fields = [
            "ts_utc", "wfo", "room", "pil", "vtec_key", "vtec_action",
            "priority", "matched_area", "is_emergency", "is_pds", "notified",
            "title", "summary", "product_id", "url",
        ]
        with path.open("w", newline="", encoding="utf-8") as fh:
            writer = csv.DictWriter(fh, fieldnames=fields, extrasaction="ignore")
            writer.writeheader()
            for row in rows:
                writer.writerow(row)
        return len(rows)

    def close(self) -> None:
        with self._lock:
            self._conn.close()


class CatalogCache:
    """Caches IEM WFO list, US counties (XXC###), and forecast zones (XXZ###)."""

    def __init__(self, path: Path = CATALOG_FILE):
        self.path = path
        self.wfos: list[dict[str, Any]] = list(FALLBACK_WFOS)
        self.counties: list[dict[str, Any]] = []
        self.zones: list[dict[str, Any]] = []
        self.updated_at: float = 0.0
        self.load()

    def load(self) -> None:
        if not self.path.exists():
            return
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            if data.get("wfos"):
                self.wfos = data["wfos"]
            if data.get("counties"):
                self.counties = data["counties"]
            if data.get("zones"):
                self.zones = data["zones"]
            self.updated_at = float(data.get("updated_at") or 0.0)
        except (OSError, json.JSONDecodeError):
            pass

    def save(self, wfos: list[dict[str, Any]], counties: list[dict[str, Any]], zones: list[dict[str, Any]]) -> None:
        self.wfos = sorted(wfos, key=lambda x: x["id"])
        self.counties = sorted(counties, key=lambda x: (x.get("state", ""), x.get("name", ""), x.get("ugc", "")))
        self.zones = sorted(zones, key=lambda x: (x.get("state", ""), x.get("name", ""), x.get("ugc", "")))
        self.updated_at = time.time()
        self.path.parent.mkdir(parents=True, exist_ok=True)
        payload = {
            "updated_at": self.updated_at,
            "wfos": self.wfos,
            "counties": self.counties,
            "zones": self.zones,
        }
        self.path.write_text(json.dumps(payload, separators=(",", ":")), encoding="utf-8")

    def wfo_by_id(self, wfo_id: str) -> dict[str, Any] | None:
        wid = wfo_id.upper()
        for w in self.wfos:
            if w["id"].upper() == wid:
                return w
        return None
