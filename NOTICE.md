# Notice

The MIT license in [LICENSE](LICENSE) covers what is ours in this repository:
the lift driver (`run_lift.py`), the host window (`src/runtime/main.c`), the
build scripts, the tools and the documentation. It does not cover the game.

*Syndicate* and its data disk *American Revolt* are © 1993-1994 Bullfrog
Productions (now Electronic Arts) and are not ours to license. Their
programs, data, music and films are not in this repository and are excluded
by `.gitignore`.

- You need your own copy of the game to use any of this.
- Lifted code is a derivative work of the binary it came from. Anything the
  pipeline writes into `work/`, `analysis/`, `data/` or `src/recomp/gen/`
  carries whatever license the original carries, not this one.
- No crack or patch is used. The programs lifted are the ones Syndicate Plus
  shipped, pinned by SHA-1 in `run_lift.py`; none of them carries a copy
  protection to restore.

## Where the code comes from

| Path | From | License |
|---|---|---|
| `run_lift.py`, `build.cmd`, `src/runtime/main.c`, `tools/disas.py` | our [X-COM recomp](https://github.com/sp00nznet/xcom-recomp), from Gabriel Knight's | MIT (ours) |
| the DOS/4GW host and the LE lifter (not vendored; built from a checkout beside this one) | [pcrecomp](https://github.com/sp00nznet/pcrecomp), `syndicate` branch | MIT (ours) |

There is no third-party code in this repository. The game is lifted from
Bullfrog's own programs, not reimplemented: nothing here is taken from
[FreeSynd](https://freesynd.sourceforge.net/) (GPL-2), whose code was not read.
