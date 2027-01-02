# สถาปัตยกรรม

MUZUwm (`LTS 5.20` บน `Stable`) ประกอบด้วย **47 ไฟล์ C, 31 headers และ 11 ธีม**  
บน `unstable` <sup>Since: next release</sup> มีโมดูล `anim_config` เพิ่มเข้ามา (`src/config/anim_config.c` และ `include/anim_config.h` รวมเป็น **48 ไฟล์ C, 32 headers ใน `include/`**)

## โครงสร้างโมดูล

| โมดูล | ไฟล์หลัก | หน้าที่ |
| :--- | :--- | :--- |
| `src/core/` | `main.c`, `wm.c`, `atoms.c`, `i18n.c`, `ipc.c`, `ping.c`, `wm_sync.c`, `startup_notify.c`, `colormap.c`, `session.c`, `wm_selection.c`, `xi2.c` | poll loop หลัก, atoms 84 ตัว (supported 69), GNU gettext, `AF_UNIX` IPC, `_NET_WM_PING`, XSync, startup notify, `WM_S0`, XSMP, XI2 |
| `src/eventcore/` | `events.c`, `events_keys.c`, `events_pointer.c`, `events_property.c`, `events_ewmh.c` | กระจาย X11 events, คีย์ลัด, focus-follows-mouse, ซิงก์ properties, ICCCM 4.1.4 synthetic `UnmapNotify`, EWMH ClientMessages |
| `src/actions/` | `actions.c`, `actions_client.c`, `actions_layout.c`, `actions_stack.c` | วงจรชีวิตหน้าต่าง, shade/maximize/fullscreen, เรียก dialog แอปค้าง, BSP reflow, stacking & focus สำหรับ group-transient modal |
| `src/client/` | `client_props.c`, `ewmh.c`, `frame.c`, `framerender.c`, `moveresize.c` | ตัดชื่อไทย UTF-8 ปลอดภัย, desktop layout/icon geometry/visible name, `obrender` SSD + shade, resistance 10px, keyboard moveresize (9/10) |
| `src/layout/` | `bsp.c`, `monitors.c`, `workspace.c`, `struts.c` | ต้นไม้ BSP (จำกัด 256 leaves), XRandR + Xinerama fallback, workspace (สูงสุด 10), struts (จำกัด 64) |
| `src/ui/` | `theme.c`, `menu.c`, `alttab.c`, `prompt.c`, `snap_preview.c` | เมนู, Alt+Tab, dialog ยืนยันปิดแอปค้าง และ snap/BSP preview ด้วย `obrender` ไร้ GTK |
| `src/config/` | `config_rules.c`, `config_gen.c` *(+ `anim_config.c` <sup>Since: next release</sup>)* | ตัวอ่าน `settings.conf`, `shortcuts.conf`, `rules.conf` และตัวสร้าง template แบบ atomic (`0600`) |
| `src/obrender/` | `color.c`, `gradient.c`, `render.c`, `font.c`, `mask.c`, `image.c`, `button.c`, `instance.c`, `theme.c` | เอนจินธีม Openbox ที่พอร์ตมา (11 ธีมใน `themes/`, PNG/SVG ผ่าน `gdk-pixbuf-2.0`, `pangoxft`/`xft`) |
| `src/settings/` | `muzuwm_settings.c` | โปรแกรมตั้งค่า C11/`obrender` ไร้ GTK (`muzu -s`) ตรวจสอบ `title_layout` (`NLIMCDS`) และบันทึกแบบ atomic |

## ความปลอดภัย & Hardening

- คอมไพล์ด้วย `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, `-Wformat -Wformat-security`, RELRO/NOW/NX
- ตรวจสอบขอบเขต property/geometry, จำกัด BSP leaves (`256`), จำกัด struts (`64`), `AF_UNIX` IPC socket สิทธิ์ `0600` พร้อมตรวจ `SO_PEERCRED`
- ตรวจสอบด้วยชุดทดสอบ AddressSanitizer + UndefinedBehaviorSanitizer บน Xvfb

## สัญญาอนุญาต

- อัลกอริทึม BSP และเรขาคณิตใน `src/layout/bsp.c` ใช้ **BSD-2-Clause**
- เอนจิน `obrender` ใน `src/obrender/` ใช้ **GPLv2+**
- ดูข้อกำหนดฉบับเต็มได้ที่ [LICENSE](https://github.com/peachyX86SABE7/MUZUwm/blob/Stable/LICENSE)
