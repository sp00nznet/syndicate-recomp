# Testing: headless runs, the mailbox, screenshots

Runs are headless (no window) and silent (the game gets `/s`, with no card on the bus) unless
`--wav FILE` asks for the sound; screenshots are the game's own framebuffer.

```
build\intro.exe --headless --seconds 30 --shot 8 street.bmp
build\syndicate.exe --nointro --headless --seconds 25 --shot 22 title.bmp
```

| Flag | |
|---|---|
| `--game DIR` | your copy of the game (default `game`) |
| `--data DIR` | the folder the game runs in, seen as `C:\` (default `data`) |
| `--args A` | the command tail (default none, or `/s` with no card) |
| `--nointro` | answer `MAIN.EXE`'s `intro` without running it |
| `--headless`, `--seconds S`, `--shot S FILE`, `--keys "S:what,..."` | as in the X-COM recomp |
| `--mailbox FILE` | read commands from FILE as they arrive |
| `--scale MODE`, `--look natural\|vivid`, `--fullscreen`, `--windowed`, `--gdi`, `--no-pad` | the window (pcrecomp's presenter): the scaling, the color, fullscreen or not, GDI instead of Direct3D, the pad off |
| `--mute`, `--wav FILE` | no sound device (`PCRECOMP_MUTE=1` too); the mix into a WAV, with the card on the bus |
| `--nosound` | no Sound Blaster on the bus, and `/s` to the game |
| `--log` | log the DOS host's calls |

`SYND_FPS` sets the frame pace (default 24, 0 flat out); `DOS32_EPOCH` pins
the clock.

## The mailbox

Lines are done as they arrive, 0.4 s apart: a key or mouse action
(`click@X;Y`, `rclick@X;Y`, `move@X;Y` in screen pixels, 640x480 in a
mission, `+S` holds), `shot PATH`, `burst N DT PREFIX` (N shots DT s apart),
`fps F`, `vga` (the VGA state), `peek ADDR N` (guest dwords), `where`, `quit`.

The route to the first mission of Syndicate, from the title: `enter`, then
`click@130;88` (Begin Mission), `click@30;180` (Brief), `click@38;180`
(Accept), `click@38;180` (Accept on the team screen). In the mission,
`click@X;Y` walks the selected agents there; `click@16;262` draws the pistol
and `rclick@X;Y` fires at X,Y.
