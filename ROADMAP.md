# Roadmap

- **Sound level.** The intro clips in places (0.5% of its samples) where its
  effects and music peak together: pcrecomp's `sb.c` adds the DSP and the FM
  chip at full scale ([docs/sound.md](docs/sound.md)).
- **American Revolt's first mission** ends in failure after ~15 s with no
  orders given. Find out whether that is the game (a defend mission lost) or
  the host.
- **Keyboard.** F-keys on the menus do nothing yet; the game reads IRQ 1 into
  a key table.
- **Finish a mission** and play on: debriefing, research, the next territory.
- **Pacing.** Frames are held to 24 a second at the ends of frame named in
  `run_lift.py` (`PACED`); check it against a period machine.
- `Setup.cmd`, Linux and macOS hosts.
