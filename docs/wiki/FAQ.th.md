# คำถามที่พบบ่อย (FAQ)

## MUZUwm เป็น X11 หรือ Wayland?

MUZUwm เป็น **X11** window manager แบบ standalone โดยเฉพาะ (C11 / Xlib / Xrandr / XSync / `obrender`) มุ่งเน้นความเร็ว ความเสถียร และกิน RAM ต่ำบน Xorg

## ใช้ธีม Openbox เดิมได้ไหม?

ได้ครับ MUZUwm มีเอนจิน `obrender` ที่พอร์ตมาในตัว (รองรับ XBM และ PNG/SVG ผ่าน `gdk-pixbuf-2.0`) นำธีม `openbox-3/themerc` ไปวางที่ `~/.themes/<name>/openbox-3/`, `~/.local/share/themes/<name>/openbox-3/`, หรือ `/usr/share/muzuwm/themes/` แล้วตั้ง `ob_theme = <name>` ใน `settings.conf` หรือผ่าน `muzu -s` ดูเพิ่มเติมที่ [ธีม (obrender)](./Configuration:-Themes.md)

## ทำไม `run-xephyr.sh` ถึงปิด compositor ไว้?

backend GLX ของ `picom` มีปัญหาการแสดงผลเมื่อรันในหน้าต่าง Xephyr ซ้อนกัน บน Xorg จริงสามารถเปิด `picom` ได้ปกติ ดูที่ [Compositor & อนิเมชัน](./Configuration:-Compositor.md)

## เกิดอะไรขึ้นเมื่อแอปค้างและไม่ตอบสนอง?

เมื่อคุณสั่งปิดหน้าต่างที่ค้าง (เช่น ++super+q++) MUZUwm จะส่ง `_NET_WM_PING` แบบไม่บล็อก และเปิดหน้าต่าง `obrender` ให้เลือก **Wait / Force Kill** โดยที่หน้าต่างอื่น ๆ ยังใช้งานต่อได้ปกติ

## Branch `Stable` กับ `unstable` ต่างกันอย่างไร?

- **`Stable`:** รุ่น `MUZUwm LTS 5.20` สำหรับใช้งานจริงประจำวัน รับเฉพาะ security และ stability backports
- **`unstable`:** Branch พัฒนาที่มีฟีเจอร์ใหม่ล่วงหน้า (เช่น ระบบ `anim_config` / `picom v13` ที่ติดป้าย `next release` ในคู่มือนี้) อาจยังมีบั๊กหรือการเปลี่ยนแปลงที่กระทบของเดิม

## MUZUwm ต้องใช้ GTK3, Cairo หรือ Pixman หรือไม่?

ไม่ต้องครับ ทั้งตัว WM, เมนูเดสก์ท็อป, Alt+Tab, dialog แอปค้าง และโปรแกรมตั้งค่า `muzuwm-settings` วาดด้วย `obrender` + `pangoxft`/`xft` + `gdk-pixbuf-2.0` + `glib-2.0` โดย **ไร้ dependency GTK3/Cairo/PangoCairo/Pixman**
