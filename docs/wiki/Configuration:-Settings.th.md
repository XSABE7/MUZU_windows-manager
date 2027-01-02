# Settings (`settings.conf`)

ค่าหลักของ MUZUwm อยู่ที่ `~/.config/muzuwm/settings.conf`

## ตัวอย่างค่าเริ่มต้น

```ini
# Optional Features (1 = enabled, 0 = disabled)
enable_compositor = 1
enable_polkit = 1
enable_clipboard = 1
enable_xdg_autostart = 0

# Global Keyboard Layout (shortcut lives in shortcuts.conf as layout_next)
keyboard_layouts = us,th
layout_switch_option = none

# Workspaces & Interaction
workspace_count = 4
enable_alttab = 1
enable_desktop_menu = 1
focus_follows_mouse = 1
new_window_behavior = float

# Default Minimum Window Size (used when an app does not define PMinSize)
min_window_width = 100
min_window_height = 100
window_gap = 0

# Theme Settings
theme_mode = light
enable_ssd = 1
ob_theme = Clearlooks-3.4
title_layout = NLIMC
```

## คำอธิบายแต่ละคีย์

| คีย์ | ค่าเริ่มต้น | หมายเหตุ |
| :--- | :--- | :--- |
| `enable_compositor` | `1` | เปิด compositor ภายนอก (`picom`) |
| `enable_polkit` | `1` | ตรวจหาและเปิด Polkit agent อัตโนมัติ |
| `enable_clipboard` | `1` | เปิดการทำงานร่วมกับ clipboard manager |
| `enable_xdg_autostart` | `0` | ปิดไว้เป็นค่าเริ่มต้นเพื่อประหยัด RAM |
| `keyboard_layouts` | `us,th` | ชุดภาษาคีย์บอร์ด XKB |
| `layout_switch_option` | `none` | ตัวเลือกสลับภาษาแบบ XKB |
| `workspace_count` | `4` | จำนวน workspace (สูงสุด `10`) |
| `enable_alttab` | `1` | เปิด Alt+Tab switcher ด้วย `obrender` |
| `enable_desktop_menu` | `1` | เปิดเมนูเดสก์ท็อปด้วย `obrender` |
| `focus_follows_mouse` | `1` | โฟกัสหน้าต่างตามตำแหน่งเมาส์ |
| `new_window_behavior` | `float` | `float` หรือ `tile` |
| `min_window_width` / `height` | `100` | ขนาดขั้นต่ำเมื่อแอปไม่ได้กำหนด `PMinSize` |
| `window_gap` | `0` | ช่องว่างระหว่างหน้าต่างที่ tile |
| `theme_mode` | `light` | `light` หรือ `dark` |
| `enable_ssd` | `1` | `1` = เปิด Openbox SSD, `0` = ไร้กรอบ |
| `ob_theme` | `Clearlooks-3.4` | ชื่อธีมใน `themes/` หรือโฟลเดอร์ธีมผู้ใช้ |
| `title_layout` | `NLIMC` | ลำดับปุ่มบนแถบชื่อ; รองรับ `NLIMCDS` (เพิ่มปุ่ม `S` สำหรับ shade) |

## คีย์อนิเมชันรุ่นถัดไป <sup>Since: next release</sup>

> [!NOTE]
> คีย์กลุ่มนี้มีอยู่เฉพาะบน branch `unstable` ในตอนนี้ และจะรวมเข้าในรุ่นถัดไปหลัง `LTS 5.20`

| คีย์ | ค่าเริ่มต้น | ค่าที่รองรับ |
| :--- | :--- | :--- |
| `enable_animations` | `1` | `1` (เปิด) หรือ `0` (ปิด) |
| `animation_preset` | `hyprland` | `hyprland`, `subtle`, `snappy`, หรือ `off` |

ดูรายละเอียดการสร้างกฎ `picom v13` ได้ที่ [Compositor & อนิเมชัน](./Configuration:-Compositor.md)
