# ธีม (`obrender`)

MUZUwm ใช้แกนหลักของ **`obrender`** ที่พอร์ตจาก Openbox (GPLv2+, `src/obrender/`) รองรับ XBM และ PNG/SVG ผ่าน `gdk-pixbuf-2.0` พร้อมการจัดรูปตัวอักษรด้วย `pangoxft`/`xft`

## ธีมที่มาพร้อมระบบ (11 ธีม)

ธีมทั้ง 11 ธีมอยู่ในโฟลเดอร์ `themes/`:

- `Artwiz-boxed`
- `Bear2`
- `Clearlooks`
- `Clearlooks-3.4` *(ค่าเริ่มต้น)*
- `Clearlooks-Olive`
- `Mikachu`
- `Natura`
- `Onyx`
- `Onyx-Citrus`
- `Orang`
- `Syscrash`

## การติดตั้งธีม Openbox เพิ่มเติม

1. วางโฟลเดอร์ธีม `openbox-3/themerc` ไว้ที่ตำแหน่งใดตำแหน่งหนึ่ง:
   - `~/.themes/<name>/openbox-3/`
   - `~/.local/share/themes/<name>/openbox-3/`
   - `/usr/share/muzuwm/themes/`
2. ตั้งค่า `ob_theme = <name>` ใน `~/.config/muzuwm/settings.conf` หรือเลือกผ่าน `muzu -s`
3. รัน `muzu msg reload` เพื่อใช้งานทันที

## กรอบหน้าต่าง SSD (Server-Side Decorations)

- แอปทั่วไปที่ไม่ใช่ CSD จะได้เฟรม `obrender` SSD แบบ reparenting (`enable_ssd = 1`)
- หน้าต่างแบบ CSD (`_GTK_FRAME_EXTENTS`), Motif `decor=0`, splash และ shaped windows จะคงสถานะไร้กรอบ
- ปรับลำดับปุ่มได้ด้วย `title_layout = NLIMC` (หรือ `NLIMCDS` เพื่อแสดงปุ่ม `S` สำหรับ shade)
