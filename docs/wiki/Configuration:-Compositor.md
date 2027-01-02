# Compositor & Animations (`picom.conf`)

MUZUwm works with an optional external **`picom` (v12.5+ / v13)** compositor controlled by `enable_compositor = 1` in [settings.conf](./Configuration:-Settings.md).

## Default `picom.conf` Highlights

- `backend = "glx"` and `vsync = false` (avoids Intel HD 4000 / WezTerm / Xephyr glitches; enable `vsync = true` on real Xorg if you see tearing).
- `detect-rounded-corners = false`, `corner-radius = 12`, deep soft shadows, and `dual_kawase` background blur.
- Fade/slide rules driven by MUZUwm's **`_MUZU_WS_SLIDE`** property (`slide_out_left`, `slide_out_right`, `slide_in_right`, `slide_in_left`).
- Excludes menus, tooltips, dnd, docks, desktop, notifications, `_GTK_FRAME_EXTENTS@` shadows/blur, and fullscreen windows.

> [!NOTE]
> `run-xephyr.sh` disables compositing by default because `picom`'s GLX backend has known glitches inside nested Xephyr.

## Managed Animation Engine <sup>Since: next release</sup>

> [!NOTE]
> The features in this section are currently on the `unstable` branch and are not yet part of `LTS 5.20` (`Stable`).

The headless `anim_config` module (`src/config/anim_config.c`) generates `picom v13` rules from `enable_animations` and `animation_preset` (`hyprland`, `subtle`, `snappy`, `off`):

- **CLI generator:** `muzuwm --gen-picom-config`
- **Animation leaves:** `windows_in`, `windows_out`, `windows_move`, `workspaces`, `minimize`, `shade`, `fade`
- **Window hint property:** `_MUZU_ANIM_HINT` emitted on transitions and cleared to avoid stale hints.
- **User override precedence:** If a user-managed `picom.conf` already exists, `anim_config_sync_picom_dir()` skips overwriting it (`return 0`).
