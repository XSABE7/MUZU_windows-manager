# Architecture

MUZUwm (`LTS 5.20` on `Stable`) consists of **47 C source files, 31 headers, and 11 themes**.  
On `unstable` <sup>Since: next release</sup>, the new `anim_config` module adds `src/config/anim_config.c` and `include/anim_config.h` (**48 C files, 32 `include/` headers**).

## Modules

| Module | Files | Responsibility |
| :--- | :--- | :--- |
| `src/core/` | `main.c`, `wm.c`, `atoms.c`, `i18n.c`, `ipc.c`, `ping.c`, `wm_sync.c`, `startup_notify.c`, `colormap.c`, `session.c`, `wm_selection.c`, `xi2.c` | Main poll loop, 84 X11/EWMH atoms (69 supported), GNU gettext init, `AF_UNIX` IPC, `_NET_WM_PING`, XSync, startup notify, `WM_S0`, XSMP, XI2. |
| `src/eventcore/` | `events.c`, `events_keys.c`, `events_pointer.c`, `events_property.c`, `events_ewmh.c` | X11 event routing, shortcuts, focus-follows-mouse, property sync, ICCCM 4.1.4 synthetic `UnmapNotify`, EWMH ClientMessages. |
| `src/actions/` | `actions.c`, `actions_client.c`, `actions_layout.c`, `actions_stack.c` | Window lifecycle, shade/maximize/fullscreen, hung-app prompt trigger, BSP reflow, group-transient modal stacking & focus. |
| `src/client/` | `client_props.c`, `ewmh.c`, `frame.c`, `framerender.c`, `moveresize.c` | UTF-8-safe Thai title truncation, desktop layout/icon geometry/visible name, `obrender` reparenting SSD + shade, 10px edge resistance, keyboard moveresize (9/10). |
| `src/layout/` | `bsp.c`, `monitors.c`, `workspace.c`, `struts.c` | `bspwm`-derived BSP tree (256-leaf cap), XRandR + Xinerama fallback, workspaces (max 10), struts (64-entry cap). |
| `src/ui/` | `theme.c`, `menu.c`, `alttab.c`, `prompt.c`, `snap_preview.c` | Zero-GTK `obrender` menu, Alt+Tab switcher, non-blocking hung-app Wait/Force Kill dialog, snap/BSP drop overlays. |
| `src/config/` | `config_rules.c`, `config_gen.c` *(+ `anim_config.c` <sup>Since: next release</sup>)* | `settings.conf`, `shortcuts.conf`, `rules.conf` parsers and atomic `0600` config template generator. |
| `src/obrender/` | `color.c`, `gradient.c`, `render.c`, `font.c`, `mask.c`, `image.c`, `button.c`, `instance.c`, `theme.c` | Ported Openbox theme engine (11 themes under `themes/`, PNG/SVG via `gdk-pixbuf-2.0`, `pangoxft`/`xft` shaping). |
| `src/settings/` | `muzuwm_settings.c` | Standalone zero-GTK C11/`obrender` Settings GUI (`muzu -s`) validating `title_layout` (`NLIMCDS`) and saving atomically. |

## Security & Hardening

- Compiled with `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX.
- Strict property/geometry clamping, bounded BSP leaves (`256`), bounded struts (`64`), `0600` `AF_UNIX` IPC socket with `SO_PEERCRED` peer check.
- Verified with AddressSanitizer + UndefinedBehaviorSanitizer integration checks under Xvfb.

## Licensing Notes

- BSP tree & geometry algorithms in `src/layout/bsp.c` preserve their **BSD-2-Clause** notice.
- Ported `obrender` engine under `src/obrender/` is **GPLv2+**.
- See [LICENSE](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/LICENSE) for full repository terms.
