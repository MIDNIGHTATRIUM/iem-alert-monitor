"""IEMBot XHTML/text parser, VTEC/UGC/IBW extractors, and alert rule evaluator."""

from __future__ import annotations

import html as html_lib
import re
import time
from typing import Any

from .constants import (
    ENTHUSIAST_PRODUCTS,
    IEM_PRODUCT_WEB_URL,
    IEM_VTEC_WEB_URL,
    PRIORITY_ORDER,
    SIMPLE_GROUPS,
    VTEC_PHENOMENA,
    VTEC_SIGNIFICANCE,
)

# URL / XHTML regexes
_HREF_RE = re.compile(r"""href=['"]([^'"]+)['"]""", re.IGNORECASE)
_TAG_RE = re.compile(r"<[^>]+>")
_WS_RE = re.compile(r"\s+")

# VTEC URL: 2026-O-EXB-KAPX-GL-W-0025_2026-12-19T21:00Z
_VTEC_URL_RE = re.compile(
    r"(\d{4})-([A-Z])-([A-Z]{3})-([A-Z0-9]{4})-([A-Z]{2})-([A-Z])-(\d{4})"
)
# Raw text VTEC: /O.NEW.KDMX.TO.W.0012.260521T2115Z-260521T2200Z/
_VTEC_TEXT_RE = re.compile(
    r"/([OTEX])\.([A-Z]{3})\.([A-Z0-9]{4})\.([A-Z]{2})\.([A-Z])\.(\d{4})\.(\d{6}T\d{4}Z|\d{6}T\d{4}Z)?-?(\d{6}T\d{4}Z)?"
)
# UGC block line(s): IAZ004>007-015>017-170300- or IAC153-169-
_UGC_TOKEN_RE = re.compile(r"^([A-Z]{2}[CZ])(\d{3})(?:>(\d{3}))?$")
_UGC_CONT_RE = re.compile(r"^(\d{3})(?:>(\d{3}))?$")
_UGC_EXP_RE = re.compile(r"^\d{6}$")

# IBW & NWS text tags
_WIND_TAG_RE = re.compile(r"(?:MAX\s+WIND\s+GUST|WIND)\.{3,}\s*(\d{2,3})\s*MPH", re.IGNORECASE)
_HAIL_TAG_RE = re.compile(r"(?:MAX\s+HAIL\s+SIZE|HAIL)\.{3,}\s*(?:UP\s+TO\s+)?([\d.]+)\s*IN", re.IGNORECASE)
_TORNADO_TAG_RE = re.compile(r"TORNADO\.{3,}\s*([A-Z ]+?)(?:\n|$)", re.IGNORECASE)
_TOR_DMG_RE = re.compile(r"TORNADO\s+DAMAGE\s+THREAT\.{3,}\s*([A-Z]+)", re.IGNORECASE)
_FF_DMG_RE = re.compile(r"FLASH\s+FLOOD\s+DAMAGE\s+THREAT\.{3,}\s*([A-Z]+)", re.IGNORECASE)
_SVR_DMG_RE = re.compile(r"THUNDERSTORM\s+DAMAGE\s+THREAT\.{3,}\s*([A-Z]+)", re.IGNORECASE)
_SQ_TAG_RE = re.compile(r"SNOW\s+SQUALL\.{3,}\s*([A-Z ]+?)(?:\n|$)", re.IGNORECASE)
_FIELD_LINE_RE = {
    "hazard": re.compile(r"^HAZARD\.{3,}\s*(.+)$", re.MULTILINE | re.IGNORECASE),
    "source": re.compile(r"^SOURCE\.{3,}\s*(.+)$", re.MULTILINE | re.IGNORECASE),
    "impact": re.compile(r"^IMPACT\.{3,}\s*(.+)$", re.MULTILINE | re.IGNORECASE),
    "motion": re.compile(r"^TIME\.\.\.MOT\.\.\.LOC\s+(.+)$", re.MULTILINE | re.IGNORECASE),
}

# ASOS gust extraction from IEMBot text
_ASOS_GUST_MPH_RE = re.compile(r"gust\s+of\s+[\d.]+\s+knots\s*\(([\d.]+)\s*mph\)", re.IGNORECASE)
_ASOS_GUST_KT_RE = re.compile(r"gust\s+of\s+([\d.]+)\s+knots", re.IGNORECASE)

# Bracket state extraction in IEMBot messages: "for Black Hawk, Story [IA]" or "[Geauga Co, OH]"
_FOR_BRACKET_RE = re.compile(r"(?:for|in)\s+([^.\[\]\(\)]+?)\s*\[([A-Z]{2})\]", re.IGNORECASE)
_PAREN_BRACKET_RE = re.compile(r"\(([^()\[\]]+?)\s*\[([A-Z]{2})\]\)")
_LSR_LOC_RE = re.compile(r"\[([^,\[\]]+?)(?:\s+(?:Co|County|Parish|Borough|City))?,\s*([A-Z]{2})\]", re.IGNORECASE)
_TRUNCATED_AREA_RE = re.compile(r"\bfor\s+\d+\s+(?:forecast\s+zones?|counties|parishes|zones?)\b", re.IGNORECASE)
_EXPIRE_RE = re.compile(r"\b(?:till|until|valid\s+through)\s+([^.]+)", re.IGNORECASE)

# Map enthusiastic PILs -> metadata
_ENTH_PRODUCT_MAP = {row[0]: row for row in ENTHUSIAST_PRODUCTS}


def strip_xhtml(markup: str) -> str:
    if not markup:
        return ""
    text = re.sub(r"<br\s*/?>", "\n", markup, flags=re.IGNORECASE)
    text = re.sub(r"</p>", "\n", text, flags=re.IGNORECASE)
    text = _TAG_RE.sub("", text)
    text = html_lib.unescape(text)
    lines = [_WS_RE.sub(" ", ln).strip() for ln in text.splitlines()]
    return "\n".join(ln for ln in lines if ln).strip()


def extract_urls(markup: str) -> list[str]:
    if not markup:
        return []
    return [html_lib.unescape(u) for u in _HREF_RE.findall(markup)]


def normalize_wfo(wfo4: str) -> str:
    w = (wfo4 or "").strip().upper()
    if len(w) == 4 and w[0] in ("K", "P", "T"):
        return w[1:]
    return w


def parse_product_id(product_id: str) -> dict[str, str]:
    """Parse IEM product_id like '202612162251-KDMX-WWUS83-SPSDMX' or '...-TAFPUW-AAA'."""
    pid = (product_id or "").strip()
    if not pid:
        return {"wmo_ts": "", "cccc": "", "wfo": "", "ttaaii": "", "pil": "", "pil3": "", "bbb": ""}
    parts = pid.split("-")
    wmo_ts = parts[0] if len(parts) >= 1 else ""
    cccc = parts[1].upper() if len(parts) >= 2 else ""
    ttaaii = parts[2].upper() if len(parts) >= 3 else ""
    pil = parts[3].upper() if len(parts) >= 4 else ""
    bbb = parts[4].upper() if len(parts) >= 5 else ""
    wfo = normalize_wfo(cccc)
    pil3 = classify_pil(pil)
    return {
        "wmo_ts": wmo_ts,
        "cccc": cccc,
        "wfo": wfo,
        "ttaaii": ttaaii,
        "pil": pil,
        "pil3": pil3,
        "bbb": bbb,
    }


def classify_pil(pil: str) -> str:
    """Map raw AFOS PIL to canonical product key."""
    p = (pil or "").strip().upper()
    if not p:
        return ""
    if p.startswith("SWOMCD"):
        return "MCD"
    if p.startswith("SWODY") or p.startswith("PTSDY"):
        return "PTS"
    if p.startswith("PFW"):
        return "PFW"
    if p.startswith("FFGMPD") or p.startswith("MPD"):
        return "MPD"
    if p.startswith("PMD"):
        return "PMD"
    if p.startswith("TCP") or p.startswith("TCU"):
        return "TCP"
    if p.startswith("TCD") or p.startswith("TCM"):
        return "TCD"
    if p.startswith("TWO"):
        return "TWO"
    if p.startswith("TWD"):
        return "TWD"
    if p.startswith("PIREP"):
        return "PIR"
    if p.startswith("TSU") or p.startswith("TIB"):
        return "TSU"
    return p[:3]


def parse_ugc_codes(raw_text: str) -> list[str]:
    """Parse all UGC county/zone codes from raw NWS text, expanding ranges like IAZ004>007."""
    if not raw_text:
        return []
    found: list[str] = []
    seen: set[str] = set()

    def _add(code: str) -> None:
        if code not in seen:
            seen.add(code)
            found.append(code)

    active_prefix = ""
    for line in raw_text.splitlines():
        s = line.strip().upper()
        if not s or "-" not in s:
            active_prefix = ""
            continue
        # UGC lines only contain A-Z, 0-9, '-', '>'
        if not re.match(r"^[A-Z0-9\->]+$", s):
            active_prefix = ""
            continue
        tokens = [t for t in s.split("-") if t]
        if not tokens:
            active_prefix = ""
            continue
        # Must begin with XXC### / XXZ###, or continuation digits if previous line left an active prefix
        first = _UGC_TOKEN_RE.match(tokens[0])
        first_cont = _UGC_CONT_RE.match(tokens[0]) if active_prefix else None
        if not first and not first_cont:
            active_prefix = ""
            continue
        prefix = active_prefix
        ended_with_exp = False
        for tok in tokens:
            if _UGC_EXP_RE.match(tok):
                # trailing DDHHMM expiration token ends this UGC block
                ended_with_exp = True
                break
            m = _UGC_TOKEN_RE.match(tok)
            if m:
                prefix, start_s, end_s = m.group(1), m.group(2), m.group(3)
                start_i = int(start_s)
                end_i = int(end_s) if end_s else start_i
                if 0 <= start_i <= end_i and (end_i - start_i) <= 200:
                    for num in range(start_i, end_i + 1):
                        _add(f"{prefix}{num:03d}")
                continue
            mc = _UGC_CONT_RE.match(tok)
            if mc and prefix:
                start_s, end_s = mc.group(1), mc.group(2)
                start_i = int(start_s)
                end_i = int(end_s) if end_s else start_i
                if 0 <= start_i <= end_i and (end_i - start_i) <= 200:
                    for num in range(start_i, end_i + 1):
                        _add(f"{prefix}{num:03d}")
                continue
            ended_with_exp = True
            break
        active_prefix = "" if ended_with_exp else prefix
    return found


def parse_ibw_and_tags(raw_text: str, sbw_props: dict[str, Any] | None = None) -> dict[str, Any]:
    """Extract Impact-Based Warning (IBW) tags, hazards, storm motion, and emergency/PDS flags."""
    tags: dict[str, Any] = {
        "is_emergency": False,
        "is_pds": False,
        "tornado_tag": "",
        "damage_threat": "",
        "wind_mph": 0,
        "hail_in": 0.0,
        "snow_squall_tag": "",
        "hazard": "",
        "source": "",
        "impact": "",
        "motion": "",
    }
    upper = (raw_text or "").upper()
    if upper:
        if "TORNADO EMERGENCY" in upper or "FLASH FLOOD EMERGENCY" in upper or "EXTREME EMERGENCY" in upper:
            tags["is_emergency"] = True
        if "PARTICULARLY DANGEROUS SITUATION" in upper or "THIS IS A PDS" in upper or "PDS TORNADO" in upper:
            tags["is_pds"] = True
        m_tor = _TORNADO_TAG_RE.search(raw_text)
        if m_tor:
            tags["tornado_tag"] = _WS_RE.sub(" ", m_tor.group(1)).strip().upper()
        for rx in (_TOR_DMG_RE, _FF_DMG_RE, _SVR_DMG_RE):
            md = rx.search(raw_text)
            if md:
                tags["damage_threat"] = md.group(1).strip().upper()
                break
        mw = _WIND_TAG_RE.search(raw_text)
        if mw:
            try:
                tags["wind_mph"] = max(tags["wind_mph"], int(mw.group(1)))
            except ValueError:
                pass
        mh = _HAIL_TAG_RE.search(raw_text)
        if mh:
            try:
                tags["hail_in"] = max(tags["hail_in"], float(mh.group(1)))
            except ValueError:
                pass
        msq = _SQ_TAG_RE.search(raw_text)
        if msq:
            tags["snow_squall_tag"] = _WS_RE.sub(" ", msq.group(1)).strip().upper()
        for key, rx in _FIELD_LINE_RE.items():
            mf = rx.search(raw_text)
            if mf:
                tags[key] = _WS_RE.sub(" ", mf.group(1)).strip()

    if sbw_props:
        if sbw_props.get("is_emergency"):
            tags["is_emergency"] = True
        if sbw_props.get("is_pds"):
            tags["is_pds"] = True
        if sbw_props.get("tornadotag") and not tags["tornado_tag"]:
            tags["tornado_tag"] = str(sbw_props["tornadotag"]).upper()
        dmg = sbw_props.get("damagetag") or sbw_props.get("floodtag_damage")
        if dmg and not tags["damage_threat"]:
            tags["damage_threat"] = str(dmg).upper()
        if sbw_props.get("windtag"):
            try:
                tags["wind_mph"] = max(tags["wind_mph"], int(float(sbw_props["windtag"])))
            except (TypeError, ValueError):
                pass
        if sbw_props.get("hailtag"):
            try:
                tags["hail_in"] = max(tags["hail_in"], float(sbw_props["hailtag"]))
            except (TypeError, ValueError):
                pass

    return tags


def extract_vtec_from_text(raw_text: str) -> dict[str, Any] | None:
    if not raw_text:
        return None
    m = _VTEC_TEXT_RE.search(raw_text)
    if not m:
        return None
    vclass, action, wfo4, phen, sig, etn_s, begin_s, end_s = m.groups()
    year = int(time.strftime("%Y", time.gmtime()))
    if begin_s and len(begin_s) >= 2:
        year = 2000 + int(begin_s[:2])
    elif end_s and len(end_s) >= 2:
        year = 2000 + int(end_s[:2])
    etn = int(etn_s)
    return {
        "year": year,
        "vtec_class": vclass,
        "vtec_action": action,
        "wfo4": wfo4,
        "phenomena": phen,
        "significance": sig,
        "eventid": etn,
        "ps_code": f"{phen}.{sig}",
        "vtec_key": f"{year}-{wfo4}-{phen}-{sig}-{etn:04d}",
    }


def _human_vtec_title(phen: str, sig: str, fallback: str) -> str:
    p_name = VTEC_PHENOMENA.get(phen.upper(), "")
    s_name = VTEC_SIGNIFICANCE.get(sig.upper(), "")
    if p_name and s_name:
        return f"{p_name} {s_name}"
    return fallback


def parse_iembot_message(room: str, msg: dict[str, Any]) -> dict[str, Any]:
    """Convert one JSON item from weather.im/iembot-json/room/{room} into a normalized alert dict."""
    seqnum = int(msg.get("seqnum") or 0)
    ts_utc = str(msg.get("ts") or "")
    author = str(msg.get("author") or "iembot")
    product_id = str(msg.get("product_id") or "").strip()
    markup = str(msg.get("message") or "")

    text = strip_xhtml(markup)
    urls = extract_urls(markup)
    pid_info = parse_product_id(product_id)

    wfo = pid_info["wfo"]
    if not wfo and room.lower().endswith("chat") and len(room) == 7:
        wfo = room[:3].upper()
    if not wfo:
        m_wfo = re.match(r"^([A-Z]{3})\s+(?:issues|continues|cancels|expires|updates|extends|upgrades)", text)
        if m_wfo:
            wfo = m_wfo.group(1)

    pil = pid_info["pil"]
    pil3 = pid_info["pil3"]

    # Classify empty product_id messages (ASOS wind gusts, routine PIREPs, spotter text)
    asos_gust_mph = 0.0
    if not pil3:
        low = text.lower()
        if "asos" in low or "awos" in low or "reports gust" in low:
            pil3 = "ASOS"
            pil = "ASOS"
            mg = _ASOS_GUST_MPH_RE.search(text)
            if mg:
                try:
                    asos_gust_mph = float(mg.group(1))
                except ValueError:
                    pass
            else:
                mkt = _ASOS_GUST_KT_RE.search(text)
                if mkt:
                    try:
                        asos_gust_mph = float(mkt.group(1)) * 1.15078
                    except ValueError:
                        pass
        elif "pilot report" in low or "pirep" in low or "ua /ov" in low:
            pil3 = "PIR"
            pil = "PIREP"
        else:
            pil3 = "BOT"
            pil = "BOT"

    # Extract VTEC from link URL if present
    vtec = {
        "year": 0,
        "vtec_class": "",
        "vtec_action": "",
        "wfo4": pid_info["cccc"],
        "phenomena": "",
        "significance": "",
        "eventid": 0,
        "ps_code": "",
        "vtec_key": "",
    }
    primary_url = urls[0] if urls else ""
    for u in urls:
        mv = _VTEC_URL_RE.search(u)
        if mv:
            yr, vcls, act, w4, phen, sig, etn_s = mv.groups()
            vtec = {
                "year": int(yr),
                "vtec_class": vcls,
                "vtec_action": act,
                "wfo4": w4,
                "phenomena": phen,
                "significance": sig,
                "eventid": int(etn_s),
                "ps_code": f"{phen}.{sig}",
                "vtec_key": f"{yr}-{w4}-{phen}-{sig}-{int(etn_s):04d}",
            }
            if not wfo:
                wfo = normalize_wfo(w4)
            break

    if not primary_url and product_id:
        primary_url = IEM_PRODUCT_WEB_URL.format(product_id=product_id)

    # Extract quick flags from message text
    upper_text = text.upper()
    is_emergency = "TORNADO EMERGENCY" in upper_text or "FLASH FLOOD EMERGENCY" in upper_text
    is_pds = "PARTICULARLY DANGEROUS SITUATION" in upper_text or "PDS " in upper_text or "(PDS)" in upper_text

    # Build clean human title
    title = ""
    if vtec["phenomena"] and vtec["significance"]:
        base = _human_vtec_title(vtec["phenomena"], vtec["significance"], f"{vtec['ps_code']}")
        action_word = {
            "NEW": "",
            "CON": " (Update)",
            "CAN": " (Cancelled)",
            "EXP": " (Expired)",
            "EXA": " (Area Extended)",
            "EXB": " (Extended)",
            "EXT": " (Time Extended)",
            "UPG": " (Upgraded)",
            "COR": " (Corrected)",
        }.get(vtec["vtec_action"], "")
        if is_emergency:
            title = f"{base.upper()} — EMERGENCY"
        elif is_pds:
            title = f"PDS {base}{action_word}"
        else:
            title = f"{base}{action_word}"
    elif pil3 in _ENTH_PRODUCT_MAP:
        title = _ENTH_PRODUCT_MAP[pil3][1]
    elif pil3:
        title = f"{wfo} {pil3}" if wfo else pil3
    else:
        title = "IEMBot Alert"

    # Extract area list mentions & states for fast county matching
    mentioned_states = sorted(set(re.findall(r"\[([A-Z]{2})\]", text)))
    for m_lsr in _LSR_LOC_RE.finditer(text):
        st = m_lsr.group(2).upper()
        if st not in mentioned_states:
            mentioned_states.append(st)

    area_truncated = bool(_TRUNCATED_AREA_RE.search(text))
    expires_text = ""
    me = _EXPIRE_RE.search(text)
    if me:
        expires_text = me.group(1).strip()

    uid = f"{room}:{seqnum}:{product_id}" if seqnum else f"{room}:{product_id}:{hash(text)}"

    return {
        "uid": uid,
        "room": room,
        "seqnum": seqnum,
        "ts_utc": ts_utc,
        "received_at": time.time(),
        "author": author,
        "product_id": product_id,
        "wmo_ts": pid_info["wmo_ts"],
        "ttaaii": pid_info["ttaaii"],
        "pil": pil,
        "pil3": pil3,
        "wfo": wfo,
        "wfo4": vtec["wfo4"] or pid_info["cccc"],
        "title": title,
        "summary": text,
        "url": primary_url,
        "vtec_url": (
            IEM_VTEC_WEB_URL.format(
                year=vtec["year"],
                wfo4=vtec["wfo4"],
                phen=vtec["phenomena"],
                sig=vtec["significance"],
                etn=vtec["eventid"],
            )
            if vtec["eventid"] and vtec["wfo4"]
            else ""
        ),
        "vtec_key": vtec["vtec_key"],
        "vtec_class": vtec["vtec_class"],
        "vtec_action": vtec["vtec_action"],
        "phenomena": vtec["phenomena"],
        "significance": vtec["significance"],
        "eventid": vtec["eventid"],
        "ps_code": vtec["ps_code"],
        "is_emergency": is_emergency,
        "is_pds": is_pds,
        "tornado_tag": "OBSERVED" if "OBSERVED TORNADO" in upper_text else "",
        "damage_threat": (
            "CATASTROPHIC" if "CATASTROPHIC" in upper_text else
            "DESTRUCTIVE" if "DESTRUCTIVE" in upper_text else
            "CONSIDERABLE" if "CONSIDERABLE" in upper_text else ""
        ),
        "wind_mph": 0,
        "hail_in": 0.0,
        "asos_gust_mph": asos_gust_mph,
        "hazard": "",
        "source": "",
        "impact": "",
        "motion": "",
        "ugc_codes": [],
        "mentioned_states": mentioned_states,
        "area_truncated": area_truncated,
        "expires_text": expires_text,
        "raw_text": "",
        "matched_area": False,
        "priority": "normal",
        "notified": False,
        "simulated": False,
    }


def enrich_alert_with_raw_text(alert: dict[str, Any], raw_text: str, sbw_props: dict[str, Any] | None = None) -> dict[str, Any]:
    """Attach raw NWS text and merge parsed UGCs, VTEC (if missing), and IBW tags."""
    if not raw_text and not sbw_props:
        return alert
    if raw_text:
        alert["raw_text"] = raw_text
        ugcs = parse_ugc_codes(raw_text)
        if ugcs:
            alert["ugc_codes"] = ugcs
        if not alert.get("vtec_key"):
            vt = extract_vtec_from_text(raw_text)
            if vt:
                alert.update(vt)
                alert["vtec_url"] = IEM_VTEC_WEB_URL.format(
                    year=vt["year"],
                    wfo4=vt["wfo4"],
                    phen=vt["phenomena"],
                    sig=vt["significance"],
                    etn=vt["eventid"],
                )
                base = _human_vtec_title(vt["phenomena"], vt["significance"], vt["ps_code"])
                alert["title"] = base
    tags = parse_ibw_and_tags(raw_text, sbw_props=sbw_props)
    for k in ("is_emergency", "is_pds"):
        if tags[k]:
            alert[k] = True
    for k in ("tornado_tag", "damage_threat", "snow_squall_tag", "hazard", "source", "impact", "motion"):
        if tags.get(k):
            alert[k] = tags[k]
    if tags["wind_mph"] > (alert.get("wind_mph") or 0):
        alert["wind_mph"] = tags["wind_mph"]
    if tags["hail_in"] > (alert.get("hail_in") or 0.0):
        alert["hail_in"] = tags["hail_in"]

    if alert.get("is_emergency") and "EMERGENCY" not in alert["title"].upper():
        alert["title"] = f"{alert['title'].upper()} — EMERGENCY"
    elif alert.get("is_pds") and "PDS" not in alert["title"].upper():
        alert["title"] = f"PDS {alert['title']}"
    return alert


def needs_raw_text_for_area(alert: dict[str, Any]) -> bool:
    """Return True when IEMBot's short summary probably omits county/zone names we need to verify."""
    if not alert.get("product_id") or alert.get("ugc_codes"):
        return False
    if alert.get("area_truncated"):
        return True
    # Many WSW/NPW/SPS/SVS/FFS/FLW/FLS/WCN/RFW/CFW alerts omit counties or use zones
    if alert.get("pil3") in ("TOR", "SVR", "FFW", "SQW", "EWW", "DSW", "WSW", "NPW", "SPS", "WCN", "FLW", "FLS", "FFA", "RFW", "CFW", "SVS", "FFS"):
        return True
    return False


def match_user_area(
    alert: dict[str, Any],
    watched_ugcs: set[str],
    watched_name_states: set[tuple[str, str]],
) -> bool:
    """Determine if alert affects the user's configured county/counties/zones."""
    if not watched_ugcs and not watched_name_states:
        return False

    # 1. Exact UGC match from parsed raw NWS text is authoritative!
    alert_ugcs = alert.get("ugc_codes") or []
    if alert_ugcs and watched_ugcs:
        return any(u.upper() in watched_ugcs for u in alert_ugcs)

    # 2. Fast text matching against IEMBot summary (county/parish/borough + state)
    summary = alert.get("summary") or ""
    if not summary:
        return False

    def _name_matches(segment: str, target_name: str) -> bool:
        seg_low = segment.lower()
        # Handle "St." vs "Saint" normalization gently
        variants = {target_name}
        if target_name.startswith("st. "):
            variants.add("saint " + target_name[4:])
        elif target_name.startswith("saint "):
            variants.add("st. " + target_name[6:])
        for v in variants:
            if re.search(rf"\b{re.escape(v)}\b", seg_low):
                return True
        return False

    # Check structured "for A, B, C [ST]" segments first
    for m in _FOR_BRACKET_RE.finditer(summary):
        area_seg, st = m.group(1), m.group(2).upper()
        for cname, cst in watched_name_states:
            if st == cst and _name_matches(area_seg, cname):
                return True

    for m in _PAREN_BRACKET_RE.finditer(summary):
        area_seg, st = m.group(1), m.group(2).upper()
        for cname, cst in watched_name_states:
            if st == cst and _name_matches(area_seg, cname):
                return True

    # LSR format: "[Geauga Co, OH]"
    for m in _LSR_LOC_RE.finditer(summary):
        loc_seg, st = m.group(1), m.group(2).upper()
        for cname, cst in watched_name_states:
            if st == cst and _name_matches(loc_seg, cname):
                return True

    # Fallback: if summary literally mentions the state code and the county name
    summary_upper = summary.upper()
    for cname, cst in watched_name_states:
        if f"[{cst}]" in summary_upper or f", {cst}" in summary_upper or f" {cst} " in f" {summary_upper} ":
            if _name_matches(summary, cname):
                return True

    return False


def _matches_pil_pattern_list(pil: str, pil3: str, raw_patterns: str) -> bool:
    if not raw_patterns.strip():
        return False
    for token in raw_patterns.split(","):
        pat = token.strip()
        if not pat:
            continue
        pat_u = pat.upper()
        if pil.upper().startswith(pat_u) or pil3.upper() == pat_u:
            return True
        try:
            if re.search(pat, pil, re.IGNORECASE) or re.search(pat, pil3, re.IGNORECASE):
                return True
        except re.error:
            pass
    return False


def _find_simple_group(alert: dict[str, Any]) -> dict[str, Any] | None:
    ps = (alert.get("ps_code") or "").upper()
    pil3 = (alert.get("pil3") or "").upper()
    # First prefer exact VTEC match so e.g. MWW Gale Warning matches marine_warnings, not NPW
    if ps:
        for grp in SIMPLE_GROUPS:
            if ps in grp["vtec"]:
                return grp
    # Then PIL match
    if pil3:
        for grp in SIMPLE_GROUPS:
            if pil3 in grp["pils"]:
                return grp
    # Fallback heuristics for SVS/FFS updates to urgent warnings
    if pil3 == "SVS":
        return next((g for g in SIMPLE_GROUPS if g["id"] == "severe_tstorm_warning"), None)
    if pil3 == "FFS":
        return next((g for g in SIMPLE_GROUPS if g["id"] == "flash_flood_warning"), None)
    return None


def evaluate_alert(
    alert: dict[str, Any],
    cfg: dict[str, Any],
    watched_ugcs: set[str],
    watched_name_states: set[tuple[str, str]],
    watched_states: set[str],
) -> tuple[bool, str, str]:
    """
    Decide if an alert should notify and at what tier.
    Returns (should_notify, tier, reason).
      tier: "silent" | "normal" | "high" | "urgent"
    """
    matched_area = match_user_area(alert, watched_ugcs, watched_name_states)
    alert["matched_area"] = matched_area
    pil = (alert.get("pil") or "").upper()
    pil3 = (alert.get("pil3") or "").upper()
    ps = (alert.get("ps_code") or "").upper()
    action = (alert.get("vtec_action") or "").upper()
    is_enth = bool(cfg.get("enthusiast_mode", False))
    has_area = bool(watched_ugcs or watched_name_states)

    # Global national-center room state filter in enthusiast mode
    if is_enth and alert.get("room") in ("botstalk", "spcchat", "wpcchat", "nhcchat"):
        ibw_cfg = cfg.get("ibw", {})
        if ibw_cfg.get("filter_national_by_state", True) and watched_states:
            m_states = set(alert.get("mentioned_states") or [])
            # Always let broad outlooks/discussions through for SPC/WPC/NHC if explicitly enabled,
            # only state-filter botstalk and state-specific VTEC alerts
            if alert.get("room") == "botstalk" and m_states and not (m_states & watched_states):
                return False, "silent", "Outside watched state(s)"

    if not is_enth:
        # ---- SIMPLE MODE ----
        grp = _find_simple_group(alert)
        if not grp:
            return False, "silent", "Product not in simple alert groups"
        if not cfg.get("simple_products", {}).get(grp["id"], False):
            return False, "silent", f"{grp['label']} disabled"

        tier = grp["tier"]
        # Suppress routine cancels/expirations/continuations in Simple Mode unless it's an upgrade or new/extended
        if action in ("EXP", "CAN", "ROU"):
            return False, "silent", f"Routine VTEC action {action}"
        if action == "CON" and pil3 not in ("TOR", "SVR", "FFW"):
            return False, "silent", "Continuation update suppressed in Simple Mode"

        # County scope check
        scope = cfg.get("simple_scope", "county")
        is_disc = grp["id"] in ("discussions",)
        if has_area and not is_disc:
            if scope == "county" and not matched_area:
                return False, "silent", "Not in selected county"
            if scope == "county_plus_urgent_wfo" and not matched_area and tier != "urgent":
                return False, "silent", "Not in selected county (non-urgent)"

        # Escalate Tornado/Flash Flood Emergency or PDS to top urgent
        if alert.get("is_emergency") or alert.get("is_pds"):
            tier = "urgent"

        return True, tier, f"Matched {grp['label']}"

    # ---- WEATHER ENTHUSIAST MODE ----
    # Custom blocklist wins immediately
    if _matches_pil_pattern_list(pil, pil3, cfg.get("custom_pil_block", "")):
        return False, "silent", "Blocked by custom PIL denylist"

    custom_allowed = _matches_pil_pattern_list(pil, pil3, cfg.get("custom_pil_allow", ""))

    # VTEC action filter
    if action:
        action_rules = cfg.get("vtec_actions", {})
        if not action_rules.get(action, False) and not alert.get("is_emergency"):
            return False, "silent", f"VTEC action {action} filtered"

    # Lookup granular rule by canonical pil3 (or VTEC fallback)
    rules = cfg.get("enthusiast_products", {})
    rule_key = pil3
    if rule_key not in rules and ps:
        # Map VTEC phenomena to best-matching PIL rule
        phen = ps.split(".")[0]
        phen_to_pil = {
            "TO": "TOR" if ps.endswith(".W") else "WCN",
            "SV": "SVR" if ps.endswith(".W") else "WCN",
            "FF": "FFW" if ps.endswith(".W") else "FFA",
            "FL": "FLW" if ps.endswith(".W") else "FLS",
            "FA": "FLW" if ps.endswith(".W") else "FLS",
            "SQ": "SQW",
            "EW": "EWW",
            "DS": "DSW",
            "MA": "SMW",
            "TS": "TSU",
            "WS": "WSW", "BZ": "WSW", "IS": "WSW", "LE": "WSW", "WW": "WSW", "WC": "WSW", "EC": "WSW",
            "HW": "NPW", "WI": "NPW", "EH": "NPW", "XH": "NPW", "HT": "NPW", "FZ": "NPW", "FR": "NPW", "FG": "NPW",
            "FW": "RFW", "RF": "RFW",
            "GL": "MWW", "SR": "MWW", "SE": "MWW", "SC": "MWW",
            "CF": "CFW", "LS": "CFW", "SU": "CFW",
        }
        rule_key = phen_to_pil.get(phen, pil3)

    rule = rules.get(rule_key)
    if not rule:
        if not custom_allowed:
            return False, "silent", f"Unlisted PIL {pil3}"
        enabled = True
        tier = "normal"
        rule_scope = "wfo"
    else:
        enabled = bool(rule.get("enabled", False)) or custom_allowed
        tier = str(rule.get("priority", "normal"))
        rule_scope = str(rule.get("scope", "wfo"))

    if not enabled:
        return False, "silent", f"{rule_key} disabled"

    # Per-product area scope
    if has_area and rule_scope == "county" and not matched_area:
        return False, "silent", f"{rule_key} outside watched counties/zones"

    # ASOS wind gust threshold
    ibw_cfg = cfg.get("ibw", {})
    if rule_key == "ASOS":
        min_gust = float(ibw_cfg.get("asos_min_gust_mph", 50))
        if (alert.get("asos_gust_mph") or 0.0) < min_gust:
            return False, "silent", f"ASOS gust below {min_gust:.0f} mph"

    # SVR significance gating (optional)
    if rule_key == "SVR" and ibw_cfg.get("svr_only_significant", False):
        dmg = (alert.get("damage_threat") or "").upper()
        wind = int(alert.get("wind_mph") or 0)
        hail = float(alert.get("hail_in") or 0.0)
        if dmg not in ("CONSIDERABLE", "DESTRUCTIVE", "CATASTROPHIC"):
            if wind < int(ibw_cfg.get("svr_min_wind_mph", 58)) and hail < float(ibw_cfg.get("svr_min_hail_in", 1.0)):
                return False, "silent", "SVR below configured wind/hail/damage threshold"

    # IBW Auto-Escalation to Urgent
    should_escalate = False
    reasons: list[str] = []
    if ibw_cfg.get("escalate_emergency", True) and alert.get("is_emergency"):
        should_escalate = True
        reasons.append("EMERGENCY")
    if ibw_cfg.get("escalate_pds", True) and alert.get("is_pds"):
        should_escalate = True
        reasons.append("PDS")
    if ibw_cfg.get("escalate_observed_tornado", True) and "OBSERVED" in (alert.get("tornado_tag") or "").upper():
        should_escalate = True
        reasons.append("OBSERVED TORNADO")
    dmg = (alert.get("damage_threat") or "").upper()
    if ibw_cfg.get("escalate_destructive", True) and dmg in ("DESTRUCTIVE", "CATASTROPHIC"):
        should_escalate = True
        reasons.append(dmg)
    if ibw_cfg.get("escalate_considerable", False) and dmg == "CONSIDERABLE":
        should_escalate = True
        reasons.append("CONSIDERABLE")
    esc_wind = int(ibw_cfg.get("escalate_wind_mph", 70))
    if esc_wind > 0 and int(alert.get("wind_mph") or 0) >= esc_wind:
        should_escalate = True
        reasons.append(f"WIND {alert['wind_mph']} MPH")
    esc_hail = float(ibw_cfg.get("escalate_hail_in", 1.75))
    if esc_hail > 0 and float(alert.get("hail_in") or 0.0) >= esc_hail:
        should_escalate = True
        reasons.append(f"HAIL {alert['hail_in']:.2f} IN")

    if should_escalate and PRIORITY_ORDER.get(tier, 1) < PRIORITY_ORDER["urgent"]:
        tier = "urgent"

    if tier == "silent":
        return False, "silent", f"{rule_key} set to silent log"

    reason = f"Matched {rule_key}" + (f" · Escalated ({', '.join(reasons)})" if reasons else "")
    return True, tier, reason
