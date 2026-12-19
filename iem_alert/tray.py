"""Pure Gio.DBus StatusNotifierItem + com.canonical.dbusmenu system tray (no GTK3!)."""

from __future__ import annotations

import os
import gi

gi.require_version("Gio", "2.0")
gi.require_version("GLib", "2.0")
from gi.repository import Gio, GLib
from typing import Any, Callable

from .constants import APP_NAME, ICONS_DIR

SNI_XML = """
<node>
  <interface name="org.kde.StatusNotifierItem">
    <property name="Category" type="s" access="read"/>
    <property name="Id" type="s" access="read"/>
    <property name="Title" type="s" access="read"/>
    <property name="Status" type="s" access="read"/>
    <property name="WindowId" type="u" access="read"/>
    <property name="IconThemePath" type="s" access="read"/>
    <property name="IconName" type="s" access="read"/>
    <property name="AttentionIconName" type="s" access="read"/>
    <property name="ItemIsMenu" type="b" access="read"/>
    <property name="Menu" type="o" access="read"/>
    <property name="ToolTip" type="(sa(iiay)ss)" access="read"/>
    <method name="ContextMenu">
      <arg type="i" name="x" direction="in"/>
      <arg type="i" name="y" direction="in"/>
    </method>
    <method name="Activate">
      <arg type="i" name="x" direction="in"/>
      <arg type="i" name="y" direction="in"/>
    </method>
    <method name="SecondaryActivate">
      <arg type="i" name="x" direction="in"/>
      <arg type="i" name="y" direction="in"/>
    </method>
    <method name="Scroll">
      <arg type="i" name="delta" direction="in"/>
      <arg type="s" name="orientation" direction="in"/>
    </method>
    <signal name="NewTitle"/>
    <signal name="NewIcon"/>
    <signal name="NewAttentionIcon"/>
    <signal name="NewToolTip"/>
    <signal name="NewStatus">
      <arg type="s" name="status"/>
    </signal>
  </interface>
</node>
"""

DBUSMENU_XML = """
<node>
  <interface name="com.canonical.dbusmenu">
    <property name="Version" type="u" access="read"/>
    <property name="TextDirection" type="s" access="read"/>
    <property name="Status" type="s" access="read"/>
    <property name="IconThemePath" type="as" access="read"/>
    <method name="GetLayout">
      <arg type="i" name="parentId" direction="in"/>
      <arg type="i" name="recursionDepth" direction="in"/>
      <arg type="as" name="propertyNames" direction="in"/>
      <arg type="u" name="revision" direction="out"/>
      <arg type="(ia{sv}av)" name="layout" direction="out"/>
    </method>
    <method name="GetGroupProperties">
      <arg type="ai" name="ids" direction="in"/>
      <arg type="as" name="propertyNames" direction="in"/>
      <arg type="a(ia{sv})" name="properties" direction="out"/>
    </method>
    <method name="GetProperty">
      <arg type="i" name="id" direction="in"/>
      <arg type="s" name="name" direction="in"/>
      <arg type="v" name="value" direction="out"/>
    </method>
    <method name="Event">
      <arg type="i" name="id" direction="in"/>
      <arg type="s" name="eventId" direction="in"/>
      <arg type="v" name="data" direction="in"/>
      <arg type="u" name="timestamp" direction="in"/>
    </method>
    <method name="EventGroup">
      <arg type="a(isvu)" name="events" direction="in"/>
      <arg type="ai" name="idErrors" direction="out"/>
    </method>
    <method name="AboutToShow">
      <arg type="i" name="id" direction="in"/>
      <arg type="b" name="needUpdate" direction="out"/>
    </method>
    <method name="AboutToShowGroup">
      <arg type="ai" name="ids" direction="in"/>
      <arg type="ai" name="updatesNeeded" direction="out"/>
      <arg type="ai" name="idErrors" direction="out"/>
    </method>
    <signal name="ItemsPropertiesUpdated">
      <arg type="a(ia{sv})" name="updatedProps"/>
      <arg type="a(ias)" name="removedProps"/>
    </signal>
    <signal name="LayoutUpdated">
      <arg type="u" name="revision"/>
      <arg type="i" name="parent"/>
    </signal>
  </interface>
</node>
"""

STATE_ICONS = {
    "normal": "iem-alert-tray-normal",
    "advisory": "iem-alert-tray-advisory",
    "urgent": "iem-alert-tray-urgent",
    "paused": "iem-alert-tray-paused",
}


class TrayIcon:
    """Native Wayland/GNOME StatusNotifierItem tray icon implemented directly via Gio.DBus."""

    def __init__(self, callbacks: dict[str, Callable[[], None]]) -> None:
        self.callbacks = callbacks
        self._bus: Gio.DBusConnection | None = None
        self._bus_name = f"org.kde.StatusNotifierItem-{os.getpid()}-1"
        self._owner_id = 0
        self._watcher_id = 0
        self._sni_reg_id = 0
        self._menu_reg_id = 0

        self.state = "normal"
        self.icon_name = STATE_ICONS["normal"]
        self.tooltip_title = APP_NAME
        self.tooltip_body = "Starting up…"
        self.status_text = "Starting up…"
        self.active_summary = "0 active warnings"
        self.paused = False
        self.enthusiast_mode = False
        self.alarm_playing = False
        self._menu_rev = 1
        self._available = False

    @property
    def is_available(self) -> bool:
        return self._available

    def start(self) -> None:
        try:
            self._bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
        except Exception:
            return

        sni_info = Gio.DBusNodeInfo.new_for_xml(SNI_XML)
        menu_info = Gio.DBusNodeInfo.new_for_xml(DBUSMENU_XML)

        self._sni_reg_id = self._bus.register_object(
            "/StatusNotifierItem",
            sni_info.interfaces[0],
            self._sni_method_call,
            self._sni_get_property,
            None,
        )
        self._menu_reg_id = self._bus.register_object(
            "/MenuBar",
            menu_info.interfaces[0],
            self._menu_method_call,
            self._menu_get_property,
            None,
        )
        self._owner_id = Gio.bus_own_name_on_connection(
            self._bus,
            self._bus_name,
            Gio.BusNameOwnerFlags.NONE,
            self._on_name_acquired,
            None,
        )
        self._watcher_id = Gio.bus_watch_name_on_connection(
            self._bus,
            "org.kde.StatusNotifierWatcher",
            Gio.BusNameWatcherFlags.NONE,
            self._on_watcher_appeared,
            self._on_watcher_vanished,
        )

    def _on_name_acquired(self, _conn: Gio.DBusConnection, _name: str) -> None:
        self._register_with_watcher()

    def _on_watcher_appeared(self, _conn: Gio.DBusConnection, _name: str, _owner: str) -> None:
        self._register_with_watcher()

    def _on_watcher_vanished(self, _conn: Gio.DBusConnection, _name: str) -> None:
        self._available = False

    def _register_with_watcher(self) -> None:
        if not self._bus:
            return
        try:
            self._bus.call(
                "org.kde.StatusNotifierWatcher",
                "/StatusNotifierWatcher",
                "org.kde.StatusNotifierWatcher",
                "RegisterStatusNotifierItem",
                GLib.Variant("(s)", (self._bus_name,)),
                None,
                Gio.DBusCallFlags.NONE,
                3000,
                None,
                self._on_register_done,
            )
        except Exception:
            self._available = False

    def _on_register_done(self, conn: Gio.DBusConnection, res: Gio.AsyncResult) -> None:
        try:
            conn.call_finish(res)
            self._available = True
        except Exception:
            self._available = False

    def update(
        self,
        *,
        state: str | None = None,
        tooltip_title: str | None = None,
        tooltip_body: str | None = None,
        status_text: str | None = None,
        active_summary: str | None = None,
        paused: bool | None = None,
        enthusiast_mode: bool | None = None,
        alarm_playing: bool | None = None,
    ) -> None:
        icon_changed = False
        tip_changed = False
        menu_changed = False
        if state is not None and state != self.state:
            self.state = state
            self.icon_name = STATE_ICONS.get(state, STATE_ICONS["normal"])
            icon_changed = True
        if tooltip_title is not None and tooltip_title != self.tooltip_title:
            self.tooltip_title = tooltip_title
            tip_changed = True
        if tooltip_body is not None and tooltip_body != self.tooltip_body:
            self.tooltip_body = tooltip_body
            tip_changed = True
        if status_text is not None and status_text != self.status_text:
            self.status_text = status_text
            menu_changed = True
        if active_summary is not None and active_summary != self.active_summary:
            self.active_summary = active_summary
            menu_changed = True
        if paused is not None and paused != self.paused:
            self.paused = paused
            menu_changed = True
        if enthusiast_mode is not None and enthusiast_mode != self.enthusiast_mode:
            self.enthusiast_mode = enthusiast_mode
            menu_changed = True
        if alarm_playing is not None and alarm_playing != self.alarm_playing:
            self.alarm_playing = alarm_playing
            menu_changed = True

        if not self._bus:
            return
        if icon_changed:
            self._emit_sni("NewIcon")
            self._emit_sni("NewStatus", GLib.Variant("(s)", ("NeedsAttention" if self.state == "urgent" else "Active",)))
        if tip_changed:
            self._emit_sni("NewToolTip")
        if menu_changed:
            self._menu_rev += 1
            try:
                self._bus.emit_signal(
                    None,
                    "/MenuBar",
                    "com.canonical.dbusmenu",
                    "LayoutUpdated",
                    GLib.Variant("(ui)", (self._menu_rev, 0)),
                )
            except Exception:
                pass

    def _emit_sni(self, signal_name: str, params: GLib.Variant | None = None) -> None:
        if not self._bus:
            return
        try:
            self._bus.emit_signal(
                None,
                "/StatusNotifierItem",
                "org.kde.StatusNotifierItem",
                signal_name,
                params,
            )
        except Exception:
            pass

    def _sni_get_property(
        self,
        _conn: Gio.DBusConnection,
        _sender: str,
        _path: str,
        _iface: str,
        prop: str,
    ) -> GLib.Variant | None:
        if prop == "Category":
            return GLib.Variant("s", "ApplicationStatus")
        if prop == "Id":
            return GLib.Variant("s", "iem-alert-tray")
        if prop == "Title":
            return GLib.Variant("s", APP_NAME)
        if prop == "Status":
            return GLib.Variant("s", "NeedsAttention" if self.state == "urgent" else "Active")
        if prop == "WindowId":
            return GLib.Variant("u", 0)
        if prop == "IconThemePath":
            return GLib.Variant("s", str(ICONS_DIR))
        if prop == "IconName":
            return GLib.Variant("s", self.icon_name)
        if prop == "AttentionIconName":
            return GLib.Variant("s", STATE_ICONS["urgent"])
        if prop == "ItemIsMenu":
            return GLib.Variant("b", False)
        if prop == "Menu":
            return GLib.Variant("o", "/MenuBar")
        if prop == "ToolTip":
            return GLib.Variant(
                "(sa(iiay)ss)",
                (self.icon_name, [], self.tooltip_title, self.tooltip_body),
            )
        return None

    def _sni_method_call(
        self,
        _conn: Gio.DBusConnection,
        _sender: str,
        _path: str,
        _iface: str,
        method: str,
        _params: GLib.Variant,
        invocation: Gio.DBusMethodInvocation,
    ) -> None:
        if method in ("Activate", "SecondaryActivate"):
            cb = self.callbacks.get("toggle_window" if method == "Activate" else "toggle_pause")
            if cb:
                GLib.idle_add(cb)
        invocation.return_value(None)

    def _menu_items(self) -> list[tuple[int, dict[str, GLib.Variant]]]:
        items: list[tuple[int, dict[str, GLib.Variant]]] = [
            (1, {"label": GLib.Variant("s", self.status_text), "enabled": GLib.Variant("b", False)}),
            (2, {"label": GLib.Variant("s", self.active_summary), "enabled": GLib.Variant("b", False)}),
            (3, {"type": GLib.Variant("s", "separator")}),
            (10, {"label": GLib.Variant("s", "Open IEM Alert Monitor")}),
            (11, {"label": GLib.Variant("s", "Refresh Now")}),
        ]
        if self.alarm_playing:
            items.append((12, {"label": GLib.Variant("s", "Stop Active Alarm")}))
        items.extend([
            (13, {"type": GLib.Variant("s", "separator")}),
            (
                20,
                {
                    "label": GLib.Variant("s", "Pause Notifications"),
                    "toggle-type": GLib.Variant("s", "checkmark"),
                    "toggle-state": GLib.Variant("i", 1 if self.paused else 0),
                },
            ),
            (
                21,
                {
                    "label": GLib.Variant("s", "Weather Enthusiast Mode"),
                    "toggle-type": GLib.Variant("s", "checkmark"),
                    "toggle-state": GLib.Variant("i", 1 if self.enthusiast_mode else 0),
                },
            ),
            (22, {"type": GLib.Variant("s", "separator")}),
            (30, {"label": GLib.Variant("s", "Send Test Normal Alert")}),
            (31, {"label": GLib.Variant("s", "Send Test Urgent Tornado Alert")}),
            (32, {"type": GLib.Variant("s", "separator")}),
            (99, {"label": GLib.Variant("s", "Quit")}),
        ])
        return items

    def _menu_item_variant(self, item_id: int, props: dict[str, GLib.Variant]) -> GLib.Variant:
        return GLib.Variant("(ia{sv}av)", (item_id, props, []))

    def _menu_get_property(
        self,
        _conn: Gio.DBusConnection,
        _sender: str,
        _path: str,
        _iface: str,
        prop: str,
    ) -> GLib.Variant | None:
        if prop == "Version":
            return GLib.Variant("u", 3)
        if prop == "TextDirection":
            return GLib.Variant("s", "ltr")
        if prop == "Status":
            return GLib.Variant("s", "normal")
        if prop == "IconThemePath":
            return GLib.Variant("as", [str(ICONS_DIR)])
        return None

    def _menu_method_call(
        self,
        _conn: Gio.DBusConnection,
        _sender: str,
        _path: str,
        _iface: str,
        method: str,
        params: GLib.Variant,
        invocation: Gio.DBusMethodInvocation,
    ) -> None:
        if method == "GetLayout":
            parent_id, _depth, _prop_names = params.unpack()
            children_v: list[GLib.Variant] = []
            if parent_id == 0:
                # GLib.Variant("(u(ia{sv}av))", ...) automatically boxes each element of `av`
                # in a single variant `v` — wrapping in GLib.Variant("v", ...) double-boxes it
                # and breaks appindicatorsupport's dbusMenu.js deep_unpack().
                children_v = [
                    self._menu_item_variant(iid, props)
                    for iid, props in self._menu_items()
                ]
            root = (0, {"children-display": GLib.Variant("s", "submenu")}, children_v)
            invocation.return_value(GLib.Variant("(u(ia{sv}av))", (self._menu_rev, root)))
            return
        if method == "GetGroupProperties":
            ids, _prop_names = params.unpack()
            lookup = dict(self._menu_items())
            out = [(int(i), lookup.get(int(i), {})) for i in ids if int(i) in lookup]
            invocation.return_value(GLib.Variant("(a(ia{sv}))", (out,)))
            return
        if method == "GetProperty":
            item_id, name = params.unpack()
            lookup = dict(self._menu_items())
            val = lookup.get(int(item_id), {}).get(name, GLib.Variant("s", ""))
            invocation.return_value(GLib.Variant("(v)", (val,)))
            return
        if method == "Event":
            item_id, event_id, _data, _ts = params.unpack()
            if event_id == "clicked":
                action_map = {
                    10: "open_window",
                    11: "refresh_now",
                    12: "stop_alarm",
                    20: "toggle_pause",
                    21: "toggle_enthusiast",
                    30: "test_normal",
                    31: "test_urgent",
                    99: "quit",
                }
                cb_name = action_map.get(int(item_id))
                cb = self.callbacks.get(cb_name) if cb_name else None
                if cb:
                    GLib.idle_add(cb)
            invocation.return_value(None)
            return
        if method == "EventGroup":
            events = params.unpack()[0]
            action_map = {
                10: "open_window",
                11: "refresh_now",
                12: "stop_alarm",
                20: "toggle_pause",
                21: "toggle_enthusiast",
                30: "test_normal",
                31: "test_urgent",
                99: "quit",
            }
            for item_id, event_id, _data, _ts in events:
                if event_id == "clicked":
                    cb_name = action_map.get(int(item_id))
                    cb = self.callbacks.get(cb_name) if cb_name else None
                    if cb:
                        GLib.idle_add(cb)
            invocation.return_value(GLib.Variant("(ai)", ([],)))
            return
        if method == "AboutToShow":
            invocation.return_value(GLib.Variant("(b)", (False,)))
            return
        if method == "AboutToShowGroup":
            invocation.return_value(GLib.Variant("(aiai)", ([], [])))
            return
        invocation.return_value(None)

    def stop(self) -> None:
        if self._watcher_id:
            Gio.bus_unwatch_name(self._watcher_id)
            self._watcher_id = 0
        if self._owner_id:
            Gio.bus_unown_name(self._owner_id)
            self._owner_id = 0
        if self._bus:
            if self._sni_reg_id:
                self._bus.unregister_object(self._sni_reg_id)
                self._sni_reg_id = 0
            if self._menu_reg_id:
                self._bus.unregister_object(self._menu_reg_id)
                self._menu_reg_id = 0
