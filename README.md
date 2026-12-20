# MUZUwm

Lightweight, floating-by-default X11 Window Manager written in C11 (`Xlib`, `Xext`, `Xcursor`, `Xrandr`, `Cairo`).

MUZUwm focuses strictly on core window management, EWMH/ICCCM compliance, multi-monitor snapping, multi-workspace support, and external shell/panel interoperability (`_NET_WM_STRUT_PARTIAL`, `_NET_WORKAREA`, `_NET_CLIENT_LIST`, `_NET_CLIENT_LIST_STACKING`). Desktop panels, app launchers, docks, and compositors are intentionally kept out of the WM core — optional GPU window animations are provided via an external `picom` config (`config/picom.conf`) while keeping UI/notification animations decoupled.

A full desktop environment is planned to layer on top of MUZUwm in the future: **Fluid LDE — Fast, Lean, Unique, IDeal Light Desktop Environment**.

See [Changelog.md](Changelog.md) for release notes and readiness status, and [doc-for-dev/](doc-for-dev/) for maintainer rules and guidelines (TH / EN).

---

## Core Features

- **Floating by Default & Hybrid Snapping:** Windows open floating at their natural size; snap resizable windows left/right (50/50) or fullscreen via keyboard or mouse drag with live snap preview.
- **Click-to-Focus, Focus-Follows-Mouse & Focus Borders:** Supports both click-to-focus (replaying clicks to clients) and pointer focus-follows-mouse (`focus_follows_mouse = 1` by default), with configurable focused/unfocused border colors (`border_width`, `focus_border_color`, `unfocus_border_color`).
- **XRandR Multi-Monitor & Per-Monitor Struts:** Detects connected monitors via `XRandR` (`RRScreenChangeNotify`), calculates per-monitor insets/snap zones, and respects external panel/dock struts.
- **Multi-Workspace Support:** Configurable workspaces (`workspace_count = 4` by default, up to 10) with `_NET_NUMBER_OF_DESKTOPS`, `_NET_CURRENT_DESKTOP`, and `_NET_WM_DESKTOP`.
- **Borderless Client, CSD & EWMH Support:** Exposes `_NET_SUPPORTED`, `_NET_SUPPORTING_WM_CHECK`, `_NET_WM_NAME`, `_NET_ACTIVE_WINDOW`, `_NET_CLIENT_LIST`, `_NET_CLIENT_LIST_STACKING`, `_NET_WORKAREA`, `_NET_FRAME_EXTENTS`, `_NET_WM_ALLOWED_ACTIONS`, `_NET_WM_STATE` (`_NET_WM_STATE_FOCUSED`, maximized, fullscreen, hidden, `ABOVE`/`BELOW` layers with transient inheritance, `STICKY` with `_NET_WM_DESKTOP = 0xFFFFFFFF`, `DEMANDS_ATTENTION` separated from ICCCM `XUrgencyHint`, `SKIP_TASKBAR`/`SKIP_PAGER`), `WM_CHANGE_STATE`, `_NET_WM_MOVERESIZE`, `_NET_CLOSE_WINDOW`, `_NET_WM_WINDOW_TYPE`, and `WM_TRANSIENT_FOR` dialog stacking — supporting CSD/Electron/GTK titlebar controls and border dragging with direct pointer delivery on focused windows.
- **ICCCM Resize Limits & Workarea Clamping:** Honors application `WM_NORMAL_HINTS` (`PMinSize`, `PMaxSize`, `PBaseSize`, `PResizeInc`) when specified, falls back to configurable `min_window_width` / `min_window_height` (default `100x100`) when `PMinSize` is omitted, and clamps interactive resizing and `ConfigureRequest` inside all four edges of the active monitor workarea.
- **Optional `picom` v12.5+ Compositor & `_MUZU_WS_SLIDE`:** Ships a minimal v12.5+/v13-compatible `config/picom.conf` (fade-only app animations + horizontal `_MUZU_WS_SLIDE` workspace slide illusion, excluding Fluid LDE/panels/menus/notifications from `picom` animations). `muzu-session` launches `picom` optionally when installed (`enable_compositor = 1 | 0`, or `MUZU_ENABLE_COMPOSITOR=0` env override).
- **Built-in Clean Log Out:** Exit cleanly back to the display manager without killing Xorg via the desktop right-click menu (`Log Out`) or **`Super + Shift + e`** (`logout` / `exit` / `quit` shortcut action).
- **On-Demand External SSD Titlebar Protocol:** Borderless by default (`enabled=0`); an external desktop environment/shell (such as **Fluid LDE** or `xprop`) can live-toggle Server-Side Decoration titlebars, colors, typography, height, and declarative window buttons (`none`, `circle`, `symbol`, `text`) via the X11 root property `_MUZU_TITLEBAR_CONFIG` while automatically skipping CSD and fullscreen windows.
- **Optional `Alt+Tab` / `Alt+\`` Switcher:** Built-in Cairo window switcher (including intra-app switching with `Alt+\``), toggleable via `enable_alttab = 1 | 0` in config.
- **Toggleable Desktop Context Menu:** Right-clicking empty desktop space opens quick actions (`Terminal`, `Internet`, `Settings`, `Log Out`). Can be disabled (`enable_desktop_menu = 0`) when using **Fluid LDE** or another desktop shell.
- **Terminal Settings, Updater & Unified `muzu` CLI:** Pure-black terminal TUI utilities (`muzuwm-settings` / `muzu-s`, `muzuwm-updater`) and unified `muzu` CLI (`muzu -u`, `muzu -c`, `muzu -s`, `muzu -v`, `muzu --uninstall`) supporting updates from GitHub `Stable` and `unstable`.
- **Configurable Rules & Shortcuts:** Per-class `fullscreen_allowlist`, startup `auto_allowlist`, `shortcuts.conf`, and `muzuwm.conf` / `settings.conf`.

---

## Controls

### Mouse

| Action | Description |
| :--- | :--- |
| `Super + Left-Drag` | Move floating window; drag to left, right, or top screen edge to snap |
| `Super + Right-Drag` | Resize resizable window |
| `Desktop Right-Click` | Open desktop context menu (`Terminal`, `Internet`, `Settings`) |

### Default Shortcuts (`config/muzuwm.conf` / `~/.config/muzuwm/shortcuts.conf`)

| Shortcut | Action |
| :--- | :--- |
| `Super + Left` / `Right` | Snap window to left / right half (`tile_left` / `tile_right`) |
| `Super + Up` / `Super + m` | Toggle maximize (`maximize`, respects panels & borders) |
| `Super + Down` | Restore to floating (`float`) |
| `Super + q` / `Super + x` | Close focused window (`close_window`) |
| `Super + z` | Minimize / iconify focused window (`minimize`) |
| `Super + Shift + e` | Cleanly log out of MUZUwm (`logout` / `exit` / `quit`) |
| `Super + 1..0` | Recall / focus client slot |
| `Super + Return` | Launch terminal (`wezterm` / `alacritty` / `xterm`) |
| `Super + b` | Launch browser |
| `Super + Ctrl + 1..4` | Switch to workspace 1..4 (`workspace_1..4`) |
| `Super + Shift + 1..4` | Move focused window to workspace 1..4 (`move_workspace_1..4`) |
| `Super + Page_Up` / `Page_Down` | Switch to previous / next workspace (`workspace_prev` / `workspace_next`) |
| `Alt + Tab` / `Alt + Shift + Tab` | Cycle applications when `enable_alttab = 1` |
| `Alt + \`` / `Alt + Shift + \`` | Cycle windows within the active application when `enable_alttab = 1` |

---

## Configuration

MUZUwm checks `~/.config/muzuwm/settings.conf`, `~/.config/muzuwm/muzuwm.conf`, and `/etc/muzuwm/muzuwm.conf`:

- `enable_alttab = 1` — Enable (`1`) or disable (`0`) the built-in `Alt+Tab` / `Alt+\`` switcher.
- `workspace_count = 4` — Number of virtual desktops (`1` to `10`).
- `focus_follows_mouse = 1` — Enable (`1`) or disable (`0`) pointer focus-follows-mouse (click-to-focus is always active).
- `enable_desktop_menu = 1` — Enable (`1`) or disable (`0`) the desktop right-click menu.
- `enable_compositor = 1` — Enable (`1`) or disable (`0`) optional `picom` launch in `muzu-session` (can also be overridden via `MUZU_ENABLE_COMPOSITOR=0|1`).
- `border_width = 2` — Window border width in pixels (`0` to `16`).
- `min_window_width = 100` — Default minimum window width when an app omits `PMinSize` (`1` to `4096`).
- `min_window_height = 100` — Default minimum window height when an app omits `PMinSize` (`1` to `4096`).
- `focus_border_color = #89b4fa` — Focused window border hex color.
- `unfocus_border_color = #45475a` — Unfocused window border hex color.
- `keyboard_layouts = us,th` — Global XKB layouts applied across all apps (`setxkbmap`).
- `layout_switch_option = super_space` — Global language switch key across all apps (`super_space` -> `grp:win_space_toggle`, or `grp:alt_shift_toggle`, `grp:caps_toggle`, `grp:ctrl_shift_toggle`, `none`).
- `~/.config/muzuwm/shortcuts.conf` — Custom keybindings (`none` to unbind).
- `~/.config/muzuwm/fullscreen_allowlist` — Window classes/titles to maximize automatically on map.
- `~/.config/muzuwm/auto_allowlist` — Commands to run at WM startup.

### External Titlebar Protocol

MUZUwm runs **borderless by default** (`enabled=0`). External desktop environments and shells (such as **Fluid LDE**) can live-toggle and style SSD titlebars by setting the newline-delimited `UTF8_STRING` root property `_MUZU_TITLEBAR_CONFIG` (advertised in `_NET_SUPPORTED`, max 8192 bytes). Client-Side Decorated windows (`_GTK_FRAME_EXTENTS` or Motif `decorations=0`), docks, splashes, and fullscreen windows are skipped automatically, and no window buttons are drawn unless explicitly declared in `buttons`.

Enable and theme titlebars live with `xprop`:

```bash
xprop -root -f _MUZU_TITLEBAR_CONFIG 8u -set _MUZU_TITLEBAR_CONFIG $'enabled=1\nheight=28\nbg_focus=#1e1e2e\nbg_unfocus=#181825\nfg_focus=#cdd6f4\nfg_unfocus=#6c7086\nborder_color=#313244\ntitle_align=left\nbutton_side=right\nbutton_style=circle\nbuttons=minimize,maximize,close\nbtn_close_color=#f38ba8\nbtn_max_color=#a6e3a1\nbtn_min_color=#f9e2af'
```

Return to borderless mode live by deleting the property (or setting `enabled=0`):

```bash
xprop -root -remove _MUZU_TITLEBAR_CONFIG
```

Supported `_MUZU_TITLEBAR_CONFIG` keys:
- **Toggle & Layout:** `enabled` (`0`/`1`), `height` (`18`–`48`, default `28`), `show_title` (`0`/`1`), `title_align` (`left` | `center`), `font_family` (default `sans-serif`), `font_size` (`8.0`–`20.0`, default `11.0`)
- **Theme Colors (`#RRGGBB`):** `bg_focus`, `bg_unfocus`, `fg_focus`, `fg_unfocus`, `border_color`, `btn_close_color`, `btn_max_color`, `btn_min_color`, `btn_unfocus_color`, `btn_disabled_color`
- **Declarative Buttons:** `buttons` (comma-separated subset of `close,maximize,minimize`, empty by default), `button_side` (`left` | `right`), `button_style` (`none` | `circle` | `symbol` | `text`; defaults to `circle` when `buttons` is non-empty), `button_size` (`8`–`24`), `button_spacing` (`16`–`40`), `btn_close_label`, `btn_max_label`, `btn_min_label` (used with `button_style=text`)

MUZUwm publishes live status (`enabled`, `height`, `framed_clients`) to the root property `_MUZU_TITLEBAR_STATE`:

```bash
xprop -root _MUZU_TITLEBAR_STATE
```

---

## Build & Install

### Dependencies

- **Debian / Ubuntu:** `build-essential pkg-config libcairo2-dev libx11-dev libxext-dev libxcursor-dev libxrandr-dev libfontconfig1-dev`
- **Arch Linux:** `base-devel pkgconf cairo libx11 libxext libxcursor libxrandr fontconfig`
- **Fedora:** `@development-tools pkgconf-pkg-config cairo-devel libX11-devel libXext-devel libXcursor-devel libXrandr-devel fontconfig-devel`

### Compile

```bash
make clean && make
```

With AddressSanitizer:

```bash
make asan
```

### Install / Uninstall

```bash
sudo make install
sudo make uninstall
```

`make install` installs `muzuwm`, `muzu-session`, `muzu`, `muzu-s`, `muzuwm-settings`, `muzuwm-updater`, `/usr/share/xsessions/muzuwm.desktop`, and `/etc/muzuwm/muzuwm.conf`.

### CLI (`muzu` / `muzu-s`)

```bash
muzu -s                 # Open MUZUwm Settings (or run: muzu-s)
muzu -c                 # Check GitHub Stable & unstable versions
muzu -u                 # Open interactive MUZUwm Updater (GitHub Stable / unstable)
muzu -u Stable          # Build & install directly from GitHub Stable
muzu -u unstable        # Build & install directly from GitHub unstable
muzu -v                 # Show installed MUZUwm version and channel
muzu --uninstall        # Uninstall MUZUwm (--purge to also remove user config/cache)
muzu --help             # Show CLI usage
```

---

## Testing

Run a nested X11 test session:

```bash
./run-xephyr.sh 1280x700            # Nested Xephyr with -glamor + picom log
./run-xephyr.sh --no-picom          # Nested Xephyr without compositor
./run-xephyr.sh --no-glamor --no-picom
```

Run the automated unit + Xvfb ASan/UBSan integration test suite:

```bash
bash tests/test_runner.sh
```

Run the headless Xvfb integration suite directly (requires `Xvfb`):

```bash
bash tests/test_integration_xvfb.sh
```

---

## Codebase (`src/`)

- `main.c` — Signals, X11 startup/shutdown lifecycle, existing-window discovery, and `poll()` event loop
- `atoms.c` — Single-roundtrip `XInternAtoms()` cache (`WmAtoms`) and `_NET_SUPPORTED` builder
- `frame.c` — SSD frame attach/detach, border/geometry sync, synthetic `ConfigureNotify`, and `_MUZU_TITLEBAR_CONFIG` reload
- `actions.c` — Client lifecycle, focus/grabs/drag, layout reflow, workspace actions, overlays, and XKB/app spawning
- `events.c` — X11 and `XRandR` event dispatch handlers
- `wm.c` — Client tracking and layout/snap geometry
- `client_props.c` — `WM_NORMAL_HINTS`, `_NET_WM_WINDOW_TYPE`, `WM_TRANSIENT_FOR`, CSD, and fullscreen capability checks
- `ewmh.c` — EWMH `ClientMessage` state resolution, fullscreen transitions, and active window/desktop helpers
- `monitors.c` — `XRandR` multi-monitor detection and per-monitor strut mapping
- `workspace.c` — Multi-workspace switching, client moving, and EWMH desktop publishing
- `config_rules.c` — Config files, `enable_alttab`, `workspace_count`, allowlists, and shortcut matching
- `struts.c` — `_NET_WM_STRUT` / `_NET_WM_STRUT_PARTIAL` and per-desktop `_NET_WORKAREA` calculation
- `snap_preview.c` — Edge-snap preview overlay
- `alttab.c` — Optional `Alt+Tab` / `Alt+\`` switcher HUD
- `menu.c` — Desktop right-click menu
- `titlebar.c` — Declarative on-demand SSD titlebar config parser, hit-testing, and Cairo renderer

---

## Maintainers & Contributing

Maintainer rules, code header requirements, communication channels, and collaboration guidelines are documented in [`doc-for-dev/`](doc-for-dev/):

- [English](doc-for-dev/rules-and-guidelines-for-muzuwm-maintainers-en.md)
- [ภาษาไทย](doc-for-dev/rules-and-guidelines-for-muzuwm-maintainers%20TH.md)

## Support & Community

- Discord: https://discord.gg/jc3QngErz8

---

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see [LICENSE](LICENSE). Based on concepts from **tinywm** and **Openbox**.
