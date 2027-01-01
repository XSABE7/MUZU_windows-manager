# Security Policy

## Supported Versions

Security fixes and advisories apply to the current **`Stable`** branch release of **MUZUwm** (`XSABE7/MUZU_windows-manager`). Older releases and development branches are not guaranteed to receive backported security patches.

| Version / Branch | Supported | Notes |
| :--- | :--- | :--- |
| `0.5.18` (`unstable`) | :white_check_mark: Yes | Current development release (`0.5.18 (Cheetah project)`) |
| `unstable` / `Daily-mess` | :warning: Best-effort | Pre-release development branches; fixes land during active development |
| `0.5.17` and earlier | :x: No | Older releases — please upgrade to `0.5.18` |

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
3. Component or file involved (for example, `src/core/ipc.c`, `bin/muzu`, `Python/muzuwm_settings.py`, or `bin/muzu-session`).
4. Minimal reproduction steps, proof-of-concept (PoC) command or X11 client snippet, or ASan/UBSan crash trace if available.
5. Impact assessment (crash/DoS, privilege escalation, arbitrary file write, command injection, etc.).

### What to Expect

* **Acknowledgment:** We aim to acknowledge private reports within a few days as a maintainer-run project.
* **Triage & Fix:** Confirmed vulnerabilities affecting `Stable` will be patched and verified against the unit test and Xvfb ASan/UBSan integration suites (`bash tests/test_runner.sh`) before publication.
* **Disclosure:** Please allow reasonable time for a fix and release on `Stable` before publicly disclosing details. Credit will be given in release notes or advisories if requested.

---

## Scope

### In Scope

* **Core Window Manager (`src/`, `include/`):** Memory safety issues (buffer overflows, use-after-free, null dereferences, integer overflows, leaks), malformed X11/EWMH/ICCCM property handling, and local IPC socket/protocol handling (`src/core/ipc.c`).
* **CLI & Session Scripts (`bin/muzu`, `bin/muzu-session`, `Makefile`):** Install prefix validation, privilege/path handling, uninstall safety, and config/environment parsing (`enable_compositor`, `MUZU_ENABLE_COMPOSITOR`, `MUZU_PICOM_LOG`, `XDG_CONFIG_HOME`).
* **Python Utilities (`Python/muzuwm_settings.py`):** Backup archive validation/extraction safety (path traversal, symlink/special entry rejection, size limits) and config handling.
* **Configuration Parsers (`src/config/config_rules.c`, `config/`):** Parsing of `muzuwm.conf`, `settings.conf`, `shortcuts.conf`, and `rules.conf`.

### Out of Scope

* **X11 Server Architecture Limitations:** Inherent X11 protocol design traits (e.g., lack of strict per-client isolation compared to Wayland) that are outside a window manager's control.
* **External / Third-Party Software:** Vulnerabilities in `picom`, `Xorg`, `Xephyr`, `Cairo`, `Fontconfig`, terminals, browsers, or external shells/desktop environments (such as Fluid LDE).
* **Nested `Xephyr` GLX Visual Glitches:** Known rendering quirks with `picom` `backend = "glx"` inside nested `Xephyr` (`run-xephyr.sh` disables `picom` by default).
* **User-Authored Commands:** Arbitrary commands intentionally configured by the user in `~/.config/muzuwm/shortcuts.conf` or `rules.conf`.

---

## Built-in Security Practices (`0.5.18`)

* **Backup Archive Hardening (`Python/muzuwm_settings.py`):** Restricts backup members to an allowlist, rejects path traversal/symlinks/special entries, and enforces per-file and total size limits.
* **Prefix Validation (`bin/muzu`):** Validates install prefixes and rejects unsafe characters or paths before uninstall operations.
* **Sanitizer Verification (`Makefile`, `tests/test_runner.sh`, `tests/test_integration_xvfb.sh`):** Includes an `asan` build target and automated unit plus headless Xvfb ASan/UBSan integration tests.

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
