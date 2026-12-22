# MUZUwm — Daily-mess Edition

> **Disclaimer:** The lead dev is extremely sleepy right now and literally told Gemini to write this README. If anything sounds weird, broken, or suspiciously confident, blame sleep deprivation and AI. Mostly sleep deprivation.

Welcome to **Daily-mess**, the glorious branch where we fight X11 grabs at night, steal battle-tested window dragging logic straight from `xfwm4`, accidentally nuke snapping for 5 minutes because someone couldn't stay awake while typing requirements, and then proudly bring snapping back like nothing ever happened.

## What Even Works Right Now?

- **Window Dragging (`src/moveresize.c`):** Ported straight from `xfwm4/src/moveresize.c` into pure Xlib so dragging `beb4u` titlebars stops sticking, lagging, or spiritually abandoning your mouse cursor.
- **Floating Mode:** Windows actually open **floating** (no surprise auto-tiling!). You can drag them around freely **and** still snap them to screen edges when you feel like being organized.
- **Motion Event Coalescing:** Because X11 loves throwing 500 `MotionNotify` events at you like confetti and pretending it's helping.
- **Escape to Cancel:** Dragged a window somewhere terrible? Smash `Esc` and pretend it never happened.
- **Snap Preview:** Left, right, top, bottom, corners — it's back, baby. Do not panic.
- **BSP Tiling Mode:** Still there for people who enjoy turning their screen into a spreadsheet of terminals.
- **Keyboard Arrows While Moving:** Yes, you can nudge windows 16 pixels at a time if your mouse has betrayed you.

## What Might Be Weird?

- If LeakSanitizer cries about `libGLX_mesa.so.0` when you hit `SIGTERM`, that's Mesa/GTK3 having an existential crisis — all 12 Xvfb integration tests passed.
- The active XFCE theme on the dev machine is `Agata-Gruvbox-Dark`. GTK frame extents (`_GTK_FRAME_EXTENTS`) are still sitting on the "maybe after a nap" list.
- This is the `Daily-mess` branch. You were warned by the branch name.

## Quick Build & Test

```bash
make -s tests muzuwm
./test_moveresize
./tests/test_runner.sh
```

If it compiles cleanly with `-Wall -Wextra -pedantic -std=c11`, celebrate responsibly.

## Credits

- **Lead Dev:** Currently running on 2% battery and pure willpower.
- **README Author:** Gemini (drafted under direct sleepy orders from the lead dev).
- **Window Move Logic:** Respectfully borrowed from `xfwm4` (`src/moveresize.c`).
- **Moral Support:** Whatever snack survives midnight debugging.

---

ไก่ทอด
