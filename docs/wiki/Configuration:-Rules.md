# Window Rules (`rules.conf`)

Per-application window rules live in `~/.config/muzuwm/rules.conf`. They let you mix floating and BSP tiling behavior seamlessly.

## Matchers

| Matcher | Matches |
| :--- | :--- |
| `class:<value>` | Window `WM_CLASS` class |
| `instance:<value>` | Window `WM_CLASS` instance |
| `title:<value>` | Window title |
| `role:<value>` | Window `WM_WINDOW_ROLE` |

## Supported Properties

| Property | Values |
| :--- | :--- |
| `workspace` | Workspace number (e.g., `2`) |
| `mode` | `float` or `tile` |
| `sticky` | `1` or `0` |
| `layer` | `normal`, `above`, or `below` |
| `border` | `1` or `0` |
| `fullscreen` | `1` or `0` |
| `center` | `1` or `0` |
| `focus` | `1` or `0` |
| `size` | `WxH` (e.g., `720x520`) |

## Examples

```ini
class:Gimp = workspace=2, mode=float, center=1
class:pavucontrol = mode=float, center=1, size=720x520
class:Picture-in-Picture = mode=float, sticky=1, layer=above
instance:scratchterm = mode=float, center=1, size=900x540
```
