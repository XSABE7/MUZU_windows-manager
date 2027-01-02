# Shortcuts (`shortcuts.conf`)

Keyboard and mouse bindings use a flat format in `~/.config/muzuwm/shortcuts.conf`:

```ini
MODS+KEY = ACTION
```

## Modifiers & Mouse Buttons

- **Modifiers:** `Super`, `Alt`, `Ctrl`, `Shift`
- **Mouse buttons:** `MLEFT`, `MRIGHT`, `MMIDDLE`

## Supported Actions

- Built-in window management actions (close, maximize, float, fullscreen, minimize, `toggle_shade`, `layout_next`, workspace/monitor switches)
- BSP tree actions (`focus_west`/`east`/`north`/`south`, `swap_west`/`east`/`north`/`south`, `rotate_cw`/`ccw`, `flip_horizontal`/`vertical`, `balance`, `equalize`)
- Arbitrary shell commands via `exec <cmd>`

> [!WARNING]
> Shell `exec` is supported in `shortcuts.conf`, **not** via IPC (`muzu msg cmd`).

## Example

```ini
Super+s = toggle_shade
Super+Alt+h = focus_west
Super+Alt+j = focus_south
Super+Alt+k = focus_north
Super+Alt+l = focus_east
Super+Shift+b = balance
Super+Return = exec wezterm
```

For the full list of default bindings, see [Keybindings](./Keybindings.md).
