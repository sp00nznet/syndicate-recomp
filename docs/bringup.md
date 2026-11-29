# Bring-up

## The programs

*Syndicate Plus* ships both games side by side. `SYND.EXE` (a launcher, not
lifted) asks which and runs `MAIN.EXE` in that folder with the sound switches
from `C:\SYND\SYND.INF` (`/s` is no sound). Saves go to `C:\SYND\SAVE` and
`SAVE2`.

| Program | Size | What |
|---|---|---|
| `SYNDICAT\MAIN.EXE` | 518,713 | Syndicate: menus, map, missions |
| `DATADISK\MAIN.EXE` | 553,529 | American Revolt, the same engine |
| `INTRO.EXE` (both folders, one file) | 45,170 | the opening film |
| `SMAIN.EXE`, `SINTRO.EXE` | | the same programs for small memory; not lifted |

Each is an MZ stub + LE, Watcom C/C++ 32-bit for DOS/4GW, with the extender
beside it (`DOS4GW.EXE`). `MAIN.EXE` runs the intro itself with
`system("intro >nul:")`. The `SB16\` folder holds the same files.

None of the programs carries a copy protection, and the copy lifted was not
patched: the SHA-1s in `run_lift.py` are the shipped files.

## Walls and fixes

1. **The intro: exec.** `MAIN.EXE` runs `intro` through `COMMAND.COM`; dos32
   failed every int 21h 4Bh. dos32 now gives `system()` a `COMSPEC` and calls
   the host's `dos32_on_exec` with the path and command tail; the host runs
   `intro.exe` beside itself, passing on `/s`.
2. **The menus ran too fast.** The menu clock and money run once a frame, and
   frames are as fast as the CPU: eleven game hours in three seconds. The
   mission's own speed check (`0x4087B3` in American Revolt) only waits on the
   72.8 Hz timer at speed 3 and up. `run_lift.py` routes each program's end of
   frame (the mission's per-frame input routine, the menus' two buffer flips)
   through the host's `synd_pace`, 24 frames a second (`SYND_FPS`).
3. **The mission screen was blank: mode 12h.** Missions draw at 640x480 in
   16 colours (the `h*` files: `HPAL`, `HSPR`, `HFNT`), copying four bit
   planes through the Map Mask. dos32 knew mode X; mode 12h now keeps its
   planes the same way, and the frame reads them as 4-bit pixels.
4. **A click sent the cursor to the corner.** dos32 scaled the mouse as if
   mode 12h were 320x200. Mode 12h is 640x480 now; the host maps the 400
   lines of the mission view (40 lines down) onto the 0..399 range the game
   sets.
5. **ITAIL to the middle of an instruction.** disasm32 started a function at
   `0x408DC3`, the last byte of a `jcc`, which cut the function before it
   short. `run_lift.py` drops entries that start inside another instruction
   and lets the function it cut run on.
6. **A callback missing** (`ICALL 0x41C390` in Syndicate, reached only through
   a table): `FORCED` in `run_lift.py` names it.

## Open

- American Revolt's first territory clicked (a defend mission) ends in
  "Mission failed" ~15 s in, orders or not.
- F-keys on the menus do nothing.
- Sound: done. `DATA\GAMEFM.DLL` and `GAMEDG.DLL` are Miles' AIL/32 drivers
  (not HMI), loaded by the API's `DLL_load`; they are lifted with each program
  and loaded at their lifted bases ([sound.md](sound.md)).
