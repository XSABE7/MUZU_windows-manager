# Themes (`obrender`)

MUZUwm includes a ported core of Openbox's **`obrender`** engine (GPLv2+, `src/obrender/`) with XBM and PNG/SVG support via `gdk-pixbuf-2.0` and `pangoxft`/`xft` text shaping.

## Bundled Themes (11)

All 11 themes are stored under `themes/`:

- `Artwiz-boxed`
- `Bear2`
- `Clearlooks`
- `Clearlooks-3.4` *(default)*
- `Clearlooks-Olive`
- `Mikachu`
- `Natura`
- `Onyx`
- `Onyx-Citrus`
- `Orang`
- `Syscrash`

## Installing Custom Openbox Themes

1. Place your `openbox-3/themerc` theme in one of:
   - `~/.themes/<name>/openbox-3/`
   - `~/.local/share/themes/<name>/openbox-3/`
   - `/usr/share/muzuwm/themes/`
2. Set `ob_theme = <name>` in `~/.config/muzuwm/settings.conf` or select it in `muzu -s`.
3. Run `muzu msg reload` to apply live.

## Server-Side Decorations (SSD)

- Non-CSD apps receive reparenting `obrender` SSD frames (`enable_ssd = 1`).
- CSD (`_GTK_FRAME_EXTENTS`), Motif `decor=0`, splash, and shaped windows remain frameless.
- Customize button order with `title_layout = NLIMC` (or `NLIMCDS` to show the `S` shade button).
