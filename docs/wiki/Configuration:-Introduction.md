# Configuration Introduction

All MUZUwm configuration lives as flat, human-readable `.conf` files in `~/.config/muzuwm/`.

| File | Purpose |
| :--- | :--- |
| [`settings.conf`](./Configuration:-Settings.md) | Session options, compositor, Polkit, XKB layouts, workspaces, themes, layout defaults |
| [`shortcuts.conf`](./Configuration:-Shortcuts.md) | Keyboard and mouse bindings (`MODS+KEY = ACTION`) |
| [`rules.conf`](./Configuration:-Rules.md) | Per-application window matching and placement rules |
| [`picom.conf`](./Configuration:-Compositor.md) | Optional external compositor configuration (`picom` v12.5+/v13) |

## Generating Default Configs

Generate atomic (`0600`) default configuration files with:

```sh
muzuwm --gen-config all
```

To reset an individual config back to defaults:

```sh
muzu --reset-config all        # or: settings | shortcuts | rules
```

## Live Reload

MUZUwm supports live configuration reload without restarting your X11 session:

- Via IPC: `muzu msg reload`
- Via X11 atom: `_MUZU_RELOAD_SETTINGS`

## Settings GUI (`muzu -s`)

Launch the built-in zero-GTK `obrender` settings window:

```sh
muzu -s
# alias:
muzu-s
```

`muzuwm-settings` validates options such as `title_layout` (`NLIMCDS`) and saves `settings.conf` atomically.
