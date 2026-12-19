"""Reusable GTK4 / libadwaita dialogs and urgent alert popup window."""

from __future__ import annotations

import datetime
import html as html_lib
from typing import Any, Callable

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Adw", "1")
gi.require_version("Gio", "2.0")
from gi.repository import Adw, Gio, Gtk


def format_local_ts(ts_utc: str) -> str:
    if not ts_utc:
        return ""
    for fmt in ("%Y-%m-%d %H:%M:%S", "%Y-%m-%dT%H:%M:%SZ", "%Y-%m-%d %H:%M:%S+00:00"):
        try:
            dt = datetime.datetime.strptime(ts_utc[:19], fmt[: len(fmt)]).replace(tzinfo=datetime.timezone.utc)
            local_dt = dt.astimezone()
            return local_dt.strftime("%b %d, %I:%M %p %Z")
        except ValueError:
            continue
    return ts_utc


def make_badge(text: str, css_class: str = "badge-neutral") -> Gtk.Label:
    lbl = Gtk.Label(label=text)
    lbl.add_css_class("iem-badge")
    lbl.add_css_class(css_class)
    lbl.set_valign(Gtk.Align.CENTER)
    return lbl


class AreaPickerDialog(Adw.Dialog):
    """Fast searchable picker for US counties (XXC###) or forecast zones (XXZ###)."""

    def __init__(
        self,
        items: list[dict[str, Any]],
        mode: str,
        on_select: Callable[[dict[str, Any]], None],
    ) -> None:
        super().__init__()
        self.items = items
        self.on_select = on_select
        self.mode = mode
        self.set_title("Choose County" if mode == "county" else "Add Forecast Zone")
        self.set_content_width(480)
        self.set_content_height(560)

        toolbar = Adw.ToolbarView()
        header = Adw.HeaderBar()
        toolbar.add_top_bar(header)

        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        box.set_margin_top(10)
        box.set_margin_bottom(12)
        box.set_margin_start(12)
        box.set_margin_end(12)

        self.search = Gtk.SearchEntry()
        self.search.set_placeholder_text(
            "Search county, state, UGC, or WFO (e.g. Polk, IA or IAC153)…"
            if mode == "county"
            else "Search forecast zone, state, UGC, or WFO (e.g. IAZ060)…"
        )
        self.search.connect("search-changed", lambda _e: self._populate())
        box.append(self.search)

        self.count_label = Gtk.Label(xalign=0)
        self.count_label.add_css_class("dim-label")
        self.count_label.add_css_class("caption")
        box.append(self.count_label)

        scrolled = Gtk.ScrolledWindow()
        scrolled.set_vexpand(True)
        scrolled.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)

        self.listbox = Gtk.ListBox()
        self.listbox.set_selection_mode(Gtk.SelectionMode.NONE)
        self.listbox.add_css_class("boxed-list")
        scrolled.set_child(self.listbox)
        box.append(scrolled)

        toolbar.set_content(box)
        self.set_child(toolbar)
        self._populate()

    def _populate(self) -> None:
        child = self.listbox.get_first_child()
        while child:
            nxt = child.get_next_sibling()
            self.listbox.remove(child)
            child = nxt

        q = self.search.get_text().strip().lower()
        terms = [t for t in q.replace(",", " ").split() if t]
        matches: list[dict[str, Any]] = []
        for it in self.items:
            if not terms:
                matches.append(it)
            else:
                hay = f"{it.get('name', '')} {it.get('state', '')} {it.get('ugc', '')} {it.get('wfo', '')}".lower()
                if all(t in hay for t in terms):
                    matches.append(it)
            if len(matches) >= 120:
                break

        total_hint = "120+ shown — keep typing to narrow" if len(matches) >= 120 else f"{len(matches)} shown"
        self.count_label.set_text(
            f"{len(self.items):,} total · {total_hint}" if self.items else "No catalog loaded yet — click Refresh Catalog in Areas"
        )

        for it in matches:
            row = Adw.ActionRow()
            suffix = " County" if self.mode == "county" and it.get("state") != "LA" else (" Parish" if self.mode == "county" and it.get("state") == "LA" else "")
            row.set_title(html_lib.escape(f"{it.get('name', '')}{suffix}, {it.get('state', '')}"))
            row.set_subtitle(html_lib.escape(f"{it.get('ugc', '')} · WFO {it.get('wfo', '—')}"))
            row.set_activatable(True)
            row.add_suffix(make_badge(it.get("wfo") or "?", "badge-info"))
            row.connect("activated", lambda _r, item=it: self._choose(item))
            self.listbox.append(row)

    def _choose(self, item: dict[str, Any]) -> None:
        self.on_select(item)
        self.close()


class WfoPickerDialog(Adw.Dialog):
    """Searchable dialog to add one or more NWS Weather Forecast Offices."""

    def __init__(
        self,
        wfos: list[dict[str, Any]],
        selected: set[str],
        on_add: Callable[[str], None],
    ) -> None:
        super().__init__()
        self.wfos = wfos
        self.selected = {s.upper() for s in selected}
        self.on_add = on_add
        self.set_title("Add Weather Forecast Office (WFO)")
        self.set_content_width(460)
        self.set_content_height(540)

        toolbar = Adw.ToolbarView()
        toolbar.add_top_bar(Adw.HeaderBar())

        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        box.set_margin_top(10)
        box.set_margin_bottom(12)
        box.set_margin_start(12)
        box.set_margin_end(12)

        self.search = Gtk.SearchEntry()
        self.search.set_placeholder_text("Search 3-letter ID, city, or state (e.g. DMX, Norman, OH)…")
        self.search.connect("search-changed", lambda _e: self._populate())
        box.append(self.search)

        scrolled = Gtk.ScrolledWindow()
        scrolled.set_vexpand(True)
        self.listbox = Gtk.ListBox()
        self.listbox.set_selection_mode(Gtk.SelectionMode.NONE)
        self.listbox.add_css_class("boxed-list")
        scrolled.set_child(self.listbox)
        box.append(scrolled)

        toolbar.set_content(box)
        self.set_child(toolbar)
        self._populate()

    def _populate(self) -> None:
        child = self.listbox.get_first_child()
        while child:
            nxt = child.get_next_sibling()
            self.listbox.remove(child)
            child = nxt

        q = self.search.get_text().strip().lower()
        for w in self.wfos:
            wid = w["id"].upper()
            hay = f"{wid} {w.get('name', '')} {w.get('state', '')}".lower()
            if q and q not in hay:
                continue
            row = Adw.ActionRow()
            row.set_title(html_lib.escape(f"{wid} — {w.get('name', wid)}"))
            row.set_subtitle(html_lib.escape(f"State: {w.get('state', '—')} · Room: {wid.lower()}chat"))
            if wid in self.selected:
                row.add_suffix(make_badge("Added", "badge-ok"))
            else:
                btn = Gtk.Button(label="Add")
                btn.set_valign(Gtk.Align.CENTER)
                btn.add_css_class("suggested-action")
                btn.connect("clicked", lambda _b, code=wid: self._add_wfo(code))
                row.add_suffix(btn)
                row.set_activatable(True)
                row.connect("activated", lambda _r, code=wid: self._add_wfo(code))
            self.listbox.append(row)

    def _add_wfo(self, code: str) -> None:
        self.selected.add(code)
        self.on_add(code)
        self._populate()


class AlertDetailDialog(Adw.Dialog):
    """Detailed view of a parsed alert with VTEC/IBW metadata and live raw NWS text."""

    def __init__(
        self,
        alert: dict[str, Any],
        engine: Any,
        enthusiast_mode: bool = False,
    ) -> None:
        super().__init__()
        self.alert = alert
        self.engine = engine
        self.set_title(alert.get("title") or "Alert Details")
        self.set_content_width(680)
        self.set_content_height(640)

        toolbar = Adw.ToolbarView()
        header = Adw.HeaderBar()
        url = alert.get("vtec_url") or alert.get("url") or ""
        if url:
            open_btn = Gtk.Button(label="Open on IEM")
            open_btn.set_tooltip_text(url)
            open_btn.connect("clicked", lambda _b, u=url: Gio.AppInfo.launch_default_for_uri(u, None))
            header.pack_end(open_btn)
        toolbar.add_top_bar(header)

        scrolled = Gtk.ScrolledWindow()
        scrolled.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)

        body = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=14)
        body.set_margin_top(16)
        body.set_margin_bottom(18)
        body.set_margin_start(18)
        body.set_margin_end(18)

        # Badges row
        badges = Gtk.FlowBox()
        badges.set_selection_mode(Gtk.SelectionMode.NONE)
        badges.set_column_spacing(6)
        badges.set_row_spacing(6)
        prio = alert.get("priority", "normal")
        if alert.get("is_emergency"):
            badges.append(make_badge("EMERGENCY", "badge-emergency"))
        elif prio == "urgent":
            badges.append(make_badge("URGENT", "badge-urgent"))
        elif prio == "high":
            badges.append(make_badge("HIGH / WATCH", "badge-high"))
        else:
            badges.append(make_badge("NORMAL", "badge-neutral"))
        if alert.get("is_pds"):
            badges.append(make_badge("PDS", "badge-emergency"))
        if alert.get("matched_area"):
            badges.append(make_badge("YOUR AREA", "badge-ok"))
        if alert.get("wfo"):
            badges.append(make_badge(f"WFO {alert['wfo']}", "badge-info"))
        if alert.get("pil"):
            badges.append(make_badge(alert["pil"], "badge-neutral"))
        if alert.get("tornado_tag"):
            badges.append(make_badge(f"TORNADO: {alert['tornado_tag']}", "badge-urgent"))
        if alert.get("damage_threat"):
            badges.append(make_badge(f"THREAT: {alert['damage_threat']}", "badge-urgent"))
        if alert.get("wind_mph"):
            badges.append(make_badge(f"WIND {alert['wind_mph']} MPH", "badge-high"))
        if alert.get("hail_in"):
            badges.append(make_badge(f"HAIL {alert['hail_in']:.2f} IN", "badge-high"))
        body.append(badges)

        # Summary card
        title_lbl = Gtk.Label(label=alert.get("title") or "Alert", xalign=0, wrap=True)
        title_lbl.add_css_class("title-2")
        title_lbl.set_selectable(True)
        body.append(title_lbl)

        meta_bits = [format_local_ts(alert.get("ts_utc", ""))]
        if alert.get("room"):
            meta_bits.append(f"Room: {alert['room']}")
        if alert.get("vtec_key"):
            meta_bits.append(f"VTEC: {alert['vtec_key']} ({alert.get('vtec_action', '')})")
        meta_lbl = Gtk.Label(label=" · ".join(b for b in meta_bits if b), xalign=0, wrap=True)
        meta_lbl.add_css_class("dim-label")
        meta_lbl.add_css_class("caption")
        meta_lbl.set_selectable(True)
        body.append(meta_lbl)

        summary_lbl = Gtk.Label(label=alert.get("summary") or "", xalign=0, wrap=True)
        summary_lbl.set_selectable(True)
        body.append(summary_lbl)

        # Parsed IBW / NWS details group
        details_group = Adw.PreferencesGroup(title="Parsed Details")
        has_details = False
        for key, label in [
            ("hazard", "Hazard"),
            ("source", "Source"),
            ("impact", "Impact"),
            ("motion", "Storm Motion"),
            ("expires_text", "Expires / Valid"),
            ("match_reason", "Filter Match"),
        ]:
            val = alert.get(key)
            if val:
                row = Adw.ActionRow(title=label, subtitle=html_lib.escape(str(val)))
                row.set_subtitle_selectable(True)
                details_group.add(row)
                has_details = True
        if enthusiast_mode or alert.get("ugc_codes"):
            if alert.get("product_id"):
                row = Adw.ActionRow(title="Product ID", subtitle=html_lib.escape(alert["product_id"]))
                row.set_subtitle_selectable(True)
                details_group.add(row)
                has_details = True
            if alert.get("ugc_codes"):
                ugcs = ", ".join(alert["ugc_codes"][:40])
                if len(alert["ugc_codes"]) > 40:
                    ugcs += f" (+{len(alert['ugc_codes']) - 40} more)"
                row = Adw.ActionRow(title="UGC Codes", subtitle=html_lib.escape(ugcs))
                row.set_subtitle_selectable(True)
                details_group.add(row)
                has_details = True
        if has_details:
            body.append(details_group)

        # Raw NWS text product
        raw_hdr = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        raw_lbl = Gtk.Label(label="Raw NWS Text Product", xalign=0, hexpand=True)
        raw_lbl.add_css_class("heading")
        raw_hdr.append(raw_lbl)
        self.fetch_btn = Gtk.Button(label="Fetch Latest")
        self.fetch_btn.connect("clicked", lambda _b: self._load_raw())
        raw_hdr.append(self.fetch_btn)
        body.append(raw_hdr)

        self.raw_view = Gtk.TextView()
        self.raw_view.set_editable(False)
        self.raw_view.set_monospace(True)
        self.raw_view.set_wrap_mode(Gtk.WrapMode.WORD_CHAR)
        self.raw_view.set_top_margin(10)
        self.raw_view.set_bottom_margin(10)
        self.raw_view.set_left_margin(10)
        self.raw_view.set_right_margin(10)
        self.raw_view.add_css_class("card")
        raw_frame = Gtk.Frame()
        raw_frame.set_child(self.raw_view)
        body.append(raw_frame)

        existing = alert.get("raw_text") or ""
        if existing:
            self.raw_view.get_buffer().set_text(existing)
        elif alert.get("product_id"):
            self.raw_view.get_buffer().set_text("Loading raw NWS text from IEM…")
            self._load_raw()
        else:
            self.raw_view.get_buffer().set_text("No NWS text product ID attached to this IEMBot message.")
            self.fetch_btn.set_sensitive(False)

        scrolled.set_child(body)
        toolbar.set_content(scrolled)
        self.set_child(toolbar)

    def _load_raw(self) -> None:
        self.fetch_btn.set_sensitive(False)
        self.engine.fetch_nwstext_async(self.alert, self._on_raw_loaded)

    def _on_raw_loaded(self, _alert: dict[str, Any], text: str) -> None:
        self.raw_view.get_buffer().set_text(text)
        self.fetch_btn.set_sensitive(bool(self.alert.get("product_id")))


class UrgentPopupWindow(Adw.Window):
    """High-visibility popup card shown for Urgent / Emergency warnings with instant Stop Alarm."""

    def __init__(
        self,
        alert: dict[str, Any],
        on_stop_alarm: Callable[[], None],
        on_view_details: Callable[[dict[str, Any]], None],
    ) -> None:
        super().__init__()
        self.set_title("URGENT WEATHER ALERT")
        self.set_default_size(520, 310)
        self.set_resizable(True)
        self.add_css_class("urgent-popup-window")

        outer = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=0)

        banner = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=4)
        banner.add_css_class("urgent-popup-banner-emergency" if alert.get("is_emergency") else "urgent-popup-banner")
        banner.set_margin_top(0)
        banner.set_margin_start(0)
        banner.set_margin_end(0)

        eyebrow = Gtk.Label(
            label="EMERGENCY — LIFE-THREATENING WEATHER" if alert.get("is_emergency") else "URGENT WEATHER WARNING",
            xalign=0,
        )
        eyebrow.add_css_class("urgent-eyebrow")
        banner.append(eyebrow)

        title = Gtk.Label(label=alert.get("title") or "Urgent Alert", xalign=0, wrap=True)
        title.add_css_class("title-1")
        title.add_css_class("urgent-title")
        banner.append(title)

        sub_parts = []
        if alert.get("wfo"):
            sub_parts.append(f"WFO {alert['wfo']}")
        if alert.get("ts_utc"):
            sub_parts.append(format_local_ts(alert["ts_utc"]))
        if sub_parts:
            sub = Gtk.Label(label=" · ".join(sub_parts), xalign=0)
            sub.add_css_class("urgent-sub")
            banner.append(sub)
        outer.append(banner)

        content = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        content.set_margin_top(16)
        content.set_margin_bottom(16)
        content.set_margin_start(18)
        content.set_margin_end(18)
        content.set_vexpand(True)

        summary = Gtk.Label(label=alert.get("summary") or "", xalign=0, wrap=True)
        summary.set_selectable(True)
        content.append(summary)

        tags: list[str] = []
        if alert.get("tornado_tag"):
            tags.append(f"Tornado: {alert['tornado_tag']}")
        if alert.get("damage_threat"):
            tags.append(f"Damage Threat: {alert['damage_threat']}")
        if alert.get("wind_mph"):
            tags.append(f"Wind: {alert['wind_mph']} mph")
        if alert.get("hail_in"):
            tags.append(f"Hail: {alert['hail_in']:.2f} in")
        if alert.get("impact"):
            tags.append(f"Impact: {alert['impact']}")
        if tags:
            t_lbl = Gtk.Label(label="\n".join(tags), xalign=0, wrap=True)
            t_lbl.add_css_class("heading")
            content.append(t_lbl)

        btn_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        btn_row.set_valign(Gtk.Align.END)
        btn_row.set_vexpand(True)

        ack_btn = Gtk.Button(label="Stop Alarm & Acknowledge")
        ack_btn.add_css_class("destructive-action")
        ack_btn.add_css_class("pill")
        ack_btn.set_hexpand(True)

        def _ack(_b: Gtk.Button) -> None:
            on_stop_alarm()
            self.close()

        ack_btn.connect("clicked", _ack)
        btn_row.append(ack_btn)

        details_btn = Gtk.Button(label="View Full Alert")
        details_btn.add_css_class("pill")

        def _view(_b: Gtk.Button) -> None:
            on_stop_alarm()
            on_view_details(alert)
            self.close()

        details_btn.connect("clicked", _view)
        btn_row.append(details_btn)
        content.append(btn_row)

        outer.append(content)
        self.set_content(outer)
