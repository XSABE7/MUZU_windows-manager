# Changelog

All notable changes to **MUZUwm** are documented in this file.

## `0.5.11(12-20-2026)`

### Readiness Status (ความพร้อม)

- **Ready for daily use on real Xorg:** Core WM lifecycle, EWMH compatibility for **Fluid LDE**, built-in clean `Log Out`, ICCCM resize limits with workarea clamping, optional `picom` v12.5+ integration, and ASan/UBSan test coverage are complete and verified on real hardware and headless Xvfb.
- **Known limitations / next follow-ups:**
  - **Debian 13 `picom 12.5-1` live visual check:** `config/picom.conf` strictly uses v12.5-compatible syntax (`geometry`/`open`/`close`/`show`/`hide` and standard `rules`, zero v13-only keywords) and was verified via `picom --diagnostics` / Xvfb against local `picom v13`; a live visual check on Debian 13 `picom 12.5-1` from `apt` is still recommended once installed.
  - **Nested `Xephyr` GLX quirk:** On Intel HD 4000 (IVB GT2), `picom` `backend = "glx"` inside nested `Xephyr` may fail to repaint popups or glitch WezTerm; real `Xorg` works cleanly, and `./run-xephyr.sh --no-picom` is provided for nested testing.
  - **Uncomposited resize black edge:** Without a compositor (`--no-picom`), rapidly resizing GPU terminals (e.g., WezTerm) may briefly expose unrendered black edges until `_NET_WM_SYNC_REQUEST` is added in a future release.
  - **Fluid LDE (shell/panel/desktop/widgets/notifications):** Developed separately from the `MUZUwm` core repo; communicates via standard EWMH plus optional `_MUZU_TITLEBAR_CONFIG`.

### Added

- **FLDE-Ready EWMH Support (`4efc8cc`..`16f385c`, `7e63969`):**
  - `_NET_CLIENT_LIST_STACKING` published in bottom→top z-order and refreshed on manage, teardown, raise, restack, and fullscreen enter/exit.
  - `_NET_WM_STATE_ABOVE` / `_NET_WM_STATE_BELOW` mutually exclusive stacking layers (`below < normal < above < fullscreen`) with transient-dialog effective-layer propagation (cycle-guarded).
  - `_NET_WM_STATE_STICKY` keeping sticky clients visible across all workspaces, publishing `_NET_WM_DESKTOP = 0xFFFFFFFF`, honoring incoming/pre-map `_NET_WM_DESKTOP = 0xFFFFFFFF`, inheriting sticky on transient dialogs, and wired across activation, `UnmapNotify`, focus shortcuts, focus-follows-mouse, desktop menu dismiss, Alt+Tab, and layout reflow.
  - `_NET_WM_STATE_DEMANDS_ATTENTION` separated from ICCCM `XUrgencyHint` (`is_urgent`) so unrelated `WM_HINTS` updates do not wipe EWMH attention; both clear on focus or explicit `REMOVE`.
  - `_NET_WM_STATE_SKIP_TASKBAR` and `_NET_WM_STATE_SKIP_PAGER` parsed, preserved across focus/maximize/minimize/fullscreen via centralized `ewmh_sync_client_state_all()`, and advertised in `_NET_SUPPORTED` (`WM_ATOM_COUNT=50`, `WM_SUPPORTED_ATOM_COUNT=45`).
- **Optional `picom` v12.5+ Compositor & Workspace Slide Illusion (`de30f34`..`c4636f9`, `2950c19`):**
  - Added `_MUZU_WS_SLIDE` directional property (`slide_out_left`, `slide_out_right`, `slide_in_left`, `slide_in_right`) stamped on non-minimized, non-sticky clients during `workspace_switch` and cleared on minimize, restore, single-window move, sticky toggle, workspace-shrink remap, frame detach, and manage.
  - Added minimal v12.5+/v13-compatible `config/picom.conf` (installed to `/etc/muzuwm/picom.conf`) with safe defaults (`vsync = false`, `use-damage = false`, `detect-rounded-corners = false`), fade-only normal window animations, horizontal workspace slide rules, and explicit exclusions for **Fluid LDE** (`fluid-bar`, `fluid-desktop`, `fluid-notify`), menus, popups, docks, desktop, and notifications.
  - Updated `bin/muzu-session` to optionally launch `picom` when installed and not already running (`picom` / `picom.bin`), respecting `enable_compositor = 0 | 1` across `/etc/muzuwm/muzuwm.conf`, `~/.config/muzuwm/muzuwm.conf`, and `~/.config/muzuwm/settings.conf`, plus `MUZU_ENABLE_COMPOSITOR` and `MUZU_PICOM_LOG` environment overrides.
  - Updated `run-xephyr.sh` to auto-enable `-glamor` when available, add `--no-picom` and `--no-glamor` flags, log compositor output to `/tmp/muzu-xephyr-picom.log`, and cleanly terminate the nested session process group.
- **Built-in Clean Log Out (`e96dc3b`):**
  - Added **`Log Out`** item to the desktop right-click menu (`DESKTOP_ACTION_LOGOUT`).
  - Added `logout` / `exit` / `quit` shortcut action (`SHORTCUT_ACT_LOGOUT`) bound by default to **`Super + Shift + e`** (works even when `enable_desktop_menu = 0`).
  - Triggers graceful `shutdown_wm()` (`WmState.should_quit = 1`), reparenting framed clients back to root and exiting cleanly with `rc=0`.
- **ICCCM Resize Limits & Workarea Clamping (`16fe2a5`, `2abed88`, `8233903`):**
  - Added `SizeLimits` + `wm_compute_resize_rect_in_bounds()` and `client_resolve_size_limits_ex()` / `client_get_size_limits_ex()`.
  - Honors app `WM_NORMAL_HINTS` (`PMinSize`, `PMaxSize`, `PBaseSize`, `PResizeInc`) when provided, falling back to configurable `min_window_width` and `min_window_height` (default `100x100`, live-reloadable) when `PMinSize` is omitted.
  - Clamps both interactive resizing (`Super+Right-Drag` / `_NET_WM_MOVERESIZE`) and `ConfigureRequest` inside all four edges of the current monitor workarea (respecting struts, `border_width`, and SSD `titlebar_height`).
- **Maintainer Guidelines:**
  - Added [`doc-for-dev/`](doc-for-dev/) containing Thai and English maintainer rules and guidelines.
- **Version:**
  - Bumped `BASE_VERSION` in `bin/muzu` to `0.5.11(12-20-2026)` (`28fa956`).

### Fixed

- Fixed uninitialized `Client` bitfields in `client_add()` by switching to `calloc(1, sizeof(Client))` with explicit zeroing.
- Fixed `UnmapNotify` duplicate-event race by tracking `ignore_unmap` and ignoring non-synthetic `UnmapNotify` events where `event != c->win`.
- Fixed `wm_minimize_client()` / `wm_activate_client()` ordering race by publishing `WM_STATE` and `_NET_WM_STATE` before `XUnmapWindow()` / `XMapWindow()`.
- Fixed `apply_settings_reload()` preserving `_NET_WM_DESKTOP = 0xFFFFFFFF` on sticky windows when `workspace_count` shrinks.
- Fixed unsticking a focused non-origin window failing to release focus and update `_NET_ACTIVE_WINDOW`.
- Fixed `wm_apply_fullscreen_client()` not calling `wm_restack_layers()` on enter/exit.
- Fixed `tests/test_config_rules.c` failing on systems where `/etc/muzuwm/muzuwm.conf` is already installed.
- Fixed `tests/test_session_install.sh` isolation with temp `HOME` and added stub tests covering default launch, `enable_compositor=0`, `settings.conf` precedence, `MUZU_ENABLE_COMPOSITOR=0`, and duplicate-`picom` suppression.
- Fixed security/memory audit findings and trailing-edge reload debounce from v0.4.0 audit (`730cf05`).

---

## `0.4.0` (Previous `Stable` baseline)

- Modular core split (`wm_state.h`, `frame.c`, `actions.c`, `events.c`) and single-roundtrip `WmAtoms` cache (`atoms.c`).
- On-demand external SSD titlebar protocol (`_MUZU_TITLEBAR_CONFIG` / `_MUZU_TITLEBAR_STATE`) for `PXMZshell` / `Fluid LDE`.
- Unified `muzu` / `muzu-s` CLI (`-s`, `-c`, `-u`, `-v`, `--uninstall`).
