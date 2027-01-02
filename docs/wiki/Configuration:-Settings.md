# Settings (`settings.conf`)

Core MUZUwm settings live in `~/.config/muzuwm/settings.conf`.

## Default Example

```ini
# Optional Features (1 = enabled, 0 = disabled)
enable_compositor = 1
enable_polkit = 1
enable_clipboard = 1
enable_xdg_autostart = 0

# Global Keyboard Layout (shortcut lives in shortcuts.conf as layout_next)
keyboard_layouts = us,th
layout_switch_option = none

# Workspaces & Interaction
workspace_count = 4
enable_alttab = 1
enable_desktop_menu = 1
focus_follows_mouse = 1
new_window_behavior = float

# Default Minimum Window Size (used when an app does not define PMinSize)
min_window_width = 100
min_window_height = 100
window_gap = 0

# Theme Settings
theme_mode = light
enable_ssd = 1
ob_theme = Clearlooks-3.4
title_layout = NLIMC
```

## Key Reference

| Key | Default | Notes |
| :--- | :--- | :--- |
| `enable_compositor` | `1` | Start optional external `picom` compositor |
| `enable_polkit` | `1` | Auto-detect and launch a Polkit agent |
| `enable_clipboard` | `1` | Enable clipboard helper integration |
| `enable_xdg_autostart` | `0` | Kept off by default to preserve low RAM usage |
| `keyboard_layouts` | `us,th` | Global XKB keyboard layouts |
| `layout_switch_option` | `none` | Optional XKB toggle option |
| `workspace_count` | `4` | Number of workspaces (max `10`) |
| `enable_alttab` | `1` | Enable built-in `obrender` Alt+Tab switcher |
| `enable_desktop_menu` | `1` | Enable built-in `obrender` desktop menu |
| `focus_follows_mouse` | `1` | Focus window under pointer |
| `new_window_behavior` | `float` | `float` or `tile` |
| `min_window_width` / `height` | `100` | Fallback when client omits `PMinSize` |
| `window_gap` | `0` | Gap between tiled windows |
| `theme_mode` | `light` | `light` or `dark` |
| `enable_ssd` | `1` | `1` = Openbox reparenting SSD, `0` = borderless |
| `ob_theme` | `Clearlooks-3.4` | Active theme under `themes/` or user theme dirs |
| `title_layout` | `NLIMC` | Titlebar button order; accepts `NLIMCDS` (adds `S` shade button) |

## Upcoming Animation Keys <sup>Since: next release</sup>

> [!NOTE]
> These keys are currently available on the `unstable` branch and will arrive in the next release after `LTS 5.20`.

| Key | Default | Values |
| :--- | :--- | :--- |
| `enable_animations` | `1` | `1` (enabled) or `0` (disabled) |
| `animation_preset` | `hyprland` | `hyprland`, `subtle`, `snappy`, or `off` |

See [Compositor & Animations](./Configuration:-Compositor.md) for how these keys drive `picom v13` rules.
