# MUZUwm vs. Openbox (and Pure Tiling WMs)

Traditional lightweight X11 window managers force a trade-off between **pure floating** simplicity (like Openbox) and **pure tiling** power (like `bspwm`), often leaving you to wire up modern desktop plumbing and verbose XML configs by hand.

MUZUwm combines both workflows in a small, hardened C11 codebase.

## Feature Comparison

| Feature | Openbox | Pure Tiling (`bspwm`) | **MUZUwm (`LTS 5.20`)** |
| :--- | :--- | :--- | :--- |
| **Window Layout** | Pure floating only | Pure tiling | **Hybrid Floating + BSP Tiling** (per-monitor / per-workspace) |
| **Snap & Edge Resistance** | Edge resistance only | No built-in snap | **Live snap + BSP drop preview + 10px floating resistance (`Shift` bypass)** |
| **Window Shading** | Frame-level shading | None | **Frame-level shading (`_NET_WM_STATE_SHADED`, optional `S` button)** |
| **Resize Sync (XSync)** | Legacy resize | Varies by setup | **Built-in `_NET_WM_SYNC_REQUEST` handshake + 120 ms fallback** |
| **Hung-App Prompt** | Confirmation dialog | None built-in | **Non-blocking `obrender` Wait / Force Kill dialog (`_NET_WM_PING`)** |
| **Local IPC Control** | None built-in | `bspc` over UNIX socket | **Built-in `AF_UNIX` JSON IPC (`muzu msg`, `get_tree`, `subscribe`)** |
| **Configuration Format** | Verbose XML (`rc.xml`) | Shell + `bspc`/`sxhkd` | **Flat `.conf` files + live reload + atomic generator** |
| **Settings GUI** | `obconf` (legacy) | None built-in | **Built-in zero-GTK `obrender` Settings (`muzu -s`)** |
| **Localization** | GNU `gettext` (`po/*.po`) | None | **GNU `gettext` (`po/th.po` Thai first, Openbox-style workflow)** |
| **Border & Decorations** | `obrender` themes | Solid border only | **Reparenting `obrender` SSD (CSD/Motif/shaped stay frameless)** |
| **Memory & Security** | Standard C packaging | Minimal checks | **Hardened flags, bounded limits, Xvfb ASan+UBSan suite** |

## Why Choose MUZUwm?

- **Hybrid Floating + BSP Tiling** — Start in comfortable floating mode (with BSP-guided initial placement and 10px edge resistance), switch `new_window_behavior = tile` live, or mix both with per-app rules in `rules.conf` and drag-to-tile / snap previews.
- **Zero-Dependency Local IPC (`muzu msg`)** — Built-in `AF_UNIX` socket server (`0600`, `SO_PEERCRED`) for querying state, `get_tree`, subscribing to live events, reloading config, focusing/pinging windows, and dispatching allowlisted WM actions.
- **Tear-Free Modern Resizing** — `_NET_WM_SYNC_REQUEST` (XSync) handshake with a 120 ms timeout fallback prevents black-edge tearing on GPU-accelerated apps (e.g., WezTerm, Alacritty).
- **Readable `.conf` Files + `obrender` Settings** — Flat config files (`settings.conf`, `shortcuts.conf`, `rules.conf`), live reload (`_MUZU_RELOAD_SETTINGS`), and a standalone zero-GTK settings GUI (`muzu -s`).
- **Thai-First GNU `gettext` Localization** — Shared `"muzuwm"` textdomain (`po/th.po`) for both `muzuwm` and `muzuwm-settings`, with UTF-8-boundary-safe Thai title truncation.
- **Modern X11 Session Integration** — Syncs `DISPLAY`/`XAUTHORITY`/`XDG_CURRENT_DESKTOP` to D-Bus, auto-detects a Polkit agent, optionally launches `picom`, supports pure-Xlib startup notification (`XC_watch`), and keeps XDG autostart off by default to minimize RAM usage.
- **Hardened First LTS** — Compiled with `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX, bounded BSP & strut limits, and verified by Xvfb ASan + UBSan integration tests.
- **Pure `obrender` Aesthetics** — Openbox theme rendering (11 bundled themes) for SSD frames, desktop menus, Alt+Tab switcher, and hung-app confirmation dialog with `pangoxft`/`xft` text shaping.
