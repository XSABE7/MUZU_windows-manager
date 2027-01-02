# บทนำการตั้งค่า

ไฟล์คอนฟิกทั้งหมดของ MUZUwm เป็นไฟล์ `.conf` แบบเรียบ อ่านง่าย อยู่ที่ `~/.config/muzuwm/`

| ไฟล์ | หน้าที่ |
| :--- | :--- |
| [`settings.conf`](./Configuration:-Settings.md) | ตัวเลือก session, compositor, Polkit, XKB layouts, workspaces, ธีม และพฤติกรรมหน้าต่าง |
| [`shortcuts.conf`](./Configuration:-Shortcuts.md) | คีย์ลัดและปุ่มเมาส์ (`MODS+KEY = ACTION`) |
| [`rules.conf`](./Configuration:-Rules.md) | กฎจับคู่และจัดวางหน้าต่างรายแอป |
| [`picom.conf`](./Configuration:-Compositor.md) | คอนฟิกสำหรับ compositor ภายนอก (`picom` v12.5+/v13) |

## สร้างไฟล์คอนฟิกเริ่มต้น

สร้างไฟล์คอนฟิกเริ่มต้นแบบ atomic (สิทธิ์ `0600`):

```sh
muzuwm --gen-config all
```

รีเซ็ตไฟล์คอนฟิกกลับเป็นค่าเริ่มต้น:

```sh
muzu --reset-config all        # หรือ: settings | shortcuts | rules
```

## โหลดคอนฟิกใหม่แบบสด (Live Reload)

MUZUwm โหลดคอนฟิกใหม่ได้ทันทีโดยไม่ต้องปิด session X11:

- ผ่าน IPC: `muzu msg reload`
- ผ่าน X11 atom: `_MUZU_RELOAD_SETTINGS`

## หน้าตั้งค่า GUI (`muzu -s`)

เปิดหน้าตั้งค่า `obrender` ไร้ GTK ในตัว:

```sh
muzu -s
# alias:
muzu-s
```

`muzuwm-settings` ตรวจสอบความถูกต้องของค่า เช่น `title_layout` (`NLIMCDS`) และบันทึก `settings.conf` แบบ atomic
