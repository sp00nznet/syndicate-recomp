# Changelog

## Unreleased

- Builds against pcrecomp main: the `syndicate` branch landed as pcrecomp#203
  to #206 (DOS functions that load ds, the pinned clock, the exec hook and
  mode 12h).

## v0.1.0 (2026-11-23)

- Syndicate, American Revolt and the intro lift with 0 errors.
- The intro (run by `MAIN.EXE` through int 21h 4Bh), the menus, the world
  map, briefing and team selection, and the first mission in 640x480: agents
  walk where clicked and fire.
- pcrecomp `syndicate` branch: exec hook, mode 12h (640x480x16), the mouse in
  mode 12h, `COMSPEC`.
