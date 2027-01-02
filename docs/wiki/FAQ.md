# FAQ

## Is MUZUwm X11 or Wayland?

MUZUwm is strictly a standalone **X11** window manager (C11 / Xlib / Xrandr / XSync / `obrender`). It is focused on speed, stability, and low RAM usage on Xorg.

## Do my Openbox themes work in MUZUwm?

Yes. MUZUwm includes a ported `obrender` theme engine (with XBM and PNG/SVG support via `gdk-pixbuf-2.0`). Place your existing `openbox-3/themerc` theme in `~/.themes/<name>/openbox-3/`, `~/.local/share/themes/<name>/openbox-3/`, or `/usr/share/muzuwm/themes/`, then set `ob_theme = <name>` in `settings.conf` or via `muzu -s`. See [Themes](./Configuration:-Themes.md).

## Why is compositing disabled in `run-xephyr.sh`?

`picom`'s GLX backend has known rendering glitches inside nested Xephyr windows. On a real Xorg session, `picom` works normally — see [Compositor & Animations](./Configuration:-Compositor.md).

## What happens when an app stops responding?

When you close an unresponsive window (e.g., ++super+q++), MUZUwm sends an asynchronous `_NET_WM_PING` probe and displays a non-blocking `obrender` **Wait / Force Kill** confirmation dialog without freezing the rest of the window manager.

## What is the difference between `Stable` and `unstable`?

- **`Stable`:** Daily-drivable `MUZUwm LTS 5.20` release receiving security and stability backports.
- **`unstable`:** Active development branch with upcoming features (such as the `anim_config` / `picom v13` animation generator marked `next release` in these docs). It may contain bugs or breaking changes.

## Does MUZUwm require GTK3, Cairo, or Pixman?

No. The WM, desktop menu, Alt+Tab switcher, hung-app prompt, and `muzuwm-settings` GUI are rendered with `obrender` + `pangoxft`/`xft` + `gdk-pixbuf-2.0` + `glib-2.0` with **zero GTK3/Cairo/PangoCairo/Pixman runtime dependencies**.
