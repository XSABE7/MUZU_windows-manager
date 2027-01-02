# เริ่มต้นใช้งาน

MUZUwm (`LTS 5.20`) คือ X11 Window Manager ขนาดเบาและเน้นความปลอดภัยแบบ standalone ที่เขียนด้วยภาษา C11 บน Xlib, Xrandr, XSync (`libXext`) และเอนจิน `obrender` ที่พอร์ตจาก Openbox (ใช้ `pangoxft`, `xft`, `gdk-pixbuf-2.0`, และ `glib-2.0` — ไร้ dependency GTK3/Cairo/PangoCairo/Pixman ตอนรัน)

> [!IMPORTANT]
> **รุ่น LTS ตัวแรก:** `MUZUwm LTS 5.20` คือรุ่น Long-Term Support ตัวแรกบน branch `Stable` ดูนโยบายการ backport ด้านความปลอดภัยและความเสถียรได้ที่ [SECURITY.md](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/SECURITY.md)

## Dependencies (Debian / Ubuntu)

```sh
sudo apt install build-essential pkg-config gettext \
  libx11-dev libxrandr-dev libxext-dev libxinerama-dev \
  libpango1.0-dev libgdk-pixbuf-2.0-dev libxft-dev xdg-user-dirs
```

ตัวเลือกเสริมตอนสั่ง `make`:

| ตัวเลือก | ค่าเริ่มต้น | หน้าที่ |
| :--- | :--- | :--- |
| `USE_XINERAMA=0` | `auto` | ปิด fallback แบบ Xinerama สำหรับหลายจอ |
| `USE_SM=0` | เปิด | ปิดการรองรับ XSMP session management |
| `USE_XI2=0` | เปิด | ปิดการเชื่อมต่อ XInput2 |

## คอมไพล์และติดตั้ง

```sh
make
sudo make install
```

หากต้องการคอมไพล์พร้อม AddressSanitizer และ UndefinedBehaviorSanitizer ดูเพิ่มเติมที่หน้า [การทดสอบ](./Development:-Testing.md)

## ทดลองรันใน Xephyr

ทดลองใช้งาน MUZUwm ในหน้าต่าง X11 ซ้อนได้อย่างปลอดภัยโดยไม่ต้องออกจาก session ปัจจุบัน:

```sh
./run-xephyr.sh 1280x720
```

> [!NOTE]
> backend GLX ของ `picom` มีปัญหาการแสดงผลเมื่อรันใน Xephyr ดังนั้น `run-xephyr.sh` จึงปิด compositor ไว้เป็นค่าเริ่มต้น

## คำสั่ง CLI ที่สำคัญ

```sh
muzu -v                                   # แสดงเวอร์ชัน (MUZUwm LTS 5.20)
muzu -s                                   # เปิด obrender Settings GUI (alias: muzu-s)
muzu msg [--socket PATH] [--json] <cmd>   # สั่งงาน WM ผ่าน AF_UNIX JSON IPC
muzu --reset-config [target]              # รีเซ็ตค่าเริ่มต้น: all|settings|shortcuts|rules
muzu --uninstall [--dry-run]              # ถอนการติดตั้ง (--purge ลบคอนฟิกผู้ใช้ด้วย)
```

ดูรายละเอียดคำสั่ง IPC ทั้งหมดได้ที่ [IPC, `muzu msg`](./IPC.md)

## ย้ายจาก Openbox

หากคุณเคยใช้ **Openbox** มาก่อน สามารถย้ายมาใช้ MUZUwm ได้ทันที:

- **ธีมเดิมใช้งานต่อได้:** MUZUwm มีเอนจิน `obrender` ในตัว (รองรับ XBM และ PNG/SVG ผ่าน `gdk-pixbuf-2.0`) วางธีม `openbox-3/themerc` เดิมใน `~/.themes/<name>/openbox-3/`, `~/.local/share/themes/<name>/openbox-3/`, หรือ `/usr/share/muzuwm/themes/` แล้วเลือกด้วย `ob_theme = <name>` ใน `~/.config/muzuwm/settings.conf` (หรือผ่าน `muzu -s`) ดูรายละเอียดที่ [ธีม (obrender)](./Configuration:-Themes.md)
- **คีย์ลัดเปลี่ยนเป็นไฟล์ `.conf`:** แทนที่ไฟล์ XML อย่าง `rc.xml` (`<keybind>`) ด้วยบรรทัด `MODS+KEY = ACTION` ใน `~/.config/muzuwm/shortcuts.conf` คีย์ลัดที่ปรับแต่งเองต้องย้ายมาเขียนใหม่ ดูที่ [Shortcuts](./Configuration:-Shortcuts.md)

## ขั้นตอนถัดไป

- ดูรายการ [คีย์ลัดเริ่มต้น](./Keybindings.md)
- เรียนรู้การใช้ [Workspaces และจอภาพ](./Workspaces-and-Monitors.md)
- ตั้งค่า [Settings](./Configuration:-Settings.md), [Shortcuts](./Configuration:-Shortcuts.md), และ [Window Rules](./Configuration:-Rules.md)
- ตั้งค่าภาษาไทยด้วย [ระบบหลายภาษา (i18n)](./Localization.md)
