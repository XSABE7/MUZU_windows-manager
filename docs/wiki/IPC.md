# IPC, `muzu msg`

MUZUwm includes a zero-dependency local UNIX socket IPC server (`src/core/ipc.c`) paired with the `muzu msg` CLI client (`bin/muzu`).

## Security Model

- Uses an **`AF_UNIX` stream socket** with **`0600`** permissions.
- Verifies peer UID via **`SO_PEERCRED`** on Linux.
- Rejects control characters in incoming commands.
- Responses are **newline-delimited JSON**.
- `cmd <action>` only dispatches **allowlisted** WM/BSP actions — arbitrary shell `exec` is explicitly disallowed over IPC.

## CLI Usage

```sh
muzu msg [--socket PATH] [--json] <cmd>
```

Common examples:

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

## Command Reference

| Command | Description |
| :--- | :--- |
| `version` | Return the running MUZUwm version string (`LTS 5.20`). |
| `state` | Summary: `version`, `workspace`, `num_workspaces`, `monitor_count`, `mode`, `client_count`, `focused_window`, `sm_client_id`, `xi2`. |
| `workspaces` | List workspaces and their active status. |
| `monitors` | List detected monitors, CRTC IDs, and geometry. |
| `clients` | List managed client windows (including frame ID). |
| `get_tree` | Export full per-monitor / per-workspace BSP layout tree as JSON. |
| `subscribe <events>` | Stream live events (`focus`, `workspace`, `window`, `title`, `monitor`, `shutdown`, `all`). |
| `reload` / `restart` | Live reload configuration or perform an in-place WM restart. |
| `focus` / `ping <window_id>` | Focus a window or send an asynchronous `_NET_WM_PING` probe. |
| `cmd <action>` | Dispatch an allowlisted WM/BSP action (shell `exec` is disallowed). |
