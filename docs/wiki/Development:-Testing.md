# Testing & Verification

Run the full automated verification suite:

```sh
make all tests po
bash tests/test_runner.sh
```

What `tests/test_runner.sh` covers:

- **28 C unit test binaries** on `Stable` (including `test_i18n` and `test_prompt`), or **29** on `unstable` <sup>Since: next release</sup> (adds `test_anim_config`).
- Python CLI tests (`bin/muzu`).
- Session install verification (`tests/test_session_install.sh`).
- **Xvfb ASan + UBSan** integration tests (IPC, EWMH, shade, resize, maximize).

## Building with Sanitizers

```sh
make asan
```
