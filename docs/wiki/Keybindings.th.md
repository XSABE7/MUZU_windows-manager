# คีย์ลัดเริ่มต้น

คีย์ลัดเริ่มต้นของ MUZUwm อยู่ที่ `~/.config/muzuwm/shortcuts.conf` ดูรูปแบบการเขียนและปรับแต่งได้ที่ [การตั้งค่า Shortcuts](./Configuration:-Shortcuts.md)

## ตารางคีย์ลัดเริ่มต้น

| คีย์ลัด | การทำงาน |
| :--- | :--- |
| ++super+return++ | เปิด terminal (`wezterm` / `alacritty` / `xterm`) |
| ++super+b++ | เปิด browser (`x-www-browser` / `firefox` / `google-chrome`) |
| ++super+e++ | เปิด file manager (`thunar` / `pcmanfm` / `nautilus`) |
| ++super+d++ | เปิด app launcher (`rofi -show drun` / `xfce4-appfinder` / `dmenu_run`) |
| ++super+v++ | เปิด clipboard history (`copyq` / `xfce4-popup-clipman`) |
| ++super+q++ / ++super+x++ | ปิดหน้าต่างที่โฟกัส (ขึ้น dialog ถามถ้าแอปค้าง) |
| ++super+left++ / ++super+right++ | จัดครึ่งซ้าย / ครึ่งขวา (tile/snap) |
| ++super+up++ / ++super+m++ | ขยายเต็มพื้นที่ (maximize) |
| ++super+down++ | เปลี่ยนเป็น float |
| ++super+f++ | สลับ fullscreen |
| ++super+z++ | ย่อหน้าต่าง (minimize) |
| `Super+MLEFT` / `Super+MRIGHT` | ลากย้าย (snap/BSP preview + resistance 10px) / ลากปรับขนาด |
| ++alt+tab++ / ++alt+grave++ | สลับหน้าต่าง / สลับหน้าต่างในแอปเดียวกัน |
| `Super+1..0` | เรียกคืน window slot 1–10 |
| `Super+Ctrl+1..4` | สลับไป workspace 1–4 |
| `Super+Shift+1..4` | ย้ายหน้าต่างไป workspace 1–4 |
| ++super+page-up++ / ++super+page-down++ | workspace ก่อนหน้า / ถัดไป |
| ++super+alt+left++ / ++super+alt+right++ | ย้ายโฟกัสไปจอที่แล้ว / จอถัดไป |
| ++super+alt+shift+left++ / ++super+alt+shift+right++ | ย้ายหน้าต่างไปจอที่แล้ว / จอถัดไป |
| ++super+space++ | สลับภาษาคีย์บอร์ด (`layout_next`) |
| ++print++ / ++shift+print++ / ++alt+print++ | จับภาพหน้าจอ (region / เต็มจอ / หน้าต่างปัจจุบัน) |
| `XF86AudioRaise/Lower/Mute` | ปรับ/ปิดเสียงผ่าน `wpctl` หรือ `pactl` |
| ++super+shift+e++ | ออกจากระบบ (logout) |

> [!TIP]
> กด ++shift++ ค้างขณะลากหน้าต่างแบบ floating (`Super+MLEFT`) เพื่อข้ามแรงต้านขอบจอ/ขอบหน้าต่าง 10px

## Action เสริมที่ผูกเพิ่มได้

คุณสามารถเพิ่มคำสั่งเหล่านี้ลงใน `shortcuts.conf` ได้:

- `toggle_shade` — พับ/กางเฟรมหน้าต่าง (shade / unshade)
- `focus_west`, `focus_east`, `focus_north`, `focus_south` — ย้ายโฟกัสในต้นไม้ BSP
- `swap_west`, `swap_east`, `swap_north`, `swap_south` — สลับตำแหน่งหน้าต่างในต้นไม้ BSP
- `rotate_cw`, `rotate_ccw` — หมุน subtree ของ BSP
- `flip_horizontal`, `flip_vertical` — กลับด้าน subtree ของ BSP
- `balance`, `equalize` — ปรับสมดุลหรือแบ่งสัดส่วน BSP ให้เท่ากัน
