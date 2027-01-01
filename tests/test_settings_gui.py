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
        self.assertEqual(mod.DEFAULT_SETTINGS["enable_ssd"], "1")
        self.assertEqual(mod.DEFAULT_SETTINGS["ob_theme"], "Clearlooks-3.4")
        self.assertEqual(mod.DEFAULT_SETTINGS["title_layout"], "NLIMC")
        self.assertNotIn("theme_backend", mod.DEFAULT_SETTINGS)
        self.assertEqual(mod.DEFAULT_SETTINGS["new_window_behavior"], "float")
        self.assertNotIn("desktop_shell", mod.DEFAULT_SETTINGS)
        self.assertEqual(mod.DEFAULT_SETTINGS["enable_clipboard"], "1")
        self.assertNotIn("focus_border_color", mod.DEFAULT_SETTINGS)
        self.assertNotIn("unfocus_border_color", mod.DEFAULT_SETTINGS)
        self.assertNotIn("border_width", mod.DEFAULT_SETTINGS)

    def test_no_auto_theme_mode(self):
        with open(MOD_PATH, "r", encoding="utf-8") as fh:
            src = fh.read()
        self.assertNotIn('("auto", "Auto")', src)
        self.assertNotIn('mode == "auto"', src)

    def test_ob_theme_discovery_and_title_layout_validation(self):
        themes = mod.ConfigManager.list_ob_themes()
        self.assertIn("Clearlooks-3.4", themes)
        self.assertIn("Onyx", themes)
        self.assertGreaterEqual(len(themes), 11)
        with tempfile.TemporaryDirectory() as tmp:
            custom_dir = os.path.join(tmp, "MyCustomOb", "openbox-3")
            os.makedirs(custom_dir)
            with open(os.path.join(custom_dir, "themerc"), "w", encoding="utf-8") as fh:
                fh.write("border.width: 1\n")
            found = mod.ConfigManager.list_ob_themes(extra_dirs=[tmp], current_theme="MissingButKept")
            self.assertIn("MyCustomOb", found)
            self.assertIn("MissingButKept", found)
        self.assertEqual(mod.ConfigManager.validate_title_layout("cmiln"), "CMILN")
        self.assertEqual(mod.ConfigManager.validate_title_layout("N L I X M C"), "NLIMC")
        with self.assertRaises(ValueError):
            mod.ConfigManager.validate_title_layout("XYZ")

    def test_category_aliases(self):
        self.assertEqual(mod.resolve_initial_page(None), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("Window Manager"), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("wallpaper"), "wallpaper")
        self.assertEqual(mod.resolve_initial_page("session"), "session")
        self.assertEqual(mod.resolve_initial_page("unknown"), "wm_behavior")
        self.assertEqual(mod.resolve_initial_page("tiling"), "shortcuts")
        self.assertEqual(mod.resolve_initial_page("keybindings"), "shortcuts")
        node_ids = {n[0] for n in mod.TREE_NODES}
        self.assertNotIn("wm_tiling", node_ids)
        self.assertNotIn("shortcuts_group", node_ids)
        self.assertNotIn("backup_group", node_ids)
        self.assertNotIn("borders", node_ids)
        self.assertNotIn("b4u", mod._GEN_CONFIG_TARGET_FILES)
        self.assertNotIn("b4u.conf", mod._ALLOWED_BACKUP_FILES)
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

    def test_run_gen_config_real_binary(self):
        with tempfile.TemporaryDirectory() as tmp:
            ok_all = mod.ConfigManager.run_gen_config("all", force=True, out_dir=tmp)
            self.assertTrue(ok_all)
            for fname in ("settings.conf", "shortcuts.conf", "rules.conf"):
                self.assertTrue(os.path.isfile(os.path.join(tmp, fname)))

    def test_run_gen_config_fallback_without_binary_no_recursion(self):
        with tempfile.TemporaryDirectory() as tmp:
            orig_dir = mod.CONFIG_DIR
            orig_settings = mod.SETTINGS_FILE
            orig_shortcuts = mod.SHORTCUTS_FILE
            orig_rules = mod.RULES_FILE
            orig_backup = mod.BACKUP_DIR
            try:
                mod.CONFIG_DIR = tmp
                mod.SETTINGS_FILE = os.path.join(tmp, "settings.conf")
                mod.SHORTCUTS_FILE = os.path.join(tmp, "shortcuts.conf")
                mod.RULES_FILE = os.path.join(tmp, "rules.conf")
                mod.BACKUP_DIR = os.path.join(tmp, "backups")
                with mock.patch.object(mod.ConfigManager, "_find_muzuwm_binary", return_value=None):
                    ok = mod.ConfigManager.run_gen_config("settings", force=True, out_dir=tmp)
                    self.assertTrue(ok)
                    self.assertTrue(os.path.isfile(mod.SETTINGS_FILE))
            finally:
                mod.CONFIG_DIR = orig_dir
                mod.SETTINGS_FILE = orig_settings
                mod.SHORTCUTS_FILE = orig_shortcuts
                mod.RULES_FILE = orig_rules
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
            orig_wallpaper = mod.WALLPAPER_FILE
            orig_backup = mod.BACKUP_DIR
            try:
                mod.CONFIG_DIR = tmp
                mod.SETTINGS_FILE = os.path.join(tmp, "settings.conf")
                mod.SHORTCUTS_FILE = os.path.join(tmp, "shortcuts.conf")
                mod.RULES_FILE = os.path.join(tmp, "rules.conf")
                mod.WALLPAPER_FILE = os.path.join(tmp, "wallpaper.png")
                mod.BACKUP_DIR = os.path.join(tmp, "backups")
                mod.ConfigManager.ensure_dirs()
                self.assertTrue(os.path.isfile(mod.SETTINGS_FILE))
                self.assertTrue(os.path.isfile(mod.SHORTCUTS_FILE))
                self.assertTrue(os.path.isfile(mod.RULES_FILE))

                mod.ConfigManager.save_settings({
                    "new_window_behavior": "tile",
                    "enable_xdg_autostart": "1",
                    "theme_mode": "dark",
                    "enable_ssd": "0",
                    "ob_theme": "Onyx",
                    "title_layout": "CMILN",
                })
                loaded = mod.ConfigManager.load_settings()
                self.assertEqual(loaded["new_window_behavior"], "tile")
                self.assertEqual(loaded["enable_xdg_autostart"], "1")
                self.assertEqual(loaded["theme_mode"], "dark")
                self.assertEqual(loaded["enable_ssd"], "0")
                self.assertEqual(loaded["ob_theme"], "Onyx")
                self.assertEqual(loaded["title_layout"], "CMILN")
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
                restored = mod.ConfigManager.restore_backup(archive)
                self.assertIn("settings.conf", restored)
                loaded_after = mod.ConfigManager.load_settings()
                self.assertEqual(loaded_after["theme_mode"], "dark")
                self.assertEqual(loaded_after["enable_clipboard"], "1")
            finally:
                mod.CONFIG_DIR = orig_dir
                mod.SETTINGS_FILE = orig_settings
                mod.SHORTCUTS_FILE = orig_shortcuts
                mod.RULES_FILE = orig_rules
                mod.WALLPAPER_FILE = orig_wallpaper
                mod.BACKUP_DIR = orig_backup


if __name__ == "__main__":
    unittest.main()
