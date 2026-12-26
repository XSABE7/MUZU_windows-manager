# Security Policy

## Supported Versions

Security fixes and advisories apply to the current **`Stable`** branch release of **MUZUwm** (`XSABE7/MUZU_windows-manager`). Older releases and development branches are not guaranteed to receive backported security patches.

| Version / Branch | Supported | Notes |
| :--- | :--- | :--- |
| `0.5.11` (`Stable`) | :white_check_mark: Yes | Current supported `Stable` release (`0.5.11(12-20-2026)`) |
| `unstable` / `Daily-mess` | :warning: Best-effort | Pre-release development branches; fixes land during active development |
| `0.4.x` and earlier | :x: No | Previous `Stable` baseline (`0.4.0`) — please upgrade to `0.5.11` |

To check your installed version, run:

```bash
muzu -v
```

---

## Reporting a Vulnerability

**Please do not report security vulnerabilities through public GitHub Issues, Pull Requests, or the public Discord server.**

Instead, report vulnerabilities privately to the Lead Developer and Maintainer (`peachyX86SABE7`):

* **Email (preferred):** `leenawatsuj@hotmail.com`
* **GitHub Private Vulnerability Reporting:** Use the **Security → Report a vulnerability** form on [XSABE7/MUZU_windows-manager](https://www.google.com/search?q=https%3A%2F%2Fgithub.com%2FXSABE7%2FMUZU_windows-manager) (if enabled)

To help reproduce and triage the issue quickly, please include:

1. Affected version (`muzu -v`) and branch (`Stable`, `unstable`, or `Daily-mess`).
2. Environment details (Linux distribution, Xorg / Xephyr / Xvfb version, optional `picom` version if enabled).
3. Component or file involved (for example, `src/titlebar.c`, `bin/muzu`, `Python/muzuwm_updater.py`, or `bin/muzu-session`).
4. Minimal reproduction steps, proof-of-concept (PoC) command or X11 client snippet, or ASan/UBSan crash trace if available.
5. Impact assessment (crash/DoS, privilege escalation, arbitrary file write, command injection, etc.).

### What to Expect

* **Acknowledgment:** We aim to acknowledge private reports within a few days as a maintainer-run project.
* **Triage & Fix:** Confirmed vulnerabilities affecting `Stable` will be patched and verified against the unit test and Xvfb ASan/UBSan integration suites (`bash tests/test_runner.sh`) before publication.
* **Disclosure:** Please allow reasonable time for a fix and release on `Stable` before publicly disclosing details. Credit will be given in release notes or advisories if requested.

---

## Scope

### In Scope

* **Core Window Manager (`src/`, `include/`):** Memory safety issues (buffer overflows, use-after-free, null dereferences, integer overflows, leaks), malformed X11/EWMH/ICCCM property handling, and `_MUZU_TITLEBAR_CONFIG` / `_MUZU_TITLEBAR_STATE` parsing (max 8192 bytes).
* **CLI & Session Scripts (`bin/muzu`, `bin/muzu-session`, `Makefile`):** Install prefix validation, privilege/path handling, uninstall safety, and config/environment parsing (`enable_compositor`, `MUZU_ENABLE_COMPOSITOR`, `MUZU_PICOM_LOG`).
* **Python Utilities (`Python/muzuwm_updater.py`, `Python/muzuwm_settings.py`):** Tarball extraction safety (path traversal / Tar-Slip, symlink/special archive entry rejection, extracted size limit, file permission sanitization), GitHub branch fetching, and config handling.
* **Configuration Parsers (`src/config_rules.c`, `config/`):** Parsing of `muzuwm.conf`, `settings.conf`, `shortcuts.conf`, `fullscreen_allowlist`, and `auto_allowlist`.

### Out of Scope

* **X11 Server Architecture Limitations:** Inherent X11 protocol design traits (e.g., lack of strict per-client isolation compared to Wayland) that are outside a window manager's control.
* **External / Third-Party Software:** Vulnerabilities in `picom`, `Xorg`, `Xephyr`, `Cairo`, `Fontconfig`, terminals, browsers, or external shells/desktop environments (such as Fluid LDE).
* **Nested `Xephyr` GLX Visual Glitches:** Known rendering quirks with `picom` `backend = "glx"` inside nested `Xephyr` (use `./run-xephyr.sh --no-picom` for testing).
* **User-Authored Commands:** Arbitrary commands intentionally configured by the user in `~/.config/muzuwm/auto_allowlist` or `~/.config/muzuwm/shortcuts.conf`.

---

## Built-in Security Practices (Stable `0.5.11`)

* **Archive Extraction Hardening (`Python/muzuwm_updater.py`):** Rejects unsafe archive entry types and path traversal outside the extraction root, caps total extracted bytes, creates the extraction directory with mode `0700`, and sanitizes extracted file permissions (`(mode & 0o755) | 0o600`).
* **Prefix Validation (`bin/muzu`, `Python/muzuwm_updater.py`):** Validates install prefixes and rejects unsafe characters or paths before build, install, or uninstall operations.
* **Property Size Limits (`src/titlebar.c`):** Caps `_MUZU_TITLEBAR_CONFIG` root property payloads at 8192 bytes.
* **Sanitizer Verification (`Makefile`, `tests/test_runner.sh`):** Includes an `asan` build target and automated unit plus headless Xvfb ASan/UBSan integration tests.

---

## Safe Verification & Testing

Please test potential issues locally using an isolated environment rather than against live user sessions:

```bash
# Run unit tests + headless Xvfb ASan/UBSan integration suite
bash tests/test_runner.sh

# Run an isolated nested Xephyr session without compositor
./run-xephyr.sh --no-picom
```

For general project rules, maintainer standards, and contribution guidelines, see [CONTRIBUTING.md](https://www.google.com/search?q=CONTRIBUTING.md) and [doc-for-dev/](https://www.google.com/search?q=doc-for-dev%2F).
