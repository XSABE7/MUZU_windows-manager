# Roadmap และชุมชน

MUZUwm มุ่งเน้นการเป็น standalone X11 window manager ที่เร็ว เสถียร และดูแลรักษาง่าย:

- **`LTS 5.20` (ปัจจุบัน — LTS ตัวแรก):** X11 WM สำหรับใช้งานจริงประจำวัน พร้อม reparenting `obrender` SSD (ไร้ GTK3/Cairo/Pixman), 84 EWMH atoms / 69 advertised, window shading, floating edge resistance, EWMH keyboard move/resize, `obrender` dialog ยืนยันปิดแอปค้าง และ GNU `gettext` ภาษาไทยก่อน (`po/th.po`) รองรับ backport security/stability
- **`0.6.0`:** ชุดอนิเมชันเต็มรูปแบบบน X11 (สไตล์ Hyprland บน X11) และการขัดเกลารูปลักษณ์
- **`0.7.x+`:** เมนูและสคริปต์แบบไดนามิกผ่าน JSON IPC (`get_tree` + `subscribe`), keychains, ปรับจูนประสิทธิภาพ และเพิ่มไฟล์แปลภาษาจากชุมชน (`po/*.po`)
- **`1.x`:** รุ่นสมบูรณ์ของ hybrid X11 window manager แบบ standalone

## ชุมชนและเอกสารโครงการ

- [Discord](https://discord.gg/jc3QngErz8) — พื้นที่พูดคุยของผู้ร่วมพัฒนาและผู้ใช้
- [CONTRIBUTING.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/CONTRIBUTING.md)
- [CODE_OF_CONDUCT.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/CODE_OF_CONDUCT.md)
- [SECURITY.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/SECURITY.md)
- [Changelog.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/Changelog.md)
- [AUTHORS](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/AUTHORS)
- [LICENSE](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/LICENSE)
