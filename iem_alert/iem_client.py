"""HTTP client for IEMBot JSON feeds, IEM catalogs, SBW polygons, and raw NWS text."""

from __future__ import annotations

import json
import urllib.error
import urllib.request
from typing import Any

from .constants import (
    IEMBOT_ROOM_URL,
    IEM_NWSTEXT_URL,
    IEM_SBW_URL,
    IEM_UGC_URL,
    IEM_WFO_URL,
    USER_AGENT,
)


class IEMClient:
    def __init__(self, timeout: float = 15.0) -> None:
        self.timeout = timeout

    def _get_bytes(self, url: str) -> bytes:
        req = urllib.request.Request(
            url,
            headers={
                "User-Agent": USER_AGENT,
                "Accept": "application/json, text/plain, */*",
            },
        )
        with urllib.request.urlopen(req, timeout=self.timeout) as resp:
            return resp.read()

    def _get_json(self, url: str) -> Any:
        raw = self._get_bytes(url)
        return json.loads(raw.decode("utf-8", errors="replace"))

    def fetch_iembot_room(self, room: str, seqnum: int = 0) -> list[dict[str, Any]]:
        url = IEMBOT_ROOM_URL.format(room=room.lower(), seqnum=int(seqnum))
        payload = self._get_json(url)
        msgs = payload.get("messages", [])
        if not isinstance(msgs, list):
            return []
        return msgs

    def fetch_wfos(self) -> list[dict[str, Any]]:
        data = self._get_json(IEM_WFO_URL)
        wfos: list[dict[str, Any]] = []
        for feat in data.get("features", []):
            props = feat.get("properties") or {}
            wid = str(feat.get("id") or props.get("wfo") or "").upper()
            if not wid:
                continue
            wfos.append(
                {
                    "id": wid,
                    "name": str(props.get("sname") or wid),
                    "state": str(props.get("state") or ""),
                    "tzname": str(props.get("tzname") or ""),
                }
            )
        return wfos

    def fetch_ugcs(self) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
        data = self._get_json(IEM_UGC_URL)
        rows = data.get("data", [])
        counties: list[dict[str, Any]] = []
        zones: list[dict[str, Any]] = []
        for row in rows:
            ugc = str(row.get("ugc") or "").upper()
            if len(ugc) < 6:
                continue
            item = {
                "ugc": ugc,
                "name": str(row.get("name") or "").strip(),
                "state": str(row.get("state") or "").upper(),
                "wfo": str(row.get("wfo") or "").upper(),
            }
            if ugc[2] == "C":
                counties.append(item)
            elif ugc[2] == "Z":
                zones.append(item)
        return counties, zones

    def fetch_active_sbw(self) -> list[dict[str, Any]]:
        data = self._get_json(IEM_SBW_URL)
        out: list[dict[str, Any]] = []
        for feat in data.get("features", []):
            props = feat.get("properties") or {}
            if not props:
                continue
            out.append(props)
        return out

    def fetch_nwstext(self, product_id: str) -> str:
        pid = (product_id or "").strip()
        if not pid:
            return ""
        url = IEM_NWSTEXT_URL.format(product_id=pid)
        try:
            raw = self._get_bytes(url)
            return raw.decode("utf-8", errors="replace").strip()
        except urllib.error.HTTPError:
            return ""
