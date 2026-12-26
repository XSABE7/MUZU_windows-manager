#!/usr/bin/env python3
# this for MUZU made in 2026-10-22 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

"""
MUZUwm GUI Settings Manager (GTK3, REAPER-style preferences layout)
Compatible with Fluid LDE setting-manager (--category <page>).
Manages Session, Keyboard, Workspaces, Window Manager Behavior, Window Rules,
Theme, Borders (beb4u), Wallpaper, Shortcuts, and Backup/Restore.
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
    "b4u.conf",
    "wallpaper.png",
})
_MAX_WALLPAPER_BYTES = 64 * 1024 * 1024
_MAX_BACKUP_MEMBER_BYTES = 64 * 1024 * 1024
_MAX_BACKUP_TOTAL_BYTES = 128 * 1024 * 1024

CONFIG_DIR = os.path.expanduser("~/.config/muzuwm")
SETTINGS_FILE = os.path.join(CONFIG_DIR, "settings.conf")
SHORTCUTS_FILE = os.path.join(CONFIG_DIR, "shortcuts.conf")
RULES_FILE = os.path.join(CONFIG_DIR, "rules.conf")
B4U_FILE = os.path.join(CONFIG_DIR, "b4u.conf")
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
    "theme_mode": "light",
    "theme_backend": "gtk3",
}

DEFAULT_B4U = {
    "enabled_border": "0",
    "width": "1",
    "focus_color": "#4a4a4a",
    "unfocus_color": "#b8b8b8",
    "windowdeco": "0",
}

_GEN_CONFIG_TARGET_FILES = {
    "settings": "settings.conf",
    "shortcuts": "shortcuts.conf",
    "rules": "rules.conf",
    "b4u": "b4u.conf",
}


class ConfigManager:
    @staticmethod
    def _find_muzuwm_binary():
        repo_bin = os.path.join(
            os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
            "muzuwm",
        )
        for cand in (repo_bin, os.path.abspath("muzuwm")):
            if os.path.isfile(cand) and os.access(cand, os.X_OK):
                return cand
        return shutil.which("muzuwm")

    @staticmethod
    def _fallback_config_text(target):
        repo_cfg_dir = os.path.join(
            os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
            "config",
        )
        mapping = {
            "settings": "muzuwm.conf",
            "shortcuts": "shortcuts.conf",
            "b4u": "b4u.conf",
        }
        fname = mapping.get(target)
        if fname:
            src = os.path.join(repo_cfg_dir, fname)
            if os.path.isfile(src):
                with open(src, "r", encoding="utf-8") as fh:
                    return fh.read()
        if target == "settings":
            return "\n".join(f"{k} = {v}" for k, v in DEFAULT_SETTINGS.items()) + "\n"
        if target == "b4u":
            return "\n".join(f"{k} = {v}" for k, v in DEFAULT_B4U.items()) + "\n"
        if target == "rules":
            return "# MUZUwm Window Rules:  match_type:match_value = key1=val1, key2=val2, ...\n"
        return ""

    @staticmethod
    def run_gen_config(target="all", force=False, out_dir=None):
        if target != "all" and target not in _GEN_CONFIG_TARGET_FILES:
            raise ValueError(f"Invalid config target: {target!r}")
        dest_dir = out_dir or CONFIG_DIR
        os.makedirs(dest_dir, mode=0o700, exist_ok=True)
        binary = ConfigManager._find_muzuwm_binary()
        if binary:
            cmd = [binary, "--gen-config", target, "--out-dir", dest_dir]
            if force:
                cmd.append("--force")
            res = subprocess.run(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                check=False,
            )
            return res.returncode == 0

        # Fallback only if muzuwm binary is absent (e.g. isolated unit tests).
        targets = list(_GEN_CONFIG_TARGET_FILES.keys()) if target == "all" else [target]
        for t in targets:
            dest = os.path.join(dest_dir, _GEN_CONFIG_TARGET_FILES[t])
            if not force and os.path.exists(dest):
                continue
            ConfigManager._atomic_write_raw(dest, ConfigManager._fallback_config_text(t))
        return True

    @staticmethod
    def get_default_config_text(target):
        if target not in _GEN_CONFIG_TARGET_FILES:
            raise ValueError(f"Invalid single config target: {target!r}")
        with tempfile.TemporaryDirectory() as tmp:
            if ConfigManager.run_gen_config(target, force=True, out_dir=tmp):
                path = os.path.join(tmp, _GEN_CONFIG_TARGET_FILES[target])
                if os.path.isfile(path):
                    return ConfigManager.read_text_file(path, "")
        return ConfigManager._fallback_config_text(target)

    @staticmethod
    def ensure_dirs():
        os.makedirs(CONFIG_DIR, mode=0o700, exist_ok=True)
        os.makedirs(BACKUP_DIR, mode=0o700, exist_ok=True)
        for d in (CONFIG_DIR, BACKUP_DIR):
            try:
                os.chmod(d, 0o700)
            except OSError:
                pass
        missing = [
            (target, path)
            for target, path in (
                ("settings", SETTINGS_FILE),
                ("shortcuts", SHORTCUTS_FILE),
                ("rules", RULES_FILE),
                ("b4u", B4U_FILE),
            )
            if not os.path.exists(path)
        ]
        if not missing:
            return
        try:
            ConfigManager.run_gen_config("all", force=False, out_dir=CONFIG_DIR)
        except OSError:
            pass
        for target, path in missing:
            if not os.path.exists(path):
                try:
                    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
                    with os.fdopen(fd, "w", encoding="utf-8") as fh:
                        fh.write(ConfigManager.get_default_config_text(target))
                except (FileExistsError, OSError):
                    pass

    @staticmethod
    def _sanitize_single_line(val):
        return str(val).replace("\r", " ").replace("\n", " ").strip()

    @staticmethod
    def _atomic_write_raw(filepath, content):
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
    def _atomic_write_text(filepath, content, create_defaults=True):
        if create_defaults:
            ConfigManager.ensure_dirs()
        ConfigManager._atomic_write_raw(filepath, content)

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
    def _strip_b4u_inline_comment(val):
        """Strip trailing `# ...` comments while preserving a leading `#RRGGBB` value."""
        s = val.strip()
        if not s:
            return s
        if s[0] in ('"', "'"):
            quote = s[0]
            end = s.find(quote, 1)
            if end != -1:
                return s[1:end].strip()
        hash_idx = s.find("#", 1)
        if hash_idx != -1:
            s = s[:hash_idx]
        return s.strip()

    @staticmethod
    def load_b4u(path=None):
        target = path or B4U_FILE
        b4u = dict(DEFAULT_B4U)
        if not os.path.exists(target):
            return b4u
        try:
            with open(target, "r", encoding="utf-8") as fh:
                for raw in fh:
                    line = raw.strip()
                    if not line or line.startswith("#") or line.startswith(";") or "=" not in line:
                        continue
                    key, val = line.split("=", 1)
                    key = key.strip().lower()
                    val = ConfigManager._strip_b4u_inline_comment(val)
                    if key and val:
                        b4u[key] = val
        except OSError:
            pass
        return b4u

    @staticmethod
    def save_b4u(updates, path=None):
        target = path or B4U_FILE
        data = ConfigManager.load_b4u(target)
        for key, val in updates.items():
            clean_key = ConfigManager._sanitize_single_line(key).lower()
            clean_val = ConfigManager._sanitize_single_line(val)
            if not clean_key:
                continue
            if clean_key in ("focus_color", "unfocus_color"):
                clean_val = ConfigManager.validate_hex_color(clean_val)
            data[clean_key] = clean_val
        lines = [
            "# MUZUwm Border & Decoration Theme Configuration (~/.config/muzuwm/b4u.conf)",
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
            os.fchmod(fd, 0o600)
            copied = 0
            with open(src_path, "rb") as src_fh, os.fdopen(fd, "wb") as dst_fh:
                while True:
                    chunk = src_fh.read(65536)
                    if not chunk:
                        break
                    copied += len(chunk)
                    if copied > _MAX_WALLPAPER_BYTES:
                        raise ValueError("Wallpaper file size exceeds 64 MB")
                    dst_fh.write(chunk)
            if copied <= 0:
                raise ValueError("Wallpaper file is empty")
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
    def get_wallpaper_fallback_color(settings=None):
        cfg = settings if settings is not None else ConfigManager.load_settings()
        return "#222222" if cfg.get("theme_mode") == "dark" else "#f5f5f5"

    @staticmethod
    def clear_wallpaper(target_path=None, settings=None):
        target = target_path or WALLPAPER_FILE
        if os.path.exists(target):
            os.unlink(target)
        fallback = ConfigManager.get_wallpaper_fallback_color(settings)
        if shutil.which("xsetroot") and os.environ.get("DISPLAY"):
            subprocess.Popen(
                ["xsetroot", "-solid", fallback],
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
        parent = os.path.dirname(os.path.abspath(out_path))
        os.makedirs(parent, mode=0o700, exist_ok=True)
        tmp_path = None
        try:
            fd, tmp_path = tempfile.mkstemp(prefix=".muzu_bak_", dir=parent)
            os.fchmod(fd, 0o600)
            with os.fdopen(fd, "wb") as fh:
                with tarfile.open(fileobj=fh, mode="w:gz") as tf:
                    for name in sorted(_ALLOWED_BACKUP_FILES):
                        full = os.path.join(CONFIG_DIR, name)
                        if os.path.isfile(full) and not os.path.islink(full):
                            tf.add(full, arcname=name)
            os.replace(tmp_path, out_path)
            tmp_path = None
        finally:
            if tmp_path and os.path.exists(tmp_path):
                try:
                    os.unlink(tmp_path)
                except OSError:
                    pass
        return out_path

    @staticmethod
    def inspect_backup_commands(archive_path):
        """Return executable entries (shortcuts exec / custom desktop_shell) found in a backup."""
        if not archive_path or not os.path.isfile(archive_path):
            return []
        findings = []
        with tarfile.open(archive_path, "r:gz") as tf:
            for member in tf.getmembers():
                name = os.path.basename(member.name)
                if (
                    member.name != name
                    or name not in ("shortcuts.conf", "settings.conf")
                    or not member.isreg()
                    or member.size < 0
                    or member.size > 1024 * 1024
                ):
                    continue
                src = tf.extractfile(member)
                if src is None:
                    continue
                raw = src.read(1024 * 1024).decode("utf-8", errors="replace")
                for line in raw.splitlines():
                    stripped = line.strip()
                    if not stripped or stripped.startswith("#") or "=" not in stripped:
                        continue
                    k, v = [p.strip() for p in stripped.split("=", 1)]
                    if name == "shortcuts.conf" and v.lower().startswith("exec "):
                        findings.append(f"shortcuts.conf: {k} = {v}")
                    elif name == "settings.conf" and k == "desktop_shell" and v not in ("auto", "none", "fluid-session", "fluid-bar", ""):
                        findings.append(f"settings.conf: desktop_shell = {v}")
        return findings

    @staticmethod
    def restore_backup(archive_path):
        if not archive_path or not os.path.isfile(archive_path):
            raise FileNotFoundError(f"Backup archive not found: {archive_path}")
        ConfigManager.ensure_dirs()
        restored = []
        total_written = 0
        with tarfile.open(archive_path, "r:gz") as tf:
            for member in tf.getmembers():
                name = os.path.basename(member.name)
                if (
                    member.name != name
                    or name not in _ALLOWED_BACKUP_FILES
                    or not member.isreg()
                    or member.issym()
                    or member.islnk()
                    or member.size < 0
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
                    written = 0
                    with os.fdopen(fd, "wb") as out_fh:
                        while True:
                            chunk = src.read(65536)
                            if not chunk:
                                break
                            written += len(chunk)
                            total_written += len(chunk)
                            if written > _MAX_BACKUP_MEMBER_BYTES or total_written > _MAX_BACKUP_TOTAL_BYTES:
                                raise ValueError(f"Backup archive exceeded maximum allowed size while extracting {name}")
                            out_fh.write(chunk)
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
    ("wm_behavior", "Behavior", "new window behavior float tile focus follows mouse minimum size bsp", "wm_group"),
    ("wm_rules", "Window Rules", "rules conf class instance title sticky above below border center", "wm_group"),
    ("shortcuts", "Keybindings", "shortcuts keybindings hotkeys bsp mleft mright focus swap rotate flip balance equalize super ctrl alt shift monitor", "wm_group"),
    ("appearance_group", "Appearance", "appearance theme light dark auto backend cairo gtk3 border beb4u color width wallpaper background", None),
    ("theme", "Theme", "theme mode light dark auto backend cairo gtk3 appearance", "appearance_group"),
    ("borders", "Borders (beb4u)", "border beb4u b4u width focus unfocus hex color windowdeco decoration mac windows", "appearance_group"),
    ("wallpaper", "Wallpaper", "wallpaper background image feh xwallpaper png jpg", "appearance_group"),
    ("backup", "Backup & Restore", "backup restore export import archive tar gz settings rules b4u wallpaper reset", None),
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
    "appearance": "theme",
    "theme": "theme",
    "borders": "borders",
    "b4u": "borders",
    "beb4u": "borders",
    "wallpaper": "wallpaper",
    "shortcuts": "shortcuts",
    "keybindings": "shortcuts",
    "backup": "backup",
}

DEFAULT_GROUP_PAGE = {
    "general_group": "session",
    "wm_group": "wm_behavior",
    "appearance_group": "theme",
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
            self.b4u = ConfigManager.load_b4u()
            self.dirty = False
            self.pending_wallpaper_src = None
            self.pending_wallpaper_clear = False
            self.widgets = {}
            self.b4u_widgets = {}
            self.iter_by_id = {}
            self.page_id_by_iter = {}
            self._apply_gtk_theme_mode(self.settings.get("theme_mode", "light"))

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

        def _apply_gtk_theme_mode(self, mode):
            gtk_settings = Gtk.Settings.get_default()
            if gtk_settings is None:
                return
            if mode == "auto" and hasattr(gtk_settings, "reset_property"):
                gtk_settings.reset_property("gtk-application-prefer-dark-theme")
            else:
                gtk_settings.set_property("gtk-application-prefer-dark-theme", mode == "dark")

        def _on_theme_mode_changed(self, combo):
            self._mark_dirty()
            mode = combo.get_active_id() or "light"
            self._apply_gtk_theme_mode(mode)
            if not self.pending_wallpaper_src and not os.path.isfile(WALLPAPER_FILE):
                self._refresh_wallpaper_preview(None, theme_mode=mode)

        def _add_combo(self, grid, row, key, label, options, store=None, data=None):
            target_store = self.widgets if store is None else store
            target_data = self.settings if data is None else data
            self._add_label(grid, row, label)
            combo = Gtk.ComboBoxText()
            for opt_id, opt_label in options:
                combo.append(opt_id, opt_label)
            cur = target_data.get(key, options[0][0])
            if not combo.set_active_id(cur):
                combo.set_active(0)
            combo.connect("changed", self._mark_dirty)
            grid.attach(combo, 1, row, 1, 1)
            target_store[key] = ("combo", combo)
            return combo

        def _add_entry(self, grid, row, key, label, width_chars=24, store=None, data=None):
            target_store = self.widgets if store is None else store
            target_data = self.settings if data is None else data
            self._add_label(grid, row, label)
            entry = Gtk.Entry()
            entry.set_text(target_data.get(key, ""))
            entry.set_width_chars(width_chars)
            entry.connect("changed", self._mark_dirty)
            grid.attach(entry, 1, row, 1, 1)
            target_store[key] = ("entry", entry)
            return entry

        def _add_spin(self, grid, row, key, label, min_val, max_val, step=1, store=None, data=None):
            target_store = self.widgets if store is None else store
            target_data = self.settings if data is None else data
            self._add_label(grid, row, label)
            adj = Gtk.Adjustment(value=int(self._safe_int(target_data.get(key), min_val)),
                                 lower=min_val, upper=max_val, step_increment=step, page_increment=step * 4)
            spin = Gtk.SpinButton(adjustment=adj, climb_rate=1, digits=0)
            spin.set_numeric(True)
            spin.connect("value-changed", self._mark_dirty)
            grid.attach(spin, 1, row, 1, 1)
            target_store[key] = ("spin", spin)
            return spin

        def _add_check(self, box, key, label, store=None, data=None):
            target_store = self.widgets if store is None else store
            target_data = self.settings if data is None else data
            chk = Gtk.CheckButton(label=label)
            chk.set_active(target_data.get(key, "0") == "1")
            chk.connect("toggled", self._mark_dirty)
            box.pack_start(chk, False, False, 0)
            target_store[key] = ("check", chk)
            return chk

        def _add_reset_footer(self, vbox, target, label="Reset to Defaults"):
            row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
            btn = Gtk.Button(label=label)
            btn.connect("clicked", lambda _w: self._on_reset_target(target))
            row.pack_end(btn, False, False, 0)
            vbox.pack_end(row, False, False, 0)
            return btn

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
            vbox.pack_start(note, False, False, 4)
            self._add_reset_footer(vbox, "settings")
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
            self._add_reset_footer(vbox, "settings")
            self.stack.add_named(frame, "keyboard")

            # 3. Workspaces
            frame, vbox = self._make_page_frame("Workspace settings")
            grid = self._make_grid()
            self._add_spin(grid, 0, "workspace_count", "Workspace count:", 1, 10)
            vbox.pack_start(grid, False, False, 0)
            self._add_check(vbox, "enable_alttab", "Enable Alt+Tab window switcher")
            self._add_check(vbox, "enable_desktop_menu", "Enable right-click desktop menu")
            self._add_reset_footer(vbox, "settings")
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
                label="Super+MLEFT drag: move & live edge snap preview (halves, quarters, maximize).\n"
                      "Super+MRIGHT drag: resize window.\n"
                      "Edit all shortcuts under Window Manager → Keybindings."
            )
            note.set_halign(Gtk.Align.START)
            note.set_line_wrap(True)
            vbox.pack_start(note, False, False, 4)
            self._add_check(vbox, "focus_follows_mouse", "Focus follows mouse pointer")
            self._add_reset_footer(vbox, "settings")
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
            self.rules_buf.set_text(
                ConfigManager.read_text_file(RULES_FILE, "")
                or ConfigManager.get_default_config_text("rules")
            )
            self.rules_buf.connect("changed", self._mark_dirty)
            scroll.add(self.rules_view)
            vbox.pack_start(scroll, True, True, 0)
            self._add_reset_footer(vbox, "rules")
            self.stack.add_named(frame, "wm_rules")

            # 6. Theme (Appearance -> Theme)
            frame, vbox = self._make_page_frame("Theme settings")
            grid = self._make_grid()
            mode_combo = self._add_combo(grid, 0, "theme_mode", "Theme mode:", [
                ("light", "Light"),
                ("dark", "Dark"),
                ("auto", "Auto"),
            ])
            mode_combo.connect("changed", self._on_theme_mode_changed)
            self._add_combo(grid, 1, "theme_backend", "Theme backend:", [
                ("auto", "Auto"),
                ("cairo", "Cairo"),
                ("gtk3", "GTK3"),
            ])
            vbox.pack_start(grid, False, False, 0)
            theme_note = Gtk.Label(
                label="Theme mode adjusts GTK preference immediately and updates WM panels/menus on Apply."
            )
            theme_note.set_halign(Gtk.Align.START)
            theme_note.set_line_wrap(True)
            vbox.pack_start(theme_note, False, False, 4)
            self._add_reset_footer(vbox, "settings")
            self.stack.add_named(frame, "theme")

            # 7. Borders (beb4u -> b4u.conf)
            frame, vbox = self._make_page_frame("Borders (beb4u / b4u.conf)")
            self._add_check(
                vbox, "enabled_border", "Enable window borders",
                store=self.b4u_widgets, data=self.b4u,
            )
            grid = self._make_grid()
            self._add_spin(
                grid, 0, "width", "Border width (px):", 0, 16,
                store=self.b4u_widgets, data=self.b4u,
            )
            self._add_entry(
                grid, 1, "focus_color", "Focused border (#RRGGBB):", 12,
                store=self.b4u_widgets, data=self.b4u,
            )
            self._add_entry(
                grid, 2, "unfocus_color", "Unfocused border (#RRGGBB):", 12,
                store=self.b4u_widgets, data=self.b4u,
            )
            self._add_combo(
                grid, 3, "windowdeco", "Window decorations:",
                [
                    ("0", "None"),
                    ("1", "Windows (Right)"),
                    ("2", "macOS (Left)"),
                ],
                store=self.b4u_widgets, data=self.b4u,
            )
            vbox.pack_start(grid, False, False, 0)
            self._add_reset_footer(vbox, "b4u")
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

            # 9. Keybindings (100% shortcuts.conf — zero hardcoded modifier dropdowns)
            frame, vbox = self._make_page_frame("Keybindings (shortcuts.conf)")
            cur_shortcuts = ConfigManager.read_text_file(SHORTCUTS_FILE, "")
            if not cur_shortcuts:
                cur_shortcuts = ConfigManager.get_default_config_text("shortcuts")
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
            reset_btn = Gtk.Button(label="Reset to Defaults")
            reset_btn.connect("clicked", lambda _w: self._on_reset_target("shortcuts"))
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
                label="Backups archive settings.conf, shortcuts.conf, rules.conf, b4u.conf, and wallpaper.png\n"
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
            reset_all_btn = Gtk.Button(label="Reset All Configs")
            reset_all_btn.connect("clicked", lambda _w: self._on_reset_target("all"))
            b_row.pack_start(exp_btn, False, False, 0)
            b_row.pack_start(imp_btn, False, False, 0)
            b_row.pack_end(reset_all_btn, False, False, 0)
            vbox.pack_start(b_row, False, False, 0)
            self.stack.add_named(frame, "backup")

        def _refresh_wallpaper_preview(self, path, theme_mode=None):
            if path and os.path.isfile(path):
                try:
                    pix = GdkPixbuf.Pixbuf.new_from_file_at_scale(path, 380, 220, True)
                    self.wp_preview.set_from_pixbuf(pix)
                    self.wp_path_label.set_text(f"Active: {path}")
                    return
                except Exception:
                    pass
            self.wp_preview.clear()
            mode_cfg = {"theme_mode": theme_mode} if theme_mode is not None else self.settings
            fallback = ConfigManager.get_wallpaper_fallback_color(mode_cfg)
            self.wp_path_label.set_text(f"No wallpaper image set (solid {fallback})")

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
                archive_file = dlg.get_filename()
                try:
                    exec_cmds = ConfigManager.inspect_backup_commands(archive_file)
                    proceed = True
                    if exec_cmds:
                        preview = "\n".join(exec_cmds[:10])
                        if len(exec_cmds) > 10:
                            preview += f"\n... and {len(exec_cmds) - 10} more"
                        warn = Gtk.MessageDialog(
                            transient_for=self,
                            flags=0,
                            message_type=Gtk.MessageType.WARNING,
                            buttons=Gtk.ButtonsType.OK_CANCEL,
                            text="Backup Contains Executable Commands",
                        )
                        warn.format_secondary_text(
                            "This backup configures shell/session commands that will run on keypress or login:\n\n"
                            f"{preview}\n\nRestore this backup?"
                        )
                        proceed = (warn.run() == Gtk.ResponseType.OK)
                        warn.destroy()
                    if proceed:
                        restored = ConfigManager.restore_backup(archive_file)
                        self.status_label.set_text(f"Restored {len(restored)} file(s)")
                        self._reload_widgets_from_disk()
                except Exception as exc:
                    self._show_error(str(exc))
            dlg.destroy()

        def _apply_dict_to_widgets(self, widget_map, data, defaults):
            for key, (kind, widget) in widget_map.items():
                val = data.get(key, defaults.get(key, ""))
                if kind == "combo":
                    widget.set_active_id(val)
                elif kind == "entry":
                    widget.set_text(val)
                elif kind == "spin":
                    widget.set_value(self._safe_int(val, 0))
                elif kind == "check":
                    widget.set_active(val == "1")

        def _reload_settings_widgets(self):
            self.settings = ConfigManager.load_settings()
            self._apply_dict_to_widgets(self.widgets, self.settings, DEFAULT_SETTINGS)
            self._apply_gtk_theme_mode(self.settings.get("theme_mode", "light"))
            if not self.pending_wallpaper_src:
                self._refresh_wallpaper_preview(None if self.pending_wallpaper_clear else WALLPAPER_FILE)

        def _reload_b4u_widgets(self):
            self.b4u = ConfigManager.load_b4u()
            self._apply_dict_to_widgets(self.b4u_widgets, self.b4u, DEFAULT_B4U)

        def _reload_rules_widget(self):
            text = ConfigManager.read_text_file(RULES_FILE, "")
            if not text:
                text = ConfigManager.get_default_config_text("rules")
            self.rules_buf.set_text(text)

        def _reload_shortcuts_widget(self):
            sc_text = ConfigManager.read_text_file(SHORTCUTS_FILE, "")
            if not sc_text:
                sc_text = ConfigManager.get_default_config_text("shortcuts")
            self._load_shortcuts_into_ui(sc_text)

        def _reload_widgets_from_disk(self):
            self._reload_settings_widgets()
            self._reload_b4u_widgets()
            self._reload_rules_widget()
            self._reload_shortcuts_widget()
            self._refresh_wallpaper_preview(WALLPAPER_FILE)
            self.pending_wallpaper_src = None
            self.pending_wallpaper_clear = False
            self._set_dirty(False)

        def _on_reset_target(self, target):
            try:
                if not ConfigManager.run_gen_config(target, force=True):
                    raise RuntimeError(f"muzuwm --gen-config {target} failed")
                was_dirty = self.dirty
                if target == "all":
                    self._reload_widgets_from_disk()
                elif target == "settings":
                    self._reload_settings_widgets()
                    self._set_dirty(was_dirty)
                elif target == "b4u":
                    self._reload_b4u_widgets()
                    self._set_dirty(was_dirty)
                elif target == "rules":
                    self._reload_rules_widget()
                    self._set_dirty(was_dirty)
                elif target == "shortcuts":
                    self._reload_shortcuts_widget()
                    self._set_dirty(was_dirty)
                reloaded = ConfigManager.trigger_wm_reload()
                label = "all configs" if target == "all" else _GEN_CONFIG_TARGET_FILES[target]
                self.status_label.set_text(
                    f"Reset {label} to defaults" + (" & reloaded WM" if reloaded else "")
                )
            except Exception as exc:
                self._show_error(str(exc))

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
            key_entry.set_placeholder_text("e.g. Super+Space, Super+MLEFT, Super+h, Super+v")
            grid.attach(key_entry, 1, 0, 1, 1)
            self._add_label(grid, 1, "Action:")
            act_entry = Gtk.Entry()
            act_entry.set_text(act_val)
            act_entry.set_width_chars(28)
            act_entry.set_placeholder_text("e.g. layout_next, move_window, focus_west, exec copyq toggle")
            grid.attach(act_entry, 1, 1, 1, 1)
            area.add(grid)
            hint = Gtk.Label(
                label="Examples: move_window (Super+MLEFT), resize_window (Super+MRIGHT),\n"
                      "focus_west/east/north/south, swap_west/east/north/south,\n"
                      "rotate_cw/ccw, flip_horizontal/vertical, balance, equalize,\n"
                      "layout_next, alttab_next, alttab_same_app, slot_1..slot_10,\n"
                      "tile_left/right, maximize, minimize, close_window,\n"
                      "monitor_focus_*/move_*, workspace_*, move_workspace_*, exec <command>"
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

        def _collect_widget_map(self, widget_map):
            updates = {}
            for key, (kind, widget) in widget_map.items():
                if kind == "combo":
                    updates[key] = widget.get_active_id() or ""
                elif kind == "entry":
                    updates[key] = widget.get_text().strip()
                elif kind == "spin":
                    updates[key] = str(int(widget.get_value()))
                elif kind == "check":
                    updates[key] = "1" if widget.get_active() else "0"
            return updates

        def _collect_settings(self):
            updates = self._collect_widget_map(self.widgets)
            updates["keyboard_layouts"] = ConfigManager.validate_xkb_token(updates["keyboard_layouts"])
            return updates

        def _collect_b4u(self):
            updates = self._collect_widget_map(self.b4u_widgets)
            updates["focus_color"] = ConfigManager.validate_hex_color(updates["focus_color"])
            updates["unfocus_color"] = ConfigManager.validate_hex_color(updates["unfocus_color"])
            return updates

        def _apply_changes(self):
            try:
                updates = self._collect_settings()
                b4u_updates = self._collect_b4u()
                ConfigManager.save_settings(updates)
                ConfigManager.save_b4u(b4u_updates)
                rules_start, rules_end = self.rules_buf.get_bounds()
                ConfigManager.write_text_file(RULES_FILE, self.rules_buf.get_text(rules_start, rules_end, True))
                sc_start, sc_end = self.shortcuts_buf.get_bounds()
                ConfigManager.write_text_file(SHORTCUTS_FILE, self.shortcuts_buf.get_text(sc_start, sc_end, True))
                if self.pending_wallpaper_clear:
                    ConfigManager.clear_wallpaper(settings=updates)
                    self.pending_wallpaper_clear = False
                    self._refresh_wallpaper_preview(None, theme_mode=updates.get("theme_mode"))
                elif self.pending_wallpaper_src:
                    ConfigManager.set_wallpaper(self.pending_wallpaper_src)
                    self.pending_wallpaper_src = None
                    self._refresh_wallpaper_preview(WALLPAPER_FILE)
                self._apply_gtk_theme_mode(updates.get("theme_mode", "light"))
                reloaded = ConfigManager.trigger_wm_reload()
                self.settings = ConfigManager.load_settings()
                self.b4u = ConfigManager.load_b4u()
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
