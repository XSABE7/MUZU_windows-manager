# เอกสารออกแบบ: `MUZUwm LTS 5.20` (Lean LTS + Thai-first GNU gettext)

- **วันที่:** 2027-01-02
- **เวอร์ชันเป้าหมาย:** `LTS 5.20` (ตัด `0.` ออกเป็นพิเศษสำหรับ LTS ตัวแรก)
- **สถานะ:** พร้อมตรวจสอบรอบสุดท้าย (ผ่าน Builder Check แล้ว)
- **ฐานโค้ดอ้างอิง:** `HEAD 60d2bed` (`unstable` / `0.5.19`)

---

## 1. เจตนาและเหตุผล (Intent & Why)

`MUZUwm LTS 5.20` จะเป็นรุ่น **Long-Term Support (LTS) ตัวแรก** ของ MUZUwm เป้าหมายหลักคือทำให้ใช้งานจริงในชีวิตประจำวันบน X11 ได้แน่นและน่าเชื่อถือที่สุด ก่อนจะแยกไปทำ `0.6.0` ที่เน้นชุดอนิเมชันสไตล์ Hyprland บน X11 ในรอบถัดไป

การเช็กโค้ดจริงที่ `HEAD 60d2bed` พบว่างานใหญ่สองชิ้นจากรายงานเปรียบเทียบ Openbox เดิม **เสร็จไปแล้ว** ใน `0.5.19`:
- ลบ GTK3, Cairo, PangoCairo และ Pixman ออกหมดแล้วในคอมมิต `1cb282a` และ `da69b45` (ทั้ง `muzuwm` และ `muzuwm-settings` ตอนนี้ลิงก์แค่ `obrender` + `pangoxft` + `xft` + `gdk-pixbuf-2.0` + X11)
- `_NET_REQUEST_FRAME_EXTENTS` มีแล้วใน `src/core/atoms.c` และ `src/eventcore/events_ewmh.c` (`WM_ATOM_COUNT = 81`, `WM_SUPPORTED_ATOM_COUNT = 64`)

ดังนั้น `LTS 5.20` จึงทุ่มแรงกับช่องว่างที่ยังเหลือจริงและกระทบการใช้งานประจำวัน พร้อมวางโครง **GNU `gettext`** (`po/th.po` ภาษาไทยก่อน) เพื่อเปิดทางให้รับไฟล์แปลภาษาอื่นแบบ Openbox ในอนาคต

---

## 2. เป้าหมาย / ไม่ใช่เป้าหมาย / สิ่งที่ห้ามเกิด

### เป้าหมาย (Goals)
1. ประกาศ **`MUZUwm LTS 5.20`** จากจุดเดียว (`VERSION`) และอัปเดตนโยบาย LTS ใน `SECURITY.md`
2. ปิดช่องว่าง **EWMH/ICCCM** ที่กระทบแอปและ panel จริง:
   - `_NET_WM_MOVERESIZE` โหมดคีย์บอร์ด (`WM_MOVERESIZE_SIZE_KEYBOARD = 9`, `WM_MOVERESIZE_MOVE_KEYBOARD = 10`)
   - `_NET_DESKTOP_LAYOUT`, `_NET_WM_ICON_GEOMETRY`, `_NET_WM_VISIBLE_NAME`
   - ความทนทานของ edge cases: `WM_CLIENT_LEADER` (group leader), modal ซ้อนหลายชั้น, circular transient, และ fake `UnmapNotify`
3. เพิ่ม **UX หน้าต่างที่ขาดจริง**:
   - **Window Shading** เต็มรูปแบบใน `frame.c` / `framerender.c` / `events_ewmh.c` / `_NET_SUPPORTED`
   - **Edge Resistance** เวลาลากหน้าต่าง floating ใน `src/client/moveresize.c`
   - **Dialog ยืนยันปิดแอปค้าง** ด้วย `obrender` ต่อจากสถานะ `ping.c`
4. วางระบบ **i18n ด้วย GNU `gettext`** โดยทำ **`po/th.po` (ภาษาไทย)** เป็นภาษาแรกสำหรับ UI ใน `muzuwm` (`menu.c`, `prompt.c`) และ `muzuwm-settings`
5. ผ่านเกณฑ์คุณภาพระดับ LTS: unit tests ใหม่ + `tests/test_runner.sh` + Xvfb ASan/UBSan integration tests

### ไม่ใช่เป้าหมาย (Non-goals)
- อนิเมชันหน้าต่าง / workspace / fade / slide (ยกไปไว้ **`0.6.0`** ทั้งหมด)
- Composable actions แยกโมดูล ~40 ตัวแบบ Openbox (`If`, `GrowToEdge`, `MoveToEdge` ฯลฯ)
- Keychains (คีย์ลัดหลายจังหวะ) และ pipe/dynamic menu
- Slit / Dockapps แบบ WindowMaker
- การรื้อ warning/flags ใน vendored `src/obrender` (`OBRENDER_CFLAGS` คงไว้ตามเดิม)
- การแปลครบ 40+ ภาษาในรอบนี้ (รอบนี้ทำ `th` เป็นต้นแบบ + `.pot`/workflow ให้เพิ่มภาษาอื่นได้ง่าย)

### สิ่งที่ห้ามเกิด (Anti-goals)
- ห้ามดึง GTK3, Cairo, PangoCairo หรือ Pixman กลับมาเป็น dependency
- ห้ามทำให้ `muzuwm` ค้าง/grab input หลุดไม่ได้เมื่อ dialog ยืนยันปิดแอปค้างเปิดอยู่ หรือเมื่อ client ตายระหว่างโหมด keyboard moveresize / shade
- ห้ามเปลี่ยนหน้าตา default ของ titlebar ผู้ใช้เดิมโดยไม่จำเป็น (default `title_layout` ยังคงเป็น `"NLIMC"`)
- ห้ามทำให้โค้ดหลักละเมิด `-Wall -Wextra -pedantic -std=c11` หรือไม่ผ่าน ASan/UBSan

---

## 3. ข้อจำกัด (Constraints)

- **Stack ปัจจุบัน:** C11 (`-Wall -Wextra -Wformat -Wformat-security -pedantic -std=c11`), Xlib + `obrender` + `pangoxft` + `xft` + `gdk-pixbuf-2.0` + `glib-2.0` (+ optional Xinerama, SM/ICE, XI2)
- **เครื่องมือ i18n บนระบบพัฒนา:** มี `msgfmt`, `xgettext`, `msgmerge` พร้อมใช้งาน (`glibc` มี `libintl` ในตัวบน Linux) และมี `en_US.utf8` locale ติดตั้งอยู่ (ยังไม่มี `th_TH.UTF-8` บนเครื่อง dev — ชุดทดสอบอัตโนมัติจึงต้องทดสอบโหลด `.mo` ได้แม้ไม่มี `th_TH.UTF-8` generate ไว้)
- **โครงสร้าง `Client` ปัจจุบัน:** `hover_btn : 3` และ `pressed_btn : 3` ใน `include/wm.h` รองรับค่า 0–7 (ใส่ `FRAME_BTN_SHADE = 5` ได้พอดีโดยไม่ขยาย bitfield)
- **Cycle protection เดิม:** `src/client/ewmh.c` มี cycle check ใน `transient_ancestor_depth()` และ bounded passes ใน `ewmh_sort_clients_with_transients()` อยู่แล้ว จึงเป็นการอุดช่องโหว่ส่วนที่เหลือและเสริมการเทสต์ ไม่ใช่เขียนใหม่ทั้งหมด
- **Security hardening:** รักษา `-fstack-protector-strong`, `-fstack-clash-protection`, `-D_FORTIFY_SOURCE=2`, RELRO/NOW และ bounds check ทุกจุด

---

## 4. แนวทางที่พิจารณา (Approaches)

| แนวทาง | ขอบเขต | ข้อดี | ข้อเสีย / ความเสี่ยง |
| --- | --- | --- | --- |
| **1. Lean LTS (ที่เลือก)** | EWMH/ICCCM edge cases ที่เหลือ + Shading + Edge Resistance + Hung-app Prompt + GNU `gettext` (`po/th.po`) + `LTS 5.20` policy & tests | ปล่อย LTS ได้เร็ว ฐานนิ่งไม่เสี่ยงพังก่อน `0.6.0` ครอบคลุมจุดที่ผู้ใช้ X11 เจอทุกวัน | ยังไม่มี keychains, pipe/dynamic menu และ composable actions ในรุ่นนี้ |
| 2. LTS + Dynamic Menu & Keychains | รวมแนวทาง 1 + pipe/IPC dynamic menu + keychains + config validation | ได้จุดขายที่ Openbox ทำไม่ได้เร็วขึ้น | ขอบเขตใหญ่ เสี่ยง regression ก่อนปิด LTS และยืดเวลาปล่อย |
| 3. Full Openbox Parity | รวมแนวทาง 2 + รื้อ action system เป็นโมดูลต่อเงื่อนไขได้ + เก็บ `src/obrender` warnings | เทียบ Openbox ได้ครบสุด | เปลี่ยนสถาปัตยกรรมหลักแทบทั้งตัว เสี่ยงเกินไปสำหรับ LTS ตัวแรก |

- **ที่ผู้ใช้เลือก:** **แนวทางที่ 1 (Lean LTS)** โดยตั้งเลขเวอร์ชันเป็น **`MUZUwm LTS 5.20`** และเลือก **GNU `gettext` + `po/th.po`** เพื่อรองรับการเพิ่มไฟล์แปลภาษาอื่นแบบ Openbox ในอนาคต

---

## 5. รายละเอียดการออกแบบ (Design Details)

### 5.1 Versioning & LTS Policy
- แก้ `VERSION` จาก `0.5.19 (Cheetah project)` เป็น `LTS 5.20`
  - `src/core/main.c` (`printf("MUZUwm %s\n", MUZUWM_VERSION)`) จะแสดง `MUZUwm LTS 5.20` ทันทีจากจุดเดียว
  - `src/core/ipc.c` จะรายงาน `"version":"LTS 5.20"`
  - `tests/test_integration_xvfb.sh` อ่านจาก `VERSION` อัตโนมัติอยู่แล้ว (ต้องตรวจ assertion ใน `test_muzu_cli.py` และ `test_ipc.c` ด้วยถ้ามีเทียบ string เก่า)
- อัปเดต `SECURITY.md` ให้ระบุว่า **`MUZUwm LTS 5.20`** เป็น LTS ตัวแรก (รองรับ backport security/stability fixes) และเพิ่มหัวข้อใน `Changelog.md`

### 5.2 EWMH & X11 Edge Cases
- **Atoms (`include/atoms.h`, `src/core/atoms.c`):**
  - เพิ่ม `_NET_DESKTOP_LAYOUT`, `_NET_WM_ICON_GEOMETRY`, `_NET_WM_VISIBLE_NAME` ใน `ATOM_NAMES` และ `WmAtoms` พร้อมอัปเดต `WM_ATOM_COUNT` และ `WM_SUPPORTED_ATOM_COUNT` ให้ตรงกัน
  - เพิ่ม `net_wm_state_shaded` และ `net_wm_action_shade` (ที่มีอยู่แล้วใน `WmAtoms`) เข้า `wm_atoms_get_supported_list()`
- **`_NET_WM_MOVERESIZE` โหมดคีย์บอร์ด (`include/wm.h`, `src/client/moveresize.c`, `src/eventcore/events_ewmh.c`):**
  - เพิ่ม `#define WM_MOVERESIZE_SIZE_KEYBOARD 9` และ `#define WM_MOVERESIZE_MOVE_KEYBOARD 10`
  - **ข้อตัดสินใจ (Builder-check call):**
    - **`MOVE_KEYBOARD` (10):** ขยับพิกัดตรงด้วยปุ่มลูกศรทีละก้าว (`Enter` ยืนยัน, `Escape` ยกเลิกกลับตำแหน่งเดิม) โดยไม่บังคับกดเมาส์ค้าง และ **ใช้เฉพาะ floating edge resistance** (ไม่เปิด snap preview/BSP drop preview ตอนกดลูกศร; ถ้าหน้าต่างเป็น tiled ให้ detach เป็น floating บนก้าวแรกที่ขยับ)
    - **`SIZE_KEYBOARD` (9):** ใช้ **edge-locking** แบบ Openbox/xfwm4/Metacity — ปุ่มลูกศรแรกเลือกขอบที่กำลังจะขยับ (เช่น กด `Right` ล็อกขอบขวาแล้วกด `Left` จะหดด้านขวา, กด `Up`/`Down` ล็อกขอบบน/ล่าง), `Enter` ยืนยัน, `Escape` ยกเลิกกลับขนาดเดิม เคารพ `SizeLimits` + `PResizeInc` และปลอดภัยหาก client ถูก unmap/destroy ระหว่าง loop
  - อัปเดต `wm_cancel_active_drag()` และ keyboard/pointer grab ให้รองรับทั้งสองโหมดอย่างสะอาด
- **`_NET_DESKTOP_LAYOUT`:**
  - **ข้อตัดสินใจ (Builder-check call):** อ่าน, validate bounds และเก็บลง `WmState` (orientation, cols, rows, starting corner) พร้อม pure helper คำนวณตำแหน่งกริดเพื่อรองรับ pager — **ไม่สลับลำดับ `WS_NEXT`/`WS_PREV` เดิม** และไม่เพิ่ม 2D workspace actions ใหม่ใน `LTS 5.20` เพื่อหลีกเลี่ยงการเปลี่ยนพฤติกรรมคีย์ลัดของผู้ใช้เดิม
- **`_NET_WM_ICON_GEOMETRY`:**
  - อ่าน/เก็บ rect เป้าหมาย (`x, y, width, height`) ต่อ `Client` เมื่อแอป/panel ตั้งหรือเปลี่ยน property นี้ (เพื่อความเข้ากันได้กับ taskbar/panel และเตรียมพร้อมใช้ในอนิเมชัน minimize ของ `0.6.0`)
- **`_NET_WM_VISIBLE_NAME` และความปลอดภัย UTF-8 ภาษาไทย:**
  - แก้ `client_copy_utf8_prop()` ใน `src/client/client_props.c` (และจุดตัด string อื่นที่เกี่ยวกับ title) ให้ตัดที่ **ขอบเขต UTF-8 codepoint เสมอ** ไม่ผ่ากลางอักขระไทย 3-byte (แก้บั๊กเดิมที่ตัดตรง byte 127)
  - **ข้อตัดสินใจ (Builder-check call):** ตั้ง `_NET_WM_VISIBLE_NAME` เป็น `UTF8_STRING` **เฉพาะเมื่อชื่อที่แสดงบน titlebar ต่างจาก `_NET_WM_NAME` จริง** (เช่น fallback `"MUZUwm"` เมื่อชื่อว่าง หรือเมื่อต้องตัดให้สั้นลงอย่างปลอดภัยตาม UTF-8) เพื่อไม่ให้ taskbar/panel แสดงชื่อที่ถูกตัดโดยไม่จำเป็น
- **Group Leader / Modal / Circular Transient / Fake Unmap:**
  - **ข้อตัดสินใจ (Builder-check call):** อ่านและเก็บ `WM_CLIENT_LEADER` ต่อ `Client` และ **คงสถานะ `is_group_transient : 1`** เมื่อ `WM_TRANSIENT_FOR == st->root` หรือ `== group_leader` (แทนการทิ้ง `new_trans == st->root -> None` แบบเดิมใน `src/actions/actions_client.c:265` และ `src/eventcore/events_property.c:212`)
  - จำกัดขอบเขต group-wide stacking และ modal focus blocking **เฉพาะหน้าต่างที่ประกาศ `is_group_transient` จริงเท่านั้น** — ห้ามเหมาว่าหน้าต่างปกติสองบานที่แชร์ `WM_CLIENT_LEADER` เดียวกันเป็น transient ของกันและกัน เมื่อมี group-transient modal เปิดอยู่ ให้ redirect focus จาก sibling ในกลุ่มเดียวกันบน workspace ปัจจุบันไปที่ modal นั้น
  - ตรวจซ้ำเส้นทาง `wm_raise_client_with_transients()`, `wm_set_focused_client()`, และ `ewmh_find_active_modal_descendant()` ให้รองรับ modal ซ้อนหลายชั้น (เลือก modal ที่ลึกที่สุดและไม่ hidden/minimized) และ circular transient (`A -> B -> A`) อย่างปลอดภัย
  - ตรวจสอบการนับ `ignore_unmap` และ fake `UnmapNotify` (`send_event == True`) ทั้งใน `events.c` และ `moveresize.c` ให้ client ที่ถูก reparent/hide/shade ไม่หลุดออกจากระบบโดยไม่ตั้งใจ และ unmap จริงยัง teardown ได้สะอาด

### 5.3 Window Shading (ระดับเฟรม)
- **State (`include/wm.h`, `include/frame.h`):**
  - เพิ่ม `unsigned int is_shaded : 1;`, `int saved_shade_h;`, และ `Window btn_shade;` ใน `Client`
  - เพิ่ม `FRAME_BTN_SHADE = 5` ใน `FrameBtn`
- **Frame & Render (`src/client/frame.c`, `src/client/framerender.c`):**
  - ขยาย `frame_compute_extents()` หรือ layout ให้เวลา `is_shaded && !is_fullscreen`: เฟรมสูงเหลือเท่าส่วนหัวหน้าต่าง (`fb + title_height + fb`), unmap/ซ่อน `plate`, `cb_*`, `handle`, `left_grip`, `right_grip` และเมื่อ unshade คืนความสูงเดิมพร้อม map `plate` และ subwindows กลับ
  - ต้องไม่ trigger fake unmap ที่ทำให้ client ถูก unmanage (เพราะ `c->win` อยู่ใน `c->plate` ที่ซ่อนอยู่ ไม่ได้ reparent ออก)
  - ผูก `btn_shade` เข้า `title_layout` ตัวอักษร `'S'` โดยใช้ `theme->btn_shade` ที่มีอยู่แล้วใน `obrender` (คง default `title_layout = "NLIMC"` ไว้ตามที่ผู้ใช้ตกลง)
  - อัปเดต `_NET_WM_STATE` (`_NET_WM_STATE_SHADED`) และ `_NET_WM_ALLOWED_ACTIONS` (`_NET_WM_ACTION_SHADE`) ใน `src/client/ewmh.c` และรองรับ toggle ผ่าน `ClientMessage` ใน `src/eventcore/events_ewmh.c`
  - รองรับ action/keybinding สำหรับ toggle shade (เช่น `toggle_shade` ใน `config_rules.c` / `events_keys.c` — รายละเอียดชื่อปุ่มเสริมปล่อยให้ builder ตาม convention เดิมได้)
  - กรณีหน้าต่างเป็น `is_fullscreen` ให้ unshade อัตโนมัติหรือข้ามการ shade และกรณี `is_maximized` / tiled BSP: builder จัดการให้สอดคล้อง (ข้อเสนอ: ข้ามหรือถอดออกจากพื้นที่ยืดขณะ shade โดยไม่ทำลาย `saved_width`/`saved_height` และไม่ทำให้ BSP tree ค้าง)

### 5.4 Floating Edge Resistance
- เพิ่มโมดูล/ฟังก์ชันคำนวณแรงต้านใน `src/client/moveresize.c` (แยกเป็น pure helper เพื่อ unit test ได้ง่ายโดยไม่ต้องมี X server):
  - ค่า threshold เริ่มต้น **`10px`** (ข้อเสนอของผู้เขียน — ปรับชื่อ constant ได้ตาม convention)
  - ต้านเมื่อขอบซ้าย/ขวา/บน/ล่างของหน้าต่าง floating ที่กำลังลากเข้าใกล้:
    1. ขอบ workarea ของจอปัจจุบัน (หลังหัก `struts`/`insets`)
    2. ขอบหน้าต่าง floating อื่นที่มองเห็นอยู่บน workspace เดียวกัน (ไม่ minimized, ไม่ ws_hidden, ไม่ใช่ตัวเอง)
  - ต้องไม่บังคับดูดข้ามไปทับ snap zone และต้องไม่ทำให้ BSP drop preview ในโหมด tile เสีย (ทำงานเฉพาะตอน `c->mode == CLIENT_FLOATING` และไม่ได้กำลัง snap)
  - รองรับกด `Shift` ค้างเพื่อทะลุแรงต้านได้ชั่วคราว (builder call)

### 5.5 Hung-App Confirmation Prompt
- เพิ่ม `include/prompt.h` และ `src/ui/prompt.c` วาดหน้าต่างยืนยันแบบ override-redirect / modal ด้วย `obrender` (ไม่ใช้ GTK3) สไตล์เดียวกับ `menu.c` และ `alttab.c`
- พฤติกรรมที่ตกลงและแก้บั๊ก kill ทันทีใน `src/actions/actions_client.c:127`:
  1. แยกสถานะ `close_prompt_pending : 1` ออกจาก `IPC_REQ_PING` พื้นหลัง: เมื่อผู้ใช้สั่งปิดหน้าต่าง (`wm_close_client`):
     - หาก `c->is_hung == 1` อยู่แล้ว (ไม่ว่าจากการ ping ครั้งก่อนหรือ IPC ping timeout) **ให้เปิด dialog ยืนยันทันที** แทนการเรียก `XKillClient()` ทันทีแบบเดิม
     - หาก `c->is_hung == 0`: ส่ง `WM_DELETE_WINDOW` ตามปกติ และหากรองรับ `_NET_WM_PING` ให้เริ่มจับเวลา ping พร้อมตั้ง `close_prompt_pending = 1`; เมื่อ timeout โดยหน้าต่างยังไม่ปิด จึงเปิด dialog ยืนยัน
     - **ไม่เด้ง dialog เอง** เมื่อ timeout มาจาก IPC `ping` พื้นหลังที่ผู้ใช้ไม่ได้สั่งปิด (`close_prompt_pending == 0`)
  2. ปุ่ม:
     - **รอต่อ (Wait):** ปิด dialog, ล้างทั้ง `close_prompt_pending = 0` และ `c->is_hung = 0` เพื่อให้โอกาสแอปอีก `PING_TIMEOUT_MS` (3 วินาที) หากผู้ใช้กดปิดซ้ำ
     - **บังคับปิด (Force Kill):** ปิด dialog และเรียก `XKillClient(st->dpy, c->win)`
  3. รองรับคีย์บอร์ด (`Tab`/`Left`/`Right`, `Return`, `Escape`) และเมาส์คลิก; หาก `c->win` ปิดหรือตอบ ping กลับมาระหว่างที่ prompt เปิดอยู่ ให้ปิด prompt และล้าง `close_prompt_pending` อัตโนมัติทันที

### 5.6 GNU `gettext` i18n (ไทยก่อน รองรับหลายภาษาแบบ Openbox)
- **โครงสร้างไฟล์:**
  - `include/i18n.h` — helper กลาง (`#include <libintl.h>`, `_(s)`, `N_(s)`, `muzu_i18n_init(const char *locale_dir)`) รองรับ build ทั้งกรณีเปิด/ปิด NLS (`ENABLE_NLS` / fallback no-op macro ถ้าไม่มี libintl)
  - `po/POTFILES.in` — รายชื่อไฟล์ที่มีข้อความแปล
  - `po/LINGUAS` — เริ่มต้นมี `th`
  - `po/muzuwm.pot` — template สกัดจาก `xgettext`
  - `po/th.po` — ไฟล์แปลภาษาไทยครบทุกข้อความ UI ใน `muzuwm` (`menu.c`, `prompt.c`, `alttab.c` ถ้ามี) และ `muzuwm-settings` (`src/settings/muzuwm_settings.c`)
- **Build & Install (`Makefile`):**
  - เพิ่ม target สร้าง `.mo` ด้วย `msgfmt` → `po/th/LC_MESSAGES/muzuwm.mo` (หรือ build dir ที่ชัดเจน) และ target `pot` / `update-po` สำหรับนักแปลในอนาคต
  - `install`: ติดตั้งไฟล์ `.mo` ลง `$(DESTDIR)$(DATADIR)/locale/<lang>/LC_MESSAGES/muzuwm.mo` (และลบใน `uninstall`)
  - ส่ง `-DMUZUWM_LOCALE_DIR='"$(DATADIR)/locale"'` เข้า `CFLAGS`
- **Runtime init:**
  - เรียก `setlocale(LC_ALL, "")`, `bindtextdomain("muzuwm", MUZUWM_LOCALE_DIR)`, `bind_textdomain_codeset("muzuwm", "UTF-8")`, `textdomain("muzuwm")` ใน `main()` ของทั้ง `muzuwm` และ `muzuwm-settings`
  - ตรวจ `pangoxft` การเรนเดอร์สระ/วรรณยุกต์ภาษาไทยใน `menu.c`, `prompt.c`, และ `muzuwm-settings` (X11/PangoXft รองรับ HarfBuzz/libthai อยู่แล้วจาก `ldd` ที่เห็น)
- **หมายเหตุ locale บนเครื่องทดสอบ:** หากเครื่องไม่มี `th_TH.UTF-8` generate ไว้ ให้ชุดทดสอบใช้ `LANGUAGE=th` กับ `LC_ALL=en_US.UTF-8` (หรือทดสอบ `bindtextdomain` ชี้ไปที่ build directory ชั่วคราว) และบันทึกวิธีตั้ง locale ไทยสำหรับผู้ใช้

### 5.7 LTS Verification Gate
- Unit tests ใหม่/ขยาย:
  - `test_atoms` (เช็ก atoms ใหม่และ supported list)
  - `test_ewmh` (modal หลายชั้น, circular transient, group leader, desktop layout, icon geometry, visible name, shade state/action)
  - `test_frame` (shade/unshade extents & geometry, `FRAME_BTN_SHADE`, `'S'` ใน `title_layout`)
  - `test_moveresize` (pure edge-resistance helper + keyboard moveresize constants/bounds)
  - `test_prompt` (state machine, wait/kill callbacks, auto-dismiss)
  - `test_i18n` (โหลด `th` `.mo` จาก temp/build dir แล้วคืนข้อความไทยจริง ไม่ fallback อังกฤษ)
- รัน `bash tests/test_runner.sh` ทั้งหมดรวม Xvfb ASan/UBSan integration tests และเช็ก `muzuwm -v` ต้องพิมพ์ `MUZUwm LTS 5.20`

---

## 6. สิ่งที่ปล่อยให้ผู้ลงมือทำตัดสินใจเอง (Left to the Builder)

- รายละเอียดการจัดเรียงปุ่ม/margin ภายใน `src/ui/prompt.c` ให้กลมกลืนกับธีม `obrender`
- ชื่อ keybinding/shortcut action string สำหรับ `toggle_shade` และปุ่มเสริม (เช่น double-click titlebar) ตราบใดที่ไม่ขัดกับ `shortcuts.conf` เดิม
- โครงสร้างภายในของ pure helper สำหรับ edge resistance และ keyboard resize step size
- การแยกไฟล์ย่อยใน `src/` ถ้าทำให้ไม่เกินขนาดอ่านง่ายและอัปเดต `Makefile` ครบ
- จะใส่ `ENABLE_NLS` toggle หรือเปิดเป็น default เมื่อเจอ `libintl`/`msgfmt`

---

## 7. ข้อตัดสินใจที่ผู้เขียนเสนอเพิ่ม (Marked Calls)

- **ค่า edge resistance เริ่มต้น `10px`** และกด `Shift` ค้างเพื่อข้ามแรงต้าน
- **ค่าเริ่มต้น `title_layout`** คงเป็น `"NLIMC"` (ปุ่ม `'S'` แสดงเมื่อผู้ใช้ใส่ `'S'` ในคอนฟิก)
- **Hung-app prompt** แยก `close_prompt_pending` จาก IPC ping พื้นหลัง, เปิด dialog ทันทีเมื่อกดปิดหน้าต่างที่ `is_hung == 1` (เลิก auto-kill แบบเดิมใน `actions_client.c:127`), และปุ่ม "รอต่อ" ล้าง `is_hung` เพื่อคืนช่วงรออีก 3 วินาที
- **`WM_CLIENT_LEADER` / group-transient** ใช้เฉพาะหน้าต่างที่มี `WM_TRANSIENT_FOR == root` หรือ `== leader` (เก็บ `is_group_transient : 1`) เพื่อไม่ให้หน้าต่างปกติที่แชร์ leader เดียวกันบล็อกโฟกัสกันเอง
- **`_NET_WM_MOVERESIZE` โหมดคีย์บอร์ด** ใช้ **edge-locking** สำหรับ `SIZE_KEYBOARD` (9) และ floating edge resistance แบบไม่เปิด snap preview สำหรับ `MOVE_KEYBOARD` (10)
- **`_NET_WM_VISIBLE_NAME` & UTF-8 ภาษาไทย** แก้ `client_copy_utf8_prop()` ให้ตัดตามขอบเขต UTF-8 codepoint และตั้ง `_NET_WM_VISIBLE_NAME` เฉพาะเมื่อชื่อที่แสดงต่างจาก `_NET_WM_NAME` จริง
- **`_NET_DESKTOP_LAYOUT`** เก็บ/validate metadata + pure coordinate helper สำหรับ pager เท่านั้น (ไม่เปลี่ยนลำดับ `WS_NEXT`/`WS_PREV` เดิม)
- **คง `OBRENDER_CFLAGS`** แยกไว้ตามเดิมใน `LTS 5.20` เพื่อหลีกเลี่ยง regression จากการแก้ vendored `src/obrender`
- **ไฟล์แปล `muzuwm-settings`** ใช้ textdomain `"muzuwm"` เดียวกับ `muzuwm` เพื่อรวมไฟล์แปลไว้ที่ `po/th.po` ชุดเดียว
