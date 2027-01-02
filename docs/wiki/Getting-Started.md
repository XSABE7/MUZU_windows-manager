# Getting Started

MUZUwm (`LTS 5.20`) is a lightweight, hardened standalone hybrid X11 window manager written in C11 on top of Xlib, Xrandr, XSync (`libXext`), and Openbox's ported `obrender` engine (with `pangoxft`, `xft`, `gdk-pixbuf-2.0`, and `glib-2.0` — zero GTK3/Cairo/PangoCairo/Pixman runtime dependencies).

> [!IMPORTANT]
> **First LTS Release:** `MUZUwm LTS 5.20` is the first Long-Term Support release on the `Stable` branch. Security and stability backports are documented in [SECURITY.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/SECURITY.md).

## Dependencies (Debian / Ubuntu)

```sh
sudo apt install build-essential pkg-config gettext \
  libx11-dev libxrandr-dev libxext-dev libxinerama-dev \
  libpango1.0-dev libgdk-pixbuf-2.0-dev libxft-dev xdg-user-dirs
```

Optional build flags passed to `make`:

| Flag | Default | Purpose |
| :--- | :--- | :--- |
| `USE_XINERAMA=0` | `auto` | Disable Xinerama multi-monitor fallback |
| `USE_SM=0` | enabled | Disable XSMP session management support |
| `USE_XI2=0` | enabled | Disable XInput2 integration |

## Compile & Install

```sh
make
sudo make install
```

To build with AddressSanitizer and UndefinedBehaviorSanitizer for debugging, see [Testing](./Development:-Testing.md).

## Run in Nested Xephyr

You can test MUZUwm safely inside a nested X11 window without leaving your current desktop session:

```sh
./run-xephyr.sh 1280x720
```

> [!NOTE]
> `picom`'s GLX backend has known glitches inside nested Xephyr, so `run-xephyr.sh` disables compositing by default.

## CLI Utilities

```sh
muzu -v                                   # Show version & channel info (MUZUwm LTS 5.20)
muzu -s                                   # Open obrender Settings GUI (alias: muzu-s)
muzu msg [--socket PATH] [--json] <cmd>   # Query/control running WM over UNIX socket IPC
muzu --reset-config [target]              # Reset defaults: all|settings|shortcuts|rules
muzu --uninstall [--dry-run]              # Uninstall MUZUwm (--purge removes user configs)
```

For full IPC commands and examples, see [IPC, `muzu msg`](./IPC.md).

## Switching from Openbox

If you already use **Openbox**, moving to MUZUwm is straightforward:

- **Themes work directly:** MUZUwm ships a ported `obrender` engine (supporting XBM and PNG/SVG via `gdk-pixbuf-2.0`). Copy existing `openbox-3/themerc` themes into `~/.themes/<name>/openbox-3/`, `~/.local/share/themes/<name>/openbox-3/`, or `/usr/share/muzuwm/themes/`, then set `ob_theme = <name>` in `~/.config/muzuwm/settings.conf` (or via `muzu -s`). See [Themes](./Configuration:-Themes.md).
- **Keybindings use flat `.conf` files:** Instead of Openbox's verbose XML `rc.xml` (`<keybind>`), MUZUwm reads `MODS+KEY = ACTION` lines from `~/.config/muzuwm/shortcuts.conf`. Custom shortcuts must be translated manually. See [Shortcuts](./Configuration:-Shortcuts.md).

## Next Steps

- Learn the default [Keybindings](./Keybindings.md)
- Explore [Workspaces and Monitors](./Workspaces-and-Monitors.md)
- Configure [Settings](./Configuration:-Settings.md), [Shortcuts](./Configuration:-Shortcuts.md), and [Window Rules](./Configuration:-Rules.md)
- Switch the UI language with [Localization (i18n)](./Localization.md)
