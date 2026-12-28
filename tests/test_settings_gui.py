#!/usr/bin/env python3
"""Unit tests for MUZUwm GTK3 Settings Manager (ConfigManager & CLI routing)."""

import importlib.util
import os
import tempfile
import unittest
from unittest import mock

MOD_PATH = os.path.join(os.path.dirname(__file__), "..", "Python", "muzuwm_settings.py")
spec = importlib.util.spec_from_file_location("muzuwm_settings", MOD_PATH)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)


class TestMuzuwmSettings(unittest.TestCase):
    def test_no_legacy_or_forbidden_references(self):
        with open(MOD_PATH, "r", encoding="utf-8") as fh:
            src = fh.read()
        src_lower = src.lower()
        for legacy in (
            "auto_allowlist",
            "mzshell",
            "desktop_shell",
            "fluid-session",
            "FREE_MOVE_MOD_OPTIONS",
            "free_move_combo",
            'self._add_combo(grid, 1, "layout_switch_option"',
            "DEFAULT_SHORTCUT_LINES",
            "DEFAULT_RULES_TEMPLATE",
            "Super+F1",
            "toggle_tiling_mode",
            "tiling_snap_",
            "free_move_",
            "Super+Shift+Drag",
        ):
            self.assertNotIn(legacy, src)
        for hex_lit in ("#89b4fa", "#45475a", "#16161a", "#1e1e2e"):
            self.assertNotIn(hex_lit, src_lower)

    def test_default_settings_schema(self):
        self.assertEqual(mod.DEFAULT_SETTINGS["theme_mode"], "light")
        self.assertEqual(mod.DEFAULT_SETTINGS["theme_backend"], "gtk3")
        self.assertEqual(mod.DEFAULT_SETTINGS["new_window_behavior"], "float")
        self.assertNotIn("desktop_shell", mod.DEFAULT_SETTINGS)
        self.assertEqual(mod.DEFAULT_SETTINGS["enable_clipboard"], "1")
        self.assertNotIn("focus_border_color", mod.DEFAULT_SETTINGS)
        self.assertNotIn("unfocus_border_color", mod.DEFAULT_SETTINGS)
        self.assertNotIn("border_width", mod.DEFAULT_SETTINGS)

    def test_category_aliases(self):
        self.assertEqual(mod.resolve_initial_page(None), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("Window Manager"), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("wallpaper"), "wallpaper")
        self.assertEqual(mod.resolve_initial_page("session"), "session")
        self.assertEqual(mod.resolve_initial_page("unknown"), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("tiling"), "shortcuts")
        self.assertEqual(mod.resolve_initial_page("keybindings"), "shortcuts")
        self.assertEqual(mod.resolve_initial_page("borders"), "borders")
        self.assertEqual(mod.resolve_initial_page("b4u"), "borders")
        node_ids = {n[0] for n in mod.TREE_NODES}
        self.assertNotIn("wm_tiling", node_ids)
        self.assertNotIn("shortcuts_group", node_ids)
        self.assertNotIn("backup_group", node_ids)
        self.assertIn("b4u.conf", mod._ALLOWED_BACKUP_FILES)
        nodes_by_id = {n[0]: n[2] for n in mod.TREE_NODES}
        for kw in ("clipboard", "copyq", "clipman"):
            self.assertIn(kw, nodes_by_id["session"])
        self.assertNotIn("fluid desktop shell", nodes_by_id["session"])
        self.assertNotIn("shell", nodes_by_id["general_group"])

    def test_shortcuts_table_roundtrip(self):
        sample = (
            "# header comment\n"
            "# Super+v = exec copyq toggle\n"
            "Super+Space = layout_next\n"
            "Super+h = focus_west\n"
        )
        comments, rows = mod.parse_shortcuts_rows(sample)
        self.assertEqual(comments, ["# header comment", "# Super+v = exec copyq toggle"])
        self.assertEqual(rows, [
            ("Super+Space", "layout_next"),
            ("Super+h", "focus_west"),
        ])
        rows[0] = ("Alt+Shift+space", "layout_next")
        rows.append(("Super+v", "exec copyq toggle"))
        out = mod.serialize_shortcuts_rows(rows, comments)
        self.assertIn("# header comment", out)
        self.assertIn("Alt+Shift+space = layout_next", out)
        self.assertIn("Super+h = focus_west", out)
        self.assertIn("Super+v = exec copyq toggle", out)
        self.assertNotIn("Super+Space = layout_next", out)

    def test_b4u_inline_comment_parsing_and_save(self):
        with tempfile.TemporaryDirectory() as tmp:
            b4u_path = os.path.join(tmp, "b4u.conf")
            with open(b4u_path, "w", encoding="utf-8") as fh:
                fh.write(
                    "# comment\n"
                    "enabled_border = 1 # enable borders\n"
                    "width = 3 # width in px\n"
                    "focus_color = #112233 # focused color\n"
                    'unfocus_color = "#aabbcc" # quoted hex\n'
                    "windowdeco = 0 # 0 is no 1 windows like on right side 2 is mac left\n"
                    "resize_border = 6 # grab border px\n"
                )
            loaded = mod.ConfigManager.load_b4u(b4u_path)
            self.assertEqual(loaded["enabled_border"], "1")
            self.assertEqual(loaded["width"], "3")
            self.assertEqual(loaded["focus_color"], "#112233")
            self.assertEqual(loaded["unfocus_color"], "#aabbcc")
            self.assertEqual(loaded["windowdeco"], "0")
            self.assertEqual(loaded["resize_border"], "6")

            mod.ConfigManager.save_b4u({
                "enabled_border": "1",
                "width": "4",
                "focus_color": "#224466",
                "unfocus_color": "#778899",
                "windowdeco": "2",
                "resize_border": "8",
            }, path=b4u_path)
            reloaded = mod.ConfigManager.load_b4u(b4u_path)
            self.assertEqual(reloaded["width"], "4")
            self.assertEqual(reloaded["focus_color"], "#224466")
            self.assertEqual(reloaded["unfocus_color"], "#778899")
            self.assertEqual(reloaded["windowdeco"], "2")
            self.assertEqual(reloaded["resize_border"], "8")

    def test_run_gen_config_real_binary(self):
        with tempfile.TemporaryDirectory() as tmp:
            ok = mod.ConfigManager.run_gen_config("b4u", force=True, out_dir=tmp)
            self.assertTrue(ok)
            b4u_path = os.path.join(tmp, "b4u.conf")
            self.assertTrue(os.path.isfile(b4u_path))
            parsed = mod.ConfigManager.load_b4u(b4u_path)
            self.assertEqual(parsed["enabled_border"], "0")
            self.assertEqual(parsed["width"], "1")
            self.assertEqual(parsed["focus_color"], "#4a4a4a")
            self.assertEqual(parsed["unfocus_color"], "#b8b8b8")
            self.assertEqual(parsed["windowdeco"], "0")
            self.assertEqual(parsed["resize_border"], "0")

            ok_all = mod.ConfigManager.run_gen_config("all", force=True, out_dir=tmp)
            self.assertTrue(ok_all)
            for fname in ("settings.conf", "shortcuts.conf", "rules.conf", "b4u.conf"):
                self.assertTrue(os.path.isfile(os.path.join(tmp, fname)))

    def test_run_gen_config_fallback_without_binary_no_recursion(self):
        with tempfile.TemporaryDirectory() as tmp:
            orig_dir = mod.CONFIG_DIR
            orig_settings = mod.SETTINGS_FILE
            orig_shortcuts = mod.SHORTCUTS_FILE
            orig_rules = mod.RULES_FILE
            orig_b4u = mod.B4U_FILE
            orig_backup = mod.BACKUP_DIR
            try:
                mod.CONFIG_DIR = tmp
                mod.SETTINGS_FILE = os.path.join(tmp, "settings.conf")
                mod.SHORTCUTS_FILE = os.path.join(tmp, "shortcuts.conf")
                mod.RULES_FILE = os.path.join(tmp, "rules.conf")
                mod.B4U_FILE = os.path.join(tmp, "b4u.conf")
                mod.BACKUP_DIR = os.path.join(tmp, "backups")
                with mock.patch.object(mod.ConfigManager, "_find_muzuwm_binary", return_value=None):
                    ok = mod.ConfigManager.run_gen_config("b4u", force=True, out_dir=tmp)
                    self.assertTrue(ok)
                    self.assertTrue(os.path.isfile(mod.B4U_FILE))
                    self.assertEqual(mod.ConfigManager.load_b4u(mod.B4U_FILE)["windowdeco"], "0")
            finally:
                mod.CONFIG_DIR = orig_dir
                mod.SETTINGS_FILE = orig_settings
                mod.SHORTCUTS_FILE = orig_shortcuts
                mod.RULES_FILE = orig_rules
                mod.B4U_FILE = orig_b4u
                mod.BACKUP_DIR = orig_backup

    def test_wallpaper_fallback_theme_aware(self):
        self.assertEqual(mod.ConfigManager.get_wallpaper_fallback_color({"theme_mode": "dark"}), "#222222")
        self.assertEqual(mod.ConfigManager.get_wallpaper_fallback_color({"theme_mode": "light"}), "#f5f5f5")
        self.assertEqual(mod.ConfigManager.get_wallpaper_fallback_color({"theme_mode": "auto"}), "#f5f5f5")

    def test_settings_roundtrip_and_validation(self):
        with tempfile.TemporaryDirectory() as tmp:
            orig_dir = mod.CONFIG_DIR
            orig_settings = mod.SETTINGS_FILE
            orig_shortcuts = mod.SHORTCUTS_FILE
            orig_rules = mod.RULES_FILE
            orig_b4u = mod.B4U_FILE
            orig_wallpaper = mod.WALLPAPER_FILE
            orig_backup = mod.BACKUP_DIR
            try:
                mod.CONFIG_DIR = tmp
                mod.SETTINGS_FILE = os.path.join(tmp, "settings.conf")
                mod.SHORTCUTS_FILE = os.path.join(tmp, "shortcuts.conf")
                mod.RULES_FILE = os.path.join(tmp, "rules.conf")
                mod.B4U_FILE = os.path.join(tmp, "b4u.conf")
                mod.WALLPAPER_FILE = os.path.join(tmp, "wallpaper.png")
                mod.BACKUP_DIR = os.path.join(tmp, "backups")
                mod.ConfigManager.ensure_dirs()
                self.assertTrue(os.path.isfile(mod.SETTINGS_FILE))
                self.assertTrue(os.path.isfile(mod.SHORTCUTS_FILE))
                self.assertTrue(os.path.isfile(mod.RULES_FILE))
                self.assertTrue(os.path.isfile(mod.B4U_FILE))

                mod.ConfigManager.save_settings({
                    "new_window_behavior": "tile",
                    "enable_xdg_autostart": "1",
                    "theme_mode": "dark",
                    "theme_backend": "cairo",
                })
                loaded = mod.ConfigManager.load_settings()
                self.assertEqual(loaded["new_window_behavior"], "tile")
                self.assertEqual(loaded["enable_xdg_autostart"], "1")
                self.assertEqual(loaded["theme_mode"], "dark")
                self.assertEqual(loaded["theme_backend"], "cairo")
                self.assertEqual(loaded["enable_polkit"], "1")

                self.assertEqual(mod.ConfigManager.validate_hex_color("#4A4A4A"), "#4a4a4a")
                with self.assertRaises(ValueError):
                    mod.ConfigManager.validate_hex_color("not-a-color")

                self.assertEqual(mod.ConfigManager.validate_xkb_token("us,th"), "us,th")
                with self.assertRaises(ValueError):
                    mod.ConfigManager.validate_xkb_token(";rm -rf /")

                with open(mod.SETTINGS_FILE, "a", encoding="utf-8") as fh:
                    fh.write("desktop_shell = custom-shell\n")
                archive = mod.ConfigManager.create_backup()
                self.assertTrue(os.path.isfile(archive))
                self.assertEqual(os.stat(archive).st_mode & 0o777, 0o600)
                cmds = mod.ConfigManager.inspect_backup_commands(archive)
                self.assertTrue(any("shortcuts.conf:" in c for c in cmds))
                self.assertFalse(any("desktop_shell" in c for c in cmds))
                os.unlink(mod.SETTINGS_FILE)
                os.unlink(mod.B4U_FILE)
                restored = mod.ConfigManager.restore_backup(archive)
                self.assertIn("settings.conf", restored)
                self.assertIn("b4u.conf", restored)
                loaded_after = mod.ConfigManager.load_settings()
                self.assertEqual(loaded_after["theme_mode"], "dark")
                self.assertEqual(loaded_after["enable_clipboard"], "1")
                self.assertEqual(mod.ConfigManager.load_b4u()["windowdeco"], "0")
            finally:
                mod.CONFIG_DIR = orig_dir
                mod.SETTINGS_FILE = orig_settings
                mod.SHORTCUTS_FILE = orig_shortcuts
                mod.RULES_FILE = orig_rules
                mod.B4U_FILE = orig_b4u
                mod.WALLPAPER_FILE = orig_wallpaper
                mod.BACKUP_DIR = orig_backup


if __name__ == "__main__":
    unittest.main()
