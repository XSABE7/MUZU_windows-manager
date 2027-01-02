(function () {
  "use strict";

  window.MUZU_DOCS = {
    features: [
      {
        title: { en: "Hybrid Floating + BSP", th: "Hybrid Floating + BSP" },
        body: {
          en: "Start in comfortable floating mode with 10px edge resistance (Shift bypass) and BSP-guided placement, switch to dynamic tiling live, or mix both with per-app rules and snap previews.",
          th: "เริ่มในโหมด floating พร้อมแรงต้านขอบจอ/ขอบหน้าต่าง 10px (กด Shift ข้ามได้) และตำแหน่งแนะนำแบบ BSP สลับเป็น tiling ได้ทันที หรือผสมทั้งสองแบบด้วยกฎรายแอป"
        }
      },
      {
        title: { en: "Pure obrender SSD & Menus", th: "obrender SSD & เมนูแท้" },
        body: {
          en: "Openbox-compatible reparenting SSD frames (11 themes), desktop menu, Alt+Tab switcher, and hung-app confirmation dialog rendered via obrender + pangoxft/xft with zero GTK3/Cairo/Pixman.",
          th: "รองรับเฟรม SSD แบบ reparenting ที่เข้ากันกับธีม Openbox (11 ธีม), เมนูเดสก์ท็อป, Alt+Tab และ dialog แอปค้าง วาดด้วย obrender + pangoxft/xft ไร้ GTK3/Cairo/Pixman"
        }
      },
      {
        title: { en: "Window Shading & Keyboard MR", th: "Window Shading & คีย์บอร์ด" },
        body: {
          en: "Full frame-level shading (_NET_WM_STATE_SHADED, toggle_shade, optional S button in NLIMCDS) plus EWMH MOVE_KEYBOARD (10) and edge-locking SIZE_KEYBOARD (9) modes.",
          th: "รองรับ shading ระดับเฟรม (_NET_WM_STATE_SHADED, toggle_shade, ปุ่ม S ใน NLIMCDS) และโหมดคีย์บอร์ด MOVE_KEYBOARD (10) กับ SIZE_KEYBOARD (9) แบบ edge-locking"
        }
      },
      {
        title: { en: "Local JSON IPC", th: "Local JSON IPC" },
        body: {
          en: "Zero-dependency AF_UNIX socket server (0600, SO_PEERCRED) lets you query state, get_tree, subscribe to live events, reload/restart, focus/ping windows, and run allowlisted actions.",
          th: "เซิร์ฟเวอร์ AF_UNIX socket ในตัว (0600, SO_PEERCRED) ใช้ถามสถานะ, get_tree, subscribe อีเวนต์สด, reload/restart, focus/ping และสั่ง action ผ่าน muzu msg"
        }
      },
      {
        title: { en: "Thai-First GNU gettext", th: "i18n ภาษาไทยด้วย gettext" },
        body: {
          en: "Shared \"muzuwm\" textdomain (po/th.po) powers both muzuwm and muzuwm-settings, with UTF-8-boundary-safe Thai title truncation and a standard .po workflow ready for more languages.",
          th: "ใช้ textdomain \"muzuwm\" ร่วมกัน (po/th.po) ทั้งใน muzuwm และ muzuwm-settings พร้อมการตัดชื่อหน้าต่างไทยตามขอบเขต UTF-8 และโครงสร้าง .po รองรับเพิ่มภาษาอื่น"
        }
      },
      {
        title: { en: "Hardened First LTS", th: "LTS ตัวแรก แน่นและปลอดภัย" },
        body: {
          en: "Hardened C11 flags (stack/clash/fortify/RELRO/NOW/NX), bounded BSP and strut caps, tear-free XSync resize handshake, and 28 C unit tests plus Xvfb ASan + UBSan integration checks.",
          th: "คอมไพล์ด้วย hardening flags ครบ จำกัดขอบเขต BSP และ strut มี XSync กันภาพฉีก พร้อม C unit tests 28 ตัว และชุดทดสอบ Xvfb ASan + UBSan"
        }
      }
    ],

    comparison: {
      headers: {
        en: ["Feature", "Openbox", "Pure Tiling (bspwm)", "MUZUwm (LTS 5.20)"],
        th: ["ฟีเจอร์", "Openbox", "Pure Tiling (bspwm)", "MUZUwm (LTS 5.20)"]
      },
      rows: {
        en: [
          ["Window Layout", "Pure floating only", "Pure tiling", "Hybrid Floating + BSP Tiling (per-monitor / per-workspace)"],
          ["Snap & Edge Resistance", "Edge resistance only", "No built-in snap", "Live snap + BSP drop preview + 10px floating resistance (Shift bypass)"],
          ["Window Shading", "Frame-level shading", "None", "Frame-level shading (_NET_WM_STATE_SHADED, optional S button)"],
          ["Resize Sync (XSync)", "Legacy resize", "Varies by setup", "Built-in _NET_WM_SYNC_REQUEST handshake + 120 ms fallback"],
          ["Hung-App Prompt", "Confirmation dialog", "None built-in", "Non-blocking obrender Wait / Force Kill dialog (_NET_WM_PING)"],
          ["Local IPC Control", "None built-in", "bspc over UNIX socket", "Built-in AF_UNIX JSON IPC (muzu msg, get_tree, subscribe)"],
          ["Configuration Format", "Verbose XML (rc.xml)", "Shell + bspc/sxhkd", "Flat .conf files + live reload + atomic generator"],
          ["Settings GUI", "obconf (legacy)", "None built-in", "Built-in zero-GTK obrender Settings (muzu -s)"],
          ["Localization", "GNU gettext (po/*.po)", "None", "GNU gettext (po/th.po Thai first, Openbox-style workflow)"],
          ["Border & Decorations", "obrender themes", "Solid border only", "Reparenting obrender SSD (CSD/Motif/shaped stay frameless)"],
          ["Memory & Security", "Standard C packaging", "Minimal checks", "Hardened flags, bounded limits, Xvfb ASan+UBSan suite"]
        ],
        th: [
          ["การจัดวางหน้าต่าง", "Floating อย่างเดียว", "Tiling อย่างเดียว", "Hybrid Floating + BSP Tiling (แยกต่อจอ/ต่อ workspace)"],
          ["Snap & แรงต้านขอบ", "มี edge resistance", "ไม่มี snap ในตัว", "Live snap + BSP drop preview + resistance 10px (กด Shift ข้าม)"],
          ["Window Shading", "Shading ระดับเฟรม", "ไม่มี", "Shading ระดับเฟรม (_NET_WM_STATE_SHADED, ปุ่ม S)"],
          ["Resize Sync (XSync)", "ปรับขนาดแบบเก่า", "แล้วแต่ชุดเครื่องมือ", "_NET_WM_SYNC_REQUEST + timeout fallback 120 ms"],
          ["Dialog แอปค้าง", "มีหน้าต่างยืนยัน", "ไม่มีในตัว", "obrender Wait / Force Kill (_NET_WM_PING ไม่บล็อก main loop)"],
          ["การสั่งงาน Local IPC", "ไม่มีในตัว", "bspc ผ่าน UNIX socket", "AF_UNIX JSON IPC ในตัว (muzu msg, get_tree, subscribe)"],
          ["รูปแบบคอนฟิก", "XML ยาว (rc.xml)", "Shell + bspc/sxhkd", "ไฟล์ .conf แบบเรียบ + live reload + atomic generator"],
          ["Settings GUI", "obconf (เก่า)", "ไม่มีในตัว", "obrender Settings ในตัว ไร้ GTK (muzu -s)"],
          ["การแปลภาษา (i18n)", "GNU gettext (po/*.po)", "ไม่มี", "GNU gettext (po/th.po ไทยก่อน พร้อมรับภาษาอื่น)"],
          ["กรอบและปุ่มหน้าต่าง", "obrender themes", "กรอบสีเรียบ", "Reparenting obrender SSD (CSD/Motif/shaped ไร้กรอบ)"],
          ["ความปลอดภัย & RAM", "แพ็กเกจ C มาตรฐาน", "ตรวจน้อย", "Hardened flags, จำกัดขอบเขต, Xvfb ASan+UBSan suite"]
        ]
      }
    },

    keybindings: {
      headers: {
        en: ["Shortcut", "Action"],
        th: ["คีย์ลัด", "การทำงาน"]
      },
      rows: {
        en: [
          ["Super+Return", "Launch terminal (wezterm / alacritty / xterm)"],
          ["Super+b", "Launch browser (x-www-browser / firefox / google-chrome)"],
          ["Super+e", "Launch file manager (thunar / pcmanfm / nautilus)"],
          ["Super+d", "Launch app launcher (rofi -show drun / xfce4-appfinder / dmenu_run)"],
          ["Super+v", "Toggle clipboard history (copyq / xfce4-popup-clipman)"],
          ["Super+q / Super+x", "Close focused window (opens obrender prompt if unresponsive)"],
          ["Super+Left / Super+Right", "Half-snap / tile left or right"],
          ["Super+Up / Super+m", "Maximize"],
          ["Super+Down", "Float window"],
          ["Super+f", "Toggle fullscreen"],
          ["Super+z", "Minimize"],
          ["Super+MLEFT / Super+MRIGHT", "Move (snap/BSP preview + 10px resistance) / Resize"],
          ["Alt+Tab / Alt+grave", "Window switcher / same-app switcher"],
          ["Super+1..0", "Recall window slot 1–10"],
          ["Super+Ctrl+1..4", "Switch workspace 1–4"],
          ["Super+Shift+1..4", "Move window to workspace 1–4"],
          ["Super+Page_Up / Page_Down", "Previous / Next workspace"],
          ["Super+Alt+Left / Right", "Focus previous / next monitor"],
          ["Super+Alt+Shift+Left / Right", "Move window to previous / next monitor"],
          ["Super+Space", "Cycle keyboard layout (layout_next)"],
          ["Print / Shift+Print / Alt+Print", "Screenshot (region / full screen / active window)"],
          ["XF86AudioRaise/Lower/Mute", "Adjust or mute audio via wpctl or pactl"],
          ["Super+Shift+e", "Log out"]
        ],
        th: [
          ["Super+Return", "เปิด terminal (wezterm / alacritty / xterm)"],
          ["Super+b", "เปิด browser (x-www-browser / firefox / google-chrome)"],
          ["Super+e", "เปิด file manager (thunar / pcmanfm / nautilus)"],
          ["Super+d", "เปิด app launcher (rofi -show drun / xfce4-appfinder / dmenu_run)"],
          ["Super+v", "เปิด clipboard history (copyq / xfce4-popup-clipman)"],
          ["Super+q / Super+x", "ปิดหน้าต่างที่โฟกัส (ขึ้น dialog ถามถ้าแอปค้าง)"],
          ["Super+Left / Super+Right", "จัดครึ่งซ้าย / ครึ่งขวา (tile/snap)"],
          ["Super+Up / Super+m", "ขยายเต็มพื้นที่ (maximize)"],
          ["Super+Down", "เปลี่ยนเป็น float"],
          ["Super+f", "สลับ fullscreen"],
          ["Super+z", "ย่อหน้าต่าง (minimize)"],
          ["Super+MLEFT / Super+MRIGHT", "ลากย้าย (snap/BSP preview + resistance 10px) / ลากปรับขนาด"],
          ["Alt+Tab / Alt+grave", "สลับหน้าต่าง / สลับหน้าต่างในแอปเดียวกัน"],
          ["Super+1..0", "เรียกคืน window slot 1–10"],
          ["Super+Ctrl+1..4", "สลับไป workspace 1–4"],
          ["Super+Shift+1..4", "ย้ายหน้าต่างไป workspace 1–4"],
          ["Super+Page_Up / Page_Down", "workspace ก่อนหน้า / ถัดไป"],
          ["Super+Alt+Left / Right", "ย้ายโฟกัสไปจอที่แล้ว / จอถัดไป"],
          ["Super+Alt+Shift+Left / Right", "ย้ายหน้าต่างไปจอที่แล้ว / จอถัดไป"],
          ["Super+Space", "สลับภาษาคีย์บอร์ด (layout_next)"],
          ["Print / Shift+Print / Alt+Print", "จับภาพหน้าจอ (region / เต็มจอ / หน้าต่างปัจจุบัน)"],
          ["XF86AudioRaise/Lower/Mute", "ปรับ/ปิดเสียงผ่าน wpctl หรือ pactl"],
          ["Super+Shift+e", "ออกจากระบบ (logout)"]
        ]
      }
    },

    configs: {
      headers: {
        en: ["File", "Purpose & Key Defaults"],
        th: ["ไฟล์", "หน้าที่และค่าเริ่มต้น"]
      },
      rows: {
        en: [
          ["settings.conf", "Session options, compositor, Polkit, XKB layouts, workspace_count = 4, ob_theme = Clearlooks-3.4, title_layout = NLIMC (accepts NLIMCDS for shade S button), new_window_behavior = float|tile, min_window_width/height = 100, theme_mode = light."],
          ["shortcuts.conf", "Flat MODS+KEY = ACTION bindings (Super, Alt, Ctrl, Shift; mouse MLEFT, MRIGHT, MMIDDLE). Supports toggle_shade, BSP actions, built-in WM actions, and exec <cmd>."],
          ["rules.conf", "Per-app rules matching class:, instance:, title:, or role: to control workspace, mode (float|tile), sticky, layer (normal|above|below), border, fullscreen, center, focus, and size (WxH)."],
          ["picom.conf", "Optional external compositor config (picom v12.5+/v13): backend = \"glx\", vsync = false, shadows, and fade/slide rules driven by _MUZU_WS_SLIDE (excludes menus, docks, desktop, notifications)."]
        ],
        th: [
          ["settings.conf", "ตัวเลือก session, compositor, Polkit, XKB layouts, workspace_count = 4, ob_theme = Clearlooks-3.4, title_layout = NLIMC (รองรับ NLIMCDS สำหรับปุ่ม S shade), new_window_behavior = float|tile, min_window_width/height = 100, theme_mode = light"],
          ["shortcuts.conf", "ผูกคีย์ลัดและเมาส์รูปแบบ MODS+KEY = ACTION (Super, Alt, Ctrl, Shift; MLEFT, MRIGHT, MMIDDLE) รองรับ toggle_shade, BSP actions, WM actions และ exec <cmd>"],
          ["rules.conf", "กฎรายแอปจับคู่ class:, instance:, title: หรือ role: เพื่อคุม workspace, mode (float|tile), sticky, layer (normal|above|below), border, fullscreen, center, focus และ size (WxH)"],
          ["picom.conf", "คอนฟิกสำหรับ compositor ภายนอก (picom v12.5+/v13): backend = \"glx\", vsync = false, เงา และ fade/slide ตาม _MUZU_WS_SLIDE (ยกเว้นเมนู, dock, desktop, notification)"]
        ]
      }
    },

    ipc: {
      headers: {
        en: ["Command", "Description"],
        th: ["คำสั่ง", "คำอธิบาย"]
      },
      rows: {
        en: [
          ["version", "Return the running MUZUwm version string (LTS 5.20)."],
          ["state", "Summary: version, workspace, num_workspaces, monitor_count, mode, client_count, focused_window, sm_client_id, xi2."],
          ["workspaces", "List workspaces and their active status."],
          ["monitors", "List detected monitors, CRTC IDs, and geometry."],
          ["clients", "List managed client windows (including frame ID)."],
          ["get_tree", "Export full per-monitor / per-workspace BSP layout tree as JSON."],
          ["subscribe <events>", "Stream live events (focus, workspace, window, title, monitor, shutdown, all)."],
          ["reload / restart", "Live reload configuration or perform an in-place WM restart."],
          ["focus / ping <window_id>", "Focus a window or send an asynchronous _NET_WM_PING probe."],
          ["cmd <action>", "Dispatch an allowlisted WM/BSP action (shell exec is disallowed)."]
        ],
        th: [
          ["version", "คืนค่าเวอร์ชันที่กำลังทำงาน (LTS 5.20)"],
          ["state", "สถานะรวม: version, workspace, num_workspaces, monitor_count, mode, client_count, focused_window, sm_client_id, xi2"],
          ["workspaces", "รายการ workspace และสถานะการใช้งาน"],
          ["monitors", "รายการจอ, CRTC ID และขนาด/พิกัดที่ตรวจพบ"],
          ["clients", "รายการหน้าต่าง client ทั้งหมด (รวม frame ID)"],
          ["get_tree", "ส่งออกโครงสร้างต้นไม้ BSP แยกตามจอและ workspace เป็น JSON"],
          ["subscribe <events>", "รับสตรีมอีเวนต์สด (focus, workspace, window, title, monitor, shutdown, all)"],
          ["reload / restart", "โหลดคอนฟิกใหม่แบบสด หรือ restart WM แบบไม่ปิด session"],
          ["focus / ping <window_id>", "โฟกัสหน้าต่าง หรือส่ง _NET_WM_PING เพื่อเช็กการตอบสนอง"],
          ["cmd <action>", "สั่ง action ใน allowlist เท่านั้น (ไม่อนุญาต exec)"]
        ]
      }
    },

    architecture: {
      headers: {
        en: ["Module", "Files", "Responsibility"],
        th: ["โมดูล", "ไฟล์หลัก", "หน้าที่"]
      },
      rows: {
        en: [
          ["src/core/", "main.c, wm.c, atoms.c, i18n.c, ipc.c, ping.c, wm_sync.c, startup_notify.c, colormap.c, session.c, wm_selection.c, xi2.c", "Main poll loop, 84 X11/EWMH atoms (69 supported), GNU gettext init, AF_UNIX IPC, _NET_WM_PING, XSync, startup notify, WM_S0, XSMP, XI2."],
          ["src/eventcore/", "events.c, events_keys.c, events_pointer.c, events_property.c, events_ewmh.c", "X11 event routing, shortcuts, focus-follows-mouse, property sync, ICCCM 4.1.4 synthetic UnmapNotify, EWMH ClientMessages."],
          ["src/actions/", "actions.c, actions_client.c, actions_layout.c, actions_stack.c", "Window lifecycle, shade/maximize/fullscreen, hung-app prompt trigger, BSP reflow, group-transient modal stacking & focus."],
          ["src/client/", "client_props.c, ewmh.c, frame.c, framerender.c, moveresize.c", "UTF-8-safe Thai title truncation, desktop layout/icon geometry/visible name, obrender reparenting SSD + shade, 10px edge resistance, keyboard moveresize (9/10)."],
          ["src/layout/", "bsp.c, monitors.c, workspace.c, struts.c", "bspwm-derived BSP tree (256-leaf cap), XRandR + Xinerama fallback, workspaces (max 10), struts (64-entry cap)."],
          ["src/ui/", "theme.c, menu.c, alttab.c, prompt.c, snap_preview.c", "Zero-GTK obrender menu, Alt+Tab switcher, non-blocking hung-app Wait/Force Kill dialog, snap/BSP drop overlays."],
          ["src/config/", "config_rules.c, config_gen.c", "settings.conf, shortcuts.conf, rules.conf parsers and atomic 0600 config template generator."],
          ["src/obrender/", "color.c, gradient.c, render.c, font.c, mask.c, image.c, button.c, instance.c, theme.c", "Ported Openbox theme engine (11 themes under themes/, PNG/SVG via gdk-pixbuf-2.0, pangoxft/xft shaping)."],
          ["src/settings/", "muzuwm_settings.c", "Standalone zero-GTK C11/obrender Settings GUI (muzu -s) validating title_layout (NLIMCDS) and saving atomically."]
        ],
        th: [
          ["src/core/", "main.c, wm.c, atoms.c, i18n.c, ipc.c, ping.c, wm_sync.c, startup_notify.c, colormap.c, session.c, wm_selection.c, xi2.c", "poll loop หลัก, atoms 84 ตัว (supported 69), GNU gettext, AF_UNIX IPC, _NET_WM_PING, XSync, startup notify, WM_S0, XSMP, XI2"],
          ["src/eventcore/", "events.c, events_keys.c, events_pointer.c, events_property.c, events_ewmh.c", "กระจาย X11 events, คีย์ลัด, focus-follows-mouse, ซิงก์ properties, ICCCM 4.1.4 synthetic UnmapNotify, EWMH ClientMessages"],
          ["src/actions/", "actions.c, actions_client.c, actions_layout.c, actions_stack.c", "วงจรชีวิตหน้าต่าง, shade/maximize/fullscreen, เรียก dialog แอปค้าง, BSP reflow, stacking & focus สำหรับ group-transient modal"],
          ["src/client/", "client_props.c, ewmh.c, frame.c, framerender.c, moveresize.c", "ตัดชื่อไทย UTF-8 ปลอดภัย, desktop layout/icon geometry/visible name, obrender SSD + shade, resistance 10px, keyboard moveresize (9/10)"],
          ["src/layout/", "bsp.c, monitors.c, workspace.c, struts.c", "ต้นไม้ BSP (จำกัด 256 leaves), XRandR + Xinerama fallback, workspace (สูงสุด 10), struts (จำกัด 64)"],
          ["src/ui/", "theme.c, menu.c, alttab.c, prompt.c, snap_preview.c", "เมนู, Alt+Tab, dialog ยืนยันปิดแอปค้าง และ snap/BSP preview ด้วย obrender ไร้ GTK"],
          ["src/config/", "config_rules.c, config_gen.c", "ตัวอ่าน settings.conf, shortcuts.conf, rules.conf และตัวสร้าง template แบบ atomic (0600)"],
          ["src/obrender/", "color.c, gradient.c, render.c, font.c, mask.c, image.c, button.c, instance.c, theme.c", "เอนจินธีม Openbox ที่พอร์ตมา (11 ธีมใน themes/, PNG/SVG ผ่าน gdk-pixbuf-2.0, pangoxft/xft)"],
          ["src/settings/", "muzuwm_settings.c", "โปรแกรมตั้งค่า C11/obrender ไร้ GTK (muzu -s) ตรวจสอบ title_layout (NLIMCDS) และบันทึกแบบ atomic"]
        ]
      }
    },

    roadmap: {
      en: [
        { version: "LTS 5.20 (Current — First LTS)", desc: "Daily-drivable, hardened standalone X11 WM with reparenting obrender SSD (zero GTK3/Cairo/Pixman), 84 EWMH atoms / 69 advertised, window shading, floating edge resistance, EWMH keyboard move/resize, obrender hung-app confirmation dialog, and Thai-first GNU gettext i18n (po/th.po). Receives security and stability backports." },
        { version: "0.6.0", desc: "Full X11 animation suite (Hyprland-style animations on X11) and visual polish." },
        { version: "0.7.x+", desc: "Dynamic/extensible menus and scripting over JSON IPC (get_tree + subscribe), keychains, performance tuning, and additional community translations (po/*.po)." },
        { version: "1.x", desc: "Mature standalone hybrid X11 window manager release." }
      ],
      th: [
        { version: "LTS 5.20 (ปัจจุบัน — LTS ตัวแรก)", desc: "X11 WM สำหรับใช้งานจริงประจำวัน พร้อม reparenting obrender SSD (ไร้ GTK3/Cairo/Pixman), 84 EWMH atoms / 69 advertised, window shading, floating edge resistance, EWMH keyboard move/resize, obrender dialog ยืนยันปิดแอปค้าง และ GNU gettext ภาษาไทยก่อน (po/th.po) รองรับ backport security/stability" },
        { version: "0.6.0", desc: "ชุดอนิเมชันเต็มรูปแบบบน X11 (สไตล์ Hyprland บน X11) และการขัดเกลารูปลักษณ์" },
        { version: "0.7.x+", desc: "เมนูและสคริปต์แบบไดนามิกผ่าน JSON IPC (get_tree + subscribe), keychains, ปรับจูนประสิทธิภาพ และเพิ่มไฟล์แปลภาษาจากชุมชน (po/*.po)" },
        { version: "1.x", desc: "รุ่นสมบูรณ์ของ hybrid X11 window manager แบบ standalone" }
      ]
    }
  };
})();
