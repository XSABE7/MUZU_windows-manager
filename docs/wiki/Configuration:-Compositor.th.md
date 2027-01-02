# Compositor & อนิเมชัน (`picom.conf`)

MUZUwm ทำงานร่วมกับ compositor ภายนอกอย่าง **`picom` (v12.5+ / v13)** เมื่อเปิด `enable_compositor = 1` ใน [settings.conf](./Configuration:-Settings.md)

## จุดสำคัญใน `picom.conf` เริ่มต้น

- `backend = "glx"` และ `vsync = false` (ลดปัญหาบน Intel HD 4000 / WezTerm / Xephyr — หากพบภาพฉีกบน Xorg จริงสามารถปรับ `vsync = true` ได้)
- `detect-rounded-corners = false`, `corner-radius = 12`, เงานุ่ม และ `dual_kawase` background blur
- กฎเลื่อน workspace ที่ขับเคลื่อนด้วย property **`_MUZU_WS_SLIDE`** (`slide_out_left`, `slide_out_right`, `slide_in_right`, `slide_in_left`)
- ยกเว้นเมนู, tooltips, dnd, dock, desktop, notification, เงา/blur ของ `_GTK_FRAME_EXTENTS@` และหน้าต่าง fullscreen

> [!NOTE]
> `run-xephyr.sh` ปิด compositor ไว้เป็นค่าเริ่มต้นเนื่องจาก GLX backend ของ `picom` มีปัญหาการแสดงผลใน Xephyr

## ระบบอนิเมชันอัตโนมัติรุ่นถัดไป <sup>Since: next release</sup>

> [!NOTE]
> ฟีเจอร์ในส่วนนี้ยังอยู่บน branch `unstable` เท่านั้น และยังไม่รวมอยู่ใน `LTS 5.20` (`Stable`)

โมดูล `anim_config` (`src/config/anim_config.c`) สร้างกฎ `picom v13` จาก `enable_animations` และ `animation_preset` (`hyprland`, `subtle`, `snappy`, `off`):

- **คำสั่ง CLI:** `muzuwm --gen-picom-config`
- **Animation leaves:** `windows_in`, `windows_out`, `windows_move`, `workspaces`, `minimize`, `shade`, `fade`
- **Window hint property:** ส่ง `_MUZU_ANIM_HINT` ระหว่างการเปลี่ยนสถานะและล้างค่าเก่าออกอัตโนมัติ
- **ลำดับความสำคัญ:** หากมี `picom.conf` ที่ผู้ใช้จัดการเองอยู่แล้ว `anim_config_sync_picom_dir()` จะไม่เขียนทับ
