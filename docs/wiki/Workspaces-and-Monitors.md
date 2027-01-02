# Workspaces and Monitors

MUZUwm combines classic floating usability with a per-monitor, per-workspace BSP tiling tree (`src/layout/bsp.c`, adapted from `bspwm` under BSD-2-Clause).

## Hybrid Floating & BSP Tiling

- **Default mode:** New windows start in `float` (controlled by `new_window_behavior = float|tile` in [settings.conf](./Configuration:-Settings.md)).
- **Floating edge resistance:** Dragging a floating window snaps gently against monitor edges and sibling windows with a **10px resistance** zone. Hold ++shift++ to bypass resistance.
- **Snap & BSP drop previews:** Dragging windows displays live `obrender` snap or BSP drop overlays (`src/ui/snap_preview.c`).
- **Per-app mixing:** Use [rules.conf](./Configuration:-Rules.md) to keep specific apps floating (e.g., GIMP, pavucontrol, Picture-in-Picture) while everything else tiles — or vice versa.
- **Safety cap:** The BSP tree enforces `BSP_MAX_LEAVES = 256` per workspace tree.

## Workspaces

- Default count is `workspace_count = 4` (maximum **10** workspaces).
- Supports standard EWMH properties: `_NET_NUMBER_OF_DESKTOPS`, `_NET_CURRENT_DESKTOP`, `_NET_DESKTOP_VIEWPORT`, `_NET_DESKTOP_NAMES`, `_NET_DESKTOP_LAYOUT`, and `_NET_WM_STRUT_PARTIAL` (capped at 64 strut entries).
- Window slots 1–10 can be recalled with `Super+1..0`.

## Multi-Monitor Support

- Uses **XRandR** hotplug events (`RRScreenChangeNotify` and `RRNotify` CRTC/Output events) to track connected displays dynamically.
- Tracks monitors by `crtc_id` so BSP layout trees remap cleanly across hotplug events.
- Automatically rescues floating, fullscreen, maximized, or off-screen windows to the primary monitor when an output is disconnected.
- Optional **Xinerama** fallback controlled at build time via `USE_XINERAMA=auto|1|0`.

## Window Shading & Keyboard Move/Resize

- **Frame-level shading:** Supports `_NET_WM_STATE_SHADED`, `_NET_WM_ACTION_SHADE`, the `toggle_shade` shortcut action, and an optional `S` titlebar button (`title_layout = NLIMCDS`).
- **EWMH keyboard move/resize:** Implements `_NET_WM_MOVERESIZE` pointer and keyboard modes `MOVE_KEYBOARD` (`10`) and edge-locking `SIZE_KEYBOARD` (`9`).

## Hung-App Prompt & Resize Sync

- **XSync resize handshake:** Uses `_NET_WM_SYNC_REQUEST` with a **120 ms timeout fallback** to prevent black-edge tearing while keeping unresponsive clients from stalling the WM.
- **Unresponsive window prompt:** Closing an unresponsive app triggers `_NET_WM_PING` and opens a non-blocking `obrender` **Wait / Force Kill** confirmation dialog (`src/ui/prompt.c`).
