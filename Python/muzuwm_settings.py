#!/usr/bin/env python3
# this for MUZU made in 2026-10-22 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

"""
MUZUwm GUI Settings Manager (GTK3, REAPER-style preferences layout)
Compatible with Fluid LDE setting-manager (--category <page>).
Manages Session, Keyboard, Workspaces, Window Manager Behavior, Window Rules,
Borders, Wallpaper, Shortcuts, and Backup/Restore.
"""

import argparse
import ctypes
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time

_XKB_TOKEN_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_,:+-]{0,127}$")
_HEX_COLOR_RE = re.compile(r"^#[0-9A-Fa-f]{6}$")
_ALLOWED_BACKUP_FILES = frozenset({
    "settings.conf",
    "shortcuts.conf",
    "rules.conf",
    "wallpaper.png",
})
_MAX_WALLPAPER_BYTES = 64 * 1024 * 1024
_MAX_BACKUP_MEMBER_BYTES = 64 * 1024 * 1024

CONFIG_DIR = os.path.expanduser("~/.config/muzuwm")
SETTINGS_FILE = os.path.join(CONFIG_DIR, "settings.conf")
SHORTCUTS_FILE = os.path.join(CONFIG_DIR, "shortcuts.conf")
RULES_FILE = os.path.join(CONFIG_DIR, "rules.conf")
WALLPAPER_FILE = os.path.join(CONFIG_DIR, "wallpaper.png")
BACKUP_DIR = os.path.join(CONFIG_DIR, "backups")

DEFAULT_SETTINGS = {
    "enable_compositor": "1",
    "enable_polkit": "1",
    "desktop_shell": "auto",
    "enable_xdg_autostart": "0",
    "keyboard_layouts": "us,th",
    "layout_switch_option": "none",
    "workspace_count": "4",
    "enable_alttab": "1",
    "enable_desktop_menu": "1",
    "new_window_behavior": "float",
    "focus_follows_mouse": "1",
    "min_window_width": "100",
    "min_window_height": "100",
    "border_width": "2",
    "focus_border_color": "#89b4fa",
    "unfocus_border_color": "#45475a",
}

DEFAULT_SHORTCUT_LINES = [
    "# MUZUwm Keyboard Shortcuts (~/.config/muzuwm/shortcuts.conf)",
    "# Format: MODS+KEY = ACTION",
    "# Modifiers: Super, Alt, Ctrl, Shift",
    "",
    "# --- Window Management ---",
    "Super+Left = tile_left",
    "Super+Right = tile_right",
    "Super+Up = maximize",
    "Super+Down = float",
    "Super+m = maximize",
    "Super+f = fullscreen",
    "Super+z = minimize",
    "Super+q = close_window",
    "Super+x = close_window",
    "",
    "# --- Window Switcher (Alt+Tab) ---",
    "Alt+Tab = alttab_next",
    "Alt+grave = alttab_same_app",
    "",
    "# --- Window Slots (1-10) ---",
    "Super+1 = slot_1",
    "Super+2 = slot_2",
    "Super+3 = slot_3",
    "Super+4 = slot_4",
    "Super+5 = slot_5",
    "Super+6 = slot_6",
    "Super+7 = slot_7",
    "Super+8 = slot_8",
    "Super+9 = slot_9",
    "Super+0 = slot_10",
    "",
    "# --- Workspaces ---",
    "Super+Ctrl+1 = workspace_1",
    "Super+Ctrl+2 = workspace_2",
    "Super+Ctrl+3 = workspace_3",
    "Super+Ctrl+4 = workspace_4",
    "Super+Shift+1 = move_workspace_1",
    "Super+Shift+2 = move_workspace_2",
    "Super+Shift+3 = move_workspace_3",
    "Super+Shift+4 = move_workspace_4",
    "Super+Page_Up = workspace_prev",
    "Super+Page_Down = workspace_next",
    "",
    "# --- Multi-Monitor ---",
    "Super+Alt+Left = monitor_focus_prev",
    "Super+Alt+Right = monitor_focus_next",
    "Super+Alt+Shift+Left = monitor_move_prev",
    "Super+Alt+Shift+Right = monitor_move_next",
    "",
    "# --- BSP Tiling Mode (Super+F1) ---",
    "Super+F1 = toggle_tiling_mode",
    "Ctrl+Left = tiling_snap_left",
    "Ctrl+Right = tiling_snap_right",
    "Super+Ctrl+Left = free_move_left",
    "Super+Ctrl+Right = free_move_right",
    "Super+Ctrl+Up = free_move_up",
    "Super+Ctrl+Down = free_move_down",
    "",
    "# --- Keyboard Language Layout ---",
    "Super+Space = layout_next",
    "",
    "# --- Apps, Launcher & Clipboard ---",
    "Super+Return = exec wezterm start --always-new-process || alacritty || xterm",
    "Super+b = exec x-www-browser || firefox || google-chrome",
    "Super+d = launcher",
    "# Super+v = exec copyq toggle",
    "",
    "# --- Session ---",
    "Super+Shift+e = logout",
]

DEFAULT_RULES_TEMPLATE = (
    "# match_type:match_value = key1=val1, key2=val2, ...\n"
    "# match_type: class | instance | title\n"
    "# keys: workspace (1..N), mode (float|tile), sticky (0|1),\n"
    "#       layer (normal|above|below), border (0|1), fullscreen (0|1),\n"
    "#       center (0|1), focus (0|1), size (WxH)\n"
)


class ConfigManager:
    @staticmethod
    def ensure_dirs():
        os.makedirs(CONFIG_DIR, mode=0o700, exist_ok=True)
        os.makedirs(BACKUP_DIR, mode=0o700, exist_ok=True)
        for d in (CONFIG_DIR, BACKUP_DIR):
            try:
                os.chmod(d, 0o700)
            except OSError:
                pass
        for path, default_body in (
            (SETTINGS_FILE, ""),
            (SHORTCUTS_FILE, "\n".join(DEFAULT_SHORTCUT_LINES) + "\n"),
            (RULES_FILE, DEFAULT_RULES_TEMPLATE),
        ):
            if not os.path.exists(path):
                try:
                    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
                    with os.fdopen(fd, "w", encoding="utf-8") as fh:
                        fh.write(default_body)
                except FileExistsError:
                    pass
                except OSError:
                    pass

    @staticmethod
    def _sanitize_single_line(val):
        return str(val).replace("\r", " ").replace("\n", " ").strip()

    @staticmethod
    def _atomic_write_text(filepath, content):
        ConfigManager.ensure_dirs()
        parent = os.path.dirname(os.path.abspath(filepath))
        os.makedirs(parent, mode=0o700, exist_ok=True)
        tmp_path = None
        try:
            fd, tmp_path = tempfile.mkstemp(prefix=".muzu_tmp_", dir=parent)
            os.fchmod(fd, 0o600)
            with os.fdopen(fd, "w", encoding="utf-8") as fh:
                fh.write(content)
            os.replace(tmp_path, filepath)
            tmp_path = None
        finally:
            if tmp_path and os.path.exists(tmp_path):
                try:
                    os.unlink(tmp_path)
                except OSError:
                    pass

    @staticmethod
    def load_settings(path=None):
        target = path or SETTINGS_FILE
        settings = dict(DEFAULT_SETTINGS)
        if not os.path.exists(target):
            return settings
        try:
            with open(target, "r", encoding="utf-8") as fh:
                for raw in fh:
                    line = raw.strip()
                    if not line or line.startswith("#") or "=" not in line:
                        continue
                    key, val = line.split("=", 1)
                    key = key.strip()
                    val = val.strip()
                    if key:
                        settings[key] = val
        except OSError:
            pass
        return settings

    @staticmethod
    def save_settings(updates, path=None):
        target = path or SETTINGS_FILE
        data = ConfigManager.load_settings(target)
        for key, val in updates.items():
            clean_key = ConfigManager._sanitize_single_line(key)
            clean_val = ConfigManager._sanitize_single_line(val)
            if clean_key:
                data[clean_key] = clean_val
        lines = [
            "# MUZUwm Settings (managed by muzuwm-settings)",
        ]
        for key, val in data.items():
            lines.append(f"{key} = {val}")
        ConfigManager._atomic_write_text(target, "\n".join(lines) + "\n")

    @staticmethod
    def validate_hex_color(value):
        s = ConfigManager._sanitize_single_line(value)
        if not _HEX_COLOR_RE.match(s):
            raise ValueError(f"Expected #RRGGBB color, got {s!r}")
        return s.lower()

    @staticmethod
    def validate_xkb_token(value, allow_empty=False):
        s = ConfigManager._sanitize_single_line(value)
        if not s:
            if allow_empty:
                return ""
            raise ValueError("XKB value cannot be empty")
        if not _XKB_TOKEN_RE.match(s):
            raise ValueError(f"Invalid XKB parameter: {s!r}")
        return s

    @staticmethod
    def read_text_file(path, default=""):
        if not os.path.exists(path):
            return default
        try:
            with open(path, "r", encoding="utf-8") as fh:
                return fh.read()
        except OSError:
            return default

    @staticmethod
    def write_text_file(path, content):
        ConfigManager._atomic_write_text(path, content)

    @staticmethod
    def set_wallpaper(src_path, dest_path=None):
        target = dest_path or WALLPAPER_FILE
        if not src_path or not os.path.isfile(src_path):
            raise FileNotFoundError(f"Wallpaper file not found: {src_path}")
        size = os.path.getsize(src_path)
        if size <= 0 or size > _MAX_WALLPAPER_BYTES:
            raise ValueError("Wallpaper file size is invalid or exceeds 64 MB")
        ConfigManager.ensure_dirs()
        parent = os.path.dirname(os.path.abspath(target))
        tmp_path = None
        try:
            fd, tmp_path = tempfile.mkstemp(prefix=".muzu_wp_", dir=parent)
            os.close(fd)
            shutil.copyfile(src_path, tmp_path)
            os.chmod(tmp_path, 0o600)
            os.replace(tmp_path, target)
            tmp_path = None
        finally:
            if tmp_path and os.path.exists(tmp_path):
                try:
                    os.unlink(tmp_path)
                except OSError:
                    pass
        ConfigManager.apply_wallpaper_now(target)

    @staticmethod
    def clear_wallpaper(target_path=None):
        target = target_path or WALLPAPER_FILE
        if os.path.exists(target):
            os.unlink(target)
        if shutil.which("xsetroot") and os.environ.get("DISPLAY"):
            subprocess.Popen(
                ["xsetroot", "-solid", "#1e1e2e"],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )

    @staticmethod
    def apply_wallpaper_now(path=None):
        target = path or WALLPAPER_FILE
        if not os.environ.get("DISPLAY") or not os.path.isfile(target):
            return False
        if shutil.which("feh"):
            subprocess.Popen(
                ["feh", "--bg-fill", target],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            return True
        if shutil.which("xwallpaper"):
            subprocess.Popen(
                ["xwallpaper", "--zoom", target],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            return True
        return False

    @staticmethod
    def create_backup(out_path=None):
        ConfigManager.ensure_dirs()
        if not out_path:
            stamp = time.strftime("%Y%m%d-%H%M%S")
            out_path = os.path.join(BACKUP_DIR, f"muzuwm-backup-{stamp}.tar.gz")
        with tarfile.open(out_path, "w:gz") as tf:
            for name in sorted(_ALLOWED_BACKUP_FILES):
                full = os.path.join(CONFIG_DIR, name)
                if os.path.isfile(full):
                    tf.add(full, arcname=name)
        os.chmod(out_path, 0o600)
        return out_path

    @staticmethod
    def restore_backup(archive_path):
        if not archive_path or not os.path.isfile(archive_path):
            raise FileNotFoundError(f"Backup archive not found: {archive_path}")
        ConfigManager.ensure_dirs()
        restored = []
        with tarfile.open(archive_path, "r:gz") as tf:
            for member in tf.getmembers():
                name = os.path.basename(member.name)
                if (
                    member.name != name
                    or name not in _ALLOWED_BACKUP_FILES
                    or not member.isfile()
                    or member.size > _MAX_BACKUP_MEMBER_BYTES
                ):
                    continue
                src = tf.extractfile(member)
                if src is None:
                    continue
                dest = os.path.join(CONFIG_DIR, name)
                fd, tmp_path = tempfile.mkstemp(prefix=".muzu_rst_", dir=CONFIG_DIR)
                try:
                    os.fchmod(fd, 0o600)
                    with os.fdopen(fd, "wb") as out_fh:
                        shutil.copyfileobj(src, out_fh)
                    os.replace(tmp_path, dest)
                    tmp_path = None
                    restored.append(name)
                finally:
                    if tmp_path and os.path.exists(tmp_path):
                        try:
                            os.unlink(tmp_path)
                        except OSError:
                            pass
        return restored

    @staticmethod
    def trigger_wm_reload():
        if not os.environ.get("DISPLAY"):
            return False
        try:
            x11 = ctypes.CDLL("libX11.so.6")
        except OSError:
            return False

        x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
        x11.XOpenDisplay.restype = ctypes.c_void_p
        x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
        x11.XDefaultRootWindow.restype = ctypes.c_ulong
        x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
        x11.XInternAtom.restype = ctypes.c_ulong
        x11.XChangeProperty.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong,
            ctypes.c_int, ctypes.c_int, ctypes.c_char_p, ctypes.c_int,
        ]
        x11.XFlush.argtypes = [ctypes.c_void_p]
        x11.XCloseDisplay.argtypes = [ctypes.c_void_p]

        dpy = x11.XOpenDisplay(None)
        if not dpy:
            return False
        try:
            root = x11.XDefaultRootWindow(dpy)
            atom_reload = x11.XInternAtom(dpy, b"_MUZU_RELOAD_SETTINGS", 0)
            atom_utf8 = x11.XInternAtom(dpy, b"UTF8_STRING", 0)
            payload = str(int(time.time() * 1000)).encode("ascii")
            x11.XChangeProperty(dpy, root, atom_reload, atom_utf8, 8, 0, payload, len(payload))
            x11.XFlush(dpy)
            return True
        finally:
            x11.XCloseDisplay(dpy)


# Lean collapsible category tree matching the REAPER-style preferences layout.
# Tuples: (page_id, label, search_keywords, parent_id_or_None)
TREE_NODES = [
    ("general_group", "General", "general session polkit shell autostart compositor keyboard workspace", None),
    ("session", "Session", "session compositor picom polkit fluid desktop shell xdg autostart dex", "general_group"),
    ("keyboard", "Keyboard", "keyboard layout xkb us th switch super space", "general_group"),
    ("workspaces", "Workspaces", "workspace count alttab desktop menu right click", "general_group"),
    ("wm_group", "Window Manager", "window manager behavior tiling rules keybindings shortcuts bsp float", None),
    ("wm_behavior", "Behavior", "new window behavior float tile focus follows mouse minimum size bsp super f1", "wm_group"),
    ("wm_rules", "Window Rules", "rules conf class instance title sticky above below border center", "wm_group"),
    ("shortcuts", "Keybindings", "shortcuts keybindings hotkeys free move tiling super ctrl alt shift monitor", "wm_group"),
    ("appearance_group", "Appearance", "appearance border color width wallpaper background theme gtk", None),
    ("borders", "Borders", "border width focus unfocus hex color", "appearance_group"),
    ("wallpaper", "Wallpaper", "wallpaper background image feh xwallpaper png jpg", "appearance_group"),
    ("backup", "Backup & Restore", "backup restore export import archive tar gz settings rules wallpaper", None),
]

CATEGORY_ALIASES = {
    "general": "session",
    "session": "session",
    "keyboard": "keyboard",
    "workspaces": "workspaces",
    "window manager": "wm_behavior",
    "window-manager": "wm_behavior",
    "wm": "wm_behavior",
    "behavior": "wm_behavior",
    "tiling": "shortcuts",
    "rules": "wm_rules",
    "window rules": "wm_rules",
    "appearance": "borders",
    "borders": "borders",
    "wallpaper": "wallpaper",
    "shortcuts": "shortcuts",
    "keybindings": "shortcuts",
    "backup": "backup",
}

DEFAULT_GROUP_PAGE = {
    "general_group": "session",
    "wm_group": "wm_behavior",
    "appearance_group": "borders",
}


def parse_shortcuts_rows(shortcuts_text):
    """Return (header_comments, rows) where rows is a list of (shortcut, action)."""
    comments = []
    rows = []
    for raw in shortcuts_text.splitlines():
        line = raw.strip()
        if not line:
            continue
        if line.startswith("#"):
            comments.append(raw.rstrip())
            continue
        if "=" not in line:
            comments.append(raw.rstrip())
            continue
        lhs, rhs = line.split("=", 1)
        key = lhs.strip()
        action = rhs.strip()
        if key and action:
            rows.append((key, action))
    return comments, rows


def serialize_shortcuts_rows(rows, comments=None):
    lines = list(comments or [])
    if lines:
        lines.append("")
    for key, action in rows:
        k = ConfigManager._sanitize_single_line(key)
        a = ConfigManager._sanitize_single_line(action)
        if k and a:
            lines.append(f"{k} = {a}")
    return "\n".join(lines) + "\n"


def resolve_initial_page(category_arg):
    if not category_arg:
        return "wm_behavior"
    key = category_arg.strip().lower()
    return CATEGORY_ALIASES.get(key, "wm_behavior")


def build_and_run_gui(initial_category=None):
    import gi
    gi.require_version("Gtk", "3.0")
    gi.require_version("GdkPixbuf", "2.0")
    from gi.repository import GdkPixbuf, Gtk

    class SettingsWindow(Gtk.Window):
        def __init__(self, start_page):
            super().__init__(title="MUZUwm Settings")
            self.set_default_size(780, 520)
            self.set_border_width(8)
            self.set_position(Gtk.WindowPosition.CENTER)

            ConfigManager.ensure_dirs()
            self.settings = ConfigManager.load_settings()
            self.dirty = False
            self.pending_wallpaper_src = None
            self.pending_wallpaper_clear = False
            self.widgets = {}
            self.iter_by_id = {}
            self.page_id_by_iter = {}

            root_vbox = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
            self.add(root_vbox)

            # Main split: collapsible category tree (left) + framed panel (right)
            paned = Gtk.Paned(orientation=Gtk.Orientation.HORIZONTAL)
            paned.set_position(210)
            root_vbox.pack_start(paned, True, True, 0)

            tree_scroll = Gtk.ScrolledWindow()
            tree_scroll.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
            tree_scroll.set_shadow_type(Gtk.ShadowType.IN)
            paned.pack1(tree_scroll, False, False)

            self.store = Gtk.TreeStore(str, str, str)  # id, label, keywords
            for node_id, label, keywords, parent_id in TREE_NODES:
                parent_iter = self.iter_by_id.get(parent_id) if parent_id else None
                it = self.store.append(parent_iter, [node_id, label, keywords])
                self.iter_by_id[node_id] = it

            self.tree = Gtk.TreeView(model=self.store)
            self.tree.set_headers_visible(False)
            self.tree.set_enable_search(False)
            renderer = Gtk.CellRendererText()
            col = Gtk.TreeViewColumn("Category", renderer, text=1)
            self.tree.append_column(col)
            self.tree.expand_all()
            self.tree_sel = self.tree.get_selection()
            self.tree_sel.set_mode(Gtk.SelectionMode.SINGLE)
            self.tree_sel.connect("changed", self._on_tree_selection_changed)
            tree_scroll.add(self.tree)

            self.stack = Gtk.Stack()
            self.stack.set_transition_type(Gtk.StackTransitionType.NONE)
            paned.pack2(self.stack, True, True)

            self._build_pages()

            # Bottom bar: Find (bottom-left) + OK / Cancel / Apply (bottom-right)
            bottom_hbox = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
            root_vbox.pack_start(bottom_hbox, False, False, 0)

            self.search_entry = Gtk.Entry()
            self.search_entry.set_placeholder_text("")
            self.search_entry.set_size_request(150, -1)
            self.search_entry.connect("activate", self._on_find_clicked)
            bottom_hbox.pack_start(self.search_entry, False, False, 0)

            find_btn = Gtk.Button(label="Find")
            find_btn.set_size_request(68, -1)
            find_btn.connect("clicked", self._on_find_clicked)
            bottom_hbox.pack_start(find_btn, False, False, 0)

            self.status_label = Gtk.Label(label="")
            self.status_label.set_halign(Gtk.Align.START)
            self.status_label.set_ellipsize(3)  # Pango.EllipsizeMode.END
            bottom_hbox.pack_start(self.status_label, True, True, 8)

            self.ok_btn = Gtk.Button(label="OK")
            self.ok_btn.set_size_request(76, -1)
            self.ok_btn.connect("clicked", self._on_ok_clicked)

            # Pack right-side buttons in exact visual order: OK | Cancel | Apply
            self.apply_btn = Gtk.Button(label="Apply")
            self.apply_btn.set_size_request(76, -1)
            self.apply_btn.set_sensitive(False)
            self.apply_btn.connect("clicked", self._on_apply_clicked)

            cancel_btn = Gtk.Button(label="Cancel")
            cancel_btn.set_size_request(76, -1)
            cancel_btn.connect("clicked", lambda _w: self.destroy())

            bottom_hbox.pack_end(self.apply_btn, False, False, 0)
            bottom_hbox.pack_end(cancel_btn, False, False, 0)
            bottom_hbox.pack_end(self.ok_btn, False, False, 0)

            self._select_page(start_page)
            self._set_dirty(False)

        def _make_page_frame(self, title):
            frame = Gtk.Frame(label=f" {title} ")
            frame.set_shadow_type(Gtk.ShadowType.ETCHED_IN)
            vbox = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)
            vbox.set_border_width(14)
            frame.add(vbox)
            return frame, vbox

        def _make_grid(self):
            grid = Gtk.Grid()
            grid.set_row_spacing(8)
            grid.set_column_spacing(12)
            return grid

        def _add_label(self, grid, row, text):
            lbl = Gtk.Label(label=text)
            lbl.set_halign(Gtk.Align.START)
            grid.attach(lbl, 0, row, 1, 1)
            return lbl

        def _mark_dirty(self, *_args):
            self._set_dirty(True)

        def _set_dirty(self, value):
            self.dirty = bool(value)
            if hasattr(self, "apply_btn"):
                self.apply_btn.set_sensitive(self.dirty)

        def _add_combo(self, grid, row, key, label, options):
            self._add_label(grid, row, label)
            combo = Gtk.ComboBoxText()
            for opt_id, opt_label in options:
                combo.append(opt_id, opt_label)
            cur = self.settings.get(key, options[0][0])
            if not combo.set_active_id(cur):
                combo.set_active(0)
            combo.connect("changed", self._mark_dirty)
            grid.attach(combo, 1, row, 1, 1)
            self.widgets[key] = ("combo", combo)
            return combo

        def _add_entry(self, grid, row, key, label, width_chars=24):
            self._add_label(grid, row, label)
            entry = Gtk.Entry()
            entry.set_text(self.settings.get(key, ""))
            entry.set_width_chars(width_chars)
            entry.connect("changed", self._mark_dirty)
            grid.attach(entry, 1, row, 1, 1)
            self.widgets[key] = ("entry", entry)
            return entry

        def _add_spin(self, grid, row, key, label, min_val, max_val, step=1):
            self._add_label(grid, row, label)
            adj = Gtk.Adjustment(value=int(self._safe_int(self.settings.get(key), min_val)),
                                 lower=min_val, upper=max_val, step_increment=step, page_increment=step * 4)
            spin = Gtk.SpinButton(adjustment=adj, climb_rate=1, digits=0)
            spin.set_numeric(True)
            spin.connect("value-changed", self._mark_dirty)
            grid.attach(spin, 1, row, 1, 1)
            self.widgets[key] = ("spin", spin)
            return spin

        def _add_check(self, box, key, label):
            chk = Gtk.CheckButton(label=label)
            chk.set_active(self.settings.get(key, "0") == "1")
            chk.connect("toggled", self._mark_dirty)
            box.pack_start(chk, False, False, 0)
            self.widgets[key] = ("check", chk)
            return chk

        @staticmethod
        def _safe_int(val, fallback):
            try:
                return int(val)
            except (TypeError, ValueError):
                return fallback

        def _build_pages(self):
            # 1. Session
            frame, vbox = self._make_page_frame("Session settings")
            grid = self._make_grid()
            self._add_combo(grid, 0, "desktop_shell", "Desktop shell:", [
                ("auto", "Auto (fluid-session / fluid-bar)"),
                ("fluid-session", "fluid-session"),
                ("fluid-bar", "fluid-bar"),
                ("none", "None (pure WM)"),
            ])
            vbox.pack_start(grid, False, False, 0)
            self._add_check(vbox, "enable_compositor", "Enable compositor (picom)")
            self._add_check(vbox, "enable_polkit", "Enable polkit authentication agent")
            self._add_check(vbox, "enable_xdg_autostart", "Enable XDG autostart (~/.config/autostart via dex)")
            note = Gtk.Label(
                label="Tip: File Chooser portals use xdg-desktop-portal-gtk via D-Bus activation.\n"
                      "Static GTK themes live in ~/.config/gtk-3.0/settings.ini and gtk-4.0/settings.ini."
            )
            note.set_halign(Gtk.Align.START)
            note.set_line_wrap(True)
            vbox.pack_end(note, False, False, 0)
            self.stack.add_named(frame, "session")

            # 2. Keyboard (XKB layouts only; layout switch shortcut lives in Keybindings)
            frame, vbox = self._make_page_frame("Keyboard settings")
            grid = self._make_grid()
            self._add_entry(grid, 0, "keyboard_layouts", "Keyboard layouts:", 20)
            vbox.pack_start(grid, False, False, 0)
            kb_note = Gtk.Label(
                label="Language/layout switch shortcut is managed in Window Manager → Keybindings\n"
                      "(via shortcuts.conf action: layout_next)."
            )
            kb_note.set_halign(Gtk.Align.START)
            kb_note.set_line_wrap(True)
            vbox.pack_start(kb_note, False, False, 4)
            self.stack.add_named(frame, "keyboard")

            # 3. Workspaces
            frame, vbox = self._make_page_frame("Workspace settings")
            grid = self._make_grid()
            self._add_spin(grid, 0, "workspace_count", "Workspace count:", 1, 10)
            vbox.pack_start(grid, False, False, 0)
            self._add_check(vbox, "enable_alttab", "Enable Alt+Tab window switcher")
            self._add_check(vbox, "enable_desktop_menu", "Enable right-click desktop menu")
            self.stack.add_named(frame, "workspaces")

            # 4. Window Manager Behavior
            frame, vbox = self._make_page_frame("Window Manager behavior")
            grid = self._make_grid()
            self._add_combo(grid, 0, "new_window_behavior", "New window behavior:", [
                ("float", "Float (BSP-guided, unlocked)"),
                ("tile", "Tile (BSP tree)"),
            ])
            self._add_spin(grid, 1, "min_window_width", "Default min width (px):", 32, 1024, 10)
            self._add_spin(grid, 2, "min_window_height", "Default min height (px):", 32, 1024, 10)
            vbox.pack_start(grid, False, False, 0)
            note = Gtk.Label(
                label="Super+Drag: live edge snap preview (left / right / maximize).\n"
                      "Super+Shift+Drag: fine snap preview (halves + 4 corner quarters).\n"
                      "Edit all shortcuts under Window Manager → Keybindings."
            )
            note.set_halign(Gtk.Align.START)
            note.set_line_wrap(True)
            vbox.pack_start(note, False, False, 4)
            spacer = Gtk.Box()
            vbox.pack_start(spacer, True, True, 0)
            self._add_check(vbox, "focus_follows_mouse", "Focus follows mouse pointer")
            self.stack.add_named(frame, "wm_behavior")

            # 5. Window Rules
            frame, vbox = self._make_page_frame("Window Rules (rules.conf)")
            lbl = Gtk.Label(label="Format: match_type:match_value = key1=val1, key2=val2")
            lbl.set_halign(Gtk.Align.START)
            vbox.pack_start(lbl, False, False, 0)
            scroll = Gtk.ScrolledWindow()
            scroll.set_shadow_type(Gtk.ShadowType.IN)
            self.rules_view = Gtk.TextView()
            self.rules_view.set_monospace(True)
            self.rules_buf = self.rules_view.get_buffer()
            self.rules_buf.set_text(ConfigManager.read_text_file(RULES_FILE, DEFAULT_RULES_TEMPLATE))
            self.rules_buf.connect("changed", self._mark_dirty)
            scroll.add(self.rules_view)
            vbox.pack_start(scroll, True, True, 0)
            self.stack.add_named(frame, "wm_rules")

            # 7. Borders
            frame, vbox = self._make_page_frame("Border settings")
            grid = self._make_grid()
            self._add_spin(grid, 0, "border_width", "Border width (px):", 0, 16)
            self._add_entry(grid, 1, "focus_border_color", "Focused border (#RRGGBB):", 12)
            self._add_entry(grid, 2, "unfocus_border_color", "Unfocused border (#RRGGBB):", 12)
            vbox.pack_start(grid, False, False, 0)
            self.stack.add_named(frame, "borders")

            # 8. Wallpaper
            frame, vbox = self._make_page_frame("Wallpaper settings")
            self.wp_preview = Gtk.Image()
            self.wp_preview.set_size_request(360, 210)
            preview_frame = Gtk.Frame()
            preview_frame.set_shadow_type(Gtk.ShadowType.IN)
            preview_frame.add(self.wp_preview)
            vbox.pack_start(preview_frame, True, True, 0)

            self.wp_path_label = Gtk.Label(label="")
            self.wp_path_label.set_halign(Gtk.Align.START)
            self.wp_path_label.set_ellipsize(3)
            vbox.pack_start(self.wp_path_label, False, False, 0)

            btn_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
            choose_btn = Gtk.Button(label="Choose Image...")
            choose_btn.connect("clicked", self._on_choose_wallpaper)
            clear_btn = Gtk.Button(label="Clear Wallpaper")
            clear_btn.connect("clicked", self._on_clear_wallpaper)
            btn_row.pack_start(choose_btn, False, False, 0)
            btn_row.pack_start(clear_btn, False, False, 0)
            vbox.pack_start(btn_row, False, False, 0)
            self._refresh_wallpaper_preview(WALLPAPER_FILE)
            self.stack.add_named(frame, "wallpaper")

            # 8. Keybindings (100% shortcuts.conf — zero hardcoded modifier dropdowns)
            frame, vbox = self._make_page_frame("Keybindings (shortcuts.conf)")
            cur_shortcuts = ConfigManager.read_text_file(
                SHORTCUTS_FILE, "\n".join(DEFAULT_SHORTCUT_LINES) + "\n"
            )
            self.shortcut_comments, initial_rows = parse_shortcuts_rows(cur_shortcuts)

            nb = Gtk.Notebook()
            self.shortcuts_nb = nb

            # Tab 1: Editable table for EVERY shortcut in shortcuts.conf
            tbl_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
            tbl_box.set_border_width(6)
            self.sc_store = Gtk.ListStore(str, str)
            for key_str, act_str in initial_rows:
                self.sc_store.append([key_str, act_str])

            self.sc_tree = Gtk.TreeView(model=self.sc_store)
            self.sc_tree.set_enable_search(True)
            self.sc_tree.set_search_column(1)
            self.sc_tree.append_column(Gtk.TreeViewColumn("Shortcut", Gtk.CellRendererText(), text=0))
            self.sc_tree.append_column(Gtk.TreeViewColumn("Action", Gtk.CellRendererText(), text=1))
            self.sc_tree.connect("row-activated", self._on_sc_row_activated)
            tbl_scroll = Gtk.ScrolledWindow()
            tbl_scroll.set_shadow_type(Gtk.ShadowType.IN)
            tbl_scroll.add(self.sc_tree)
            tbl_box.pack_start(tbl_scroll, True, True, 0)

            sc_btns = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
            add_btn = Gtk.Button(label="Add...")
            add_btn.connect("clicked", self._on_sc_add)
            edit_btn = Gtk.Button(label="Edit...")
            edit_btn.connect("clicked", self._on_sc_edit)
            del_btn = Gtk.Button(label="Remove")
            del_btn.connect("clicked", self._on_sc_remove)
            reset_btn = Gtk.Button(label="Load Full Defaults")
            reset_btn.connect("clicked", self._on_sc_reset_defaults)
            sc_btns.pack_start(add_btn, False, False, 0)
            sc_btns.pack_start(edit_btn, False, False, 0)
            sc_btns.pack_start(del_btn, False, False, 0)
            sc_btns.pack_end(reset_btn, False, False, 0)
            tbl_box.pack_start(sc_btns, False, False, 0)
            nb.append_page(tbl_box, Gtk.Label(label="Shortcuts"))

            # Tab 2: Direct raw shortcuts.conf editor
            raw_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
            raw_box.set_border_width(6)
            raw_scroll = Gtk.ScrolledWindow()
            raw_scroll.set_shadow_type(Gtk.ShadowType.IN)
            self.shortcuts_view = Gtk.TextView()
            self.shortcuts_view.set_monospace(True)
            self.shortcuts_buf = self.shortcuts_view.get_buffer()
            self.shortcuts_buf.set_text(cur_shortcuts)
            self.shortcuts_buf.connect("changed", self._on_raw_shortcuts_changed)
            raw_scroll.add(self.shortcuts_view)
            raw_box.pack_start(raw_scroll, True, True, 0)
            nb.append_page(raw_box, Gtk.Label(label="Raw shortcuts.conf"))

            self._syncing_shortcuts = False
            nb.connect("switch-page", self._on_sc_tab_switched)
            vbox.pack_start(nb, True, True, 0)
            self.stack.add_named(frame, "shortcuts")

            # 10. Backup & Restore
            frame, vbox = self._make_page_frame("Backup & Restore")
            info = Gtk.Label(
                label="Backups archive settings.conf, shortcuts.conf, rules.conf, and wallpaper.png\n"
                      f"into {BACKUP_DIR}"
            )
            info.set_halign(Gtk.Align.START)
            info.set_line_wrap(True)
            vbox.pack_start(info, False, False, 0)

            b_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
            exp_btn = Gtk.Button(label="Create Backup...")
            exp_btn.connect("clicked", self._on_create_backup)
            imp_btn = Gtk.Button(label="Restore Backup...")
            imp_btn.connect("clicked", self._on_restore_backup)
            b_row.pack_start(exp_btn, False, False, 0)
            b_row.pack_start(imp_btn, False, False, 0)
            vbox.pack_start(b_row, False, False, 0)
            self.stack.add_named(frame, "backup")

        def _refresh_wallpaper_preview(self, path):
            if path and os.path.isfile(path):
                try:
                    pix = GdkPixbuf.Pixbuf.new_from_file_at_scale(path, 380, 220, True)
                    self.wp_preview.set_from_pixbuf(pix)
                    self.wp_path_label.set_text(f"Active: {path}")
                    return
                except Exception:
                    pass
            self.wp_preview.clear()
            self.wp_path_label.set_text("No wallpaper image set (solid #1e1e2e)")

        def _on_choose_wallpaper(self, _btn):
            dlg = Gtk.FileChooserDialog(
                title="Select Wallpaper Image",
                parent=self,
                action=Gtk.FileChooserAction.OPEN,
            )
            dlg.add_buttons(
                Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL,
                Gtk.STOCK_OPEN, Gtk.ResponseType.OK,
            )
            flt = Gtk.FileFilter()
            flt.set_name("Images (PNG, JPG, WebP)")
            for pat in ("*.png", "*.jpg", "*.jpeg", "*.webp", "*.PNG", "*.JPG", "*.JPEG"):
                flt.add_pattern(pat)
            dlg.add_filter(flt)
            if dlg.run() == Gtk.ResponseType.OK:
                self.pending_wallpaper_src = dlg.get_filename()
                self.pending_wallpaper_clear = False
                self._refresh_wallpaper_preview(self.pending_wallpaper_src)
                self._set_dirty(True)
            dlg.destroy()

        def _on_clear_wallpaper(self, _btn):
            self.pending_wallpaper_src = None
            self.pending_wallpaper_clear = True
            self._refresh_wallpaper_preview(None)
            self._set_dirty(True)

        def _on_create_backup(self, _btn):
            try:
                out = ConfigManager.create_backup()
                self.status_label.set_text(f"Backup saved: {os.path.basename(out)}")
            except Exception as exc:
                self._show_error(str(exc))

        def _on_restore_backup(self, _btn):
            dlg = Gtk.FileChooserDialog(
                title="Select Backup Archive",
                parent=self,
                action=Gtk.FileChooserAction.OPEN,
            )
            dlg.add_buttons(
                Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL,
                Gtk.STOCK_OPEN, Gtk.ResponseType.OK,
            )
            dlg.set_current_folder(BACKUP_DIR)
            if dlg.run() == Gtk.ResponseType.OK:
                try:
                    restored = ConfigManager.restore_backup(dlg.get_filename())
                    self.status_label.set_text(f"Restored {len(restored)} file(s)")
                    self._reload_widgets_from_disk()
                except Exception as exc:
                    self._show_error(str(exc))
            dlg.destroy()

        def _reload_widgets_from_disk(self):
            self.settings = ConfigManager.load_settings()
            for key, (kind, widget) in self.widgets.items():
                val = self.settings.get(key, DEFAULT_SETTINGS.get(key, ""))
                if kind == "combo":
                    widget.set_active_id(val)
                elif kind == "entry":
                    widget.set_text(val)
                elif kind == "spin":
                    widget.set_value(self._safe_int(val, 0))
                elif kind == "check":
                    widget.set_active(val == "1")
            self.rules_buf.set_text(ConfigManager.read_text_file(RULES_FILE, DEFAULT_RULES_TEMPLATE))
            sc_text = ConfigManager.read_text_file(SHORTCUTS_FILE, "\n".join(DEFAULT_SHORTCUT_LINES) + "\n")
            self._load_shortcuts_into_ui(sc_text)
            self._refresh_wallpaper_preview(WALLPAPER_FILE)
            self.pending_wallpaper_src = None
            self.pending_wallpaper_clear = False
            self._set_dirty(False)

        def _load_shortcuts_into_ui(self, text):
            self._syncing_shortcuts = True
            try:
                self.shortcut_comments, rows = parse_shortcuts_rows(text)
                self.sc_store.clear()
                for key_str, act_str in rows:
                    self.sc_store.append([key_str, act_str])
                self.shortcuts_buf.set_text(text)
            finally:
                self._syncing_shortcuts = False

        def _sync_table_to_raw(self):
            rows = [(row[0], row[1]) for row in self.sc_store]
            text = serialize_shortcuts_rows(rows, self.shortcut_comments)
            self._syncing_shortcuts = True
            try:
                self.shortcuts_buf.set_text(text)
            finally:
                self._syncing_shortcuts = False

        def _on_raw_shortcuts_changed(self, _buf):
            if self._syncing_shortcuts:
                return
            self._set_dirty(True)

        def _on_sc_tab_switched(self, _nb, _page, page_num):
            if page_num == 0:
                sc_start, sc_end = self.shortcuts_buf.get_bounds()
                raw_text = self.shortcuts_buf.get_text(sc_start, sc_end, True)
                self.shortcut_comments, rows = parse_shortcuts_rows(raw_text)
                self._syncing_shortcuts = True
                try:
                    self.sc_store.clear()
                    for key_str, act_str in rows:
                        self.sc_store.append([key_str, act_str])
                finally:
                    self._syncing_shortcuts = False
            else:
                self._sync_table_to_raw()

        def _prompt_shortcut_dialog(self, title, key_val="", act_val=""):
            dlg = Gtk.Dialog(title=title, transient_for=self, flags=0)
            dlg.add_buttons(
                Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL,
                Gtk.STOCK_OK, Gtk.ResponseType.OK,
            )
            dlg.set_default_size(420, -1)
            area = dlg.get_content_area()
            area.set_border_width(12)
            area.set_spacing(8)
            grid = self._make_grid()
            self._add_label(grid, 0, "Shortcut:")
            key_entry = Gtk.Entry()
            key_entry.set_text(key_val)
            key_entry.set_width_chars(28)
            key_entry.set_placeholder_text("e.g. Super+Space, Super+Ctrl+Left, Super+v")
            grid.attach(key_entry, 1, 0, 1, 1)
            self._add_label(grid, 1, "Action:")
            act_entry = Gtk.Entry()
            act_entry.set_text(act_val)
            act_entry.set_width_chars(28)
            act_entry.set_placeholder_text("e.g. layout_next, free_move_left, exec copyq toggle")
            grid.attach(act_entry, 1, 1, 1, 1)
            area.add(grid)
            hint = Gtk.Label(
                label="Examples: layout_next, toggle_tiling_mode, free_move_left/right/up/down,\n"
                      "tiling_snap_left/right, alttab_next, alttab_same_app, slot_1..slot_10,\n"
                      "tile_left/right, maximize, minimize, close_window, monitor_focus_*/move_*,\n"
                      "workspace_*, move_workspace_*, exec <command> (apps / clipboard)"
            )
            hint.set_halign(Gtk.Align.START)
            hint.set_line_wrap(True)
            area.add(hint)
            dlg.show_all()
            result = None
            if dlg.run() == Gtk.ResponseType.OK:
                k = key_entry.get_text().strip()
                a = act_entry.get_text().strip()
                if k and a:
                    result = (k, a)
            dlg.destroy()
            return result

        def _on_sc_add(self, _btn):
            res = self._prompt_shortcut_dialog("Add Shortcut")
            if res:
                self.sc_store.append([res[0], res[1]])
                self._sync_table_to_raw()
                self._set_dirty(True)

        def _on_sc_edit(self, _btn):
            model, it = self.sc_tree.get_selection().get_selected()
            if not it:
                return
            res = self._prompt_shortcut_dialog("Edit Shortcut", model.get_value(it, 0), model.get_value(it, 1))
            if res:
                model.set_value(it, 0, res[0])
                model.set_value(it, 1, res[1])
                self._sync_table_to_raw()
                self._set_dirty(True)

        def _on_sc_row_activated(self, _tree, _path, _col):
            self._on_sc_edit(None)

        def _on_sc_remove(self, _btn):
            model, it = self.sc_tree.get_selection().get_selected()
            if not it:
                return
            model.remove(it)
            self._sync_table_to_raw()
            self._set_dirty(True)

        def _on_sc_reset_defaults(self, _btn):
            self._load_shortcuts_into_ui("\n".join(DEFAULT_SHORTCUT_LINES) + "\n")
            self._set_dirty(True)
            self.status_label.set_text("Loaded full default shortcuts (click Apply to save)")

        def _select_page(self, page_id):
            target = DEFAULT_GROUP_PAGE.get(page_id, page_id)
            it = self.iter_by_id.get(target)
            if it is not None:
                path = self.store.get_path(it)
                self.tree.expand_to_path(path)
                self.tree_sel.select_iter(it)
            if self.stack.get_child_by_name(target) is not None:
                self.stack.set_visible_child_name(target)

        def _on_tree_selection_changed(self, sel):
            model, it = sel.get_selected()
            if not it:
                return
            node_id = model.get_value(it, 0)
            target = DEFAULT_GROUP_PAGE.get(node_id, node_id)
            if self.stack.get_child_by_name(target) is not None:
                self.stack.set_visible_child_name(target)

        def _on_find_clicked(self, _widget):
            query = self.search_entry.get_text().strip().lower()
            if not query:
                return
            for node_id, label, keywords, _parent in TREE_NODES:
                if node_id in DEFAULT_GROUP_PAGE:
                    continue
                if query in label.lower() or query in keywords.lower():
                    self._select_page(node_id)
                    self.status_label.set_text(f"Found: {label}")
                    return
            self.status_label.set_text(f"No match for '{query}'")

        def _collect_settings(self):
            updates = {}
            for key, (kind, widget) in self.widgets.items():
                if kind == "combo":
                    updates[key] = widget.get_active_id() or ""
                elif kind == "entry":
                    updates[key] = widget.get_text().strip()
                elif kind == "spin":
                    updates[key] = str(int(widget.get_value()))
                elif kind == "check":
                    updates[key] = "1" if widget.get_active() else "0"

            updates["focus_border_color"] = ConfigManager.validate_hex_color(updates["focus_border_color"])
            updates["unfocus_border_color"] = ConfigManager.validate_hex_color(updates["unfocus_border_color"])
            updates["keyboard_layouts"] = ConfigManager.validate_xkb_token(updates["keyboard_layouts"])
            return updates

        def _apply_changes(self):
            try:
                updates = self._collect_settings()
                ConfigManager.save_settings(updates)
                rules_start, rules_end = self.rules_buf.get_bounds()
                ConfigManager.write_text_file(RULES_FILE, self.rules_buf.get_text(rules_start, rules_end, True))
                sc_start, sc_end = self.shortcuts_buf.get_bounds()
                ConfigManager.write_text_file(SHORTCUTS_FILE, self.shortcuts_buf.get_text(sc_start, sc_end, True))
                if self.pending_wallpaper_clear:
                    ConfigManager.clear_wallpaper()
                    self.pending_wallpaper_clear = False
                elif self.pending_wallpaper_src:
                    ConfigManager.set_wallpaper(self.pending_wallpaper_src)
                    self.pending_wallpaper_src = None
                    self._refresh_wallpaper_preview(WALLPAPER_FILE)
                reloaded = ConfigManager.trigger_wm_reload()
                self.settings = ConfigManager.load_settings()
                self._set_dirty(False)
                self.status_label.set_text("Applied" + (" & reloaded WM" if reloaded else ""))
                return True
            except Exception as exc:
                self._show_error(str(exc))
                return False

        def _on_apply_clicked(self, _btn):
            self._apply_changes()

        def _on_ok_clicked(self, _btn):
            if not self.dirty or self._apply_changes():
                self.destroy()

        def _show_error(self, message):
            dlg = Gtk.MessageDialog(
                transient_for=self,
                flags=0,
                message_type=Gtk.MessageType.ERROR,
                buttons=Gtk.ButtonsType.OK,
                text="Invalid Setting",
            )
            dlg.format_secondary_text(message)
            dlg.run()
            dlg.destroy()

    win = SettingsWindow(resolve_initial_page(initial_category))
    win.connect("destroy", Gtk.main_quit)
    win.show_all()
    Gtk.main()


def main(argv=None):
    parser = argparse.ArgumentParser(description="MUZUwm GUI Settings Manager")
    parser.add_argument("--category", default=None,
                        help="Open directly on a category (e.g. 'Window Manager', 'wallpaper', 'session')")
    parser.add_argument("--list-categories", action="store_true",
                        help="Print supported category IDs (for Fluid LDE setting-manager integration)")
    args = parser.parse_args(argv)

    if args.list_categories:
        for node_id, label, _kw, _parent in TREE_NODES:
            if node_id not in DEFAULT_GROUP_PAGE:
                print(f"{node_id}\t{label}")
        return 0

    if not os.environ.get("DISPLAY"):
        sys.stderr.write("muzuwm-settings: DISPLAY is not set (GTK3 GUI requires an X11 display).\n")
        return 1

    build_and_run_gui(initial_category=args.category)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
