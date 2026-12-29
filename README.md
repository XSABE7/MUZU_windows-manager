<p align="center">
  <img src="muZU.jpg" alt="MUZUwm logo" width="128" height="128">
</p>

# MUZUwm

**A lightweight, hardened hybrid X11 window manager combining floating usability with dynamic BSP tiling.**

> **Current Version:** `0.5.16 (Cheetah project)` · **Branch:** `unstable`

> [!WARNING]
> **Unstable Branch:** This branch receives active development changes and testing updates—it **may not be as stable as the `Stable` branch** and may contain bugs or breaking changes. For daily use, please switch to the **`Stable`** branch.

MUZUwm (`XSABE7/MUZU_windows-manager`) is written in **C11** on top of Xlib, Xrandr, XSync (`libXext`), Cairo, and optional GTK3. It is designed to be fast, minimal, modern, and easy to configure—serving both as a standalone X11 window manager (paired with tools like `rofi` or `tint2`) and as the core WM for the upcoming **Fluid LDE** desktop environment.

---

## Why Choose MUZUwm?

Traditional lightweight X11 window managers force a trade-off between **pure floating** simplicity (like Openbox) and **pure tiling** power (like `bspwm`), often leaving you to wire up modern desktop plumbing and XML configs by hand.

MUZUwm gives you the best of both worlds in a small, hardened codebase:

- **Hybrid Floating + BSP Tiling** — Start in comfortable floating mode (with BSP-guided initial placement), switch `new_window_behavior = tile` live, or mix both with per-app window rules (`rules.conf`) and drag-to-tile / snap previews.
- **Tear-Free Modern Resizing** — Built-in `_NET_WM_SYNC_REQUEST` (XSync) resize handshake with stalled-counter timeout fallback prevents black-edge tearing on GPU-accelerated terminals and apps (e.g., WezTerm, Alacritty).
- **Readable `.conf` Files + GUI Settings** — Flat, human-friendly config files (`settings.conf`, `shortcuts.conf`, `rules.conf`, `b4u.conf`) with atomic config generation, live reload (`_MUZU_RELOAD_SETTINGS`), and a built-in GTK3 Preferences GUI (`muzuwm-settings` / `muzu -s`).
- **Modern X11 Session Integration Out of the Box** — Syncs `DISPLAY`/`XAUTHORITY`/`XDG_CURRENT_DESKTOP` to D-Bus, ships `xdg-desktop-portal` routing (`muzuwm-portals.conf`), auto-detects a Polkit agent, optionally launches `picom`, and keeps XDG autostart off by default to preserve low RAM usage.
- **Security & Memory-Safety Hardened** — Compiled with `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX, bounded BSP tree & strut limits, strict property/geometry clamping, and verified by **ASan + UBSan** integration tests.
- **Modular & Clean Aesthetics (`beb4u` + Theme Engine)** — Neutral Light/Dark palettes (optional GTK3 theme sampling) and a standalone border/decoration module (`beb4u`) that defaults to clean borderless windows, with optional Windows (right) or macOS (left) button layouts.

---

## MUZUwm vs. Openbox (and Traditional WMs)

| Feature | Openbox | Pure Tiling WMs (e.g., `bspwm`) | **MUZUwm (`0.5.16`)** |
| :--- | :--- | :--- | :--- |
| **Window Layout** | Pure floating only | Pure tiling (manual rules for float) | **Hybrid Floating + BSP Tiling** (per-monitor / per-workspace) |
| **Edge / Corner Snap & Drag-to-Tile** | Manual XML keybinds | No built-in edge snap | **Live snap & BSP drop preview** |
| **Resize Sync (`_NET_WM_SYNC_REQUEST`)** | Legacy resize behavior | Varies by setup | **Built-in XSync handshake + timeout fallback** |
| **Configuration Format** | Verbose XML (`rc.xml`, `menu.xml`) | Shell script + IPC (`bspc` / `sxhkd`) | **Flat `.conf` files + live reload + atomic generator** |
| **Settings GUI** | `obconf` (legacy) | None built-in | **Built-in GTK3 Settings (`muzu -s`)** with backup/restore |
| **Session Plumbing** | Manual `autostart` scripting | Manual `xinitrc` / `autostart` | **Built-in D-Bus sync, portal config, Polkit auto-detect** |
| **Border & Decorations** | Theme engines | Solid border only | **Borderless default + `beb4u` (Windows/macOS buttons)** |
| **Memory & Security Hardening** | Standard C packaging | Minimal checks | **Hardened flags, bounded limits, ASan+UBSan Xvfb CI suite** |

---

## Features at a Glance

- **Core WM & EWMH:** Full multi-monitor support (RandR disconnect migration), workspaces, `_NET_WM_STRUT_PARTIAL`, `_NET_CLIENT_LIST_STACKING`, `ABOVE`/`BELOW`/`STICKY`/`DEMANDS_ATTENTION`/`SKIP_*`, `WM_TAKE_FOCUS`, `Alt+Tab` switcher (same-app cycling via `Alt+grave`), and global XKB keyboard layout switching.
- **BSP Tree Engine:** Adapted from `bspwm` (BSD-2-Clause) with `focus_*`, `swap_*`, `rotate_cw`/`rotate_ccw`, `flip_horizontal`/`flip_vertical`, `balance`, `equalize`, and `BSP_MAX_LEAVES` (256) safety cap.
- **Per-Application Window Rules (`rules.conf`):** Match by `class:`, `instance:`, or `title:` to control `workspace`, `mode` (`float|tile`), `sticky`, `layer` (`normal|above|below`), `border`, `fullscreen`, `center`, `focus`, and `size` (`WxH`).
- **Desktop Menu & Theme Engine:** Flat neutral Light (`#f5f5f5`) and Dark (`#222222`) themes with `theme_backend = auto|cairo|gtk3` (`USE_GTK3=auto|1|0` at build time).

---

## Build & Install

### Dependencies (Debian / Ubuntu)
```sh
sudo apt install build-essential pkg-config \
  libcairo2-dev libx11-dev libxrandr-dev libxext-dev libgtk-3-dev \
  xdg-desktop-portal xdg-desktop-portal-gtk xdg-user-dirs
```
*(To build without GTK3, pass `USE_GTK3=0` to `make`.)*

### Compile & Install
```sh
make
sudo make install
```

### Run in Nested Xephyr (Testing)
```sh
./run-xephyr.sh 1280x720
```

### CLI Utilities
```sh
muzu -v                      # Show version & channel info
muzu -s                      # Open GTK3 Settings GUI (alias: muzu-s)
muzu --reset-config [target] # Reset defaults: all|settings|shortcuts|rules|b4u
muzu --uninstall [--dry-run] # Uninstall MUZUwm (--purge removes user configs)
```

---

## Configuration Files (`~/.config/muzuwm/`)

| File | Purpose |
| :--- | :--- |
| `settings.conf` | Session options, compositor, Polkit, XKB layouts, workspaces, theme, `new_window_behavior`, min window size |
| `shortcuts.conf` | Keyboard & mouse bindings (`MLEFT`/`MRIGHT`/`MMIDDLE`), BSP actions, launchers |
| `rules.conf` | Per-application window matching and placement rules |
| `b4u.conf` | `beb4u` border enable/width/colors and optional `windowdeco` (`0`=none, `1`=Windows, `2`=macOS) |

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

Run the full automated suite (C unit tests, Python GUI tests, session install verification, and **Xvfb ASan+UBSan** integration suite):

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

Licensed under the terms in [LICENSE](LICENSE). BSP tree & geometry algorithms in `src/bsp.c` preserve their original BSD-2-Clause notice.
