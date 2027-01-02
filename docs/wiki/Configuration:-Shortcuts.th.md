# Shortcuts (`shortcuts.conf`)

การผูกคีย์ลัดและปุ่มเมาส์ใช้รูปแบบบรรทัดเดียวใน `~/.config/muzuwm/shortcuts.conf`:

```ini
MODS+KEY = ACTION
```

## Modifiers และปุ่มเมาส์

- **Modifiers:** `Super`, `Alt`, `Ctrl`, `Shift`
- **ปุ่มเมาส์:** `MLEFT`, `MRIGHT`, `MMIDDLE`

## Actions ที่รองรับ

- คำสั่งจัดการหน้าต่างในตัว (close, maximize, float, fullscreen, minimize, `toggle_shade`, `layout_next`, สลับ workspace/monitor)
- คำสั่งจัดการต้นไม้ BSP (`focus_west`/`east`/`north`/`south`, `swap_west`/`east`/`north`/`south`, `rotate_cw`/`ccw`, `flip_horizontal`/`vertical`, `balance`, `equalize`)
- รันคำสั่ง shell ด้วย `exec <cmd>`

> [!WARNING]
> `exec` ใช้ได้เฉพาะใน `shortcuts.conf` เท่านั้น **ไม่อนุญาต** ให้สั่งผ่าน IPC (`muzu msg cmd`)

## ตัวอย่าง

```ini
Super+s = toggle_shade
Super+Alt+h = focus_west
Super+Alt+j = focus_south
Super+Alt+k = focus_north
Super+Alt+l = focus_east
Super+Shift+b = balance
Super+Return = exec wezterm
```

ดูรายการคีย์ลัดเริ่มต้นทั้งหมดได้ที่ [คีย์ลัด](./Keybindings.md)
