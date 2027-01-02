# Changelog

All notable changes to **MUZUwm** are documented in this file.

## LTS 5.20 (2027-01-02)

### Scope

- **First Long-Term Support (LTS) Release (`LTS 5.20`):** Establishes `MUZUwm LTS 5.20` (`lts-5.20`) as the first supported LTS branch receiving security and stability backports (`0.5.19` and earlier remain EOL).
- **Daily-Driver X11 Reliability & EWMH/ICCCM Completeness:** Closes remaining protocol and lifecycle edge cases (`_NET_WM_MOVERESIZE` keyboard move/size modes, `_NET_DESKTOP_LAYOUT`, `_NET_WM_ICON_GEOMETRY`, `_NET_WM_VISIBLE_NAME`, UTF-8-safe title truncation, `WM_CLIENT_LEADER` group-transient handling, nested modals, circular transient protection, and fake `UnmapNotify` resilience).
- **Window Management UX:** Adds full frame-level window shading (`_NET_WM_STATE_SHADED`, `'S'` titlebar button), floating edge resistance, and an `obrender` hung-application confirmation prompt (`Wait` / `Force Kill`) without reintroducing GTK3, Cairo, PangoCairo, or Pixman.
- **GNU `gettext` i18n:** Introduces shared `"muzuwm"` textdomain localization (`po/th.po` Thai translation first) across `muzuwm` and `muzuwm-settings`.

## `0.5.19 (Cheetah project)` (2027-01-02)

### Changed

- **Removed GTK3 Dependency (`Makefile`, `src/ui/theme.c`, `include/theme.h`, `src/core/main.c`):**
  - Dropped `gtk+-3.0` from build flags and `pkg-config` checks; added `gdk-pixbuf-2.0` explicitly to `LIBS` so `obrender` PNG/SVG theme images keep linking.
  - Replaced GTK3 style sampling and `settings.ini` parsing in `src/ui/theme.c` with the built-in neutral light/dark palette.
  - Removed `<gtk/gtk.h>`, `gtk_events_pending()`/`gtk_main_iteration_do()`, and the 16ms menu poll timeout from `src/core/main.c` (kept `_GTK_FRAME_EXTENTS` atom for CSD detection).
- **`obrender` Desktop Menu (`src/ui/menu.c`, `include/menu.h`, `src/eventcore/events*.c`):**
  - Replaced `GtkMenu` with an X11 override-redirect popup rendered via `obrender` (`RrTheme` menu appearances, separator, hover, pointer grab/hit-test, and keyboard `Up`/`Down`/`Return`/`Escape`).
- **`obrender` Settings GUI (`src/settings/muzuwm_settings.c`, `Makefile`, `bin/muzu`, `src/actions/actions.c`):**
  - Replaced the GTK3 Python settings app (`Python/muzuwm_settings.py`) with a zero-GTK C11 + X11 + `obrender` binary (`muzuwm-settings`, launched via `muzu -s`, `muzu-s`, or the desktop menu `Settings` item).
  - Mirrors the 780×520  layout: collapsible left category tree (`General`: Session/Keyboard/Workspaces; `Window Manager`: Behavior/Window Rules/Keybindings; `Appearance`: Theme/Wallpaper; `Backup & Restore`), right framed panel with all 18 `settings.conf` keys, scrollable `rules.conf`/`shortcuts.conf` viewers, wallpaper clear, config defaults reset, bottom `Find` box + `OK | Cancel | Apply` bar, `--category`, and `--list-categories`.
  - Saves atomically (`mkstemp` + `fsync` + `rename`) while preserving comments and unknown keys, reloads its own `ob_theme`, and triggers `_MUZU_RELOAD_SETTINGS`.
- **Trimmed `src/core/main.c` (1,037 → 743 lines):**
  - Deduplicated startup cleanup via `close_sig_pipe()` + `goto fail;`, option parsing via `parse_opt_val()`, timeout clamping via `min_timeout()`, and poll fd setup via `add_poll_fd()`.
  - Merged `IPC_REQ_FOCUS`/`IPC_REQ_PING` client lookup, looped `publish_wm_identity()` properties, and removed single-use `write_restart_state_err()` without changing behavior or security checks.
- **Openbox Reparenting SSD & `obrender` Theme Images (`8b5dc8a`, `7db710e`):**
  - Restored Openbox reparenting SSD with `obrender` themes, borderless toggle, PNG/SVG theme button images via `gdk-pixbuf-2.0`, title separator, client padding, and sticky `D` button.

### Removed

- Deleted `Python/muzuwm_settings.py`, `tests/test_settings_gui.py`, and `config/muzuwm-portals.conf` (also cleaned up stale `/usr/share/xdg-desktop-portal/muzuwm-portals.conf` on `make install`).
- Updated `tests/test_theme.c`, `tests/test_menu.c`, `tests/test_runner.sh`, `tests/test_session_install.sh`, `tests/test_integration_xvfb.sh`, `README.md`, `SECURITY.md`, and `.gitignore`.

## `0.5.18 (Cheetah project)` (2027-01-01)

### Changed

- **Strict GTK3 + PangoCairo Backend (Zero Fallback):**
  - Made `gtk+-3.0` and `pangocairo` mandatory build dependencies in `Makefile`; removed `USE_GTK3`, `USE_PANGO`, `HAVE_GTK3`, and `HAVE_PANGO`.
  - Removed `theme_backend` (`auto|cairo|gtk3`), the custom Cairo theme fallback palette (`src/ui/theme.c`), raw `cairo_show_text` rendering (Thai UTF-8 always shapes via PangoCairo in `src/ui/text_render.c`), and the custom Cairo menu renderer (`GtkMenu` only in `src/ui/menu.c`).
  - Added startup fast-fail (`stderr` message + exit `1`) when `DISPLAY` or GTK3 theme loading fails.
- **Frameless, Unreparented Windows:**
  - Removed `beb4u` (`include/beb4u.h`, `src/ui/beb4u.c`, `config/b4u.conf`, `tests/test_beb4u.c`) and all `c->frame*` reparenting/chrome code (`client_outer_win(c) == c->win`, `border_width == 0`, `_NET_FRAME_EXTENTS == [0, 0, 0, 0]`, IPC `"frame": "0x0"`).
  - Removed `b4u` from `Makefile`, `config_gen`, `bin/muzu`, `Python/muzuwm_settings.py`, `README.md`, `SECURITY.md`, `index.html`, and tests.
- **Config, IPC & Session Updates:**
  - Merged `Daily-mess` into `unstable` (including `get_tree`, `subscribe` event stream, in-place restart, `_NET_WM_PID`/`WM_WINDOW_ROLE`/`role:` rules, `MWM_FUNC_*`, `window_gap`, `--debug`, `XDG_CONFIG_HOME` support, XSMP/XI2 optional modules, and `config_templates.h` build-time codegen).
  - Added `run-tty.sh` helper for testing MUZUwm on a real TTY Xorg session (`:1 vt3`).
  - Updated `config/picom.conf` defaults (Hyprland-style rules, `vsync = false`, `detect-rounded-corners = false`, `animations = ()` on notifications) and defaulted `MUZU_ENABLE_COMPOSITOR=0` in `run-xephyr.sh`.

### Fixed

- **Desktop `GtkMenu` Not Showing on Real Right-Click (`src/ui/menu.c`, `src/eventcore/events_pointer.c`):**
  - Released `st->dpy`'s implicit Button3 grab (`XUngrabPointer` + `XSync`) before `gtk_menu_popup_at_rect()` grabs on GDK's separate `Display*` connection.
  - Passed the real `ev->xbutton.time` timestamp instead of `GDK_CURRENT_TIME` (`0`) so GTK3 keeps the menu open on release.
  - Removed the leftover `XGrabPointer()` fallback in `show_desktop_menu_at()` that could lock pointer input if a menu popup failed.
- **GTK3 Theme Sampling Safety (`src/ui/theme.c`):** Derived `accent_color`, `hover_bg`, and `hover_fg` from already-sampled GTK3 colors if a theme leaves alpha `<= 0.0`.
- **Tests:** Added live Xvfb `GtkMenu` lifecycle and implicit-grab regression checks (`tests/test_menu.c`), Thai PangoCairo pixel check (`tests/test_text_render.c`), `xvfb-run -a` wrapping for UI tests (`tests/test_runner.sh`), and full `[0, 0, 0, 0]` `_NET_FRAME_EXTENTS` assertions (`tests/test_integration_xvfb.sh`).

### Removed

- Deleted dead `window_menu` infrastructure, dead Cairo menu math/`DOCK_ACTION_*` enums, unused `had_gtk_menu`/`XUngrabPointer()` cleanup, unused `include/shape.h`/`src/client/shape.c`/`tests/test_shape.c`, write-only `master_count`/`config_get_master_count()`, always-`0` `LayoutConfig.border_width`, permanent no-op shading plumbing (`c->is_shaded`, `wm_set_client_shaded()`, `ewmh_client_can_shade()`), unused `_NET_WM_STATE_SHADED`/`_NET_WM_ACTION_SHADE` from `_NET_SUPPORTED`, duplicate `GtkTheme.panel_bg`, 3 dead `DESKTOP_ACTION_*` enum values, 3 zero-caller functions (`snap_preview_update`, `strut_apply_workarea`, `workspace_set_client_desktop`), and 5 test-only legacy wrappers.

## `0.5.17 (Cheetah project)` (2026-12-29)

### Added

- **Protocol Pack (Phase 1):**
  - **XShape Frame Sync (`src/client/shape.c`, `include/shape.h`):** Syncs client XShape bounding masks to `beb4u` frame windows.
  - **Pure-Xlib Startup Notification (`src/core/startup_notify.c`, `include/startup_notify.h`, `src/core/atoms.c`):** Tracks `_NET_STARTUP_ID` and `_NET_STARTUP_INFO` / `_NET_STARTUP_INFO_BEGIN` launch sequences, honors `SILENT=1`, and displays an `XC_watch` busy cursor during active launches.
  - **Optional Xinerama Fallback (`src/layout/monitors.c`, `Makefile`):** Added `USE_XINERAMA ?= auto` build support and Xinerama monitor fallback when RandR reports no active CRTCs.
- **IPC Server & `muzu msg` CLI (Phase 2):**
  - **Zero-Dependency `AF_UNIX` IPC (`src/core/ipc.c`, `include/ipc.h`, `src/core/main.c`):** Added local UNIX domain socket server (`0600` permissions, `SO_PEERCRED` UID verification, embedded-NUL and control-char rejection) with newline-delimited JSON responses for `version`, `state` (`version`, `workspace`, `num_workspaces`, `monitor_count`, `mode`, `client_count`, `focused_window`), `workspaces`, `monitors`, `clients`, `reload`, `focus <window_id>`, and allowlisted `cmd <action>` with pre-dispatch validation and snake_case error codes (`invalid_request`, `request_too_long`, `unknown_action`, `action_not_allowed`, `workspace_out_of_range`, `no_focused_client`, `client_not_found`, `out_of_memory`, `response_too_large`).
  - **CLI Client (`bin/muzu`):** Added `muzu msg [--socket PATH] [--json] <command...>` mirroring server socket-path resolution (`--socket`, `MUZUWM_SOCKET`, `XDG_RUNTIME_DIR`, `/tmp`).

### Notes

- Explicit non-goals remain unchanged: external `picom` compositing (no built-in compositor), no XPresent, and no XCB migration.

## `0.5.16 (Cheetah project)` (2026-12-26)

### Security & Stability (Audit Fixes)

- **GTK3 Menu `GdkDevice` Refcount Fix (`src/menu.c`):** Removed redundant direct `event->button.device = device` assignment before `gdk_event_set_device()` to prevent `GdkDevice` refcount underflow / potential use-after-free.
- **Modal Move Ungrab Freeze Fix (`src/moveresize.c`):** Passed `CurrentTime` to `XUngrabKeyboard()` / `XUngrabPointer()` on move exit so stale `st->last_x_time` cannot leave input grabbed indefinitely.
- **Drag Coordinate Overflow Guards (`src/moveresize.c`, `src/events.c`):** Clamped `_NET_WM_MOVERESIZE` coordinates to `[-32768, 32768]`, performed `dx`/`dy`/`ddx`/`ddy`/`nx`/`ny` arithmetic in `long` before clamping, and cast `compute_drop_presel()` operands to `double`.
- **Strut List DoS Cap (`src/struts.c`):** Added `STRUT_MAX_ENTRIES` (64) to bound heap usage and reflow cost from untrusted windows setting `_NET_WM_STRUT(_PARTIAL)`.
- **UnmapNotify & Teardown State (`src/moveresize.c`, `src/actions.c`):** Filtered duplicate `UnmapNotify` events by `event` window and skipped `c->frame` during drag loops; cleared stale `drop_target_win`/`drop_presel` and hid `snap_preview` on client teardown.
- **Parser & Input Hardening (`src/theme.c`, `src/beb4u.c`, `src/config_rules.c`):** Validated `font_size` (`isfinite` in `[1, 256]`), replaced `atoi()` with bounded `strtol()` for `cursor_theme_size`, required absolute `XDG_CONFIG_HOME`/`HOME`, added `feof`/`ferror` guards in `discard_rest_of_line()` (fixing `clang --analyze` `[unix.Stream]` warnings), removed dead store in `beb4u.c`, and rejected overlong `match_value` in `rules.conf`.
- **Config & Docs Sync:** Synced `b4u.conf` template (`src/config_gen.c`, `config/b4u.conf`, `tests/test_config_gen.c`) and synced `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, and `SECURITY.md` from `Stable`.

## `0.5.16 (Cheetah project)` (2026-12-25)

### Security & Stability

- **GTK3 X11 Error Handler Fix:** Saved and restored `XSetErrorHandler` around `gtk_init_check()` in `src/theme.c` and `src/menu.c` (and restored `x_error_handler` in `src/main.c`), preventing fatal `gdk_x_error` aborts on benign `BadWindow`/`BadValue` races.
- **Hardened Build Flags (`Makefile`):** Enabled `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, `-Wl,-z,relro,-z,now,-z,noexecstack`, and `-fsanitize=address,undefined` on `make asan`.
- **Modal Move Loop & Drag Safety (`src/moveresize.c`, `src/events.c`):** Rejected concurrent drags, handled `SIGTERM`/`SIGINT` via `poll()`, forwarded background X11 lifecycle events, respected `ignore_unmap`, called `wm_client_teardown()` on destroyed dragged windows, deferred `_MUZU_RELOAD_SETTINGS` during active drags, and restricted `_NET_WM_MOVERESIZE` to active-workspace visible clients.
- **Integer Overflow & Geometry Clamping:** Restored `long` arithmetic and `[1, 16384]` / `[-32768, 32768]` clamping in `ConfigureRequest` (`src/events.c`), clamped `PBaseSize`/`PResizeInc` (`src/client_props.c`), guarded `XMoveResizeWindow` unsigned casts (`src/frame.c`, `src/ewmh.c`), and capped `frame_w <= 16384` in `src/beb4u.c`.
- **BSP Tree Scaling & Safety (`include/bsp.h`, `src/bsp.c`):** Added `BSP_MAX_LEAVES` (256) cap, iterative `bsp_find_leaf`/`bsp_free_subtree`, and cached `w_units`/`h_units` for $O(N)$ `bsp_tree_compute_rects_min()`.
- **UI, Config & Script Hardening:** Destroyed closed GTK3 desktop menu widgets to stop the 62.5 Hz poll loop (`src/main.c`), guarded `XGrabKeyboard()` on `alttab_show()` failure (`src/actions.c`), rejected overlong `exec` commands instead of truncating (`src/config_rules.c`), added `discard_rest_of_line()` in `src/theme.c`, guarded XSync counter sign wraparound (`src/wm_sync.c`), hardened backup/wallpaper handling in `Python/muzuwm_settings.py`, stripped inline `#` comments in `bin/muzu-session`, and switched `run-xephyr.sh` to `mktemp`.

### Removed

- **Removed Updater (`muzu -u` / `Python/muzuwm_updater.py`):** Removed `Python/muzuwm_updater.py`, `-u`/`--update` and `-c`/`--check` from `bin/muzu`, and `muzuwm-updater` from `Makefile` (`--uninstall` now also cleans up `muzuwm-portals.conf`).

## `0.5.13 (Cheetah project)` (2026-12-21)

### Added

- **Single-source `VERSION` (`9d8e6ad`):** `Makefile` compiles `-DMUZUWM_VERSION` from root `VERSION` and installs it to `/etc/muzuwm/VERSION`; `muzuwm --version` / `-v` and `bin/muzu -v` both read from `VERSION` with no hardcoded version literals.
- **Config Generator & Reset CLI (`cde8925`, `7e0d6e4`):** Added `src/config_gen.c` owning canonical templates for `settings.conf`, `shortcuts.conf`, `rules.conf`, and `b4u.conf` (atomic `0600` writes), `muzuwm --gen-config`, and `bin/muzu --reset-config` (with strict target allowlist validation).
- **Theme Manager & Optional GTK3 Backend (`456596d`):** Added `src/theme.c` with neutral **Light** (default `#f5f5f5`) and **Dark** (`#222222`) palettes, `auto` detection from `~/.config/gtk-3.0/settings.ini`, and `USE_GTK3=auto|1|0` build flag in `Makefile`.
- **Standalone `beb4u` Border & Decoration Module (`bcc7f33`):** Added `src/beb4u.c` configured via `~/.config/muzuwm/b4u.conf` (inline `# ...` comment stripping while preserving `#RRGGBB` hex colors). Borderless by default (`enabled_border = 0`, `windowdeco = 0`), with optional `windowdeco = 1` (Windows right-side buttons) and `windowdeco = 2` (macOS left-side buttons).
- **Ported `bspwm` Tree & Geometry Engine (`6e4c1b9`):** Ported `find_neighbor`, `swap_nodes`, `find_fence`/`resize_fence`, `rotate`, `flip`, `balance`, `equalize`, `leaf_at_point`, and `compute_rects_min` from `bspwm` (BSD-2-Clause notice preserved in `src/bsp.c`).
- **`AUTHORS`:** Added project contributors and maintainers file.

### Changed

- **Flat Menu & Theme-Driven UI (`196f510`):** Flattened `src/menu.c` (`0px` square corners, 1px hairline border, solid flat hover fill, normal font weight). Updated `src/alttab.c`, `src/snap_preview.c`, and `bin/muzu-session` wallpaper fallback (`#f5f5f5` / `#222222`) to read from the active theme.
- **Flat `shortcuts.conf` & Mouse Bindings (`8cbb23e`):** Added `MLEFT`/`MRIGHT`/`MMIDDLE` mouse bindings (`Super+MLEFT = move_window`, `Super+MRIGHT = resize_window`, inherited for legacy files) and new `bspwm` actions (`focus_*`, `swap_*`, `rotate_*`, `flip_*`, `balance`, `equalize`).
- **Core WM Wiring (`51e8c72`, `5c93231`, `2ace222`, `6de016d`):** Per-monitor/per-workspace `bsp_trees[MAX_MONITORS][MAX_WORKSPACE_COUNT]`, live `new_window_behavior` (`float`/`tile`) conversion, single-modifier live-preview drag, RandR monitor-disconnect BSP migration, clean-shutdown frame remapping, sticky tiled BSP support across workspaces, and full `mode=tile` window-rule support in float mode.
- **Settings GUI (`3430841`, `628433f`):** Added `theme_mode` / `theme_backend` controls (live dark-theme toggle), **Borders (beb4u)** page backed by `b4u.conf`, and per-page / Reset All buttons calling `muzuwm --gen-config` (recursion-safe fallback).
- **Test Suites (`3ad1c8e`):** Updated `tests/test_runner.sh`, `tests/test_session_install.sh`, and `tests/test_integration_xvfb.sh`.

### Removed

- Removed hardcoded blue-black palette (`#89b4fa`, `#45475a`, `#16161a`, `#1e1e2e`), `Super+F1` / `toggle_tiling_mode`, `tiling_snap_*`, `free_move_*`, `Super+Shift+Drag`, legacy master-stack `layout_calculate()`, and core WM border config keys.

## `0.5.12(12-20-2026)`

### Readiness Status

- **Desktop-ready Xorg session, dynamic BSP tiling & tear-free resize:** Builds on `0.5.11` with D-Bus / XDG portal integration, polkit & Fluid LDE session auto-launch, per-app `rules.conf`, multi-monitor navigation, optional `Super+F1` BSP tiling with drag-to-tile preview, and `_NET_WM_SYNC_REQUEST` resize synchronization.
- **Static GTK theming guidance (zero extra RAM):** Instead of running an always-on settings daemon (`xsettingsd`), configure GTK theme, icons, and fonts statically via `~/.config/gtk-3.0/settings.ini` and `~/.config/gtk-4.0/settings.ini`.
- **Portal runtime dependencies:** Install `xdg-desktop-portal`, `xdg-desktop-portal-gtk`, and `xdg-user-dirs` on Debian/Linux targets for native file-chooser dialogs and standard XDG user directories.
- **Planned companion follow-up:** GUI Settings updates, **Fluid LDE** `setting-manager`, and the dedicated Wallpaper manager are planned as the companion follow-up release.

### Added

- **Session, Portals, Polkit, Fluid LDE & XDG Autostart (`8d5dcd0`):**
  - Synced `DISPLAY`, `XAUTHORITY`, `XDG_CURRENT_DESKTOP=MUZUwm`, and `XDG_SESSION_DESKTOP=muzuwm` into `dbus-update-activation-environment --systemd` (with automatic non-`--systemd` fallback).
  - Added `config/muzuwm-portals.conf` (installed to `/usr/share/xdg-desktop-portal/muzuwm-portals.conf` and cleaned up on `uninstall`) routing `org.freedesktop.impl.portal.FileChooser=gtk`.
  - Added polkit agent auto-detection (`enable_polkit = 1` default, `MUZU_ENABLE_POLKIT` override, duplicate-process guard) supporting `polkit-gnome-authentication-agent-1`, `lxpolkit`, `lxqt-policykit-agent`, and `xfce-polkit`.
  - Added `desktop_shell = auto` (`MUZU_DESKTOP_SHELL` override) to auto-launch **Fluid LDE** (`fluid-session` or `fluid-bar`), or a custom shell binary, or `none`.
  - Added optional XDG autostart via `dex --autostart --environment MUZUwm` controlled by `enable_xdg_autostart = 0` (off by default to preserve ~400 MB boot RAM) and `MUZU_ENABLE_XDG_AUTOSTART`.
- **Multi-Monitor Shortcuts (`372d57f`):**
  - Added `monitor_focus_prev` (`Super+Alt+Left`), `monitor_focus_next` (`Super+Alt+Right`), `monitor_move_prev` (`Super+Alt+Shift+Left`), and `monitor_move_next` (`Super+Alt+Shift+Right`) with relative geometry mapping across monitor workareas.
- **Per-Application Window Rules (`aeea7f5`, `71c6125`):**
  - Added `rules.conf` parser and matcher (`class:`, `instance:`, `title:`) supporting `workspace`, `mode` (`float|tile`), `sticky`, `layer` (`normal|above|below`), `border`, `fullscreen`, `center`, `focus`, and `size` (`WxH`).
  - Wired rules on client manage and live config reload.
- **BSP Tiling, Float-Like-Tile Placement & Drag-to-Tile Preview (`f4b56bb`, `22a8ecf`, `0b124c5`):**
  - Added binary space partitioning (`bsp.c` / `include/bsp.h`) tree layout engine for automatic dynamic tiling splits.
  - Added `Super+F1` (`toggle_tiling_mode`) to toggle per-session BSP tiling mode, `Ctrl+Shift+Arrow` (`free_move_left/right/up/down`) for fine movement, and `new_window_behavior = float` (default; `float` or `tile`).
  - Added float-like-tile smart initial placement and `Super+Drag` / `Super+Shift+Drag` drag-to-tile / snap preview overlays across monitor workareas.
- **`_NET_WM_SYNC_REQUEST` Resize Handshake (`2322830`):**
  - Added XSync (`-lXext`) `_NET_WM_SYNC_REQUEST` counter synchronization during interactive resizing with timeout fallback so GPU-accelerated windows (e.g., WezTerm) repaint cleanly without black edge tearing.
- **Version & Defaults:**
  - Updated `config/muzuwm.conf` defaults (`enable_polkit = 1`, `desktop_shell = auto`, `enable_xdg_autostart = 0`, `new_window_behavior = float`, `Super+F1`, `Ctrl+Shift+Arrow`, `Super+Alt+Arrow` / `Super+Alt+Shift+Arrow`) and bumped `BASE_VERSION` in `bin/muzu` to `0.5.12(12-20-2026)`.

### Removed

- **Legacy Feature Cleanup (`4d0e6fa`):**
  - Removed legacy `mzshell` integration, built-in SSD `titlebar` option, `auto_allowlist`, and `fullscreen_allowlist` config/code paths (while retaining `menu.c` desktop right-click menu).

---

## `0.5.11(12-20-2026)`

### Readiness Status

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
