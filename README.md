# MUZUwm — *Daily-mess* Edition, Volume 0.5.15 *(The Cheetah Project)*

> **A Most Humbling Disclaimer from the Estate:**
> Pray pardon any eccentricity within these pages. The Chief Proprietor & Lead Engineer of this esteemed Window Manager finds himself presently overcome by the most dreadful drowsiness, and has therefore commanded his tireless automaton scribe, **Gemini**, to compose this manifesto whilst he retires for a spot of tea and a proper slumber.

Good day, esteemed Lady or Gentleman, and welcome to **MUZUwm (Daily-mess, Release 0.5.15)** — a rather brisk, floating-by-default X11 Window Manager fashioned in the finest **C11** (`Xlib`, `Xext`, `Xcursor`, `Xrandr`, `Cairo`, and, when fortune permits, **GTK+ 3**).

---

## I. Chronicles of the Latest Refinements (v0.5.15)

Should Your Grace inquire as to what noble labours have transpired since the preceding edition:

- **Default GTK3 Backend:** `theme_backend` now defaults most decisively to **`gtk3`** across the realm (`config/muzuwm.conf`, `src/config_rules.c`, `src/config_gen.c`, and `Python/muzuwm_settings.py`). Should an austere gentleman compile with `USE_GTK3=0`, the ever-polite Cairo fallback remains at his service.
- **Nocturnal Attire Restored (GTK3 Dark Mode & Menu Fix):** Heretofore, when one requested `theme_mode = dark`, both the theme sampler (`src/theme.c`) and the desktop right-click menu (`src/menu.c`) exhibited the regrettable manners of appearing clad in dazzling white. We now dutifully instruct `GtkSettings` via `gtk-application-prefer-dark-theme`, guard against blinding backgrounds with luminance verification, and bestow tailored CSS upon `menu`, `menuitem`, and `separator` alike.
- **The Great Move-Loop Transplantation (`src/moveresize.c`):** Window dragging has been respectfully procured from the venerable house of `xfwm4` and adapted to pure Xlib. Clicking and dragging `beb4u` titlebars no longer clings like an overstaying dinner guest; queued `MotionNotify` events are neatly coalesced, `Esc` gracefully revokes a misguided voyage, and arrow keys nudge a window sixteen pixels at a time should the rodent device prove obstinate.
- **Proper Floating Etiquette:** Windows in floating mode now open *floating*, refusing to arrange themselves into unsolicited tiles — whilst still obliging Your Grace with manual edge snapping whenever you drag one against the borders of the display.

---

## II. Concerning the Art of Compilation & Verification

```sh
make -s tests muzuwm
./test_moveresize
./test_theme
./test_menu
./tests/test_runner.sh
```

Should the compiler (`-Wall -Wextra -pedantic -std=c11`) utter neither complaint nor sigh, you may raise a modest teacup in quiet triumph.

---

## III. Known Trifles & Evening Musings

- Should LeakSanitizer weep politely over `libGLX_mesa.so.0` upon receipt of `SIGTERM`, kindly assure the fellow that the misbehaviour originates within Mesa/GTK3 itself, and not our spotless C11 chambers.
- This remains the **`Daily-mess`** branch; proceed with monocle firmly affixed and expectations tempered by good humour.
- When `theme_mode = dark` is summoned upon a machine with an empty `gtk-theme-name=`, MUZUwm now dons proper Adwaita Dark attire (`#353535` surface, `#eeeeec` ink).

---

## IV. Acknowledgements

- **Chief Proprietor / Lead Dev:** Currently enduring terminal fatigue with admirable British composure.
- **Royal Scribe:** Gemini, ever faithful to late-night dictation.
- **Borrowed Carriage Mechanics:** Courtesy of the splendid `xfwm4` (`src/moveresize.c`).
- **Provisions:** Tea, biscuits, and — naturally — *fried chicken*.

---

*I remain, Your Most Humble and Obedient Servant,*
**MUZUwm v0.5.15** — ไก่ทอด
