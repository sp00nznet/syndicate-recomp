# Syndicate Plus — Static Recompilation

Static recompilation of **Syndicate** (Bullfrog Productions, 1993) and its
data disk **American Revolt** (1994), as released together on the *Syndicate
Plus* CD, the DOS version, to native Windows programs. The game is 32-bit
Watcom C/C++ programs run under DOS/4GW: `INTRO.EXE` (the opening film) and
`MAIN.EXE` (the menus and the missions), one `MAIN.EXE` for Syndicate and one
for American Revolt. Each is lifted to C and built into a host of its own. No
emulator, no DOSBox.

Built on the [pcrecomp](https://github.com/sp00nznet/pcrecomp) toolchain, on
its `syndicate` branch: its LE front end lifts the programs, and its DOS/4GW
host (`runtime/dos32`) answers DOS, DPMI, the BIOS, the VGA, the timer, the
keyboard and the mouse. The lift driver and the host window come from the
[X-COM recomp](https://github.com/sp00nznet/xcom-recomp). This is not
[FreeSynd](https://freesynd.sourceforge.net/), a separate engine that
reimplements the game: this runs Bullfrog's own code, recompiled.

![The first mission: Western Europe](docs/screenshots/mission.png)

## Getting Started

You need **your own copy** of *Syndicate Plus* (DOS, the CD with `SYNDICAT\`
and `DATADISK\` folders, each holding `MAIN.EXE`, `INTRO.EXE` and `DATA\`).
Nothing from the game is in this repository or downloaded for you; everything
is built on your machine from your copy.

### Building

1. Install Python 3.10+ with `capstone` and `Pillow`, Visual Studio 2022 with
   clang-cl, CMake and Ninja.
2. Clone [pcrecomp](https://github.com/sp00nznet/pcrecomp) beside this folder
   and check out its `syndicate` branch.
3. Copy the game into `game\` (so `game\SYNDICAT\MAIN.EXE` exists).
4. Lift and build:

   ```
   py -3 run_lift.py syndicate
   py -3 run_lift.py main
   py -3 run_lift.py intro
   build.cmd
   ```

5. Play: `build\syndicate.exe` (Syndicate) or `build\main.exe` (American
   Revolt). The first run copies `game\` to `data\`; the game runs there, so
   saves never touch your copy. Each plays the intro first, as it always did
   (`--nointro` skips it).

There is no `Setup.cmd` yet ([ROADMAP.md](ROADMAP.md)).

## Status

**v0.1.0, early alpha: the intro, the menus, and the first mission played,
agents walking and firing.** All three programs lift with 0 errors.

| Stage | State |
|---|---|
| Version recompiled | Syndicate Plus (SHA-1s pinned in `run_lift.py`) |
| Lift: `SYNDICAT\MAIN.EXE` (Syndicate) | 2,495 functions, 0 errors |
| Lift: `DATADISK\MAIN.EXE` (American Revolt) | 2,574 functions, 0 errors |
| Lift: `INTRO.EXE` | 337 functions, 0 errors |
| The intro film | ✅ (started by `MAIN.EXE` itself, as on DOS) |
| Title, main menu, load/save screen | ✅ |
| World map, briefing, team selection | ✅ |
| A mission (640x480): agents walk where clicked, draw and fire weapons | ✅ |
| American Revolt's first mission | runs, but ends in "Mission failed" after ~15 s; not yet understood |
| Finishing a mission, the debriefing, the next territory | untested |
| Keyboard shortcuts (F1..F6 on the menus) | not working yet; the mouse does it all |
| Sound and music | off (`/s`): the game's HMI driver (`DATA\GAMEFM.DLL`) is not lifted yet |
| Linux, macOS | not yet |

[docs/bringup.md](docs/bringup.md) is the log of each wall and its fix,
[docs/testing.md](docs/testing.md) how the runs and screenshots are made, and
[ROADMAP.md](ROADMAP.md) what comes next.

## Screenshots

Real output of the recompiled programs, saved from the game's own
framebuffer:

| | |
|---|---|
| ![The intro: the street](docs/screenshots/intro-street.png) | ![The intro: the lab](docs/screenshots/intro-lab.png) |
| ![Title](docs/screenshots/title.png) | ![Main menu](docs/screenshots/main-menu.png) |
| ![World map](docs/screenshots/world-map.png) | ![Mission briefing](docs/screenshots/briefing.png) |
| ![Team selection](docs/screenshots/team.png) | ![An agent walks](docs/screenshots/agent-moves.png) |
| ![An agent fires](docs/screenshots/agent-fires.png) | |

## Documentation

- [docs/bringup.md](docs/bringup.md): the programs, and every wall so far and its fix
- [docs/testing.md](docs/testing.md): headless runs, the mailbox, screenshots
- [ROADMAP.md](ROADMAP.md), [CHANGELOG.md](CHANGELOG.md)

## Contributors

See **[CONTRIBUTORS.md](CONTRIBUTORS.md)** for who did what. Thank you, all of
you.

## License

MIT for this repository's own code ([LICENSE](LICENSE)). Syndicate and
American Revolt are © 1993-1994 Bullfrog Productions (now Electronic Arts);
none of their files, and nothing generated from them, is in this repository
([NOTICE.md](NOTICE.md)).
