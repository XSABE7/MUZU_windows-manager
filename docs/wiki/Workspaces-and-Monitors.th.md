# Workspaces และจอภาพ

MUZUwm รวมความใช้ง่ายแบบ floating เข้ากับต้นไม้ BSP tiling ที่แยกอิสระต่อจอและต่อ workspace (`src/layout/bsp.c`, ดัดแปลงจาก `bspwm` ภายใต้ BSD-2-Clause)

## Hybrid Floating & BSP Tiling

- **โหมดเริ่มต้น:** หน้าต่างใหม่จะเริ่มเป็น `float` (ตั้งค่าได้ที่ `new_window_behavior = float|tile` ใน [settings.conf](./Configuration:-Settings.md))
- **แรงต้านขอบหน้าต่าง (Edge Resistance):** เมื่อลากหน้าต่างแบบ floating จะมีแรงต้าน **10px** ที่ขอบจอและขอบหน้าต่างอื่น กด ++shift++ ค้างเพื่อข้ามได้
- **Snap & BSP drop preview:** ระหว่างลากจะแสดง overlay ด้วย `obrender` (`src/ui/snap_preview.c`) เพื่อบอกตำแหน่งที่จะวาง
- **ผสมโหมดรายแอป:** ใช้ [rules.conf](./Configuration:-Rules.md) บังคับให้บางแอป float (เช่น GIMP, pavucontrol, Picture-in-Picture) ในขณะที่แอปอื่น tile ได้
- **ขีดจำกัดความปลอดภัย:** จำกัดจำนวน leaf สูงสุดที่ `BSP_MAX_LEAVES = 256` ต่อต้นไม้ workspace

## Workspaces

- ค่าเริ่มต้นคือ `workspace_count = 4` (สูงสุด **10** workspaces)
- รองรับ EWMH ครบ: `_NET_NUMBER_OF_DESKTOPS`, `_NET_CURRENT_DESKTOP`, `_NET_DESKTOP_VIEWPORT`, `_NET_DESKTOP_NAMES`, `_NET_DESKTOP_LAYOUT`, และ `_NET_WM_STRUT_PARTIAL` (จำกัดสูงสุด 64 struts)
- เรียกคืน window slot 1–10 ได้ด้วย `Super+1..0`

## การรองรับหลายจอภาพ (Multi-Monitor)

- ใช้ event จาก **XRandR** (`RRScreenChangeNotify` และ `RRNotify` CRTC/Output) เพื่อตรวจจับการต่อ/ถอดจอแบบสด
- จับคู่ต้นไม้ BSP ด้วย `crtc_id` เพื่อให้ layout ของแต่ละจอกลับมาตรงจอเดิม
- กู้หน้าต่างแบบ floating, fullscreen, maximized หรือหน้าต่างที่หลุดขอบจอกลับมายังจอหลักอัตโนมัติเมื่อถอดจอ
- รองรับ **Xinerama** fallback เป็นตัวเลือกเสริมตอน build (`USE_XINERAMA=auto|1|0`)

## Window Shading & การย้าย/ปรับขนาดด้วยคีย์บอร์ด

- **Shading ระดับเฟรม:** รองรับ `_NET_WM_STATE_SHADED`, `_NET_WM_ACTION_SHADE`, action `toggle_shade` และปุ่ม `S` บนแถบชื่อหน้าต่าง (`title_layout = NLIMCDS`)
- **EWMH Keyboard Move/Resize:** รองรับ `_NET_WM_MOVERESIZE` ทั้งเมาส์และคีย์บอร์ดโหมด `MOVE_KEYBOARD` (`10`) และ `SIZE_KEYBOARD` (`9`) แบบ edge-locking

## Dialog แอปค้าง & Resize Sync

- **XSync resize handshake:** ใช้ `_NET_WM_SYNC_REQUEST` พร้อม **timeout fallback 120 ms** เพื่อกันขอบดำ/ภาพฉีกโดยไม่ทำให้ WM ค้างตามแอป
- **Dialog ยืนยันปิดแอปค้าง:** เมื่อสั่งปิดแอปที่ไม่ตอบสนอง ระบบจะส่ง `_NET_WM_PING` และเปิดหน้าต่าง `obrender` แบบ **Wait / Force Kill** โดยไม่บล็อก main loop (`src/ui/prompt.c`)
