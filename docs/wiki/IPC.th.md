# IPC, `muzu msg`

MUZUwm มาพร้อมเซิร์ฟเวอร์ IPC ผ่าน UNIX socket แบบไร้ dependency ภายนอก (`src/core/ipc.c`) และเครื่องมือสั่งงาน `muzu msg` (`bin/muzu`)

## โมเดลความปลอดภัย

- ใช้ **`AF_UNIX` stream socket** ที่กำหนดสิทธิ์ **`0600`**
- ตรวจสอบ UID ของฝั่งเรียกผ่าน **`SO_PEERCRED`**
- ปฏิเสธ control characters ในคำสั่งที่ส่งเข้ามา
- ตอบกลับเป็น **JSON แบบคั่นด้วยบรรทัดใหม่ (newline-delimited JSON)**
- คำสั่ง `cmd <action>` อนุญาตเฉพาะ action ที่อยู่ใน **allowlist** เท่านั้น — ไม่อนุญาตให้สั่ง `exec` shell command ผ่าน IPC

## ตัวอย่างการใช้งาน CLI

```sh
muzu msg [--socket PATH] [--json] <cmd>
```

```sh
muzu msg version
muzu msg state
muzu msg --json get_tree
muzu msg subscribe focus,workspace,window
muzu msg reload
muzu msg focus 0x02400003
muzu msg ping 0x02400003
muzu msg cmd toggle_shade
```

## รายการคำสั่งทั้งหมด

| คำสั่ง | คำอธิบาย |
| :--- | :--- |
| `version` | คืนค่าเวอร์ชันที่กำลังทำงาน (`LTS 5.20`) |
| `state` | สถานะรวม: `version`, `workspace`, `num_workspaces`, `monitor_count`, `mode`, `client_count`, `focused_window`, `sm_client_id`, `xi2` |
| `workspaces` | รายการ workspace และสถานะการใช้งาน |
| `monitors` | รายการจอ, CRTC ID และขนาด/พิกัดที่ตรวจพบ |
| `clients` | รายการหน้าต่าง client ทั้งหมด (รวม frame ID) |
| `get_tree` | ส่งออกโครงสร้างต้นไม้ BSP แยกตามจอและ workspace เป็น JSON |
| `subscribe <events>` | รับสตรีมอีเวนต์สด (`focus`, `workspace`, `window`, `title`, `monitor`, `shutdown`, `all`) |
| `reload` / `restart` | โหลดคอนฟิกใหม่แบบสด หรือ restart WM แบบไม่ปิด session |
| `focus` / `ping <window_id>` | โฟกัสหน้าต่าง หรือส่ง `_NET_WM_PING` เพื่อเช็กการตอบสนอง |
| `cmd <action>` | สั่ง action ใน allowlist เท่านั้น (ไม่อนุญาต `exec`) |
