- **เพิ่ม** `case ClientMessage:` **ใน** `main.c`**:** ตอนนี้มีแค่การส่ง `WM_DELETE_WINDOW` ออกไป แต่ยังไม่รับ `ClientMessage` กลับมา ทำให้เวลาคลิกชื่อแอปบน Taskbar/Dock ภายนอก (`_NET_ACTIVE_WINDOW`) หรือกดปุ่ม Fullscreen ใน YouTube/VLC (`_NET_WM_STATE`) ตัว WM จะไม่ตอบสนอง
- **รองรับหลายหน้าจอด้วย** `XRandR`**:** เปลี่ยนจากการอ่านขนาดจอรวมผ่าน `DisplayWidth`/`DisplayHeight` เป็นการดึงพิกัดและขนาดแยกตาม Monitor เพื่อให้การ Snap และ `_NET_WORKAREA` ไม่กางข้าม 2 จอ
- **รองรับ** `WM_TRANSIENT_FOR` **และ** `_NET_WM_WINDOW_TYPE`**:** เพื่อให้หน้าต่าง Dialog (เช่น หน้าต่าง Save File, Pop-up แจ้งเตือน) ลอยอยู่เหนือหน้าต่างแม่อย่างถูกต้อง และไม่เผลอเอา Dock/Notification/Splash Screen มาใส่ Titlebar หรือ Snap รวมกับแอปปกติ
- **เปิดใช้งาน Workspace เต็มรูปแบบ:** ต่อยอดตัวแปร `current_workspace` ที่เตรียมไว้ใน `LayoutConfig` ให้สลับโต๊ะทำงาน ย้ายหน้าต่างข้ามโต๊ะ และประกาศ `_NET_NUMBER_OF_DESKTOPS` / `_NET_CURRENT_DESKTOP` ให้ Bar ภายนอกอ่านได้



### เหตุผลที่ยังไม่ควรลงแรงกับ Theme Engine เต็มรูป

- **ของเดิมมีฐานครบเกือบหมดแล้ว:** ใน `include/wm.h` คุณมี `struct GtkTheme` (`bg_titlebar`, `fg_titlebar`, `accent_color`, `bg_surface`, `border_color`, `font_family`, `font_size`) ที่ส่งเข้าไปใช้ใน `titlebar.c`, `menu.c` และ `alttab.c` อยู่แล้ว แถม `muzuwm_[settings.py](http://settings.py)` ก็สแกนธีมจาก `/usr/share/themes` และ `~/.themes` ให้แล้วด้วย
- **ผลตอบแทนต่อแรงที่ลงไป (ROI) ต่ำ:** การเขียน parser สำหรับ `themerc` (แบบ Openbox), CSS หรือระบบโหลดรูปภาพ/SVG มาทำปุ่มหน้าต่าง จะเพิ่มความซับซ้อนและจุดเสี่ยงเรื่อง memory leak ใน C11 เยอะมาก ทั้งที่แอปยุคใหม่ส่วนใหญ่ (GTK4, Electron, Chrome) เป็น CSD ที่วาดกรอบตัวเองอยู่แล้ว — Theme Engine ของ WM จะมีผลแค่กับหน้าต่าง SSD, เมนูคลิกขวา และ `Alt+Tab` เท่านั้น
- **คอขวดของ MUZUwm ยังอยู่ที่ WM Core:** ตอนนี้สิ่งที่ทำให้ MUZUwm ยังแพ้ Openbox/XFWM4 ในการใช้งานจริงคือ `ClientMessage`, `XRandR` (หลายจอ), `WM_TRANSIENT_FOR` และ `Workspace` ไม่ใช่เรื่องหน้าตา

### ทางเลือกที่แนะนำ (ได้ฟีล Theme Engine โดยโค้ด C ไม่บวม)

แทนที่จะทำ Engine แยก ให้ขยาย `GtkTheme` และ `muzuwm.conf` เพิ่มแค่พารามิเตอร์ที่ส่งผลต่อการวาดของ Cairo โดยตรง:

- **เพิ่ม Geometry & Layout Tokens:** เช่น `titlebar_height`, `border_width`, `corner_radius` และ `button_layout` (เช่น ซ้ายแบบ macOS หรือขวาแบบดั้งเดิม)
- **แยก Preset ไว้ฝั่ง Python (**`muzuwm_[settings.py](http://settings.py)`**):** ให้ตัว Settings จัดการชุดสีสำเร็จรูป (เช่น Catppuccin, Nord, Gruvbox) แล้วเขียนค่าสีลง config พร้อมส่ง `_MUZU_RELOAD_SETTINGS` มาให้ WM วาดใหม่ — ฝั่ง C แค่อ่านค่าตัวเลขกับสีเพิ่มไม่กี่บรรทัด แต่ผู้ใช้เปลี่ยนลุคได้หลากหลายทันที