"""GTK4 + libadwaita application and main window for IEM Alert Monitor."""

from __future__ import annotations

import datetime
import html as html_lib
import os
import signal
import sys
import time
from pathlib import Path
from typing import Any

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Adw", "1")
gi.require_version("Gio", "2.0")
gi.require_version("GLib", "2.0")
gi.require_version("Gdk", "4.0")
from gi.repository import Adw, Gdk, Gio, GLib, Gtk

from . import __version__
from .config import ConfigStore
from .constants import (
    APP_ID,
    APP_NAME,
    ENTHUSIAST_PRODUCTS,
    ICONS_DIR,
    NATIONAL_CENTERS,
    SIMPLE_GROUPS,
    VTEC_ACTIONS,
)
from .engine import AlertEngine
from .notifications import DesktopNotifier, is_gnome_dnd_enabled
from .sounds import SoundPlayer
from .storage import AlertStorage, CatalogCache
from .tray import TrayIcon
from .widgets import (
    AlertDetailDialog,
    AreaPickerDialog,
    UrgentPopupWindow,
    WfoPickerDialog,
    format_local_ts,
    make_badge,
)

APP_CSS = """
.iem-badge {
    font-size: 11px;
    font-weight: 700;
    padding: 2px 7px;
    border-radius: 999px;
    letter-spacing: 0.2px;
}
.badge-emergency {
    background-color: #a51d2d;
    color: #ffffff;
}
.badge-urgent {
    background-color: #e01b24;
    color: #ffffff;
}
.badge-high {
    background-color: #e5a50a;
    color: #1c1b1f;
}
.badge-ok {
    background-color: alpha(#2ec27e, 0.24);
    color: #26a269;
}
.badge-info {
    background-color: alpha(#3584e4, 0.20);
    color: #1c71d8;
}
.badge-neutral {
    background-color: alpha(currentColor, 0.11);
    color: alpha(currentColor, 0.85);
}
.status-dot {
    min-width: 9px;
    min-height: 9px;
    border-radius: 999px;
}
.status-dot-live {
    background-color: #2ec27e;
}
.status-dot-warn {
    background-color: #f5c211;
}
.status-dot-urgent {
    background-color: #e01b24;
}
.status-dot-paused {
    background-color: #77767b;
}
.alert-row-bar {
    min-width: 4px;
    border-radius: 2px;
}
.bar-urgent {
    background-color: #e01b24;
}
.bar-emergency {
    background-color: #a51d2d;
}
.bar-high {
    background-color: #f5c211;
}
.bar-normal {
    background-color: alpha(#3584e4, 0.65);
}
.bar-silent {
    background-color: alpha(currentColor, 0.18);
}
.alarm-banner {
    background-color: #c01c28;
    color: #ffffff;
    padding: 10px 14px;
    border-radius: 10px;
}
.active-strip {
    background-color: alpha(#e01b24, 0.10);
    border: 1px solid alpha(#e01b24, 0.30);
    border-radius: 10px;
    padding: 8px 12px;
}
.active-strip-calm {
    background-color: alpha(#2ec27e, 0.08);
    border: 1px solid alpha(#2ec27e, 0.22);
    border-radius: 10px;
    padding: 8px 12px;
}
.setup-banner {
    background-color: alpha(#3584e4, 0.12);
    border: 1px solid alpha(#3584e4, 0.30);
    border-radius: 10px;
    padding: 12px 14px;
}
.enthusiast-pill {
    padding: 2px 10px;
    border-radius: 999px;
    background-color: alpha(currentColor, 0.06);
}
.enthusiast-pill-on {
    background-color: alpha(#e5a50a, 0.22);
}
.urgent-popup-banner {
    background-color: #c01c28;
    color: #ffffff;
    padding: 16px 18px;
}
.urgent-popup-banner-emergency {
    background-color: #7a1019;
    color: #ffffff;
    padding: 16px 18px;
}
.urgent-eyebrow {
    font-size: 11px;
    font-weight: 800;
    letter-spacing: 1px;
    color: rgba(255, 255, 255, 0.88);
}
.urgent-title {
    color: #ffffff;
}
.urgent-sub {
    color: rgba(255, 255, 255, 0.82);
    font-size: 12px;
}
"""


def _clear_box(box: Gtk.Box | Gtk.ListBox) -> None:
    child = box.get_first_child()
    while child:
        nxt = child.get_next_sibling()
        box.remove(child)
        child = nxt


class MainWindow(Adw.ApplicationWindow):
    def __init__(self, app: "IEMAlertApp") -> None:
        super().__init__(application=app)
        self.app = app
        self.config = app.config
        self.storage = app.storage
        self.catalog = app.catalog
        self.engine = app.engine
        self.sounds = app.sounds
        self.tray = app.tray

        self.set_title(APP_NAME)
        self.set_icon_name("iem-alert-tray")
        w = int(self.config.get("app", "window_width", default=980))
        h = int(self.config.get("app", "window_height", default=680))
        self.set_default_size(max(760, w), max(540, h))
        self.connect("close-request", self._on_close_request)

        self._alert_filter = "all"
        self._suppress_enth_signal = False
        self._toast_overlay = Adw.ToastOverlay()
        self.set_content(self._toast_overlay)

        toolbar = Adw.ToolbarView()
        self._toast_overlay.set_child(toolbar)

        # ---- Header Bar ----
        header = Adw.HeaderBar()
        self.status_btn = Gtk.Button()
        self.status_btn.add_css_class("flat")
        self.status_btn.set_tooltip_text("Click to poll IEMBot now")
        sbox = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        self.status_dot = Gtk.Box()
        self.status_dot.add_css_class("status-dot")
        self.status_dot.add_css_class("status-dot-paused")
        self.status_dot.set_valign(Gtk.Align.CENTER)
        self.status_lbl = Gtk.Label(label="Starting…")
        self.status_lbl.add_css_class("caption")
        sbox.append(self.status_dot)
        sbox.append(self.status_lbl)
        self.status_btn.set_child(sbox)
        self.status_btn.connect("clicked", lambda _b: self.app.refresh_now())
        header.pack_start(self.status_btn)

        self.view_stack = Adw.ViewStack()
        self.view_stack.set_vexpand(True)
        switcher = Adw.ViewSwitcher()
        switcher.set_stack(self.view_stack)
        switcher.set_policy(Adw.ViewSwitcherPolicy.WIDE)
        header.set_title_widget(switcher)

        # Prominent Weather Enthusiast toggle in header
        self.enth_pill = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        self.enth_pill.add_css_class("enthusiast-pill")
        self.enth_pill.set_valign(Gtk.Align.CENTER)
        enth_lbl = Gtk.Label(label="Enthusiast")
        enth_lbl.add_css_class("caption")
        enth_lbl.set_tooltip_text("Toggle Weather Enthusiast Mode for granular AFOS/VTEC/IBW controls")
        self.enth_switch = Gtk.Switch()
        self.enth_switch.set_valign(Gtk.Align.CENTER)
        self.enth_switch.set_active(bool(self.config.get("enthusiast_mode", default=False)))
        self.enth_switch.connect("state-set", self._on_enthusiast_toggled)
        self.enth_pill.append(enth_lbl)
        self.enth_pill.append(self.enth_switch)
        header.pack_end(self._build_menu_button())
        header.pack_end(self.enth_pill)

        toolbar.add_top_bar(header)
        toolbar.set_content(self.view_stack)

        # Bottom switcher bar for narrow widths
        bottom_bar = Adw.ViewSwitcherBar()
        bottom_bar.set_stack(self.view_stack)
        toolbar.add_bottom_bar(bottom_bar)

        # Build pages inside permanent wrappers so rebuilding never reorders ViewSwitcher tabs
        self.alerts_page = self._build_alerts_page()
        self.areas_slot = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        self.products_slot = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        self.settings_slot = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        self.areas_slot.append(self._build_areas_page())
        self.products_slot.append(self._build_products_page())
        self.settings_slot.append(self._build_settings_page())

        self.view_stack.add_titled_with_icon(self.alerts_page, "alerts", "Alerts", "dialog-warning-symbolic")
        self.view_stack.add_titled_with_icon(self.areas_slot, "areas", "Areas", "mark-location-symbolic")
        self.view_stack.add_titled_with_icon(self.products_slot, "products", "Products", "view-list-symbolic")
        self.view_stack.add_titled_with_icon(self.settings_slot, "settings", "Audio & App", "preferences-system-symbolic")

        self._update_enth_pill_style()
        self.refresh_all_views()

        # Keep live UI indicators (alarm banner, DND status, tray tooltip) synced lightly
        GLib.timeout_add(600, self._tick_ui)

    def _build_menu_button(self) -> Gtk.MenuButton:
        menu = Gio.Menu()
        s1 = Gio.Menu()
        s1.append("Refresh Now", "app.refresh")
        s1.append("Pause / Resume Notifications", "app.toggle-pause")
        s1.append("Stop Active Alarm", "app.stop-alarm")
        menu.append_section(None, s1)

        s2 = Gio.Menu()
        s2.append("Export History (JSON)…", "app.export-json")
        s2.append("Export History (CSV)…", "app.export-csv")
        s2.append("Clear Alert History", "app.clear-history")
        menu.append_section(None, s2)

        s3 = Gio.Menu()
        s3.append("About", "app.about")
        s3.append("Quit Completely", "app.quit")
        menu.append_section(None, s3)

        btn = Gtk.MenuButton()
        btn.set_icon_name("open-menu-symbolic")
        btn.set_tooltip_text("Menu")
        btn.set_menu_model(menu)
        return btn

    def toast(self, message: str) -> None:
        t = Adw.Toast.new(message)
        t.set_timeout(3)
        self._toast_overlay.add_toast(t)

    def _on_close_request(self, _win: Gtk.Window) -> bool:
        # Persist window size
        try:
            self.config.set("app", "window_width", int(self.get_width()))
            self.config.set("app", "window_height", int(self.get_height()))
        except Exception:
            pass
        if self.config.get("app", "close_to_tray", default=True):
            self.set_visible(False)
            return True
        self.app.quit_completely()
        return True

    def _update_enth_pill_style(self) -> None:
        if self.config.get("enthusiast_mode", default=False):
            self.enth_pill.add_css_class("enthusiast-pill-on")
        else:
            self.enth_pill.remove_css_class("enthusiast-pill-on")

    def _on_enthusiast_toggled(self, _sw: Gtk.Switch, state: bool) -> bool:
        if self._suppress_enth_signal:
            return False
        self.app.set_enthusiast_mode(bool(state))
        return False

    def sync_enthusiast_switch(self, value: bool) -> None:
        self._suppress_enth_signal = True
        try:
            self.enth_switch.set_active(bool(value))
        finally:
            self._suppress_enth_signal = False
        self._update_enth_pill_style()
        self._rebuild_areas_page()
        self._rebuild_products_page()
        self._rebuild_settings_page()

    # =========================================================================
    # Page 1: Alerts Feed
    # =========================================================================
    def _build_alerts_page(self) -> Gtk.Widget:
        outer = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)
        outer.set_margin_top(12)
        outer.set_margin_bottom(12)
        outer.set_margin_start(14)
        outer.set_margin_end(14)

        # Alarm active banner
        self.alarm_banner = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        self.alarm_banner.add_css_class("alarm-banner")
        ab_lbl = Gtk.Label(label="URGENT ALERT ALARM PLAYING", xalign=0, hexpand=True)
        ab_lbl.add_css_class("heading")
        ab_stop = Gtk.Button(label="Stop Alarm")
        ab_stop.add_css_class("pill")
        ab_stop.connect("clicked", lambda _b: self.app.stop_alarm())
        self.alarm_banner.append(ab_lbl)
        self.alarm_banner.append(ab_stop)
        self.alarm_banner.set_visible(False)
        outer.append(self.alarm_banner)

        # Setup banner when no area configured yet
        self.setup_banner = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        self.setup_banner.add_css_class("setup-banner")
        sb_txt = Gtk.Label(
            label="Pick your County and WFO to start receiving real-time NWS alerts from IEM & IEMBot.",
            xalign=0,
            wrap=True,
            hexpand=True,
        )
        sb_btn = Gtk.Button(label="Set Up Areas")
        sb_btn.add_css_class("suggested-action")
        sb_btn.add_css_class("pill")
        sb_btn.connect("clicked", lambda _b: self.view_stack.set_visible_child_name("areas"))
        self.setup_banner.append(sb_txt)
        self.setup_banner.append(sb_btn)
        outer.append(self.setup_banner)

        # Active warnings strip
        self.active_strip = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        self.active_strip.add_css_class("active-strip-calm")
        self.active_strip_lbl = Gtk.Label(label="No active storm-based warnings in your watched WFO(s).", xalign=0, wrap=True, hexpand=True)
        self.active_strip_lbl.add_css_class("caption")
        self.active_strip.append(self.active_strip_lbl)
        self.view_active_btn = Gtk.Button(label="View Active")
        self.view_active_btn.add_css_class("flat")
        self.view_active_btn.set_visible(False)
        self.view_active_btn.connect("clicked", lambda _b: self._open_active_warnings_dialog())
        self.active_strip.append(self.view_active_btn)
        refresh_btn = Gtk.Button(icon_name="view-refresh-symbolic")
        refresh_btn.add_css_class("flat")
        refresh_btn.set_tooltip_text("Refresh IEMBot & Active Warnings")
        refresh_btn.connect("clicked", lambda _b: self.app.refresh_now())
        self.active_strip.append(refresh_btn)
        outer.append(self.active_strip)

        # Filter + search row
        frow = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        self.filter_buttons: dict[str, Gtk.ToggleButton] = {}
        first_btn: Gtk.ToggleButton | None = None
        for key, lbl in [("all", "All"), ("county", "My County"), ("urgent", "Urgent"), ("notified", "Notified")]:
            tb = Gtk.ToggleButton(label=lbl)
            if first_btn is None:
                first_btn = tb
                tb.set_active(True)
            else:
                tb.set_group(first_btn)
            tb.connect("toggled", self._on_filter_toggled, key)
            self.filter_buttons[key] = tb
            frow.append(tb)

        self.alert_search = Gtk.SearchEntry()
        self.alert_search.set_placeholder_text("Filter feed by PIL, WFO, county, or text…")
        self.alert_search.set_hexpand(True)
        self.alert_search.connect("search-changed", lambda _e: self.reload_alert_list())
        frow.append(self.alert_search)
        outer.append(frow)

        # List of alerts
        scrolled = Gtk.ScrolledWindow()
        scrolled.set_vexpand(True)
        scrolled.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)

        self.alert_listbox = Gtk.ListBox()
        self.alert_listbox.set_selection_mode(Gtk.SelectionMode.NONE)
        self.alert_listbox.add_css_class("boxed-list")
        self.alert_listbox.connect("row-activated", self._on_alert_row_activated)
        scrolled.set_child(self.alert_listbox)
        outer.append(scrolled)

        return outer

    def _on_filter_toggled(self, btn: Gtk.ToggleButton, key: str) -> None:
        if btn.get_active():
            self._alert_filter = key
            self.reload_alert_list()

    def reload_alert_list(self) -> None:
        _clear_box(self.alert_listbox)
        alerts = self.storage.recent_alerts(
            limit=150,
            filter_mode=self._alert_filter,
            search=self.alert_search.get_text(),
        )
        if not alerts:
            empty = Adw.ActionRow(
                title="No alerts match this view yet",
                subtitle="New products from IEMBot appear here automatically. You can also run a test alert under Audio &amp; App.",
            )
            self.alert_listbox.append(empty)
            return

        for a in alerts:
            self.alert_listbox.append(self._make_alert_row(a))

    def _make_alert_row(self, alert: dict[str, Any]) -> Gtk.ListBoxRow:
        row = Gtk.ListBoxRow()
        row.set_activatable(True)

        hbox = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        hbox.set_margin_top(9)
        hbox.set_margin_bottom(9)
        hbox.set_margin_start(10)
        hbox.set_margin_end(12)

        bar = Gtk.Box()
        bar.add_css_class("alert-row-bar")
        prio = alert.get("priority", "normal")
        if alert.get("is_emergency"):
            bar.add_css_class("bar-emergency")
        elif prio == "urgent":
            bar.add_css_class("bar-urgent")
        elif prio == "high":
            bar.add_css_class("bar-high")
        elif alert.get("notified"):
            bar.add_css_class("bar-normal")
        else:
            bar.add_css_class("bar-silent")
        hbox.append(bar)

        vbox = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=3)
        vbox.set_hexpand(True)

        top = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        title = Gtk.Label(label=alert.get("title") or "Alert", xalign=0, hexpand=True)
        title.set_ellipsize(3)  # PANGO_ELLIPSIZE_END
        title.add_css_class("heading")
        top.append(title)

        if alert.get("is_emergency"):
            top.append(make_badge("EMERG", "badge-emergency"))
        elif prio == "urgent":
            top.append(make_badge("URGENT", "badge-urgent"))
        elif prio == "high":
            top.append(make_badge("WATCH/HIGH", "badge-high"))
        if alert.get("is_pds"):
            top.append(make_badge("PDS", "badge-emergency"))
        if alert.get("matched_area"):
            top.append(make_badge("MY AREA", "badge-ok"))
        if alert.get("wfo"):
            top.append(make_badge(alert["wfo"], "badge-info"))
        if alert.get("pil3"):
            top.append(make_badge(alert["pil3"], "badge-neutral"))
        vbox.append(top)

        summary = Gtk.Label(label=(alert.get("summary") or "").replace("\n", " "), xalign=0)
        summary.set_ellipsize(3)
        summary.set_lines(2)
        summary.set_wrap(True)
        summary.add_css_class("dim-label")
        vbox.append(summary)

        meta_bits = [format_local_ts(alert.get("ts_utc", ""))]
        if alert.get("vtec_action"):
            meta_bits.append(f"Action: {alert['vtec_action']}")
        if alert.get("wind_mph"):
            meta_bits.append(f"Wind {alert['wind_mph']} mph")
        if alert.get("hail_in"):
            meta_bits.append(f"Hail {alert['hail_in']:.2f}\"")
        if alert.get("notified"):
            meta_bits.append("Notified")
        meta = Gtk.Label(label=" · ".join(b for b in meta_bits if b), xalign=0)
        meta.add_css_class("caption")
        meta.add_css_class("dim-label")
        vbox.append(meta)

        hbox.append(vbox)
        row.set_child(hbox)
        row.alert_data = alert  # type: ignore[attr-defined]
        return row

    def _on_alert_row_activated(self, _listbox: Gtk.ListBox, row: Gtk.ListBoxRow | None) -> None:
        alert = getattr(row, "alert_data", None) if row is not None else None
        if isinstance(alert, dict):
            self.open_alert_detail(alert)

    def open_alert_detail(self, alert: dict[str, Any]) -> None:
        dlg = AlertDetailDialog(
            alert,
            self.engine,
            enthusiast_mode=bool(self.config.get("enthusiast_mode", default=False)),
        )
        dlg.present(self)

    def _open_active_warnings_dialog(self) -> None:
        dlg = Adw.Dialog()
        dlg.set_title("Active Storm-Based Warnings")
        dlg.set_content_width(600)
        dlg.set_content_height(460)
        tv = Adw.ToolbarView()
        tv.add_top_bar(Adw.HeaderBar())
        sc = Gtk.ScrolledWindow()
        lb = Gtk.ListBox()
        lb.set_selection_mode(Gtk.SelectionMode.NONE)
        lb.add_css_class("boxed-list")
        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        box.set_margin_top(12)
        box.set_margin_bottom(12)
        box.set_margin_start(14)
        box.set_margin_end(14)
        warnings = list(self.engine.active_warnings)
        if not warnings:
            lb.append(Adw.ActionRow(title="No active storm-based warnings"))
        else:
            for p in warnings:
                title = f"{p.get('wfo', '')} — {p.get('ps') or p.get('phenomena', '')} #{p.get('eventid', '')}"
                bits = []
                if p.get("is_emergency"):
                    bits.append("EMERGENCY")
                if p.get("is_pds"):
                    bits.append("PDS")
                if p.get("damagetag") or p.get("floodtag_damage"):
                    bits.append(f"Threat: {p.get('damagetag') or p.get('floodtag_damage')}")
                if p.get("windtag"):
                    bits.append(f"Wind: {p['windtag']} mph")
                if p.get("hailtag"):
                    bits.append(f"Hail: {p['hailtag']} in")
                if p.get("expire_utc"):
                    bits.append(f"Exp: {format_local_ts(str(p['expire_utc']))}")
                row = Adw.ActionRow(
                    title=html_lib.escape(title),
                    subtitle=html_lib.escape(" · ".join(bits) or "Active polygon"),
                )
                href = p.get("href") or ""
                if href:
                    btn = Gtk.Button(label="Open VTEC")
                    btn.set_valign(Gtk.Align.CENTER)
                    btn.connect("clicked", lambda _b, u=href: Gio.AppInfo.launch_default_for_uri(u, None))
                    row.add_suffix(btn)
                lb.append(row)
        sc.set_child(lb)
        sc.set_vexpand(True)
        box.append(sc)
        tv.set_content(box)
        dlg.set_child(tv)
        dlg.present(self)

    # =========================================================================
    # Page 2: Areas (County, Zones, WFOs, National Centers)
    # =========================================================================
    def _build_areas_page(self) -> Gtk.Widget:
        self.areas_pref = Adw.PreferencesPage()
        self._populate_areas_page()
        return self.areas_pref

    def _rebuild_areas_page(self) -> None:
        _clear_box(self.areas_slot)
        self.areas_slot.append(self._build_areas_page())

    def _populate_areas_page(self) -> None:
        is_enth = bool(self.config.get("enthusiast_mode", default=False))

        # Primary County
        g_county = Adw.PreferencesGroup(
            title="Your County",
            description="Selecting your county automatically adds its serving NWS Weather Forecast Office (WFO).",
        )
        primary = self.config.get("primary_county")
        if primary:
            suffix = " Parish" if primary.get("state") == "LA" else " County"
            p_title = f"{primary.get('name', '')}{suffix}, {primary.get('state', '')}"
            p_sub = f"{primary.get('ugc', '')} · Serving WFO: {primary.get('wfo', '—')}"
        else:
            p_title = "No primary county selected"
            p_sub = "Click Choose County to pick from all 3,284 US counties & parishes"

        prow = Adw.ActionRow(title=html_lib.escape(p_title), subtitle=html_lib.escape(p_sub))
        choose_btn = Gtk.Button(label="Choose County…")
        choose_btn.add_css_class("suggested-action")
        choose_btn.set_valign(Gtk.Align.CENTER)
        choose_btn.connect("clicked", self._open_primary_county_picker)
        prow.add_suffix(choose_btn)
        if primary:
            clr_btn = Gtk.Button(icon_name="edit-clear-symbolic")
            clr_btn.add_css_class("flat")
            clr_btn.set_valign(Gtk.Align.CENTER)
            clr_btn.set_tooltip_text("Clear primary county")
            clr_btn.connect("clicked", self._clear_primary_county)
            prow.add_suffix(clr_btn)
        g_county.add(prow)

        zone_sw = Adw.SwitchRow(
            title="Auto-link matching forecast zone",
            subtitle="Matches winter storm, wind, freeze &amp; fog advisories issued by NWS zone (XXZ###) instead of county (XXC###)",
        )
        zone_sw.set_active(bool(self.config.get("auto_link_zone", default=True)))
        zone_sw.connect("notify::active", lambda r, _p: self.config.set("auto_link_zone", r.get_active()))
        g_county.add(zone_sw)

        if not is_enth:
            scopes = [
                ("county", "My County Only (recommended)"),
                ("county_plus_urgent_wfo", "My County + Urgent Warnings Across WFO"),
                ("wfo", "All Alerts Across Selected WFO(s)"),
            ]
            srow = Adw.ComboRow(title="Notification Scope")
            srow.set_model(Gtk.StringList.new([lbl for _k, lbl in scopes]))
            cur = self.config.get("simple_scope", default="county")
            idx = next((i for i, (k, _l) in enumerate(scopes) if k == cur), 0)
            srow.set_selected(idx)
            srow.connect(
                "notify::selected",
                lambda r, _p, sc=scopes: self.config.set("simple_scope", sc[r.get_selected()][0]),
            )
            g_county.add(srow)

        self.areas_pref.add(g_county)

        # Watched WFOs
        g_wfo = Adw.PreferencesGroup(
            title="Weather Forecast Offices (WFOs)",
            description="Subscribes directly to each office's live IEMBot chatroom (e.g. dmxchat, ounchat, lixchat).",
        )
        add_wfo_row = Adw.ActionRow(title="Add NWS WFO office")
        add_wfo_btn = Gtk.Button(label="Add WFO…")
        add_wfo_btn.set_valign(Gtk.Align.CENTER)
        add_wfo_btn.connect("clicked", self._open_wfo_picker)
        add_wfo_row.add_suffix(add_wfo_btn)
        g_wfo.add(add_wfo_row)

        wfos = list(self.config.get("wfos", default=[]))
        if not wfos:
            g_wfo.add(Adw.ActionRow(title="No WFOs selected yet", subtitle="Pick a county or click Add WFO…"))
        else:
            for code in wfos:
                info = self.catalog.wfo_by_id(code) or {}
                w_row = Adw.ActionRow(
                    title=html_lib.escape(f"{code} — {info.get('name', code)}"),
                    subtitle=html_lib.escape(f"State: {info.get('state', '—')} · IEMBot room: {code.lower()}chat"),
                )
                rm = Gtk.Button(icon_name="user-trash-symbolic")
                rm.add_css_class("flat")
                rm.set_valign(Gtk.Align.CENTER)
                rm.set_tooltip_text(f"Remove {code}")
                rm.connect("clicked", lambda _b, c=code: self._remove_wfo(c))
                w_row.add_suffix(rm)
                g_wfo.add(w_row)

        cat_sub = (
            f"{len(self.catalog.wfos)} WFOs · {len(self.catalog.counties):,} counties · {len(self.catalog.zones):,} zones cached"
            if self.catalog.counties
            else "County list not downloaded yet (uses live IEM API)"
        )
        cat_row = Adw.ActionRow(title="IEM Area Catalog", subtitle=html_lib.escape(cat_sub))
        cat_btn = Gtk.Button(label="Refresh Catalog")
        cat_btn.set_valign(Gtk.Align.CENTER)
        cat_btn.connect("clicked", self._refresh_catalog_clicked)
        cat_row.add_suffix(cat_btn)
        g_wfo.add(cat_row)
        self.areas_pref.add(g_wfo)

        # Enthusiast-only sections
        if is_enth:
            # Extra counties
            g_extra_c = Adw.PreferencesGroup(
                title="Additional Watched Counties (Enthusiast)",
                description="Monitor extra counties (work, family, travel) alongside your primary county.",
            )
            add_ec = Adw.ActionRow(title="Add watched county")
            add_ec_btn = Gtk.Button(label="Add County…")
            add_ec_btn.set_valign(Gtk.Align.CENTER)
            add_ec_btn.connect("clicked", self._open_extra_county_picker)
            add_ec.add_suffix(add_ec_btn)
            g_extra_c.add(add_ec)
            for item in list(self.config.get("watched_counties", default=[])):
                r = Adw.ActionRow(
                    title=html_lib.escape(f"{item.get('name')}, {item.get('state')}"),
                    subtitle=html_lib.escape(f"{item.get('ugc')} · WFO {item.get('wfo')}"),
                )
                rm = Gtk.Button(icon_name="user-trash-symbolic")
                rm.add_css_class("flat")
                rm.set_valign(Gtk.Align.CENTER)
                rm.connect("clicked", lambda _b, u=item["ugc"]: self._remove_watched_county(u))
                r.add_suffix(rm)
                g_extra_c.add(r)
            self.areas_pref.add(g_extra_c)

            # Explicit forecast zones
            g_zones = Adw.PreferencesGroup(
                title="Explicit Forecast Zones (XXZ###)",
                description="Precise NWS public/fire/marine zone codes for winter, wind, fog &amp; coastal alerts.",
            )
            add_z = Adw.ActionRow(title="Add forecast zone")
            add_z_btn = Gtk.Button(label="Add Zone…")
            add_z_btn.set_valign(Gtk.Align.CENTER)
            add_z_btn.connect("clicked", self._open_zone_picker)
            add_z.add_suffix(add_z_btn)
            g_zones.add(add_z)
            for item in list(self.config.get("watched_zones", default=[])):
                r = Adw.ActionRow(
                    title=html_lib.escape(f"{item.get('name')}, {item.get('state')}"),
                    subtitle=html_lib.escape(f"{item.get('ugc')} · WFO {item.get('wfo')}"),
                )
                rm = Gtk.Button(icon_name="user-trash-symbolic")
                rm.add_css_class("flat")
                rm.set_valign(Gtk.Align.CENTER)
                rm.connect("clicked", lambda _b, u=item["ugc"]: self._remove_watched_zone(u))
                r.add_suffix(rm)
                g_zones.add(r)
            self.areas_pref.add(g_zones)

            # National Centers
            g_nat = Adw.PreferencesGroup(
                title="National Center IEMBot Rooms",
                description="Enable SPC, WPC, NHC, or the global botstalk feed (remember to enable matching products in Products tab).",
            )
            for key, code, label, room, desc in NATIONAL_CENTERS:
                sw = Adw.SwitchRow(title=f"{code} — {html_lib.escape(label)}", subtitle=html_lib.escape(f"{desc} ({room})"))
                sw.set_active(bool(self.config.get("national_rooms", key, default=False)))
                sw.connect("notify::active", self._on_national_room_toggled, key)
                g_nat.add(sw)
            st_sw = Adw.SwitchRow(
                title="Filter botstalk by my watched state(s)",
                subtitle="Drops nationwide products mentioning states outside your watched counties/zones",
            )
            st_sw.set_active(bool(self.config.get("ibw", "filter_national_by_state", default=True)))
            st_sw.connect("notify::active", lambda r, _p: self.config.set("ibw", "filter_national_by_state", r.get_active()))
            g_nat.add(st_sw)
            self.areas_pref.add(g_nat)

    def _open_primary_county_picker(self, _btn: Gtk.Button) -> None:
        if not self.catalog.counties:
            self.toast("Downloading county list from IEM…")
            self.engine.refresh_catalog_async(lambda ok, msg: (self.toast(msg), self._rebuild_areas_page()))
            return
        dlg = AreaPickerDialog(self.catalog.counties, "county", self._set_primary_county)
        dlg.present(self)

    def _set_primary_county(self, item: dict[str, Any]) -> None:
        self.config.set("primary_county", item)
        wfo = (item.get("wfo") or "").upper()
        wfos = list(self.config.get("wfos", default=[]))
        if wfo and wfo not in wfos:
            wfos.append(wfo)
            self.config.set("wfos", wfos)
            self.toast(f"Set {item['name']}, {item['state']} and added WFO {wfo}")
        else:
            self.toast(f"Set primary county to {item['name']}, {item['state']}")
        self._rebuild_areas_page()
        self.engine.trigger_poll()
        self.app.update_status_displays()

    def _clear_primary_county(self, _btn: Gtk.Button) -> None:
        self.config.set("primary_county", None)
        self._rebuild_areas_page()
        self.app.update_status_displays()

    def _open_extra_county_picker(self, _btn: Gtk.Button) -> None:
        dlg = AreaPickerDialog(self.catalog.counties, "county", self._add_watched_county)
        dlg.present(self)

    def _add_watched_county(self, item: dict[str, Any]) -> None:
        cur = list(self.config.get("watched_counties", default=[]))
        if not any(x.get("ugc") == item["ugc"] for x in cur):
            cur.append(item)
            self.config.set("watched_counties", cur)
        wfo = (item.get("wfo") or "").upper()
        wfos = list(self.config.get("wfos", default=[]))
        if wfo and wfo not in wfos:
            wfos.append(wfo)
            self.config.set("wfos", wfos)
        self._rebuild_areas_page()
        self.engine.trigger_poll()

    def _remove_watched_county(self, ugc: str) -> None:
        cur = [x for x in self.config.get("watched_counties", default=[]) if x.get("ugc") != ugc]
        self.config.set("watched_counties", cur)
        self._rebuild_areas_page()

    def _open_zone_picker(self, _btn: Gtk.Button) -> None:
        dlg = AreaPickerDialog(self.catalog.zones, "zone", self._add_watched_zone)
        dlg.present(self)

    def _add_watched_zone(self, item: dict[str, Any]) -> None:
        cur = list(self.config.get("watched_zones", default=[]))
        if not any(x.get("ugc") == item["ugc"] for x in cur):
            cur.append(item)
            self.config.set("watched_zones", cur)
        self._rebuild_areas_page()

    def _remove_watched_zone(self, ugc: str) -> None:
        cur = [x for x in self.config.get("watched_zones", default=[]) if x.get("ugc") != ugc]
        self.config.set("watched_zones", cur)
        self._rebuild_areas_page()

    def _open_wfo_picker(self, _btn: Gtk.Button) -> None:
        selected = set(self.config.get("wfos", default=[]))
        dlg = WfoPickerDialog(self.catalog.wfos, selected, self._add_wfo)
        dlg.present(self)

    def _add_wfo(self, code: str) -> None:
        wfos = list(self.config.get("wfos", default=[]))
        if code not in wfos:
            wfos.append(code)
            self.config.set("wfos", wfos)
            self.toast(f"Added WFO {code} ({code.lower()}chat)")
            self._rebuild_areas_page()
            self.engine.trigger_poll()
            self.app.update_status_displays()

    def _remove_wfo(self, code: str) -> None:
        wfos = [w for w in self.config.get("wfos", default=[]) if w != code]
        self.config.set("wfos", wfos)
        self._rebuild_areas_page()
        self.engine.trigger_poll()
        self.app.update_status_displays()

    def _on_national_room_toggled(self, row: Adw.SwitchRow, _pspec: Any, key: str) -> None:
        self.config.set("national_rooms", key, row.get_active())
        self.engine.trigger_poll()
        self.app.update_status_displays()

    def _refresh_catalog_clicked(self, btn: Gtk.Button) -> None:
        btn.set_sensitive(False)
        self.toast("Refreshing WFOs, counties & zones from IEM…")

        def _done(ok: bool, msg: str) -> None:
            btn.set_sensitive(True)
            self.toast(msg)
            if ok:
                self._rebuild_areas_page()

        self.engine.refresh_catalog_async(_done)

    # =========================================================================
    # Page 3: Products (Simple Mode vs Weather Enthusiast Mode)
    # =========================================================================
    def _build_products_page(self) -> Gtk.Widget:
        self.products_pref = Adw.PreferencesPage()
        self._populate_products_page()
        return self.products_pref

    def _rebuild_products_page(self) -> None:
        _clear_box(self.products_slot)
        self.products_slot.append(self._build_products_page())

    def _populate_products_page(self) -> None:
        is_enth = bool(self.config.get("enthusiast_mode", default=False))

        if not is_enth:
            # Simple Mode
            banner_g = Adw.PreferencesGroup()
            info_row = Adw.ActionRow(
                title="Simple Alert Selection",
                subtitle="Need individual AFOS PILs, VTEC action filters, IBW wind/hail thresholds, SPC/WPC/NHC rooms, or per-product priority? Enable Weather Enthusiast Mode.",
            )
            e_btn = Gtk.Button(label="Enable Enthusiast Mode")
            e_btn.set_valign(Gtk.Align.CENTER)
            e_btn.connect("clicked", lambda _b: self.app.set_enthusiast_mode(True))
            info_row.add_suffix(e_btn)
            banner_g.add(info_row)
            self.products_pref.add(banner_g)

            g_urg = Adw.PreferencesGroup(
                title="Urgent Warnings (Loud Tone + DND Bypass)",
                description="Life-threatening warnings trigger your urgent alert tone and bypass Do Not Disturb when enabled.",
            )
            g_mid = Adw.PreferencesGroup(title="Watches &amp; Seasonal Hazards")
            g_low = Adw.PreferencesGroup(title="Flood, Advisories, Reports &amp; Discussions")

            for grp in SIMPLE_GROUPS:
                sw = Adw.SwitchRow(
                    title=html_lib.escape(grp["label"]),
                    subtitle=html_lib.escape(grp["subtitle"]),
                )
                sw.set_active(bool(self.config.get("simple_products", grp["id"], default=grp["default"])))
                sw.connect(
                    "notify::active",
                    lambda r, _p, gid=grp["id"]: self.config.set("simple_products", gid, r.get_active()),
                )
                badge_cls = "badge-urgent" if grp["tier"] == "urgent" else ("badge-high" if grp["tier"] == "high" else "badge-neutral")
                sw.add_suffix(make_badge(grp["tier"].upper(), badge_cls))
                if grp["tier"] == "urgent":
                    g_urg.add(sw)
                elif grp["tier"] == "high":
                    g_mid.add(sw)
                else:
                    g_low.add(sw)

            self.products_pref.add(g_urg)
            self.products_pref.add(g_mid)
            self.products_pref.add(g_low)
            return

        # Weather Enthusiast Mode quick presets
        g_presets = Adw.PreferencesGroup(
            title="Enthusiast Quick Actions",
            description="Apply fast presets across the 48 AFOS/PIL products below.",
        )
        p_row = Adw.ActionRow(title="Bulk Product Selection")
        p_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        p_box.set_valign(Gtk.Align.CENTER)
        for label, mode in [("Severe Only", "severe"), ("Enable All", "all"), ("Disable All", "none"), ("Reset Defaults", "default")]:
            b = Gtk.Button(label=label)
            b.connect("clicked", lambda _b, m=mode: self._apply_enth_preset(m))
            p_box.append(b)
        p_row.add_suffix(p_box)
        g_presets.add(p_row)
        self.products_pref.add(g_presets)

        # Weather Enthusiast Mode
        g_ibw = Adw.PreferencesGroup(
            title="IBW Escalation &amp; Severity Gates (Enthusiast)",
            description="Auto-escalate warnings to Urgent + DND Bypass based on NWS Impact-Based Warning tags parsed from raw text &amp; SBW polygons.",
        )
        for key, title, sub in [
            ("escalate_emergency", "Escalate Tornado / Flash Flood Emergency", "Always trigger emergency klaxon + DND bypass"),
            ("escalate_pds", "Escalate PDS (Particularly Dangerous Situation)", "Applies to PDS Watches &amp; PDS Tornado Warnings"),
            ("escalate_observed_tornado", "Escalate TORNADO…OBSERVED tag", "Spotter-confirmed or TDS-confirmed tornadoes"),
            ("escalate_destructive", "Escalate DESTRUCTIVE / CATASTROPHIC damage threat", "Severe thunderstorm or flash flood high-end tags"),
            ("escalate_considerable", "Escalate CONSIDERABLE damage threat", "Elevates considerable SVR/FFW/TOR tags to urgent"),
        ]:
            sw = Adw.SwitchRow(title=title, subtitle=sub)
            sw.set_active(bool(self.config.get("ibw", key, default=False)))
            sw.connect("notify::active", lambda r, _p, k=key: self.config.set("ibw", k, r.get_active()))
            g_ibw.add(sw)

        w_spin = Adw.SpinRow.new_with_range(0, 140, 5)
        w_spin.set_title("Escalate wind gust ≥ (mph)")
        w_spin.set_subtitle("0 disables wind-based escalation")
        w_spin.set_value(float(self.config.get("ibw", "escalate_wind_mph", default=70)))
        w_spin.connect("notify::value", lambda r, _p: self.config.set("ibw", "escalate_wind_mph", int(r.get_value())))
        g_ibw.add(w_spin)

        h_spin = Adw.SpinRow.new_with_range(0.0, 5.0, 0.25)
        h_spin.set_digits(2)
        h_spin.set_title("Escalate hail size ≥ (inches)")
        h_spin.set_subtitle("0 disables hail-based escalation")
        h_spin.set_value(float(self.config.get("ibw", "escalate_hail_in", default=1.75)))
        h_spin.connect("notify::value", lambda r, _p: self.config.set("ibw", "escalate_hail_in", float(r.get_value())))
        g_ibw.add(h_spin)

        svr_gate = Adw.SwitchRow(
            title="Filter baseline SVR (only notify if significant)",
            subtitle="Suppresses routine 60 mph / 1.0\" SVR unless meeting wind, hail, or Considerable/Destructive tag below",
        )
        svr_gate.set_active(bool(self.config.get("ibw", "svr_only_significant", default=False)))
        svr_gate.connect("notify::active", lambda r, _p: self.config.set("ibw", "svr_only_significant", r.get_active()))
        g_ibw.add(svr_gate)

        asos_spin = Adw.SpinRow.new_with_range(25, 130, 5)
        asos_spin.set_title("ASOS minimum gust alert (mph)")
        asos_spin.set_value(float(self.config.get("ibw", "asos_min_gust_mph", default=50)))
        asos_spin.connect("notify::value", lambda r, _p: self.config.set("ibw", "asos_min_gust_mph", int(r.get_value())))
        g_ibw.add(asos_spin)
        self.products_pref.add(g_ibw)

        # VTEC Actions
        g_act = Adw.PreferencesGroup(
            title="VTEC Action Codes",
            description="Choose which event lifecycle updates trigger notifications (emergency tags always pass).",
        )
        for code, desc, default_on in VTEC_ACTIONS:
            sw = Adw.SwitchRow(title=f"{code} — {html_lib.escape(desc)}")
            sw.set_active(bool(self.config.get("vtec_actions", code, default=default_on)))
            sw.connect("notify::active", lambda r, _p, c=code: self.config.set("vtec_actions", c, r.get_active()))
            g_act.add(sw)
        self.products_pref.add(g_act)

        # Custom PIL Allow/Block
        g_custom = Adw.PreferencesGroup(
            title="Custom AFOS / PIL Overrides",
            description="Comma-separated PIL prefixes or regex patterns (e.g. AFD, SWOMCD, ^CLI).",
        )
        allow_e = Adw.EntryRow(title="Custom PIL Allowlist")
        allow_e.set_text(str(self.config.get("custom_pil_allow", default="")))
        allow_e.connect("changed", lambda r: self.config.set("custom_pil_allow", r.get_text()))
        g_custom.add(allow_e)

        block_e = Adw.EntryRow(title="Custom PIL Denylist (takes priority)")
        block_e.set_text(str(self.config.get("custom_pil_block", default="")))
        block_e.connect("changed", lambda r: self.config.set("custom_pil_block", r.get_text()))
        g_custom.add(block_e)
        self.products_pref.add(g_custom)

        # Granular AFOS/PIL product matrix grouped by category
        priorities = ["silent", "normal", "high", "urgent"]
        prio_labels = ["Silent", "Normal", "High", "Urgent"]
        scopes = ["county", "wfo"]
        scope_labels = ["County", "WFO"]

        by_cat: dict[str, list[tuple[str, str, str, bool, str, str]]] = {}
        for item in ENTHUSIAST_PRODUCTS:
            by_cat.setdefault(item[2], []).append(item)

        for cat_name, items in by_cat.items():
            g_cat = Adw.PreferencesGroup(title=html_lib.escape(cat_name))
            for key, label, _cat, def_en, def_prio, def_scope in items:
                rule = self.config.get("enthusiast_products", key, default={})
                row = Adw.ActionRow(title=html_lib.escape(label))

                scope_dd = Gtk.DropDown.new_from_strings(scope_labels)
                scope_dd.set_valign(Gtk.Align.CENTER)
                cur_s = rule.get("scope", def_scope)
                scope_dd.set_selected(scopes.index(cur_s) if cur_s in scopes else 1)
                scope_dd.connect(
                    "notify::selected",
                    lambda dd, _p, k=key: self._set_enth_rule(k, "scope", scopes[dd.get_selected()]),
                )

                prio_dd = Gtk.DropDown.new_from_strings(prio_labels)
                prio_dd.set_valign(Gtk.Align.CENTER)
                cur_p = rule.get("priority", def_prio)
                prio_dd.set_selected(priorities.index(cur_p) if cur_p in priorities else 1)
                prio_dd.connect(
                    "notify::selected",
                    lambda dd, _p, k=key: self._set_enth_rule(k, "priority", priorities[dd.get_selected()]),
                )

                sw = Gtk.Switch()
                sw.set_valign(Gtk.Align.CENTER)
                sw.set_active(bool(rule.get("enabled", def_en)))
                sw.connect(
                    "state-set",
                    lambda _s, state, k=key: self._set_enth_rule(k, "enabled", bool(state)),
                )

                row.add_suffix(scope_dd)
                row.add_suffix(prio_dd)
                row.add_suffix(sw)
                g_cat.add(row)
            self.products_pref.add(g_cat)

    def _set_enth_rule(self, key: str, field: str, value: Any) -> bool:
        self.config.set("enthusiast_products", key, field, value)
        return False

    def _apply_enth_preset(self, mode: str) -> None:
        rules = dict(self.config.get("enthusiast_products", default={}))
        for key, _label, cat, def_en, def_prio, def_scope in ENTHUSIAST_PRODUCTS:
            cur = dict(rules.get(key, {"enabled": def_en, "priority": def_prio, "scope": def_scope}))
            if mode == "all":
                cur["enabled"] = True
            elif mode == "none":
                cur["enabled"] = False
            elif mode == "severe":
                cur["enabled"] = key in ("TOR", "SVR", "FFW", "SQW", "EWW", "DSW", "WCN", "SEL", "SVS", "FFS")
            else:
                cur = {"enabled": bool(def_en), "priority": def_prio, "scope": def_scope}
            rules[key] = cur
        self.config.set("enthusiast_products", rules)
        self._rebuild_products_page()
        self.toast(f"Applied preset: {mode}")

    # =========================================================================
    # Page 4: Audio, DND, Tray, Simulator & Advanced Settings
    # =========================================================================
    def _build_settings_page(self) -> Gtk.Widget:
        self.settings_pref = Adw.PreferencesPage()
        self._populate_settings_page()
        return self.settings_pref

    def _rebuild_settings_page(self) -> None:
        _clear_box(self.settings_slot)
        self.settings_slot.append(self._build_settings_page())

    def _dnd_summary_text(self) -> str:
        dnd = is_gnome_dnd_enabled()
        if dnd is True:
            return "ON — Urgent alerts use CRITICAL urgency + direct audio to break through"
        if dnd is False:
            return "OFF — Normal and urgent banners are currently shown"
        return "Unknown desktop DND state — CRITICAL urgency hint will still be sent"

    def _populate_settings_page(self) -> None:
        is_enth = bool(self.config.get("enthusiast_mode", default=False))

        # Notifications & DND
        g_notif = Adw.PreferencesGroup(
            title="Notifications &amp; Do Not Disturb",
            description="Urgent warnings send freedesktop CRITICAL urgency (bypasses GNOME Shell DND) plus direct PipeWire audio.",
        )
        self.dnd_row = Adw.ActionRow(title="GNOME Do Not Disturb", subtitle=html_lib.escape(self._dnd_summary_text()))
        dnd_ref = Gtk.Button(icon_name="view-refresh-symbolic")
        dnd_ref.add_css_class("flat")
        dnd_ref.set_valign(Gtk.Align.CENTER)
        dnd_ref.connect("clicked", lambda _b: self.dnd_row.set_subtitle(html_lib.escape(self._dnd_summary_text())))
        self.dnd_row.add_suffix(dnd_ref)
        g_notif.add(self.dnd_row)

        for key, title, sub in [
            ("enabled", "Enable System Notifications", "Show desktop banners via org.freedesktop.Notifications"),
            ("bypass_dnd", "Bypass Do Not Disturb for Urgent Alerts", "Marks Tornado/SVR/FFW/Emergency alerts as CRITICAL"),
            ("persistent_urgent", "Keep Urgent Notifications On Screen", "Stay visible until clicked or dismissed"),
            ("urgent_popup_window", "Show Urgent Popup Alert Window", "Opens a high-visibility warning window with instant Stop Alarm"),
            ("show_vtec_in_body", "Show VTEC code in notification body", "Example: 2026-KDMX-TO-W-0012 (NEW)"),
        ]:
            sw = Adw.SwitchRow(title=title, subtitle=sub)
            sw.set_active(bool(self.config.get("notifications", key, default=True)))
            sw.connect("notify::active", lambda r, _p, k=key: self.config.set("notifications", k, r.get_active()))
            g_notif.add(sw)
        self.settings_pref.add(g_notif)

        # Alert Audio
        g_audio = Adw.PreferencesGroup(title="Alert Tones &amp; Volume")
        # Normal
        n_sw = Adw.SwitchRow(title="Normal Alert Tone", subtitle="Gentle chime for advisories, statements, LSRs &amp; discussions")
        n_sw.set_active(bool(self.config.get("audio", "normal_enabled", default=True)))
        n_sw.connect("notify::active", lambda r, _p: self.config.set("audio", "normal_enabled", r.get_active()))
        n_test = Gtk.Button(label="Test")
        n_test.set_valign(Gtk.Align.CENTER)
        n_test.connect("clicked", lambda _b: self.sounds.play_tier("normal", self.config.get("audio", default={})))
        n_sw.add_suffix(n_test)
        g_audio.add(n_sw)
        g_audio.add(self._make_volume_row("Normal Volume", "normal_volume", 0.70))

        # Watch / High
        w_sw = Adw.SwitchRow(title="Watch / High-Priority Tone", subtitle="Distinct 3-note pulse for Watches and Winter Warnings")
        w_sw.set_active(bool(self.config.get("audio", "watch_enabled", default=True)))
        w_sw.connect("notify::active", lambda r, _p: self.config.set("audio", "watch_enabled", r.get_active()))
        w_test = Gtk.Button(label="Test")
        w_test.set_valign(Gtk.Align.CENTER)
        w_test.connect("clicked", lambda _b: self.sounds.play_tier("high", self.config.get("audio", default={})))
        w_sw.add_suffix(w_test)
        g_audio.add(w_sw)
        g_audio.add(self._make_volume_row("Watch Volume", "watch_volume", 0.80))

        # Urgent
        u_sw = Adw.SwitchRow(title="Urgent Warning Alarm Tone", subtitle="Loud siren/EAS alarm for Tornado, SVR, FFW &amp; Emergency warnings")
        u_sw.set_active(bool(self.config.get("audio", "urgent_enabled", default=True)))
        u_sw.connect("notify::active", lambda r, _p: self.config.set("audio", "urgent_enabled", r.get_active()))
        u_stop = Gtk.Button(label="Stop")
        u_stop.set_valign(Gtk.Align.CENTER)
        u_stop.connect("clicked", lambda _b: self.app.stop_alarm())
        u_test = Gtk.Button(label="Test")
        u_test.add_css_class("destructive-action")
        u_test.set_valign(Gtk.Align.CENTER)
        u_test.connect("clicked", lambda _b: self.sounds.play_tier("urgent", self.config.get("audio", default={})))
        u_sw.add_suffix(u_stop)
        u_sw.add_suffix(u_test)
        g_audio.add(u_sw)

        styles = [("siren", "Sweeping Warning Siren"), ("eas", "EAS Dual-Tone (853/960 Hz)"), ("alarm", "Emergency Klaxon")]
        st_row = Adw.ComboRow(title="Urgent Tone Style")
        st_row.set_model(Gtk.StringList.new([l for _k, l in styles]))
        cur_style = self.config.get("audio", "urgent_tone_style", default="siren")
        st_row.set_selected(next((i for i, (k, _l) in enumerate(styles) if k == cur_style), 0))
        st_row.connect(
            "notify::selected",
            lambda r, _p, s=styles: self.config.set("audio", "urgent_tone_style", s[r.get_selected()][0]),
        )
        g_audio.add(st_row)
        g_audio.add(self._make_volume_row("Urgent Volume", "urgent_volume", 0.95))

        rep = Adw.SpinRow.new_with_range(1, 6, 1)
        rep.set_title("Urgent Alarm Repeat Cycles")
        rep.set_subtitle("Emergencies play +1 extra cycle")
        rep.set_value(float(self.config.get("audio", "urgent_repeats", default=3)))
        rep.connect("notify::value", lambda r, _p: self.config.set("audio", "urgent_repeats", int(r.get_value())))
        g_audio.add(rep)

        if is_enth:
            for key, label in [
                ("normal_sound", "Custom Normal Sound File"),
                ("watch_sound", "Custom Watch Sound File"),
                ("urgent_sound", "Custom Urgent Sound File"),
                ("emergency_sound", "Custom Emergency Sound File"),
            ]:
                cur_f = self.config.get("audio", key, default="") or "Built-in synthesized tone"
                row = Adw.ActionRow(title=label, subtitle=html_lib.escape(Path(cur_f).name if cur_f != "Built-in synthesized tone" else cur_f))
                pick = Gtk.Button(label="Choose…")
                pick.set_valign(Gtk.Align.CENTER)
                pick.connect("clicked", lambda _b, k=key: self._pick_sound_file(k))
                clr = Gtk.Button(icon_name="edit-clear-symbolic")
                clr.add_css_class("flat")
                clr.set_valign(Gtk.Align.CENTER)
                clr.set_tooltip_text("Reset to built-in tone")
                clr.connect("clicked", lambda _b, k=key: (self.config.set("audio", k, ""), self._rebuild_settings_page()))
                row.add_suffix(pick)
                row.add_suffix(clr)
                g_audio.add(row)
        self.settings_pref.add(g_audio)

        # Simulator / End-to-End Test
        g_sim = Adw.PreferencesGroup(
            title="Test Alert Pipeline",
            description="Sends synthetic alerts through the exact notification, audio, DND-bypass, popup, and history pipeline.",
        )
        sim_row = Adw.ActionRow(title="Quick Simulations")
        sim_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        sim_box.set_valign(Gtk.Align.CENTER)
        for preset, lbl, cls in [
            ("normal", "Normal", None),
            ("watch", "Watch", None),
            ("tor", "Tornado Warn", "destructive-action"),
            ("tor_emergency", "TOR Emergency", "destructive-action"),
        ]:
            b = Gtk.Button(label=lbl)
            if cls:
                b.add_css_class(cls)
            b.connect("clicked", lambda _b, p=preset: self.engine.simulate_alert(p))
            sim_box.append(b)
        sim_row.add_suffix(sim_box)
        g_sim.add(sim_row)

        if is_enth:
            sim_e = Adw.ActionRow(title="Enthusiast Simulations")
            eb = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
            eb.set_valign(Gtk.Align.CENTER)
            for preset, lbl in [("svr", "70mph SVR"), ("lsr", "Golfball LSR"), ("afd", "AFD")]:
                b = Gtk.Button(label=lbl)
                b.connect("clicked", lambda _b, p=preset: self.engine.simulate_alert(p))
                eb.append(b)
            sim_e.add_suffix(eb)
            g_sim.add(sim_e)
        self.settings_pref.add(g_sim)

        # System Tray & Behavior
        g_app = Adw.PreferencesGroup(title="System Tray &amp; Startup")
        tray_status = "Connected to StatusNotifierWatcher" if self.tray.is_available else "Waiting for tray host (e.g. AppIndicator extension)"
        self.tray_row = Adw.ActionRow(title="Tray Icon Status", subtitle=html_lib.escape(tray_status))
        g_app.add(self.tray_row)

        close_sw = Adw.SwitchRow(
            title="Close Window to System Tray",
            subtitle="Keeps monitoring silently in the background when you click the window close button",
        )
        close_sw.set_active(bool(self.config.get("app", "close_to_tray", default=True)))
        close_sw.connect("notify::active", lambda r, _p: self.config.set("app", "close_to_tray", r.get_active()))
        g_app.add(close_sw)

        auto_sw = Adw.SwitchRow(
            title="Start Hidden to Tray at Login",
            subtitle="Creates ~/.config/autostart/io.github.iemalerttray.desktop",
        )
        auto_sw.set_active(bool(self.config.get("app", "autostart", default=False)))
        auto_sw.connect("notify::active", lambda r, _p: self.config.sync_autostart(r.get_active()))
        g_app.add(auto_sw)
        self.settings_pref.add(g_app)

        # Enthusiast Advanced Feed & Quiet Hours
        if is_enth:
            g_adv = Adw.PreferencesGroup(title="Advanced Feed &amp; Polling (Enthusiast)")
            poll = Adw.SpinRow.new_with_range(5, 300, 5)
            poll.set_title("IEMBot Poll Interval (seconds)")
            poll.set_subtitle("Default 15s balances speed and politeness to weather.im")
            poll.set_value(float(self.config.get("app", "poll_interval_sec", default=15)))
            poll.connect("notify::value", lambda r, _p: self.config.set("app", "poll_interval_sec", int(r.get_value())))
            g_adv.add(poll)

            sbw_sw = Adw.SwitchRow(
                title="Sync Active SBW Warning Polygons",
                subtitle="Polls mesonet.agron.iastate.edu/geojson/sbw.geojson for live IBW tags",
            )
            sbw_sw.set_active(bool(self.config.get("app", "enable_sbw_sync", default=True)))
            sbw_sw.connect("notify::active", lambda r, _p: self.config.set("app", "enable_sbw_sync", r.get_active()))
            g_adv.add(sbw_sw)

            txt_sw = Adw.SwitchRow(
                title="Auto-fetch Raw NWS Text Products",
                subtitle="Verifies exact UGC county/zone headers and extracts wind/hail/damage tags",
            )
            txt_sw.set_active(bool(self.config.get("app", "auto_fetch_nwstext", default=True)))
            txt_sw.connect("notify::active", lambda r, _p: self.config.set("app", "auto_fetch_nwstext", r.get_active()))
            g_adv.add(txt_sw)

            wmo_sw = Adw.SwitchRow(
                title="Include Product ID / WMO Header in Notifications",
                subtitle="Appends full IEM product_id to desktop notification body",
            )
            wmo_sw.set_active(bool(self.config.get("notifications", "include_wmo_headers", default=False)))
            wmo_sw.connect("notify::active", lambda r, _p: self.config.set("notifications", "include_wmo_headers", r.get_active()))
            g_adv.add(wmo_sw)

            dd = Adw.SpinRow.new_with_range(0, 600, 15)
            dd.set_title("Duplicate Alert Suppression Window (seconds)")
            dd.set_subtitle("Escalations (e.g. to Emergency or higher tier) always bypass dedupe")
            dd.set_value(float(self.config.get("notifications", "dedupe_window_sec", default=90)))
            dd.connect("notify::value", lambda r, _p: self.config.set("notifications", "dedupe_window_sec", int(r.get_value())))
            g_adv.add(dd)
            self.settings_pref.add(g_adv)

            g_qh = Adw.PreferencesGroup(title="Quiet Hours (Enthusiast)")
            qh_sw = Adw.SwitchRow(title="Enable Quiet Hours", subtitle="Suppresses non-urgent alerts between start and end times")
            qh_sw.set_active(bool(self.config.get("notifications", "quiet_hours_enabled", default=False)))
            qh_sw.connect("notify::active", lambda r, _p: self.config.set("notifications", "quiet_hours_enabled", r.get_active()))
            g_qh.add(qh_sw)

            qs = Adw.EntryRow(title="Start Time (24h HH:MM)")
            qs.set_text(str(self.config.get("notifications", "quiet_start", default="22:30")))
            qs.connect("changed", lambda r: self.config.set("notifications", "quiet_start", r.get_text().strip()))
            g_qh.add(qs)

            qe = Adw.EntryRow(title="End Time (24h HH:MM)")
            qe.set_text(str(self.config.get("notifications", "quiet_end", default="07:00")))
            qe.connect("changed", lambda r: self.config.set("notifications", "quiet_end", r.get_text().strip()))
            g_qh.add(qe)

            qa = Adw.SwitchRow(title="Allow Urgent Alerts During Quiet Hours", subtitle="Tornado/SVR/FFW/Emergency break through")
            qa.set_active(bool(self.config.get("notifications", "quiet_allow_urgent", default=True)))
            qa.connect("notify::active", lambda r, _p: self.config.set("notifications", "quiet_allow_urgent", r.get_active()))
            g_qh.add(qa)
            self.settings_pref.add(g_qh)

    def _make_volume_row(self, title: str, key: str, default: float) -> Adw.ActionRow:
        row = Adw.ActionRow(title=title)
        scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.05)
        scale.set_size_request(180, -1)
        scale.set_valign(Gtk.Align.CENTER)
        scale.set_draw_value(True)
        scale.set_value_pos(Gtk.PositionType.RIGHT)
        scale.set_format_value_func(lambda _s, v: f"{int(round(v * 100))}%")
        scale.set_value(float(self.config.get("audio", key, default=default)))
        scale.connect("value-changed", lambda s, k=key: self.config.set("audio", k, round(float(s.get_value()), 2)))
        row.add_suffix(scale)
        return row

    def _pick_sound_file(self, key: str) -> None:
        dlg = Gtk.FileDialog()
        dlg.set_title("Choose Alert Sound")
        flt = Gtk.FileFilter()
        flt.set_name("Audio files (WAV, OGG, MP3, FLAC)")
        for pat in ("*.wav", "*.ogg", "*.oga", "*.mp3", "*.flac"):
            flt.add_pattern(pat)
        filters = Gio.ListStore.new(Gtk.FileFilter)
        filters.append(flt)
        dlg.set_filters(filters)

        def _cb(dialog: Gtk.FileDialog, res: Gio.AsyncResult) -> None:
            try:
                f = dialog.open_finish(res)
                if f and f.get_path():
                    self.config.set("audio", key, f.get_path())
                    self._rebuild_settings_page()
            except Exception:
                pass

        dlg.open(self, None, _cb)

    def refresh_all_views(self) -> None:
        has_area = bool(self.config.get("primary_county") or self.config.get("wfos"))
        self.setup_banner.set_visible(not has_area)
        self.reload_alert_list()
        self.update_status_strip()

    def update_status_strip(self) -> None:
        paused = bool(self.config.get("paused", default=False))
        active = list(self.engine.active_warnings)
        has_area = bool(self.config.get("primary_county") or self.config.get("wfos"))
        self.setup_banner.set_visible(not has_area)

        # Header dot & label
        for cls in ("status-dot-live", "status-dot-warn", "status-dot-urgent", "status-dot-paused"):
            self.status_dot.remove_css_class(cls)

        if paused:
            self.status_dot.add_css_class("status-dot-paused")
            self.status_lbl.set_text("Paused")
        elif self.engine.last_error:
            self.status_dot.add_css_class("status-dot-warn")
            self.status_lbl.set_text("Retrying…")
        elif any(p.get("phenomena") in ("TO", "SV", "FF", "SQ", "EW") and p.get("significance") == "W" for p in active):
            self.status_dot.add_css_class("status-dot-urgent")
            self.status_lbl.set_text(f"{len(active)} active")
        elif self.engine.active_rooms():
            self.status_dot.add_css_class("status-dot-live")
            self.status_lbl.set_text(self.engine.status)
        else:
            self.status_dot.add_css_class("status-dot-paused")
            self.status_lbl.set_text("Setup")

        # Active warnings strip
        self.active_strip.remove_css_class("active-strip")
        self.active_strip.remove_css_class("active-strip-calm")
        if active:
            self.active_strip.add_css_class("active-strip")
            self.view_active_btn.set_visible(True)
            parts = []
            for p in active[:4]:
                lbl = p.get("ps") or f"{p.get('phenomena', '')}.{p.get('significance', '')}"
                wfo = p.get("wfo", "")
                extra = " [EMERGENCY]" if p.get("is_emergency") else (" [PDS]" if p.get("is_pds") else "")
                parts.append(f"{wfo} {lbl}{extra}")
            more = f" (+{len(active) - 4} more)" if len(active) > 4 else ""
            self.active_strip_lbl.set_text(f"Active SBW warnings ({len(active)}): " + " · ".join(parts) + more)
        else:
            self.active_strip.add_css_class("active-strip-calm")
            self.view_active_btn.set_visible(False)
            last_str = (
                f" · Last checked {datetime.datetime.fromtimestamp(self.engine.last_poll_time).strftime('%I:%M:%S %p')}"
                if self.engine.last_poll_time
                else ""
            )
            self.active_strip_lbl.set_text(f"No active storm-based warnings in watched WFO(s){last_str}")

    def _tick_ui(self) -> bool:
        playing = self.sounds.is_playing
        self.alarm_banner.set_visible(playing)
        self.tray.update(alarm_playing=playing)
        if hasattr(self, "tray_row"):
            txt = "Connected to StatusNotifierWatcher" if self.tray.is_available else "Waiting for tray host (e.g. AppIndicator extension)"
            self.tray_row.set_subtitle(html_lib.escape(txt))
        return True


class IEMAlertApp(Adw.Application):
    def __init__(self, start_background: bool = False) -> None:
        super().__init__(application_id=APP_ID, flags=Gio.ApplicationFlags.HANDLES_COMMAND_LINE)
        self.start_background = start_background
        self.config = ConfigStore()
        self.storage = AlertStorage()
        self.catalog = CatalogCache()
        self.sounds = SoundPlayer()
        self.notifier = DesktopNotifier(on_action=self._on_notification_action)
        self.tray = TrayIcon(
            {
                "toggle_window": self.toggle_window,
                "open_window": self.show_window,
                "refresh_now": self.refresh_now,
                "stop_alarm": self.stop_alarm,
                "toggle_pause": self.toggle_pause,
                "toggle_enthusiast": self.toggle_enthusiast,
                "test_normal": lambda: self.engine.simulate_alert("normal"),
                "test_urgent": lambda: self.engine.simulate_alert("tor"),
                "quit": self.quit_completely,
            }
        )
        self.engine = AlertEngine(
            config=self.config,
            storage=self.storage,
            catalog=self.catalog,
            notifier=self.notifier,
            sounds=self.sounds,
            on_state_change=self.update_status_displays,
            on_alert=self._on_new_alert,
            on_urgent_popup=self._show_urgent_popup,
        )
        self.window: MainWindow | None = None
        self._did_startup = False
        self._holding = False

    def do_command_line(self, cmd: Gio.ApplicationCommandLine) -> int:
        args = cmd.get_arguments()[1:]
        bg = ("--background" in args) or self.start_background
        if not self._did_startup:
            self.activate()
            if bg:
                if self.window:
                    self.window.set_visible(False)
            else:
                self.show_window()
        else:
            if not bg:
                self.show_window()
        return 0

    def do_startup(self) -> None:
        Adw.Application.do_startup(self)
        self._install_icons_and_css()
        self._register_actions()
        if hasattr(GLib, "unix_signal_add"):
            for sig in (signal.SIGINT, signal.SIGTERM):
                try:
                    GLib.unix_signal_add(
                        GLib.PRIORITY_DEFAULT,
                        sig,
                        lambda: (self.quit_completely(), False)[1],
                    )
                except Exception:
                    pass
        if not self._holding:
            self.hold()
            self._holding = True
        self.tray.start()
        self.engine.start()
        self._did_startup = True

    def do_activate(self) -> None:
        if not self.window:
            self.window = MainWindow(self)
        self.update_status_displays()
        if not self.start_background and not self.config.get("app", "start_hidden", default=False):
            self.window.present()

    def _install_icons_and_css(self) -> None:
        display = Gdk.Display.get_default()
        if display:
            theme = Gtk.IconTheme.get_for_display(display)
            theme.add_search_path(str(ICONS_DIR))
            css = Gtk.CssProvider()
            css.load_from_data(APP_CSS.encode("utf-8"))
            Gtk.StyleContext.add_provider_for_display(
                display, css, Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION
            )
        Gtk.Window.set_default_icon_name("iem-alert-tray")

    def _register_actions(self) -> None:
        actions = {
            "refresh": self.refresh_now,
            "toggle-pause": self.toggle_pause,
            "stop-alarm": self.stop_alarm,
            "export-json": lambda: self._export_history("json"),
            "export-csv": lambda: self._export_history("csv"),
            "clear-history": self._clear_history,
            "about": self._show_about,
            "quit": self.quit_completely,
        }
        for name, cb in actions.items():
            act = Gio.SimpleAction.new(name, None)
            act.connect("activate", lambda _a, _p, fn=cb: fn())
            self.add_action(act)

    def show_window(self) -> None:
        if not self.window:
            self.window = MainWindow(self)
        self.window.set_visible(True)
        self.window.present()

    def toggle_window(self) -> None:
        if not self.window:
            self.show_window()
            return
        if self.window.get_visible() and self.window.is_active():
            self.window.set_visible(False)
        else:
            self.show_window()

    def refresh_now(self) -> None:
        self.engine.trigger_poll()
        if self.window:
            self.window.toast("Polling IEM & IEMBot now…")

    def stop_alarm(self) -> None:
        self.sounds.stop()
        self.tray.update(alarm_playing=False)
        if self.window:
            self.window.alarm_banner.set_visible(False)

    def toggle_pause(self) -> None:
        new_val = not bool(self.config.get("paused", default=False))
        self.config.set("paused", new_val)
        self.update_status_displays()
        if self.window:
            self.window.toast("Notifications paused" if new_val else "Notifications resumed")

    def toggle_enthusiast(self) -> None:
        self.set_enthusiast_mode(not bool(self.config.get("enthusiast_mode", default=False)))

    def set_enthusiast_mode(self, value: bool) -> None:
        self.config.set("enthusiast_mode", bool(value))
        self.tray.update(enthusiast_mode=bool(value))
        if self.window:
            self.window.sync_enthusiast_switch(bool(value))
            self.window.toast(
                "Weather Enthusiast Mode ON — granular controls unlocked"
                if value
                else "Switched to Simple Mode"
            )
        self.engine.trigger_poll()
        self.update_status_displays()

    def _on_new_alert(self, _alert: dict[str, Any]) -> None:
        if self.window:
            self.window.reload_alert_list()
        self.update_status_displays()

    def _show_urgent_popup(self, alert: dict[str, Any]) -> None:
        win = UrgentPopupWindow(
            alert,
            on_stop_alarm=self.stop_alarm,
            on_view_details=self._open_alert_from_external,
        )
        win.present()

    def _open_alert_from_external(self, alert: dict[str, Any]) -> None:
        self.show_window()
        if self.window:
            self.window.view_stack.set_visible_child_name("alerts")
            self.window.open_alert_detail(alert)

    def _on_notification_action(self, uid: str, action_key: str) -> None:
        if action_key == "ack":
            self.stop_alarm()
            return
        self.show_window()
        if self.window and uid:
            for a in self.storage.recent_alerts(limit=100):
                if a.get("uid") == uid:
                    self.window.view_stack.set_visible_child_name("alerts")
                    self.window.open_alert_detail(a)
                    break

    def update_status_displays(self) -> None:
        paused = bool(self.config.get("paused", default=False))
        primary = self.config.get("primary_county")
        wfos = self.config.get("wfos", default=[])
        if primary:
            area_str = f"{primary['name']}, {primary['state']}"
        elif wfos:
            area_str = f"{len(wfos)} WFO(s)"
        else:
            area_str = "Not configured"

        active = list(self.engine.active_warnings)
        has_urgent = any(
            p.get("phenomena") in ("TO", "SV", "FF", "SQ", "EW") and p.get("significance") == "W"
            for p in active
        )
        has_advisory = len(active) > 0 and not has_urgent

        if paused:
            tray_state = "paused"
            status_text = f"Paused · {area_str}"
        elif not wfos and not primary:
            tray_state = "normal"
            status_text = "Setup needed — pick County / WFO"
        elif has_urgent:
            tray_state = "urgent"
            status_text = f"URGENT WARNING · {area_str}"
        elif has_advisory:
            tray_state = "advisory"
            status_text = f"Active Advisory · {area_str}"
        else:
            tray_state = "normal"
            status_text = f"Monitoring: {area_str}"

        wfo_txt = ", ".join(wfos[:4]) + ("…" if len(wfos) > 4 else "") if wfos else "no WFO"
        self.tray.update(
            state=tray_state,
            tooltip_title=APP_NAME,
            tooltip_body=f"{status_text}\nWFOs: {wfo_txt} · {len(active)} active warning(s)",
            status_text=status_text,
            active_summary=f"{len(active)} active warning(s) · {self.engine.status}",
            paused=paused,
            enthusiast_mode=bool(self.config.get("enthusiast_mode", default=False)),
            alarm_playing=self.sounds.is_playing,
        )
        if self.window:
            self.window.update_status_strip()

    def _export_history(self, fmt: str) -> None:
        if not self.window:
            return
        dlg = Gtk.FileDialog()
        dlg.set_title(f"Export Alert History ({fmt.upper()})")
        dlg.set_initial_name(f"iem-alerts.{fmt}")

        def _cb(dialog: Gtk.FileDialog, res: Gio.AsyncResult) -> None:
            try:
                f = dialog.save_finish(res)
                if f and f.get_path():
                    p = Path(f.get_path())
                    n = self.storage.export_json(p) if fmt == "json" else self.storage.export_csv(p)
                    self.window.toast(f"Exported {n} alerts to {p.name}")
            except Exception as exc:
                self.window.toast(f"Export cancelled or failed: {exc}")

        dlg.save(self.window, None, _cb)

    def _clear_history(self) -> None:
        self.storage.clear_history()
        if self.window:
            self.window.reload_alert_list()
            self.window.toast("Alert history cleared")

    def _show_about(self) -> None:
        dlg = Adw.AboutDialog(
            application_name=APP_NAME,
            application_icon="iem-alert-tray",
            version=__version__,
            developer_name="Local GTK4 Weather Utility",
            comments=(
                "Simple, fast, utilitarian desktop alert monitor powered directly by "
                "Iowa Environmental Mesonet (IEM) and IEMBot real-time NWS feeds.\n\n"
                "Supports system tray background operation, Do Not Disturb bypass via "
                "freedesktop CRITICAL urgency, synthesized urgent sirens, and a granular "
                "Weather Enthusiast Mode."
            ),
            website="https://mesonet.agron.iastate.edu/projects/iembot/",
            license_type=Gtk.License.MIT_X11,
        )
        dlg.present(self.window)

    def quit_completely(self) -> None:
        self.engine.stop()
        self.tray.stop()
        self.notifier.close()
        self.storage.close()
        if self._holding:
            self.release()
            self._holding = False
        self.quit()


def main(argv: list[str] | None = None) -> int:
    args = argv if argv is not None else sys.argv
    bg = "--background" in args
    app = IEMAlertApp(start_background=bg)
    return app.run(args)
