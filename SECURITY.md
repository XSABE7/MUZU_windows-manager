# Security Policy

## Supported Versions

Security and stability fixes apply to **`MUZUwm LTS 5.20`**, the **first Long-Term Support (LTS) branch** of **MUZUwm** (`peachyX86SABE7/MUZUwm`), as well as the latest `Stable` release. Security and stability backports are maintained on the `LTS 5.20` (`lts-5.20`) branch; `0.5.19` and earlier releases remain End-of-Life (EOL) without backports.

| Version / Branch | Supported | Notes |
| :--- | :--- | :--- |
| `LTS 5.20` (`lts-5.20`) | :white_check_mark: Yes (LTS) | First Long-Term Support branch — receives security and stability backports |
| `unstable` | :warning: Best-effort | Pre-release development branch; fixes land during active development |
| `0.5.19` and earlier | :x: No | End-of-life (EOL, no backports) — please upgrade to `LTS 5.20` |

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

1. Affected version (`muzu -v`) and branch (`lts-5.20`, `Stable`, or `unstable`).
2. Environment details (Linux distribution, Xorg / Xephyr / Xvfb version, optional `picom` version if enabled).
3. Component or file involved (for example, `src/core/ipc.c`, `bin/muzu`, or `bin/muzu-session`).
4. Minimal reproduction steps, proof-of-concept (PoC) command or X11 client snippet, or ASan/UBSan crash trace if available.
5. Impact assessment (crash/DoS, privilege escalation, arbitrary file write, command injection, etc.).

### What to Expect

* **Acknowledgment:** We aim to acknowledge private reports within a few days as a maintainer-run project.
* **Triage & Fix:** Confirmed vulnerabilities affecting `LTS 5.20` or `Stable` will be patched and verified against the unit test and Xvfb ASan/UBSan integration suites (`bash tests/test_runner.sh`) before publication.
* **Disclosure:** Please allow reasonable time for a fix and release/backport on `LTS 5.20` and `Stable` before publicly disclosing details. Credit will be given in release notes or advisories if requested.

---

## Scope

### In Scope

* **Core Window Manager (`src/`, `include/`):** Memory safety issues (buffer overflows, use-after-free, null dereferences, integer overflows, leaks), malformed X11/EWMH/ICCCM property handling, and local IPC socket/protocol handling (`src/core/ipc.c`).
* **CLI & Session Scripts (`bin/muzu`, `bin/muzu-session`, `Makefile`):** Install prefix validation, privilege/path handling, uninstall safety, and config/environment parsing (`enable_compositor`, `MUZU_ENABLE_COMPOSITOR`, `MUZU_PICOM_LOG`, `XDG_CONFIG_HOME`).
* **Configuration Parsers (`src/config/config_rules.c`, `config/`):** Parsing of `muzuwm.conf`, `settings.conf`, `shortcuts.conf`, and `rules.conf`.

### Out of Scope

* **X11 Server Architecture Limitations:** Inherent X11 protocol design traits (e.g., lack of strict per-client isolation compared to Wayland) that are outside a window manager's control.
* **External / Third-Party Software:** Vulnerabilities in `picom`, `Xorg`, `Xephyr`, `Pango`, `HarfBuzz`, `Fontconfig`, `gdk-pixbuf`, terminals, browsers, or external shells/desktop environments.
* **Nested `Xephyr` GLX Visual Glitches:** Known rendering quirks with `picom` `backend = "glx"` inside nested `Xephyr` (`run-xephyr.sh` disables `picom` by default).
* **User-Authored Commands:** Arbitrary commands intentionally configured by the user in `~/.config/muzuwm/shortcuts.conf` or `rules.conf`.

---

## Built-in Security Practices (`LTS 5.20`)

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
