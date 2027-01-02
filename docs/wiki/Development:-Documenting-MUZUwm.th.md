# การเขียนเอกสาร MUZUwm

เอกสารของ MUZUwm อยู่ใน `docs/wiki/` โดยวางโครงสร้างแบบเดียวกับ [docs ของ niri](https://github.com/niri-wm/niri/tree/main/docs) และเผยแพร่ไปที่:

- การดูไฟล์ Markdown บน GitHub ใน `docs/wiki/`
- [เว็บคู่มือ](https://peachyX86SABE7.github.io/MUZUwm/) (สร้างด้วย MkDocs Material + `mkdocs-static-i18n`)
- GitHub Wiki (คัดเฉพาะไฟล์ภาษาอังกฤษและ `_Sidebar.md` โดยตัด `index*.md` และ `*.th.md` ออก)

## ทดลองดูเว็บในเครื่องด้วย `uv`

เข้าไปที่โฟลเดอร์ `docs/`:

```sh
uv sync
uv run mkdocs serve
```

ก่อนเปิด PR ให้ตรวจสอบลิงก์และโครงสร้างแบบ strict:

```sh
uv run mkdocs build --strict
```

## แนวทางการเขียน

### ไฟล์ 2 ภาษา (EN / TH)
- หน้าภาษาอังกฤษใช้ชื่อ `<Page-Name>.md`
- หน้าภาษาไทยใช้ชื่อ `<Page-Name>.th.md`
- เมื่อเพิ่มหน้าใหม่ ให้อัปเดต `docs/mkdocs.yaml` (`nav` + `nav_translations`) และ `docs/wiki/_Sidebar.md`

### ลิงก์แบบ Relative
ใช้ลิงก์ `.md` แบบ relative เสมอ (เช่น `./FAQ.md` หรือ `./Getting-Started.md#ขั้นตอนถัดไป`) โดย `mkdocs build --strict` จะตรวจสอบให้

### กล่องข้อความ (GitHub Alerts)
ใช้รูปแบบ GitHub alerts เพื่อให้อ่านสวยทั้งบน GitHub และ MkDocs:

```markdown
> [!TIP]
> คำแนะนำเพิ่มเติมตรงนี้
```

### ป้ายเวอร์ชัน (Badges)
เขียน `<sup>Since: next release</sup>` หรือ `<sup>Since: 0.5.16</sup>` (ไม่ใส่ prefix `v` ให้ตรงกับ tag ของ MUZUwm) hook `docs/hooks/shortcodes.py` จะแปลงเป็นป้ายให้อัตโนมัติ
