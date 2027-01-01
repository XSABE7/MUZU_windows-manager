#!/usr/bin/env python3
"""Unit and mock-socket integration tests for `muzu msg` CLI."""

import importlib.machinery
import importlib.util
import os
import socket
import subprocess
import sys
import tempfile
import threading
import unittest

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
BIN_PATH = os.path.join(REPO_ROOT, "bin", "muzu")


def load_muzu_module():
    loader = importlib.machinery.SourceFileLoader("muzu_cli", BIN_PATH)
    spec = importlib.util.spec_from_loader("muzu_cli", loader)
    mod = importlib.util.module_from_spec(spec)
    loader.exec_module(mod)
    return mod


muzu = load_muzu_module()


class MockIpcServer:
    """Single-request or multi-request AF_UNIX mock server for tests."""

    def __init__(self, sock_path, handler):
        self.sock_path = sock_path
        self.handler = handler
        self.received = []
        self._stop = threading.Event()
        self._srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self._srv.bind(sock_path)
        self._srv.listen(4)
        self._srv.settimeout(0.1)
        self._thread = threading.Thread(target=self._serve, daemon=True)

    def __enter__(self):
        self._thread.start()
        return self

    def __exit__(self, exc_type, exc, tb):
        self._stop.set()
        self._thread.join(timeout=2.0)
        self._srv.close()

    def _serve(self):
        while not self._stop.is_set():
            try:
                conn, _ = self._srv.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            with conn:
                conn.settimeout(1.0)
                buf = bytearray()
                while True:
                    chunk = conn.recv(1024)
                    if not chunk:
                        break
                    nl = chunk.find(b"\n")
                    if nl != -1:
                        buf.extend(chunk[:nl])
                        break
                    buf.extend(chunk)
                req = buf.decode("utf-8", errors="replace")
                self.received.append(req)
                resp = self.handler(req, conn)
                if resp is not None:
                    try:
                        conn.sendall(resp)
                    except OSError:
                        pass


class TestMuzuCliHelpers(unittest.TestCase):
    def test_resolve_socket_path_matches_c_logic(self):
        self.assertEqual(
            muzu.resolve_socket_path(
                env={
                    "MUZUWM_SOCKET": "/tmp/custom-muzu.sock",
                    "XDG_RUNTIME_DIR": "/run/user/1000",
                    "DISPLAY": ":0",
                },
                uid=1000,
            ),
            "/tmp/custom-muzu.sock",
        )

        # Reject invalid MUZUWM_SOCKET (relative, control chars, >= 108 bytes)
        for bad in ("relative.sock", "/tmp/bad\n.sock", "/tmp/bad\x01.sock", "/" + "a" * 107):
            with self.assertRaises(ValueError):
                muzu.resolve_socket_path(
                    env={
                        "MUZUWM_SOCKET": bad,
                        "XDG_RUNTIME_DIR": "/run/user/1000",
                        "DISPLAY": ":0",
                    },
                    uid=1000,
                )

        # XDG_RUNTIME_DIR with and without trailing slash
        self.assertEqual(
            muzu.resolve_socket_path(
                env={"XDG_RUNTIME_DIR": "/run/user/1000", "DISPLAY": ":0.0"},
                uid=1000,
            ),
            "/run/user/1000/muzuwm-:0.0.sock",
        )
        self.assertEqual(
            muzu.resolve_socket_path(
                env={"XDG_RUNTIME_DIR": "/run/user/1000/", "DISPLAY": ":1"},
                uid=1000,
            ),
            "/run/user/1000/muzuwm-:1.sock",
        )

        # Fallback to /tmp when XDG_RUNTIME_DIR is absent or relative
        self.assertEqual(
            muzu.resolve_socket_path(env={"DISPLAY": ":2"}, uid=1042),
            "/tmp/muzuwm-1042-:2.sock",
        )
        self.assertEqual(
            muzu.resolve_socket_path(
                env={"XDG_RUNTIME_DIR": "relative/dir", "DISPLAY": ":2"},
                uid=1042,
            ),
            "/tmp/muzuwm-1042-:2.sock",
        )

        # Display sanitization and empty/unset fallback to "0"
        san_path = muzu.resolve_socket_path(
            env={"XDG_RUNTIME_DIR": "/run/user/1000", "DISPLAY": ":0/../../x y"},
            uid=1000,
        )
        self.assertEqual(os.path.dirname(san_path), "/run/user/1000")
        self.assertTrue(os.path.basename(san_path).startswith("muzuwm-"))
        self.assertNotIn(" ", os.path.basename(san_path))
        self.assertEqual(
            muzu.resolve_socket_path(env={"XDG_RUNTIME_DIR": "/run/user/1000"}, uid=1000),
            "/run/user/1000/muzuwm-0.sock",
        )
        self.assertEqual(
            muzu.resolve_socket_path(env={"DISPLAY": ""}, uid=1000),
            "/tmp/muzuwm-1000-0.sock",
        )
        # Overlong XDG_RUNTIME_DIR falls back to /tmp, and DISPLAY truncates at 47 chars
        long_disp = "A" * 60
        self.assertEqual(
            muzu.resolve_socket_path(
                env={"XDG_RUNTIME_DIR": "/" + "d" * 100, "DISPLAY": long_disp},
                uid=1000,
            ),
            f"/tmp/muzuwm-1000-{'A' * 47}.sock",
        )

    def test_send_ipc_command_read_cap_and_timeout(self):
        with tempfile.TemporaryDirectory() as tmp:
            sock_path = os.path.join(tmp, "cap.sock")
            oversized = b'{"ok":true,"data":"' + (b"x" * 70000) + b'"}\n'
            with MockIpcServer(sock_path, lambda _req, _conn: oversized):
                with self.assertRaises(ValueError):
                    muzu.send_ipc_command(sock_path, "state")

            slow_path = os.path.join(tmp, "slow.sock")

            def slow_handler(_req, _conn):
                threading.Event().wait(0.4)
                return b'{"ok":true}\n'

            with MockIpcServer(slow_path, slow_handler):
                with self.assertRaises(OSError):
                    muzu.send_ipc_command(slow_path, "version", timeout=0.05)


class TestMuzuMsgCli(unittest.TestCase):
    def _run_cli(self, args, env_overrides=None):
        env = os.environ.copy()
        if env_overrides:
            env.update(env_overrides)
        return subprocess.run(
            [sys.executable, BIN_PATH] + args,
            capture_output=True,
            text=True,
            env=env,
            timeout=5,
        )

    def test_version_prints_json_line(self):
        with tempfile.TemporaryDirectory() as tmp:
            sock_path = os.path.join(tmp, "muzu.sock")
            with MockIpcServer(
                sock_path, lambda _req, _conn: b'{"ok":true,"version":"0.5.17"}\n'
            ) as srv:
                res = self._run_cli(["msg", "--socket", sock_path, "version"])
                self.assertEqual(res.returncode, 0, res.stderr)
                self.assertEqual(res.stdout.strip(), '{"ok":true,"version":"0.5.17"}')
                self.assertEqual(res.stderr, "")
                self.assertEqual(srv.received, ["version"])

    def test_reload_ack_plain_and_json_modes(self):
        with tempfile.TemporaryDirectory() as tmp:
            sock_path = os.path.join(tmp, "muzu.sock")
            with MockIpcServer(
                sock_path, lambda _req, _conn: b'{"ok":true,"command":"reload"}\n'
            ) as srv:
                plain = self._run_cli(["msg", f"--socket={sock_path}", "cmd", "reload"])
                self.assertEqual(plain.returncode, 0, plain.stderr)
                self.assertEqual(plain.stdout.strip(), "ok")
                self.assertEqual(plain.stderr, "")

                raw = self._run_cli(["msg", "--socket", sock_path, "--json", "cmd", "reload"])
                self.assertEqual(raw.returncode, 0, raw.stderr)
                self.assertEqual(raw.stdout.strip(), '{"ok":true,"command":"reload"}')
                self.assertEqual(raw.stderr, "")
                self.assertEqual(srv.received, ["cmd reload", "cmd reload"])

    def test_error_response_plain_and_json_modes(self):
        with tempfile.TemporaryDirectory() as tmp:
            sock_path = os.path.join(tmp, "muzu.sock")
            err_payload = b'{"ok":false,"error":"workspace out of range"}\n'
            with MockIpcServer(sock_path, lambda _req, _conn: err_payload):
                plain = self._run_cli(
                    ["msg", "cmd", "workspace_99"],
                    env_overrides={"MUZUWM_SOCKET": sock_path},
                )
                self.assertEqual(plain.returncode, 1)
                self.assertEqual(plain.stdout, "")
                self.assertIn("workspace out of range", plain.stderr)
                self.assertNotIn("Traceback", plain.stderr)

                raw = self._run_cli(
                    ["msg", "--json", "cmd", "workspace_99"],
                    env_overrides={"MUZUWM_SOCKET": sock_path},
                )
                self.assertEqual(raw.returncode, 1)
                self.assertEqual(raw.stdout.strip(), '{"ok":false,"error":"workspace out of range"}')
                self.assertEqual(raw.stderr, "")

    def test_missing_socket_exits_1_without_traceback(self):
        with tempfile.TemporaryDirectory() as tmp:
            missing = os.path.join(tmp, "does-not-exist.sock")
            res = self._run_cli(["msg", "--socket", missing, "version"])
            self.assertEqual(res.returncode, 1)
            self.assertEqual(res.stdout, "")
            self.assertTrue(res.stderr.strip())
            self.assertNotIn("Traceback", res.stderr)

    def test_malformed_json_exits_1_without_traceback(self):
        with tempfile.TemporaryDirectory() as tmp:
            for payload in (b"{not-valid-json\n", b'{"ok":"true"}\n', b""):
                sock_path = os.path.join(tmp, f"bad_{len(payload)}.sock")
                with MockIpcServer(sock_path, lambda _req, _conn, p=payload: p):
                    res = self._run_cli(["msg", "--socket", sock_path, "version"])
                    self.assertEqual(res.returncode, 1)
                    self.assertEqual(res.stdout, "")
                    self.assertTrue(res.stderr.strip())
                    self.assertNotIn("Traceback", res.stderr)

    def test_usage_errors_exit_2(self):
        for args in (
            ["msg"],
            ["msg", "--unknown-flag", "version"],
            ["msg", "--socket"],
            ["msg", "--socket=", "version"],
            ["msg", "cmd\nbad"],
            ["msg", "cmd\rbad"],
            ["msg", "x" * 512],
        ):
            res = self._run_cli(args)
            self.assertEqual(res.returncode, 2, f"args={args} stdout={res.stdout} stderr={res.stderr}")
            self.assertTrue(res.stderr.strip(), f"expected stderr for {args}")
            self.assertNotIn("Traceback", res.stderr)

        with self.assertRaises(ValueError):
            muzu.send_ipc_command("/tmp/unused.sock", "cmd\x00bad")

    def test_help_mentions_msg(self):
        top_help = self._run_cli(["--help"])
        self.assertEqual(top_help.returncode, 0)
        self.assertIn("msg", top_help.stdout)

        msg_help = self._run_cli(["msg", "--help"])
        self.assertEqual(msg_help.returncode, 0)
        self.assertIn("--socket", msg_help.stdout)
        self.assertIn("--json", msg_help.stdout)


if __name__ == "__main__":
    unittest.main()
