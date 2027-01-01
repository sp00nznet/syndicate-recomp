# Changelog

## [Unreleased]

### Fixed
- `build.cmd`, which Setup runs, takes a pcrecomp path with a space in it.

## [0.1.0] - 2026-12-04

- `Setup.cmd` / `tools/setup.ps1`: checks and installs the tools (Python with pefile and
  capstone, Git, pcrecomp, Visual Studio 2022 with clang-cl), copies your Syndicate Plus into
  `game\`, lifts the three programs, builds them and leaves a `Syndicate` and a
  `Syndicate - American Revolt` shortcut. `setup.sh` (Windows only for now),
  `launcher/launcher.json` and the installer workflow (an installer on every push to `main`, a
  release file on a `v*` tag).

- Sound and music: `DATA\GAMEFM.DLL` and `GAMEDG.DLL` are Miles' AIL/32 drivers (the AdLib's FM
  music, the Sound Blaster's effects), not HMI. `run_lift.py` lifts both with each program at
  bases of their own (pcrecomp's `tools/le/ail32.py`), and the host has the game's `DLL_load`
  load them there; they drive pcrecomp's emulated Sound Blaster (pcrecomp#220) at 220h, IRQ 7,
  DMA 1, its FM chip on ymfm's OPL3. The intro's music and sounds, the menus' sounds, a mission's
  music and gunfire. Needs pcrecomp#224 (selector 0040h, the PIC's in-service register).
  `--mute`, `--wav FILE`, `--nosound`; the presenter's Mute. docs/sound.md.

- Builds against pcrecomp main: the `syndicate` branch landed as pcrecomp#203
  to #206 (DOS functions that load ds, the pinned clock, the exec hook and
  mode 12h).
- The window is pcrecomp's shared presenter (`runtime/present`, pcrecomp#213) in place of a
  plain GDI one, in all three programs: Direct3D 11 with five scalings (F12), vivid color (F9),
  borderless fullscreen (F11, Alt+Enter), the F10 settings menu and `syndicate.ini`, the picture
  at 4:3, and an Xbox pad whose left stick is the mouse (`controller.ini`, pcrecomp#219). The
  game's window is hidden while the intro's plays. `--scale`, `--look`, `--fullscreen`,
  `--windowed`, `--gdi` and `--no-pad`.

- Syndicate, American Revolt and the intro lift with 0 errors.
- The intro (run by `MAIN.EXE` through int 21h 4Bh), the menus, the world
  map, briefing and team selection, and the first mission in 640x480: agents
  walk where clicked and fire.
- pcrecomp `syndicate` branch: exec hook, mode 12h (640x480x16), the mouse in
  mode 12h, `COMSPEC`.
