# เปรียบเทียบ MUZUwm กับ Openbox (และ Pure Tiling WMs)

X11 Window Manager ขนาดเบาทั่วไปมักบังคับให้เลือกข้างระหว่างความใช้ง่ายแบบ **Floating อย่างเดียว** (เช่น Openbox) กับพลังจัดเรียงแบบ **Tiling อย่างเดียว** (เช่น `bspwm`) และมักต้องเขียนไฟล์ XML ยาว ๆ หรือผูกสคริปต์ระบบเอง

MUZUwm รวมข้อดีของทั้งสองโลกไว้ใน codebase ภาษา C11 ขนาดเล็กและเน้นความปลอดภัย

## ตารางเปรียบเทียบฟีเจอร์

| ฟีเจอร์ | Openbox | Pure Tiling (`bspwm`) | **MUZUwm (`LTS 5.20`)** |
| :--- | :--- | :--- | :--- |
| **การจัดวางหน้าต่าง** | Floating อย่างเดียว | Tiling อย่างเดียว | **Hybrid Floating + BSP Tiling** (แยกต่อจอ/ต่อ workspace) |
| **Snap & แรงต้านขอบ** | มี edge resistance | ไม่มี snap ในตัว | **Live snap + BSP drop preview + resistance 10px (กด `Shift` ข้าม)** |
| **Window Shading** | Shading ระดับเฟรม | ไม่มี | **Shading ระดับเฟรม (`_NET_WM_STATE_SHADED`, ปุ่ม `S`)** |
| **Resize Sync (XSync)** | ปรับขนาดแบบเก่า | แล้วแต่ชุดเครื่องมือ | **`_NET_WM_SYNC_REQUEST` + timeout fallback 120 ms** |
| **Dialog แอปค้าง** | มีหน้าต่างยืนยัน | ไม่มีในตัว | **`obrender` Wait / Force Kill (`_NET_WM_PING` ไม่บล็อก main loop)** |
| **การสั่งงาน Local IPC** | ไม่มีในตัว | `bspc` ผ่าน UNIX socket | **`AF_UNIX` JSON IPC ในตัว (`muzu msg`, `get_tree`, `subscribe`)** |
| **รูปแบบคอนฟิก** | XML ยาว (`rc.xml`) | Shell + `bspc`/`sxhkd` | **ไฟล์ `.conf` แบบเรียบ + live reload + atomic generator** |
| **Settings GUI** | `obconf` (เก่า) | ไม่มีในตัว | **`obrender` Settings ในตัว ไร้ GTK (`muzu -s`)** |
| **การแปลภาษา (i18n)** | GNU `gettext` (`po/*.po`) | ไม่มี | **GNU `gettext` (`po/th.po` ไทยก่อน พร้อมรับภาษาอื่น)** |
| **กรอบและปุ่มหน้าต่าง** | `obrender` themes | กรอบสีเรียบ | **Reparenting `obrender` SSD (CSD/Motif/shaped ไร้กรอบ)** |
| **ความปลอดภัย & RAM** | แพ็กเกจ C มาตรฐาน | ตรวจน้อย | **Hardened flags, จำกัดขอบเขต, Xvfb ASan+UBSan suite** |

## จุดเด่นของ MUZUwm

- **Hybrid Floating + BSP Tiling** — เริ่มในโหมด floating พร้อมแรงต้านขอบจอ/ขอบหน้าต่าง 10px และตำแหน่งแนะนำแบบ BSP สลับ `new_window_behavior = tile` ได้ทันที หรือผสมทั้งสองแบบด้วยกฎรายแอปใน `rules.conf`
- **Local JSON IPC ในตัว (`muzu msg`)** — เซิร์ฟเวอร์ `AF_UNIX` socket (`0600`, `SO_PEERCRED`) ใช้ถามสถานะ, `get_tree`, subscribe อีเวนต์สด, reload/restart, focus/ping และสั่ง action ใน allowlist
- **ปรับขนาดลื่นไหลไม่ฉีก** — มี `_NET_WM_SYNC_REQUEST` (XSync) พร้อม timeout fallback 120 ms ป้องกันขอบดำ/ภาพฉีกบนแอปที่ใช้ GPU อย่าง WezTerm หรือ Alacritty
- **ไฟล์ `.conf` อ่านง่าย + `obrender` Settings** — แยก `settings.conf`, `shortcuts.conf`, `rules.conf` รองรับ live reload (`_MUZU_RELOAD_SETTINGS`) และหน้าตั้งค่าไร้ GTK (`muzu -s`)
- **i18n ภาษาไทยด้วย GNU `gettext`** — ใช้ textdomain `"muzuwm"` ร่วมกัน (`po/th.po`) ทั้งใน `muzuwm` และ `muzuwm-settings` พร้อมการตัดชื่อหน้าต่างไทยตามขอบเขต UTF-8
- **เชื่อมระบบ X11 สมัยใหม่ในตัว** — ซิงก์ `DISPLAY`/`XAUTHORITY`/`XDG_CURRENT_DESKTOP` ไปที่ D-Bus, ตรวจหา Polkit agent อัตโนมัติ, เปิด `picom` ได้, รองรับ startup notification แบบ Xlib ล้วน (`XC_watch`) และปิด XDG autostart เป็นค่าเริ่มต้นเพื่อประหยัด RAM
- **LTS ตัวแรกที่แน่นและปลอดภัย** — คอมไพล์ด้วย `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX จำกัดขอบเขต BSP/strut และผ่านชุดทดสอบ Xvfb ASan + UBSan
- **ความสวยงามแบบ `obrender` แท้** — รองรับธีม Openbox (11 ธีมในชุด) ทั้งเฟรม SSD, เมนูเดสก์ท็อป, Alt+Tab และ dialog แอปค้างด้วย `pangoxft`/`xft`
