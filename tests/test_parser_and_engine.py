"""Unit tests for parser, rule evaluator, config, storage, and synthesized alert sounds."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from iem_alert.config import ConfigStore, default_config
from iem_alert.parser import (
    enrich_alert_with_raw_text,
    evaluate_alert,
    match_user_area,
    parse_ibw_and_tags,
    parse_iembot_message,
    parse_product_id,
    parse_ugc_codes,
)
from iem_alert.sounds import ensure_default_sounds
from iem_alert.storage import AlertStorage


class TestParser(unittest.TestCase):
    def test_parse_product_id_with_bbb_suffix(self) -> None:
        info = parse_product_id("202612191611-KOTX-FTUS46-TAFPUW-AAA")
        self.assertEqual(info["wfo"], "OTX")
        self.assertEqual(info["pil"], "TAFPUW")
        self.assertEqual(info["pil3"], "TAF")
        self.assertEqual(info["bbb"], "AAA")

    def test_parse_special_national_pils(self) -> None:
        self.assertEqual(parse_product_id("202612191613-KWNS-WUUS01-PTSDY1")["pil3"], "PTS")
        self.assertEqual(parse_product_id("202612191613-KWNS-ACUS11-SWOMCD")["pil3"], "MCD")
        self.assertEqual(parse_product_id("202612191625-KWNS-FNUS31-PFWFD1")["pil3"], "PFW")
        self.assertEqual(parse_product_id("202612191625-KWBC-ACUS11-FFGMPD")["pil3"], "MPD")

    def test_parse_real_iembot_sps_and_vtec(self) -> None:
        msg = {
            "seqnum": 10008891,
            "ts": "2026-12-16 22:51:44",
            "author": "iembot",
            "product_id": "202612162251-KDMX-WWUS83-SPSDMX",
            "message": "<body xmlns='http://www.w3.org/1999/xhtml'><p>DMX issues <a href='https://mesonet.agron.iastate.edu/p.php?pid=202612162251-KDMX-WWUS83-SPSDMX'>Snowfall Resulting in Hazardous Travel</a> for Black Hawk, Boone, Story [IA] till 9:00 PM CST</p></body>",
        }
        a = parse_iembot_message("dmxchat", msg)
        self.assertEqual(a["wfo"], "DMX")
        self.assertEqual(a["pil3"], "SPS")
        self.assertIn("IA", a["mentioned_states"])
        self.assertTrue(match_user_area(a, {"IAC169"}, {("story", "IA")}))
        self.assertFalse(match_user_area(a, {"MNC119"}, {("story", "MN")}))

        mww = {
            "seqnum": 10081354,
            "ts": "2026-12-19 16:15:00",
            "author": "iembot",
            "product_id": "202612191615-KAPX-WHUS73-MWWAPX",
            "message": "<body xmlns='http://www.w3.org/1999/xhtml'><p>APX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-EXB-KAPX-GL-W-0025_2026-12-19T21:00Z'>upgrades Small Craft Advisory to Gale Warning</a> valid at Dec 19, 4:00 PM EST for Sturgeon Pt to Alabaster MI [LH] till Dec 20, 4:00 AM EST</p></body>",
        }
        am = parse_iembot_message("apxchat", mww)
        self.assertEqual(am["vtec_action"], "EXB")
        self.assertEqual(am["ps_code"], "GL.W")
        self.assertEqual(am["eventid"], 25)
        self.assertEqual(am["vtec_key"], "2026-KAPX-GL-W-0025")

    def test_parse_asos_and_lsr(self) -> None:
        asos = {
            "seqnum": 10005783,
            "ts": "2026-12-16 20:56:04",
            "author": "iembot",
            "product_id": "",
            "message": "<body xmlns='http://www.w3.org/1999/xhtml'><p>Frederick,OK (FDR) ASOS reports <strong>gust of 55 knots (63.3 mph) from WNW @ 2013Z</strong></p></body>",
        }
        aa = parse_iembot_message("ounchat", asos)
        self.assertEqual(aa["pil3"], "ASOS")
        self.assertAlmostEqual(aa["asos_gust_mph"], 63.3, places=1)

        lsr = {
            "seqnum": 10081300,
            "ts": "2026-12-19 16:08:00",
            "author": "iembot",
            "product_id": "202612191608-KCLE-NWUS51-LSRCLE",
            "message": "<body xmlns='http://www.w3.org/1999/xhtml'><p>3 SW Chardon [Geauga Co, OH] TRAINED SPOTTER reports SNOW of 2.0 INCH</p></body>",
        }
        al = parse_iembot_message("clechat", lsr)
        self.assertEqual(al["pil3"], "LSR")
        self.assertTrue(match_user_area(al, {"OHC055"}, {("geauga", "OH")}))
        self.assertFalse(match_user_area(al, {"PAC055"}, {("geauga", "PA")}))

    def test_parse_ugc_ranges_and_continuation(self) -> None:
        raw = """667
WWUS83 KDMX 162251
SPSDMX

IAZ004>007-015>017-
044>046-170300-
IAC153-170300-
Emmet-Kossuth-
$$"""
        ugcs = parse_ugc_codes(raw)
        self.assertIn("IAZ004", ugcs)
        self.assertIn("IAZ007", ugcs)
        self.assertIn("IAZ016", ugcs)
        self.assertIn("IAZ045", ugcs)
        self.assertIn("IAC153", ugcs)
        self.assertNotIn("IAZ170", ugcs)
        self.assertNotIn("IAZ300", ugcs)

    def test_parse_ibw_and_emergency(self) -> None:
        raw = """WFUS53 KDMX 212115
TORDMX
IAC153-212200-
/O.NEW.KDMX.TO.W.0012.260521T2115Z-260521T2200Z/
TORNADO EMERGENCY FOR DES MOINES
THIS IS A PARTICULARLY DANGEROUS SITUATION.
HAZARD...Deadly tornado.
SOURCE...Weather spotters confirmed tornado.
IMPACT...You are in a life-threatening situation.
TORNADO...OBSERVED
TORNADO DAMAGE THREAT...CATASTROPHIC
WIND...85MPH
HAIL...2.50IN
TIME...MOT...LOC 240DEG 40KT
$$"""
        tags = parse_ibw_and_tags(raw)
        self.assertTrue(tags["is_emergency"])
        self.assertTrue(tags["is_pds"])
        self.assertEqual(tags["tornado_tag"], "OBSERVED")
        self.assertEqual(tags["damage_threat"], "CATASTROPHIC")
        self.assertEqual(tags["wind_mph"], 85)
        self.assertAlmostEqual(tags["hail_in"], 2.50)
        self.assertIn("240DEG 40KT", tags["motion"])


class TestRuleEvaluation(unittest.TestCase):
    def test_simple_mode_county_filtering_and_urgency(self) -> None:
        cfg = default_config()
        cfg["primary_county"] = {"ugc": "IAC153", "name": "Polk", "state": "IA", "wfo": "DMX"}
        cfg["wfos"] = ["DMX"]

        tor_in = parse_iembot_message("dmxchat", {
            "seqnum": 1,
            "ts": "2026-05-21 21:15:00",
            "product_id": "202605212115-KDMX-WFUS53-TORDMX",
            "message": "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-TO-W-0012_2026-05-21T22:00Z'>issues Tornado Warning</a> for Polk [IA]</p>",
        })
        ok, tier, _ = evaluate_alert(tor_in, cfg, {"IAC153", "IAZ060"}, {("polk", "IA")}, {"IA"})
        self.assertTrue(ok)
        self.assertEqual(tier, "urgent")

        tor_out = parse_iembot_message("dmxchat", {
            "seqnum": 2,
            "ts": "2026-05-21 21:16:00",
            "product_id": "202605212116-KDMX-WFUS53-TORDMX",
            "message": "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-TO-W-0013_2026-05-21T22:00Z'>issues Tornado Warning</a> for Story [IA]</p>",
        })
        ok_out, _, _ = evaluate_alert(tor_out, cfg, {"IAC153", "IAZ060"}, {("polk", "IA")}, {"IA"})
        self.assertFalse(ok_out)

        cfg["simple_scope"] = "county_plus_urgent_wfo"
        ok_out2, tier2, _ = evaluate_alert(tor_out, cfg, {"IAC153", "IAZ060"}, {("polk", "IA")}, {"IA"})
        self.assertTrue(ok_out2)
        self.assertEqual(tier2, "urgent")

        # Cross-state same county name collision prevented
        tor_mn = parse_iembot_message("fgfchat", {
            "seqnum": 3,
            "ts": "2026-05-21 21:17:00",
            "product_id": "202605212117-KFGF-WFUS53-TORFGF",
            "message": "<p>FGF <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KFGF-TO-W-0001_2026-05-21T22:00Z'>issues Tornado Warning</a> for Polk [MN]</p>",
        })
        cfg["simple_scope"] = "county"
        ok_mn, _, _ = evaluate_alert(tor_mn, cfg, {"IAC153", "IAZ060"}, {("polk", "IA")}, {"IA"})
        self.assertFalse(ok_mn)

    def test_enthusiast_svr_gate_and_escalation(self) -> None:
        cfg = default_config()
        cfg["enthusiast_mode"] = True
        cfg["ibw"]["svr_only_significant"] = True
        cfg["ibw"]["svr_min_wind_mph"] = 70
        cfg["ibw"]["svr_min_hail_in"] = 1.75
        cfg["enthusiast_products"]["SVR"]["priority"] = "normal"
        cfg["enthusiast_products"]["SVR"]["scope"] = "wfo"

        svr_base = parse_iembot_message("dmxchat", {
            "seqnum": 10,
            "ts": "2026-05-21 22:00:00",
            "product_id": "202605212200-KDMX-WUUS53-SVRDMX",
            "message": "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-SV-W-0005_2026-05-21T23:00Z'>issues Severe Thunderstorm Warning</a> for Story [IA]</p>",
        })
        enrich_alert_with_raw_text(svr_base, "WIND...60MPH\nHAIL...1.00IN\n")
        ok_base, _, _ = evaluate_alert(svr_base, cfg, {"IAC153"}, {("polk", "IA")}, {"IA"})
        self.assertFalse(ok_base)

        svr_dest = parse_iembot_message("dmxchat", {
            "seqnum": 11,
            "ts": "2026-05-21 22:05:00",
            "product_id": "202605212205-KDMX-WUUS53-SVRDMX",
            "message": "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-SV-W-0006_2026-05-21T23:00Z'>issues Severe Thunderstorm Warning</a> for Polk [IA]</p>",
        })
        enrich_alert_with_raw_text(
            svr_dest,
            "WIND...80MPH\nHAIL...2.00IN\nTHUNDERSTORM DAMAGE THREAT...DESTRUCTIVE\n",
        )
        ok_d, tier_d, reason_d = evaluate_alert(svr_dest, cfg, {"IAC153"}, {("polk", "IA")}, {"IA"})
        self.assertTrue(ok_d)
        self.assertEqual(tier_d, "urgent")
        self.assertIn("DESTRUCTIVE", reason_d)

        # Custom denylist overrides everything
        cfg["custom_pil_block"] = "SVRDMX"
        ok_blk, _, _ = evaluate_alert(svr_dest, cfg, {"IAC153"}, {("polk", "IA")}, {"IA"})
        self.assertFalse(ok_blk)


class TestStorageAndSounds(unittest.TestCase):
    def test_config_and_zone_autolink(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            p = Path(td) / "config.json"
            cs = ConfigStore(p)
            cs.set("primary_county", {"ugc": "IAC153", "name": "Polk", "state": "IA", "wfo": "DMX"})
            zones = [
                {"ugc": "IAZ060", "name": "Polk", "state": "IA", "wfo": "DMX"},
                {"ugc": "IAZ061", "name": "Jasper", "state": "IA", "wfo": "DMX"},
                {"ugc": "MNZ022", "name": "Polk", "state": "MN", "wfo": "FGF"},
            ]
            ugcs, names = cs.watched_ugcs(zones)
            self.assertIn("IAC153", ugcs)
            self.assertIn("IAZ060", ugcs)
            self.assertNotIn("MNZ022", ugcs)
            self.assertIn(("polk", "IA"), names)

            cs2 = ConfigStore(p)
            self.assertEqual(cs2.get("primary_county", "ugc"), "IAC153")

    def test_storage_insert_mark_notified_and_export(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            db = AlertStorage(Path(td) / "alerts.db")
            a = parse_iembot_message("dmxchat", {
                "seqnum": 100,
                "ts": "2026-12-19 16:00:00",
                "product_id": "202612191600-KDMX-FXUS63-AFDDMX",
                "message": "<p>DMX issues AFD</p>",
            })
            rid = db.insert_alert(a)
            self.assertIsNotNone(rid)
            self.assertIsNone(db.insert_alert(a))  # dedupe by uid
            db.mark_notified(a["uid"])
            rows = db.recent_alerts(filter_mode="notified")
            self.assertEqual(len(rows), 1)
            self.assertTrue(rows[0]["notified"])

            jp = Path(td) / "out.json"
            cp = Path(td) / "out.csv"
            self.assertEqual(db.export_json(jp), 1)
            self.assertEqual(db.export_csv(cp), 1)
            self.assertEqual(len(json.loads(jp.read_text())), 1)
            db.close()

    def test_sound_synthesis_creates_valid_wavs(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            paths = ensure_default_sounds(Path(td))
            for key in ("normal", "watch", "siren", "eas", "alarm"):
                p = paths[key]
                self.assertTrue(p.exists())
                with wave.open(str(p), "rb") as wf:
                    self.assertEqual(wf.getnchannels(), 1)
                    self.assertGreater(wf.getnframes(), 10000)

    def test_dbusmenu_variant_not_double_boxed(self) -> None:
        try:
            import gi
        except ModuleNotFoundError:
            self.skipTest("PyGObject (gi) not installed in this Python environment")
        gi.require_version("GLib", "2.0")
        from gi.repository import GLib
        from iem_alert.tray import TrayIcon

        tray = TrayIcon({})
        children = [tray._menu_item_variant(iid, props) for iid, props in tray._menu_items()]
        root = (0, {"children-display": GLib.Variant("s", "submenu")}, children)
        packed = GLib.Variant("(u(ia{sv}av))", (1, root))
        arr = packed.get_child_value(1).get_child_value(2)
        self.assertGreater(arr.n_children(), 5)
        for i in range(arr.n_children()):
            outer_v = arr.get_child_value(i)
            self.assertEqual(outer_v.get_type_string(), "v")
            # Must unwrap ONCE directly to (ia{sv}av), NOT another 'v'
            self.assertEqual(outer_v.get_child_value(0).get_type_string(), "(ia{sv}av)")


if __name__ == "__main__":
    unittest.main()
