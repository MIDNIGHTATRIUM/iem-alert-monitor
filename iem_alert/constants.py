"""Constants, NWS VTEC/AFOS catalogs, endpoints, and default presets."""

from pathlib import Path

APP_ID = "io.github.iemalerttray"
APP_NAME = "IEM Alert Monitor"
USER_AGENT = "IEMAlertMonitor/1.0 (+local GTK4 desktop alert utility)"

PROJECT_ROOT = Path(__file__).resolve().parent.parent
ICONS_DIR = PROJECT_ROOT / "data" / "icons"
LAUNCHER_PATH = PROJECT_ROOT / "iem-alert-tray"

CONFIG_DIR = Path.home() / ".config" / "iem-alert-tray"
CONFIG_FILE = CONFIG_DIR / "config.json"

DATA_DIR = Path.home() / ".local" / "share" / "iem-alert-tray"
DB_FILE = DATA_DIR / "alerts.db"
CATALOG_FILE = DATA_DIR / "catalog.json"
SOUNDS_DIR = DATA_DIR / "sounds"
AUTOSTART_DIR = Path.home() / ".config" / "autostart"
AUTOSTART_FILE = AUTOSTART_DIR / f"{APP_ID}.desktop"

# IEM / IEMBot endpoints
IEMBOT_ROOM_URL = "https://weather.im/iembot-json/room/{room}?seqnum={seqnum}"
IEM_WFO_URL = "https://mesonet.agron.iastate.edu/geojson/network/WFO.geojson"
IEM_UGC_URL = "https://mesonet.agron.iastate.edu/api/1/nws/ugcs.json"
IEM_SBW_URL = "https://mesonet.agron.iastate.edu/geojson/sbw.geojson"
IEM_NWSTEXT_URL = "https://mesonet.agron.iastate.edu/api/1/nwstext/{product_id}"
IEM_PRODUCT_WEB_URL = "https://mesonet.agron.iastate.edu/p.php?pid={product_id}"
IEM_VTEC_WEB_URL = "https://mesonet.agron.iastate.edu/vtec/?year={year}&wfo={wfo4}&phenomena={phen}&significance={sig}&eventid={etn:04d}"

# National Center IEMBot chatrooms
NATIONAL_CENTERS = [
    ("spc", "SPC", "Storm Prediction Center", "spcchat", "Convective outlooks, MCDs, watches, fire weather"),
    ("wpc", "WPC", "Weather Prediction Center", "wpcchat", "Excessive rainfall, MPDs, national discussions"),
    ("nhc", "NHC", "National Hurricane Center", "nhcchat", "Tropical cyclones, advisories, discussions"),
    ("botstalk", "ALL", "Global botstalk (High Volume!)", "botstalk", "All NWS offices nationwide — use strict filters"),
]

# VTEC phenomena human-readable names
VTEC_PHENOMENA = {
    "TO": "Tornado",
    "SV": "Severe Thunderstorm",
    "FF": "Flash Flood",
    "FA": "Flood",
    "FL": "River Flood",
    "SQ": "Snow Squall",
    "EW": "Extreme Wind",
    "HU": "Hurricane",
    "TY": "Typhoon",
    "TR": "Tropical Storm",
    "TS": "Tsunami",
    "MA": "Special Marine",
    "DS": "Dust Storm",
    "SS": "Storm Surge",
    "BZ": "Blizzard",
    "WS": "Winter Storm",
    "IS": "Ice Storm",
    "LE": "Lake Effect Snow",
    "WW": "Winter Weather",
    "WC": "Wind Chill",
    "CW": "Cold Weather",
    "EC": "Extreme Cold",
    "HW": "High Wind",
    "WI": "Wind",
    "FW": "Fire Weather",
    "RF": "Fire Weather",
    "EH": "Excessive Heat",
    "XH": "Extreme Heat",
    "HT": "Heat",
    "FZ": "Freeze",
    "FR": "Frost",
    "FG": "Dense Fog",
    "ZF": "Freezing Fog",
    "AQ": "Air Quality",
    "SM": "Dense Smoke",
    "GL": "Gale",
    "SR": "Storm",
    "HF": "Hurricane Force Wind",
    "SC": "Small Craft",
    "SE": "Hazardous Seas",
    "SU": "High Surf",
    "RP": "Rip Current",
    "CF": "Coastal Flood",
    "LS": "Lakeshore Flood",
    "BH": "Beach Hazards",
    "DU": "Blowing Dust",
    "LO": "Low Water",
    "UP": "Ice Accretion",
    "AF": "Ashfall",
    "AS": "Air Stagnation",
    "LW": "Lake Wind",
    "MS": "Dense Smoke",
    "RB": "Small Craft (Rough Bar)",
    "SI": "Small Craft (Winds)",
    "SW": "Small Craft (Hazardous Seas)",
    "MH": "Ashfall",
    "BS": "Blowing Snow",
    "SN": "Snow",
    "ZR": "Freezing Rain",
    "HS": "Heavy Snow",
    "SB": "Snow and Blowing Snow",
    "HP": "Heavy Sleet",
    "TY": "Typhoon",
}

VTEC_SIGNIFICANCE = {
    "W": "Warning",
    "A": "Watch",
    "Y": "Advisory",
    "S": "Statement",
    "O": "Outlook",
    "F": "Forecast",
    "N": "Synopsis",
}

VTEC_ACTIONS = [
    ("NEW", "New event issued", True),
    ("UPG", "Upgraded", True),
    ("EXA", "Extended in area", True),
    ("EXB", "Extended in area & time", True),
    ("EXT", "Extended in time", True),
    ("CON", "Continuation / update", False),
    ("COR", "Correction", False),
    ("CAN", "Cancelled", False),
    ("EXP", "Expired", False),
    ("ROU", "Routine", False),
]

# Simple-mode product categories shown to normal users.
# Each maps to a tier ("urgent", "high", "normal"), default enabled, label, subtitle.
SIMPLE_GROUPS = [
    {
        "id": "tornado_warning",
        "label": "Tornado Warnings",
        "subtitle": "TOR / TO.W — life-threatening rotation",
        "tier": "urgent",
        "default": True,
        "pils": ["TOR"],
        "vtec": ["TO.W"],
    },
    {
        "id": "severe_tstorm_warning",
        "label": "Severe Thunderstorm Warnings",
        "subtitle": "SVR / SV.W — destructive wind or large hail",
        "tier": "urgent",
        "default": True,
        "pils": ["SVR"],
        "vtec": ["SV.W"],
    },
    {
        "id": "flash_flood_warning",
        "label": "Flash Flood Warnings",
        "subtitle": "FFW / FF.W — rapid life-threatening flooding",
        "tier": "urgent",
        "default": True,
        "pils": ["FFW"],
        "vtec": ["FF.W"],
    },
    {
        "id": "extreme_warnings",
        "label": "Extreme & Special Warnings",
        "subtitle": "Snow Squall, Extreme Wind, Hurricane, Storm Surge, Tsunami, Dust Storm",
        "tier": "urgent",
        "default": True,
        "pils": ["SQW", "EWW", "DSW", "TCV", "TSU"],
        "vtec": ["SQ.W", "EW.W", "HU.W", "TY.W", "TR.W", "SS.W", "TS.W", "DS.W", "HF.W", "AF.W"],
    },
    {
        "id": "marine_warnings",
        "label": "Special Marine & Gale Warnings",
        "subtitle": "SMW, Gale, Storm, Hazardous Seas warnings",
        "tier": "high",
        "default": False,
        "pils": ["SMW", "MWW"],
        "vtec": ["MA.W", "GL.W", "SR.W", "SE.W"],
    },
    {
        "id": "watches",
        "label": "Severe, Flood & Winter Watches",
        "subtitle": "Tornado, Severe T-Storm, Flash Flood, Winter Storm & Hurricane Watches",
        "tier": "high",
        "default": True,
        "pils": ["SEL", "SAW", "WOU", "FFA", "WCN"],
        "vtec": ["TO.A", "SV.A", "FF.A", "WS.A", "BZ.A", "HU.A", "TR.A", "SS.A", "HW.A", "EC.A"],
    },
    {
        "id": "winter_weather",
        "label": "Winter Warnings & Advisories",
        "subtitle": "Blizzard, Winter Storm, Ice Storm, Lake Effect, Winter Weather Advisory",
        "tier": "high",
        "default": True,
        "pils": ["WSW"],
        "vtec": ["BZ.W", "WS.W", "IS.W", "LE.W", "WW.Y", "WC.W", "WC.Y", "EC.W", "CW.Y", "CW.W"],
    },
    {
        "id": "flood_hydro",
        "label": "Flood Warnings & Advisories",
        "subtitle": "River Flood, Areal Flood warnings, watches, and advisories",
        "tier": "normal",
        "default": True,
        "pils": ["FLW", "FLS", "FFS"],
        "vtec": ["FL.W", "FA.W", "FL.A", "FA.A", "FL.Y", "FA.Y"],
    },
    {
        "id": "advisories_sps",
        "label": "Other Advisories & Special Statements",
        "subtitle": "Wind, Heat, Freeze, Red Flag, Dense Fog, Coastal, Air Quality, SPS",
        "tier": "normal",
        "default": True,
        "pils": ["NPW", "RFW", "CFW", "SPS", "AQW", "AQA", "HWW"],
        "vtec": [
            "HW.W", "WI.Y", "LW.Y", "FW.W", "FW.A", "RF.W", "EH.W", "XH.W", "HT.Y",
            "FZ.W", "FZ.A", "FR.Y", "FG.Y", "ZF.Y", "DU.Y", "AQ.Y", "SM.Y", "CF.W",
            "CF.Y", "CF.A", "LS.W", "LS.Y", "SU.Y", "SU.W", "RP.S", "BH.S", "SC.Y",
        ],
    },
    {
        "id": "lsr",
        "label": "Local Storm Reports (LSR)",
        "subtitle": "Spotter & measured reports of tornadoes, hail, wind, snow, flooding",
        "tier": "normal",
        "default": False,
        "pils": ["LSR"],
        "vtec": [],
    },
    {
        "id": "discussions",
        "label": "Outlooks & Forecast Discussions",
        "subtitle": "HWO (Hazardous Weather Outlook) & AFD (Area Forecast Discussion)",
        "tier": "normal",
        "default": False,
        "pils": ["HWO", "AFD"],
        "vtec": [],
    },
]

# Granular AFOS/PIL product catalog for Weather Enthusiast mode.
# Tuple: (key, label, category, default_enabled, default_priority, default_scope)
# default_scope: "county" | "wfo"
ENTHUSIAST_PRODUCTS = [
    # Warnings & Critical
    ("TOR", "Tornado Warning (TOR / TO.W)", "Severe Warnings", True, "urgent", "county"),
    ("SVR", "Severe Thunderstorm Warning (SVR / SV.W)", "Severe Warnings", True, "urgent", "county"),
    ("FFW", "Flash Flood Warning (FFW / FF.W)", "Severe Warnings", True, "urgent", "county"),
    ("SVS", "Severe Weather Statement (SVS)", "Severe Warnings", True, "normal", "county"),
    ("FFS", "Flash Flood Statement (FFS)", "Severe Warnings", True, "normal", "county"),
    ("SQW", "Snow Squall Warning (SQW / SQ.W)", "Severe Warnings", True, "urgent", "county"),
    ("EWW", "Extreme Wind Warning (EWW / EW.W)", "Severe Warnings", True, "urgent", "county"),
    ("DSW", "Dust Storm Warning (DSW / DS.W)", "Severe Warnings", True, "urgent", "county"),
    ("SMW", "Special Marine Warning (SMW / MA.W)", "Marine & Tropical", False, "high", "wfo"),
    ("TSU", "Tsunami Message (TSU / TS.W)", "Marine & Tropical", True, "urgent", "wfo"),
    # Watches & Advisories
    ("WCN", "Watch County Notification (WCN)", "Watches & Advisories", True, "high", "county"),
    ("SEL", "Severe Weather Watch (SEL / SPC)", "Watches & Advisories", True, "high", "wfo"),
    ("SAW", "Watch Preliminary Notice (SAW / SPC)", "Watches & Advisories", False, "normal", "wfo"),
    ("WOU", "Watch Outline Update (WOU / SPC)", "Watches & Advisories", False, "normal", "wfo"),
    ("WSW", "Winter Weather Message (WSW)", "Watches & Advisories", True, "high", "county"),
    ("NPW", "Non-Precip Weather Message (NPW)", "Watches & Advisories", True, "normal", "county"),
    ("FLW", "Flood Warning (FLW)", "Hydro", True, "high", "county"),
    ("FLS", "Flood Statement / Advisory (FLS)", "Hydro", True, "normal", "county"),
    ("FFA", "Flood Watch (FFA)", "Hydro", True, "normal", "county"),
    ("RFW", "Red Flag / Fire Weather (RFW)", "Watches & Advisories", True, "normal", "county"),
    ("CFW", "Coastal / Lakeshore Flood (CFW)", "Marine & Tropical", False, "normal", "county"),
    ("MWW", "Marine Weather Message (MWW)", "Marine & Tropical", False, "normal", "wfo"),
    ("MWS", "Marine Weather Statement (MWS)", "Marine & Tropical", False, "silent", "wfo"),
    ("SPS", "Special Weather Statement (SPS)", "Statements & Reports", True, "normal", "county"),
    # Reports & Outlooks
    ("LSR", "Local Storm Report (LSR)", "Statements & Reports", False, "normal", "wfo"),
    ("ASOS", "IEMBot ASOS Reports (gusts/extremes)", "Statements & Reports", False, "normal", "wfo"),
    ("PNS", "Public Information Statement (PNS)", "Statements & Reports", False, "normal", "wfo"),
    ("HWO", "Hazardous Weather Outlook (HWO)", "Discussions & Outlooks", False, "normal", "wfo"),
    ("AFD", "Area Forecast Discussion (AFD)", "Discussions & Outlooks", False, "normal", "wfo"),
    ("NOW", "Short Term Forecast (NOW)", "Discussions & Outlooks", False, "silent", "wfo"),
    ("RWS", "Regional Weather Summary (RWS)", "Discussions & Outlooks", False, "silent", "wfo"),
    # National Center Products
    ("MCD", "SPC Mesoscale Discussion (SWOMCD)", "National Centers", False, "high", "wfo"),
    ("PTS", "SPC Convective Outlook (PTS / SWODY)", "National Centers", False, "normal", "wfo"),
    ("PFW", "SPC Fire Weather Outlook (PFW)", "National Centers", False, "silent", "wfo"),
    ("MPD", "WPC Mesoscale Precip Discussion (MPD)", "National Centers", False, "normal", "wfo"),
    ("PMD", "WPC Forecast Discussions (PMD)", "National Centers", False, "silent", "wfo"),
    ("TCP", "NHC Tropical Public Advisory (TCP)", "National Centers", False, "high", "wfo"),
    ("TCD", "NHC Tropical Discussion (TCD)", "National Centers", False, "normal", "wfo"),
    ("TWO", "NHC Tropical Weather Outlook (TWO)", "National Centers", False, "normal", "wfo"),
    ("TWD", "NHC Tropical Weather Discussion (TWD)", "National Centers", False, "silent", "wfo"),
    # Routine / Aviation / Climate
    ("CLI", "Daily Climate Report (CLI)", "Routine & Aviation", False, "silent", "wfo"),
    ("RTP", "Regional Temp & Precip (RTP)", "Routine & Aviation", False, "silent", "wfo"),
    ("ZFP", "Zone Forecast Package (ZFP)", "Routine & Aviation", False, "silent", "wfo"),
    ("TAF", "Terminal Aerodrome Forecast (TAF)", "Routine & Aviation", False, "silent", "wfo"),
    ("PIR", "Pilot Reports (PIREP)", "Routine & Aviation", False, "silent", "wfo"),
    ("FTM", "Radar Free Text Message (FTM)", "Routine & Aviation", False, "silent", "wfo"),
    ("HMD", "RFC Hydrometeorological Discussion (HMD)", "Routine & Aviation", False, "silent", "wfo"),
    ("FWF", "Fire Weather Planning Forecast (FWF)", "Routine & Aviation", False, "silent", "wfo"),
]

URGENT_PIL_DEFAULTS = {"TOR", "SVR", "FFW", "SQW", "EWW", "DSW", "TSU"}
WATCH_PIL_DEFAULTS = {"SEL", "SAW", "WOU", "WCN", "FFA"}

PRIORITY_ORDER = {"silent": 0, "normal": 1, "high": 2, "urgent": 3}

# Small offline fallback WFO list in case first startup has no network.
# Replaced automatically by live https://mesonet.agron.iastate.edu/geojson/network/WFO.geojson
FALLBACK_WFOS = [
    {"id": "ABQ", "name": "Albuquerque", "state": "NM"},
    {"id": "AKQ", "name": "Wakefield", "state": "VA"},
    {"id": "ALY", "name": "Albany", "state": "NY"},
    {"id": "AMA", "name": "Amarillo", "state": "TX"},
    {"id": "BMX", "name": "Birmingham", "state": "AL"},
    {"id": "BOU", "name": "Denver/Boulder", "state": "CO"},
    {"id": "BOX", "name": "Boston/Norton", "state": "MA"},
    {"id": "CLE", "name": "Cleveland", "state": "OH"},
    {"id": "CRP", "name": "Corpus Christi", "state": "TX"},
    {"id": "CTP", "name": "State College", "state": "PA"},
    {"id": "DMX", "name": "Des Moines", "state": "IA"},
    {"id": "DTX", "name": "Detroit/Pontiac", "state": "MI"},
    {"id": "DVN", "name": "Quad Cities", "state": "IA"},
    {"id": "EAX", "name": "Kansas City", "state": "MO"},
    {"id": "FFC", "name": "Peachtree City", "state": "GA"},
    {"id": "FWD", "name": "Fort Worth", "state": "TX"},
    {"id": "HGX", "name": "Houston/Galveston", "state": "TX"},
    {"id": "HUN", "name": "Huntsville", "state": "AL"},
    {"id": "ICT", "name": "Wichita", "state": "KS"},
    {"id": "ILN", "name": "Wilmington", "state": "OH"},
    {"id": "ILX", "name": "Lincoln", "state": "IL"},
    {"id": "IND", "name": "Indianapolis", "state": "IN"},
    {"id": "JAN", "name": "Jackson", "state": "MS"},
    {"id": "JAX", "name": "Jacksonville", "state": "FL"},
    {"id": "LIX", "name": "New Orleans", "state": "LA"},
    {"id": "LOT", "name": "Chicago", "state": "IL"},
    {"id": "LSX", "name": "St. Louis", "state": "MO"},
    {"id": "LWX", "name": "Baltimore/Washington", "state": "VA"},
    {"id": "MEG", "name": "Memphis", "state": "TN"},
    {"id": "MFL", "name": "Miami", "state": "FL"},
    {"id": "MKX", "name": "Milwaukee", "state": "WI"},
    {"id": "MLB", "name": "Melbourne", "state": "FL"},
    {"id": "MPX", "name": "Twin Cities", "state": "MN"},
    {"id": "MTR", "name": "San Francisco Bay Area", "state": "CA"},
    {"id": "OAX", "name": "Omaha/Valley", "state": "NE"},
    {"id": "OHX", "name": "Nashville", "state": "TN"},
    {"id": "OKX", "name": "New York", "state": "NY"},
    {"id": "OUN", "name": "Norman", "state": "OK"},
    {"id": "PAH", "name": "Paducah", "state": "KY"},
    {"id": "PBZ", "name": "Pittsburgh", "state": "PA"},
    {"id": "PHI", "name": "Mount Holly", "state": "NJ"},
    {"id": "PQR", "name": "Portland", "state": "OR"},
    {"id": "PSR", "name": "Phoenix", "state": "AZ"},
    {"id": "RAH", "name": "Raleigh", "state": "NC"},
    {"id": "SEW", "name": "Seattle", "state": "WA"},
    {"id": "SGF", "name": "Springfield", "state": "MO"},
    {"id": "SHV", "name": "Shreveport", "state": "LA"},
    {"id": "SLC", "name": "Salt Lake City", "state": "UT"},
    {"id": "STO", "name": "Sacramento", "state": "CA"},
    {"id": "TBW", "name": "Tampa Bay", "state": "FL"},
    {"id": "TSA", "name": "Tulsa", "state": "OK"},
]
