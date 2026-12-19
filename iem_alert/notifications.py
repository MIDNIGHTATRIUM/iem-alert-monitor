"""Desktop notifications via org.freedesktop.Notifications with CRITICAL DND bypass."""

from __future__ import annotations

import gi

gi.require_version("Gio", "2.0")
gi.require_version("GLib", "2.0")
from gi.repository import Gio, GLib
from typing import Any, Callable

from .constants import APP_NAME, ICONS_DIR


def is_gnome_dnd_enabled() -> bool | None:
    """Return True if GNOME Do Not Disturb (show-banners=false) is active, False if off, None if unknown."""
    try:
        src = Gio.SettingsSchemaSource.get_default()
        if not src or not src.lookup("org.gnome.desktop.notifications", True):
            return None
        settings = Gio.Settings.new("org.gnome.desktop.notifications")
        return not settings.get_boolean("show-banners")
    except Exception:
        return None


class DesktopNotifier:
    """Direct Gio.DBus client for org.freedesktop.Notifications."""

    def __init__(
        self,
        on_action: Callable[[str, str], None] | None = None,
    ) -> None:
        self._on_action = on_action
        self._bus: Gio.DBusConnection | None = None
        self._notif_meta: dict[int, str] = {}  # notif_id -> alert_uid
        self._signal_sub: int = 0
        self._connect()

    def _connect(self) -> None:
        try:
            self._bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
            self._signal_sub = self._bus.signal_subscribe(
                "org.freedesktop.Notifications",
                "org.freedesktop.Notifications",
                "ActionInvoked",
                "/org/freedesktop/Notifications",
                None,
                Gio.DBusSignalFlags.NONE,
                self._handle_action_invoked,
            )
        except Exception:
            self._bus = None

    def _handle_action_invoked(
        self,
        _conn: Gio.DBusConnection,
        _sender: str,
        _path: str,
        _iface: str,
        _signal: str,
        params: GLib.Variant,
    ) -> None:
        try:
            nid, action_key = params.unpack()
            uid = self._notif_meta.get(int(nid), "")
            if self._on_action:
                GLib.idle_add(self._on_action, uid, str(action_key))
        except Exception:
            pass

    def send(
        self,
        alert_uid: str,
        summary: str,
        body: str,
        tier: str = "normal",
        bypass_dnd: bool = True,
        persistent_urgent: bool = True,
        suppress_server_sound: bool = True,
        is_emergency: bool = False,
        timeout_ms: int | None = None,
    ) -> int:
        if not self._bus:
            self._connect()
        if not self._bus:
            return 0

        if tier == "urgent":
            # Urgency byte: 0=low, 1=normal, 2=critical (bypasses GNOME Shell Do Not Disturb!)
            urgency = 2 if bypass_dnd else 1
            icon = str(ICONS_DIR / "iem-alert-tray-urgent.svg")
            actions = ["default", "Open", "view", "View Alert", "ack", "Stop Alarm"]
            if timeout_ms is None:
                timeout_ms = 0 if persistent_urgent else 20000
        elif tier == "high":
            urgency = 1
            icon = str(ICONS_DIR / "iem-alert-tray-advisory.svg")
            actions = ["default", "Open", "view", "View Alert"]
            if timeout_ms is None:
                timeout_ms = 12000
        else:
            urgency = 1
            icon = str(ICONS_DIR / "iem-alert-tray-normal.svg")
            actions = ["default", "Open", "view", "View Alert"]
            if timeout_ms is None:
                timeout_ms = 7500

        hints: dict[str, GLib.Variant] = {
            "urgency": GLib.Variant("y", urgency),
            "desktop-entry": GLib.Variant("s", "io.github.iemalerttray"),
            "category": GLib.Variant("s", "weather.alert" if tier != "urgent" else "im.received"),
            "suppress-sound": GLib.Variant("b", bool(suppress_server_sound)),
        }
        if tier == "urgent" and (persistent_urgent or is_emergency):
            hints["resident"] = GLib.Variant("b", True)

        try:
            res = self._bus.call_sync(
                "org.freedesktop.Notifications",
                "/org/freedesktop/Notifications",
                "org.freedesktop.Notifications",
                "Notify",
                GLib.Variant(
                    "(susssasa{sv}i)",
                    (
                        APP_NAME,
                        0,
                        icon,
                        summary,
                        body,
                        actions,
                        hints,
                        int(timeout_ms),
                    ),
                ),
                GLib.VariantType.new("(u)"),
                Gio.DBusCallFlags.NONE,
                3000,
                None,
            )
            nid = int(res.unpack()[0])
            if nid:
                self._notif_meta[nid] = alert_uid
                if len(self._notif_meta) > 150:
                    oldest = sorted(self._notif_meta.keys())[:50]
                    for k in oldest:
                        self._notif_meta.pop(k, None)
            return nid
        except Exception:
            return 0

    def close(self) -> None:
        if self._bus and self._signal_sub:
            try:
                self._bus.signal_unsubscribe(self._signal_sub)
            except Exception:
                pass
            self._signal_sub = 0
