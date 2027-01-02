# Keybindings

MUZUwm's default shortcuts live in `~/.config/muzuwm/shortcuts.conf`. See [Shortcuts Configuration](./Configuration:-Shortcuts.md) for syntax and customization.

## Default Shortcuts

| Shortcut | Action |
| :--- | :--- |
| ++super+return++ | Launch terminal (`wezterm` / `alacritty` / `xterm`) |
| ++super+b++ | Launch browser (`x-www-browser` / `firefox` / `google-chrome`) |
| ++super+e++ | Launch file manager (`thunar` / `pcmanfm` / `nautilus`) |
| ++super+d++ | Launch app launcher (`rofi -show drun` / `xfce4-appfinder` / `dmenu_run`) |
| ++super+v++ | Toggle clipboard history (`copyq` / `xfce4-popup-clipman`) |
| ++super+q++ / ++super+x++ | Close focused window (opens `obrender` prompt if unresponsive) |
| ++super+left++ / ++super+right++ | Half-snap / tile left or right |
| ++super+up++ / ++super+m++ | Maximize |
| ++super+down++ | Float window |
| ++super+f++ | Toggle fullscreen |
| ++super+z++ | Minimize |
| `Super+MLEFT` / `Super+MRIGHT` | Move (snap/BSP preview + 10px resistance) / Resize |
| ++alt+tab++ / ++alt+grave++ | Window switcher / same-app switcher |
| `Super+1..0` | Recall window slot 1–10 |
| `Super+Ctrl+1..4` | Switch workspace 1–4 |
| `Super+Shift+1..4` | Move window to workspace 1–4 |
| ++super+page-up++ / ++super+page-down++ | Previous / Next workspace |
| ++super+alt+left++ / ++super+alt+right++ | Focus previous / next monitor |
| ++super+alt+shift+left++ / ++super+alt+shift+right++ | Move window to previous / next monitor |
| ++super+space++ | Cycle keyboard layout (`layout_next`) |
| ++print++ / ++shift+print++ / ++alt+print++ | Screenshot (region / full screen / active window) |
| `XF86AudioRaise/Lower/Mute` | Adjust or mute audio via `wpctl` or `pactl` |
| ++super+shift+e++ | Log out |

> [!TIP]
> Hold ++shift++ while dragging a floating window (`Super+MLEFT`) to bypass the 10px edge resistance.

## Optional Bindings

You can bind additional window, shading, and BSP tree actions in `shortcuts.conf`:

- `toggle_shade` — Shade / unshade the active window frame
- `focus_west`, `focus_east`, `focus_north`, `focus_south` — Move focus in the BSP tree
- `swap_west`, `swap_east`, `swap_north`, `swap_south` — Swap nodes in the BSP tree
- `rotate_cw`, `rotate_ccw` — Rotate the active BSP split subtree
- `flip_horizontal`, `flip_vertical` — Flip the active BSP split subtree
- `balance`, `equalize` — Rebalance or equalize BSP split ratios
