# การทดสอบและตรวจสอบ

รันชุดทดสอบอัตโนมัติทั้งหมดได้ด้วยคำสั่ง:

```sh
make all tests po
bash tests/test_runner.sh
```

สิ่งที่ `tests/test_runner.sh` ครอบคลุม:

- **C unit tests 28 ตัว** บน `Stable` (รวม `test_i18n` และ `test_prompt`) หรือ **29 ตัว** บน `unstable` <sup>Since: next release</sup> (เพิ่ม `test_anim_config`)
- ชุดทดสอบ Python CLI (`bin/muzu`)
- ตรวจสอบการติดตั้ง session (`tests/test_session_install.sh`)
- ชุดทดสอบ integration บน **Xvfb พร้อม ASan + UBSan** (IPC, EWMH, shade, resize, maximize)

## คอมไพล์พร้อม Sanitizers

```sh
make asan
```
