<p align="center">
  <img src="muZU.jpg" alt="MUZUwm logo" width="128" height="128">
</p>

# MUZUwm

**A lightweight, hardened hybrid X11 window manager combining floating usability with dynamic BSP tiling.**

> **Current Version:** `0.5.19 (Cheetah project)` · **Branch:** `unstable`

> [!WARNING]
> **Unstable Branch:** This branch receives active development changes and testing updates—it **may not be as stable as the `Stable` branch** and may contain bugs or breaking changes. For daily use, please switch to the **`Stable`** branch.

MUZUwm (`XSABE7/MUZU_windows-manager`) is written in **C11** on top of Xlib, Xrandr, XSync (`libXext`), a ported core of Openbox's **`obrender`** (GPLv2+, `src/obrender/` + 11 Openbox themes under `themes/`), Cairo, PangoCairo, and PangoXft (full Thai UTF-8 shaping). It provides full reparenting Server-Side Decorations (SSD) for non-CSD apps (`ob_theme = Clearlooks-3.4`, `title_layout = NLIMC`), while leaving CSD (`_GTK_FRAME_EXTENTS`), Motif `decor=0`, splash, and shaped windows frameless. It is designed to be fast, minimal, modern, and easy to configure—serving as a standalone X11 window manager.

---

## Why Choose MUZUwm?

Traditional lightweight X11 window managers force a trade-off between **pure floating** simplicity (like Openbox) and **pure tiling** power (like `bspwm`), often leaving you to wire up modern desktop plumbing and XML configs by hand.

MUZUwm gives you the best of both worlds in a small, hardened codebase:

- **Hybrid Floating + BSP Tiling** — Start in comfortable floating mode (with BSP-guided initial placement), switch `new_window_behavior = tile` live, or mix both with per-app window rules (`rules.conf`) and drag-to-tile / snap previews.
- **Zero-Dependency Local IPC (`muzu msg`)** — Built-in `AF_UNIX` socket server (`0600`, `SO_PEERCRED` UID verification, JSON responses) for querying state/workspaces/monitors/clients, reloading config, focusing windows, and dispatching allowlisted WM actions.
- **Tear-Free Modern Resizing** — Built-in `_NET_WM_SYNC_REQUEST` (XSync) resize handshake with stalled-counter timeout fallback prevents black-edge tearing on GPU-accelerated terminals and apps (e.g., WezTerm, Alacritty).
- **Readable `.conf` Files + `obrender` Settings** — Flat, human-friendly config files (`settings.conf`, `shortcuts.conf`, `rules.conf`) with atomic config generation, live reload (`_MUZU_RELOAD_SETTINGS`), and a zero-GTK C/`obrender` settings window (`muzuwm-settings` / `muzu -s`).
- **Modern X11 Session Integration Out of the Box** — Syncs `DISPLAY`/`XAUTHORITY`/`XDG_CURRENT_DESKTOP` to D-Bus, auto-detects a Polkit agent, optionally launches `picom`, supports pure-Xlib startup notification (`XC_watch` cursor), and keeps XDG autostart off by default to preserve low RAM usage.
- **Security & Memory-Safety Hardened** — Compiled with `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX, bounded BSP tree & strut limits, strict property/geometry clamping, and verified by **ASan + UBSan** integration tests.
- **Pure `obrender` Aesthetics** — Openbox theme rendering (`obrender`) for SSD frames and desktop menus with PangoCairo/PangoXft text shaping (full Thai support), zero GTK runtime dependency.

---

## MUZUwm vs. Openbox (and Traditional WMs)

| Feature | Openbox | Pure Tiling WMs (e.g., `bspwm`) | **MUZUwm (`0.5.19`)** |
| :--- | :--- | :--- | :--- |
| **Window Layout** | Pure floating only | Pure tiling (manual rules for float) | **Hybrid Floating + BSP Tiling** (per-monitor / per-workspace) |
| **Edge / Corner Snap & Drag-to-Tile** | Manual XML keybinds | No built-in edge snap | **Live snap & BSP drop preview** |
| **Resize Sync (`_NET_WM_SYNC_REQUEST`)** | Legacy resize behavior | Varies by setup | **Built-in XSync handshake + timeout fallback** |
| **Local IPC Control** | None built-in | `bspc` over UNIX socket | **Built-in `AF_UNIX` JSON IPC (`muzu msg`)** |
| **Configuration Format** | Verbose XML (`rc.xml`, `menu.xml`) | Shell script + IPC (`bspc` / `sxhkd`) | **Flat `.conf` files + live reload + atomic generator** |
| **Settings GUI** | `obconf` (legacy) | None built-in | **Built-in `obrender` Settings (`muzu -s`)** (zero GTK) |
| **Session Plumbing** | Manual `autostart` scripting | Manual `xinitrc` / `autostart` | **Built-in D-Bus sync, portal config, Polkit auto-detect** |
| **Border & Decorations** | Theme engines | Solid border only | **Frameless (apps draw CSD headers)** |
| **Memory & Security Hardening** | Standard C packaging | Minimal checks | **Hardened flags, bounded limits, ASan+UBSan Xvfb suite** |

---

## Switching from Openbox

If you used **Openbox** before, you can switch directly to MUZUwm:

- **Themes still work:** MUZUwm includes a ported `obrender` engine (with XBM and PNG/SVG support via `gdk-pixbuf-2.0`), so your existing `openbox-3/themerc` themes are still usable. Drop them into `~/.themes/<name>/openbox-3/`, `~/.local/share/themes/<name>/openbox-3/`, or `/usr/share/muzuwm/themes/`, then select the theme with `ob_theme = <name>` in `~/.config/muzuwm/settings.conf` (or via `muzu -s`).
- **Keybindings take some time to re-configure:** MUZUwm uses flat `combo = action` lines in `~/.config/muzuwm/shortcuts.conf` instead of Openbox's XML `rc.xml` (`<keybind>`), so custom keybindings must be translated manually.

---

## Features at a Glance

- **Core WM & EWMH (`60` atoms / `55` advertised in `_NET_SUPPORTED`):**
  - Multi-monitor support with XRandR hotplug (`RRScreenChangeNotify` + `RRNotify` CRTC/Output events, `crtc_id` BSP tree remapping, rescuing floating/fullscreen/maximized/off-screen windows to primary monitor) and optional Xinerama fallback (`USE_XINERAMA=auto|1|0`).
  - Workspaces with `_NET_NUMBER_OF_DESKTOPS`, `_NET_CURRENT_DESKTOP`, `_NET_DESKTOP_VIEWPORT`, `_NET_DESKTOP_NAMES`, and `_NET_WM_STRUT_PARTIAL`.
  - Window state & protocol support: `_NET_CLIENT_LIST_STACKING`, `ABOVE`/`BELOW`/`STICKY`/`DEMANDS_ATTENTION`/`SKIP_TASKBAR`/`SKIP_PAGER`/`MODAL`, `_NET_WM_USER_TIME` & `_NET_WM_USER_TIME_WINDOW` focus-stealing prevention, `_NET_REQUEST_FRAME_EXTENTS`, `_NET_MOVERESIZE_WINDOW` (gravity + extents + workarea clamping), `WM_TAKE_FOCUS`, XShape frame sync, and pure-Xlib startup notification (`_NET_STARTUP_ID`, `_NET_STARTUP_INFO_BEGIN`, `_NET_STARTUP_INFO`).
  - Desktop/app compatibility fixes: popup/tooltip suppression (`WIN_TYPE_POPUP`), separate `can_resize` vs `can_fullscreen`, `USPosition`/`PPosition` honoring (including `(0,0)` and negative multi-monitor coordinates), `CWStackMode` (`Above`/`Below`) handling, dynamic `WM_TRANSIENT_FOR` updates, cycle-guarded BFS transient raising, and parent→child modal focus redirection & stacking.
  - `Alt+Tab` switcher (same-app cycling via `Alt+grave`) and global XKB keyboard layout switching.
- **IPC Server & CLI (`src/core/ipc.c`, `bin/muzu`):**
  - Zero-dependency local UNIX socket server (`0600` permissions, `SO_PEERCRED` peer check, control-char rejection) with newline-delimited JSON responses for `version`, `state`, `workspaces`, `monitors`, `clients`, `reload`, `focus <window_id>`, and allowlisted `cmd <action>`.
- **BSP Tree Engine (`src/layout/bsp.c`):** Adapted from `bspwm` (BSD-2-Clause) with `focus_*`, `swap_*`, `rotate_cw`/`rotate_ccw`, `flip_horizontal`/`flip_vertical`, `balance`, `equalize`, and `BSP_MAX_LEAVES` (256) safety cap.
- **Per-Application Window Rules (`rules.conf`):** Match by `class:`, `instance:`, or `title:` to control `workspace`, `mode` (`float|tile`), `sticky`, `layer` (`normal|above|below`), `border`, `fullscreen`, `center`, `focus`, and `size` (`WxH`).
- **Desktop Menu & Theme Engine:** `obrender`-rendered desktop menu and built-in light/dark palette with PangoCairo/PangoXft text shaping (full Thai vowel/tone mark support). Required build dependencies: `pangocairo`, `glib-2.0`, `gdk-pixbuf-2.0`, `pangoxft`, and `xft`.

---

## Build & Install

### Dependencies (Debian / Ubuntu)
```sh
sudo apt install build-essential pkg-config \
  libcairo2-dev libx11-dev libxrandr-dev libxext-dev libxinerama-dev \
  libpango1.0-dev libgdk-pixbuf-2.0-dev libxft-dev xdg-user-dirs
```
*(Optional build flag: `USE_XINERAMA=0` to build without Xinerama fallback.)*

### Compile & Install
```sh
make
sudo make install
```

### Run in Nested Xephyr (Testing) has know bug lag and picom not work on
```sh
./run-xephyr.sh 1280x720
```

### CLI Utilities
```sh
muzu -v                                   # Show version & channel info
muzu -s                                   # Open obrender Settings GUI (alias: muzu-s)
muzu msg [--socket PATH] [--json] <cmd>   # Query/control running WM over UNIX socket IPC
muzu --reset-config [target]              # Reset defaults: all|settings|shortcuts|rules
muzu --uninstall [--dry-run]              # Uninstall MUZUwm (--purge removes user configs)
```

---

## Configuration Files (`~/.config/muzuwm/`)

| File | Purpose |
| :--- | :--- |
| `settings.conf` | Session options, compositor, Polkit, XKB layouts, workspaces, theme, `new_window_behavior`, min window size |
| `shortcuts.conf` | Keyboard & mouse bindings (`MLEFT`/`MRIGHT`/`MMIDDLE`), BSP actions, launchers |
| `rules.conf` | Per-application window matching and placement rules |

Generate default configs directly with:
```sh
muzuwm --gen-config all
```

---

## Default Keybindings

| Shortcut | Action |
| :--- | :--- |
| `Super+Return` | Launch terminal (`wezterm` / `alacritty` / `xterm`) |
| `Super+b` | Launch browser (`x-www-browser` / `firefox` / `google-chrome`) |
| `Super+d` | Launch app launcher (`rofi -show drun`) |
| `Super+q` / `Super+x` | Close focused window |
| `Super+Left` / `Super+Right` | Half-snap / tile left or right |
| `Super+Up` / `Super+m` | Maximize |
| `Super+Down` | Float window |
| `Super+f` | Toggle fullscreen |
| `Super+z` | Minimize |
| `Super+MLEFT` / `Super+MRIGHT` | Move (with snap/BSP preview) / Resize |
| `Alt+Tab` / `Alt+grave` | Window switcher / same-app switcher |
| `Super+1..0` | Recall window slot 1–10 |
| `Super+Ctrl+1..4` | Switch workspace 1–4 |
| `Super+Shift+1..4` | Move window to workspace 1–4 |
| `Super+Page_Up` / `Super+Page_Down` | Previous / Next workspace |
| `Super+Alt+Left/Right` | Focus previous / next monitor |
| `Super+Alt+Shift+Left/Right` | Move window to previous / next monitor |
| `Super+Space` | Cycle keyboard layout |
| `Super+Shift+e` | Log out |

Optional BSP navigation bindings (`focus_*`, `swap_*`, `rotate_*`, `flip_*`, `balance`, `equalize`) are included as commented templates in `shortcuts.conf`.

---

## Verification & Testing

Run the full automated suite (C unit test binaries, Python CLI tests, session install verification, and **Xvfb ASan+UBSan** integration suite including IPC and EWMH checks):

```sh
make all tests
./tests/test_runner.sh
```

Build with AddressSanitizer & UndefinedBehaviorSanitizer directly:
```sh
make asan
```

---

## Roadmap

MUZUwm is currently in **0.5.x (Cheetah)** focusing on core WM stability and hardening:
- **0.6.x (Tiger):** Daily-drivable standalone WM release & early **Fluid LDE** integration
- **0.7.x (Leopard):** Deeper WM–DE integration, replacing external shell tools gradually
- **0.8.x (Snow Leopard):** Performance tuning, polish, and stabilization
- **1.x:** Complete **MUZUwm + Fluid LDE** release & **Visual LDE** editor

---

## Contributing & Community

- [CONTRIBUTING.md](CONTRIBUTING.md) — How to contribute and submit pull requests
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) — Community standards
- [SECURITY.md](SECURITY.md) — Reporting security vulnerabilities
- [Changelog.md](Changelog.md) — Release and change history
- [AUTHORS](AUTHORS) — Contributors and maintainers

## [Discord](https://discord.gg/jc3QngErz8) — Contributors and maintainers place

## License

Licensed under the terms in [LICENSE](LICENSE). BSP tree & geometry algorithms in `src/layout/bsp.c` preserve their original BSD-2-Clause notice.
