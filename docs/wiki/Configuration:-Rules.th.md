# Window Rules (`rules.conf`)

กฎรายแอปอยู่ที่ `~/.config/muzuwm/rules.conf` ช่วยให้คุณผสมหน้าต่างแบบ floating และ BSP tiling เข้าด้วยกันได้ตามต้องการ

## ตัวจับคู่ (Matchers)

| ตัวจับคู่ | จับคู่กับ |
| :--- | :--- |
| `class:<value>` | ค่า `WM_CLASS` class ของหน้าต่าง |
| `instance:<value>` | ค่า `WM_CLASS` instance ของหน้าต่าง |
| `title:<value>` | ชื่อหน้าต่าง (title) |
| `role:<value>` | ค่า `WM_WINDOW_ROLE` ของหน้าต่าง |

## คุณสมบัติที่รองรับ

| คุณสมบัติ | ค่าที่ใช้ได้ |
| :--- | :--- |
| `workspace` | หมายเลข workspace (เช่น `2`) |
| `mode` | `float` หรือ `tile` |
| `sticky` | `1` หรือ `0` |
| `layer` | `normal`, `above`, หรือ `below` |
| `border` | `1` หรือ `0` |
| `fullscreen` | `1` หรือ `0` |
| `center` | `1` หรือ `0` |
| `focus` | `1` หรือ `0` |
| `size` | `WxH` (เช่น `720x520`) |

## ตัวอย่าง

```ini
class:Gimp = workspace=2, mode=float, center=1
class:pavucontrol = mode=float, center=1, size=720x520
class:Picture-in-Picture = mode=float, sticky=1, layer=above
instance:scratchterm = mode=float, center=1, size=900x540
```
