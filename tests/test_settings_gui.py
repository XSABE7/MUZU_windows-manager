#!/usr/bin/env python3
"""Unit tests for MUZUwm GTK3 Settings Manager (ConfigManager & CLI routing)."""

import importlib.util
import os
import tempfile
import unittest

MOD_PATH = os.path.join(os.path.dirname(__file__), "..", "Python", "muzuwm_settings.py")
spec = importlib.util.spec_from_file_location("muzuwm_settings", MOD_PATH)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)


class TestMuzuwmSettings(unittest.TestCase):
    def test_no_legacy_references(self):
        with open(MOD_PATH, "r", encoding="utf-8") as fh:
            src = fh.read()
        self.assertNotIn("auto_allowlist", src)
        self.assertNotIn("mzshell", src)
        self.assertNotIn("FREE_MOVE_MOD_OPTIONS", src)
        self.assertNotIn("free_move_combo", src)
        self.assertNotIn('self._add_combo(grid, 1, "layout_switch_option"', src)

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

    def test_shortcuts_table_roundtrip(self):
        sample = "# header comment\n# Super+v = exec copyq toggle\nSuper+Space = layout_next\nSuper+Ctrl+Left = free_move_left\n"
        comments, rows = mod.parse_shortcuts_rows(sample)
        self.assertEqual(comments, ["# header comment", "# Super+v = exec copyq toggle"])
        self.assertEqual(rows, [
            ("Super+Space", "layout_next"),
            ("Super+Ctrl+Left", "free_move_left"),
        ])
        rows[0] = ("Alt+Shift+space", "layout_next")
        rows.append(("Super+v", "exec copyq toggle"))
        out = mod.serialize_shortcuts_rows(rows, comments)
        self.assertIn("# header comment", out)
        self.assertIn("Alt+Shift+space = layout_next", out)
        self.assertIn("Super+Ctrl+Left = free_move_left", out)
        self.assertIn("Super+v = exec copyq toggle", out)
        self.assertNotIn("Super+Space = layout_next", out)

    def test_settings_roundtrip_and_validation(self):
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
                mod.ConfigManager.ensure_dirs()
                self.assertTrue(os.path.isfile(mod.SETTINGS_FILE))
                self.assertTrue(os.path.isfile(mod.SHORTCUTS_FILE))
                self.assertTrue(os.path.isfile(mod.RULES_FILE))

                mod.ConfigManager.save_settings({
                    "new_window_behavior": "tile",
                    "enable_xdg_autostart": "1",
                    "border_width": "3",
                })
                loaded = mod.ConfigManager.load_settings()
                self.assertEqual(loaded["new_window_behavior"], "tile")
                self.assertEqual(loaded["enable_xdg_autostart"], "1")
                self.assertEqual(loaded["border_width"], "3")
                self.assertEqual(loaded["enable_polkit"], "1")

                self.assertEqual(mod.ConfigManager.validate_hex_color("#89B4FA"), "#89b4fa")
                with self.assertRaises(ValueError):
                    mod.ConfigManager.validate_hex_color("not-a-color")

                self.assertEqual(mod.ConfigManager.validate_xkb_token("us,th"), "us,th")
                with self.assertRaises(ValueError):
                    mod.ConfigManager.validate_xkb_token(";rm -rf /")

                archive = mod.ConfigManager.create_backup()
                self.assertTrue(os.path.isfile(archive))
                os.unlink(mod.SETTINGS_FILE)
                restored = mod.ConfigManager.restore_backup(archive)
                self.assertIn("settings.conf", restored)
                self.assertEqual(mod.ConfigManager.load_settings()["border_width"], "3")
            finally:
                mod.CONFIG_DIR = orig_dir
                mod.SETTINGS_FILE = orig_settings
                mod.SHORTCUTS_FILE = orig_shortcuts
                mod.RULES_FILE = orig_rules
                mod.BACKUP_DIR = orig_backup


if __name__ == "__main__":
    unittest.main()
