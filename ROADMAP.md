# Roadmap

- **Sound and music.** `MAIN.EXE` and `INTRO.EXE` load an HMI driver
  (`DATA\GAMEFM.DLL`) into memory and call it. Lift it as a run-time module
  (as Gabriel Knight's drivers are, `dos32_module`), and answer the AdLib/SB
  FM ports with [ymfm](https://github.com/aaronsgiles/ymfm) (BSD-3), as the
  Stunts and Wing Commander hosts do; muted in tests.
- **American Revolt's first mission** ends in failure after ~15 s with no
  orders given. Find out whether that is the game (a defend mission lost) or
  the host.
- **Keyboard.** F-keys on the menus do nothing yet; the game reads IRQ 1 into
  a key table.
- **Finish a mission** and play on: debriefing, research, the next territory.
- **Pacing.** Frames are held to 24 a second at the ends of frame named in
  `run_lift.py` (`PACED`); check it against a period machine.
- `Setup.cmd`, Linux and macOS hosts.
