# ระบบหลายภาษา (GNU `gettext`)

MUZUwm ใช้ GNU `gettext` ด้วย textdomain `"muzuwm"` ร่วมกันทั้ง `muzuwm` และ `muzuwm-settings` โดยมี **ภาษาไทย (`po/th.po`)** เป็นไฟล์แปลชุดแรกที่มากับระบบ

การวาดตัวอักษรใช้ `pangoxft` และ `xft` (รองรับ HarfBuzz/libthai shaping) พร้อมการตัดชื่อหน้าต่างแบบ **ปลอดภัยตามขอบเขต UTF-8 codepoint** ทำให้สระและวรรณยุกต์ภาษาไทยไม่ขาดกลางตัวอักษร

## ทดลองและคอมไพล์ไฟล์แปลภาษา

```sh
LANGUAGE=th muzuwm-settings   # ทดลองแสดงผล UI ภาษาไทย
make pot                      # ดึงข้อความใหม่เป็น po/muzuwm.pot
make update-po                # รวม po/muzuwm.pot เข้าสู่ po/*.po
make po                       # คอมไพล์เป็น po/<lang>/LC_MESSAGES/muzuwm.mo
```

## วิธีเพิ่มภาษาใหม่

1. เพิ่มรหัสภาษา (เช่น `ja`, `de`) ลงในไฟล์ `po/LINGUAS`
2. คัดลอก `po/muzuwm.pot` เป็น `po/<lang>.po`
3. แปลข้อความในช่อง `msgstr` ของ `po/<lang>.po`
4. สั่ง `make po` เพื่อคอมไพล์ `po/<lang>/LC_MESSAGES/muzuwm.mo`
5. ทดสอบด้วย `LANGUAGE=<lang> muzuwm-settings` และรัน `make all tests po` (`test_i18n`)
