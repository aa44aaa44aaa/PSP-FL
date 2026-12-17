# PSP-FL design rules

Every screen follows these rules. A screen that breaks one is a bug, the same as a crash.
The reference is FL Studio's default skin: slate windows, grey buttons, orange for what's active.

## 1. The look
- Every screen is one FL-style window under the toolbar: the small fruit (`ui_fruit_s`, 9 x 11) and title on the left,
  short context on the right. The big fruit (13 x 15) is only for the toolbar.
- Text never sits on top of a waveform or graph: labels go in a header strip above it.
- Toolbar = FL's top bar: PAT/SONG with LEDs, play/stop, tempo and position LCDs, the pattern picker,
  the five view buttons (Browser, Channel rack, Piano roll, Playlist, Mixer), the 8-band spectrum analyser.
- Pop-ups are FL dialogs (`ui_dialog`): drop shadow and a title bar. The menu is FL's drop-down under the logo.
- No paragraphs on screens. The hint bar is the only place for button instructions.

## 2. The grid (numbers in `src/ui/pfl.h`)
| | Value |
|---|---|
| Toolbar | 22 px (`TB_H`) |
| Hint bar | 16 px (`HINT_H`) |
| Main window | x 2, y 24, 476 x 230 (`WIN_*`), title bar 15 px (`TITLE_H`), content from `IN_Y` to `IN_B` |
| Channel rack row | 16 px: LED, pan, vol, mixer track, name button (78 px), 32 steps of 8 px in groups of 4, select light |
| Knob cell | value / knob (r 8) / label, 46 px tall, cells spaced evenly in a row (`Cell`, `cells_draw`) |
| Lists | 13-15 px rows; the selected row is a lighter bar with orange text |

## 3. Components (use these, don't redraw them)
`ui_window`, `ui_dialog`, `ui_btn` (also for toggles: on = orange), `ui_led`, `ui_mknob`, `ui_lcd`, `ui_icon`,
`ui_scroll`, `ui_focus` (the orange cursor box), `ui_text_box` (cap-height centring), and `Cell` grids
(`cells_draw` + `cells_nav`) for every set of knobs and buttons, so the d-pad moves the same way everywhere.

## 4. Colour roles
- Orange (`C_ACCENT`) = selected, focused, active, the playhead. Not decoration.
- Text is `C_TEXT`; labels under knobs and secondary info are the lighter grey `0xAEB9C0`.
- Pattern colours come from `PAT_COL`, channel-type colours from the rack's `type_col`.

## 5. Text
- Centre on the ink, never the advance: `ui_text_c` measures the real pixels of the text it draws.
- Centre vertically on cap height: `ui_text_box`.
- At least 1 px between text and anything else; nothing outside the screen.
- Channel names are 7 letters (the DS-FL song format), so imports get short names ("01 Kick - boom" -> "Kick").

## 5a. Hint bar and icons
- The hint bar is split into equal slots (4-6), each hint centred in its slot, faint dividers between them.
  Status messages replace it for a moment, centred.
- Every button glyph is the same 11 px badge (`C_BADGE`): face buttons, L/R, SELECT/START, the d-pad
  (0x05 any way, 0x1E up/down, 0x1F left/right, single arrows) and the analog stick (0x06). Never the word "stick".
- Window icons are DS-FL's dock shapes in one colour (orange = open). Browser files use DS-FL's six-bar wave,
  folders DS-FL's tab folder.

## 5b. Gross Beat window (`v_gb.c`)
- Beat numbers live in a ruler strip above the plot; the envelope stays inside the padded plot area (`PL_T`..`PL_B`).
- The other envelope (VOLUME when editing TIME and the reverse) is drawn dimmed behind, like FL.
- Slots edited in this song get an orange dot at the right of their row.

## 6. Checks for every change
1. `make -f Makefile.host` builds with no warnings.
2. `tools/run_sim.sh` plays `tools/s_tour.txt` (every screen and pop-up), saves the screenshots, then runs
   `tools/ui_audit.py`: **0 overlaps, 0 cut or off-screen text, 0 off-centre labels, 0 broken frames, 0 misplaced parts**.
   Read the list, don't just count it. Overlaps and cut text are logged by the app itself; centring is re-measured from the pixels.
   - *Broken frames*: every border and divider line (`audit_border` / `audit_line`: windows, title bars, buttons, steps,
     panels, the toolbar and hint bar) must stay one clean colour in the screenshot. An icon poking through a title bar fails this.
   - *Misplaced parts*: every icon, LED, glyph and marker is declared with its box (`audit_inside`) and needs at least
     1 px of room on every side, centred to within 1 px where it should be.
3. Add every new screen or pop-up to `tools/s_tour.txt`.
4. Look at every changed screen zoomed 3x: equal margins, even rows, centred text, nothing touching,
   the same control looking the same everywhere.
5. Keep before/after screenshots of every changed screen.
