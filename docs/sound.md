# Sound

Syndicate's sound is Miles Design's AIL/32 (1992), the 32-bit edition of the Audio Interface
Library. The API is linked into each program; the card drivers are files it loads at run time:

| File | What | Plays |
|---|---|---|
| `DATA\GAMEFM.DLL` | `a32adlib`, the AdLib's FM music driver, with `DATA\SAMPLE.AD` (its timbres) | `INTRO.XMI` (the intro's music), `SYNGAME.XMI` (a mission's) |
| `DATA\GAMEDG.DLL` | `a32sbdg`, the Sound Blaster's digital driver (220h, IRQ 7, DMA 1 by default) | `ISNDS-*` (the intro's sounds), `SOUND-*` (the menus' and a mission's) |

(The README used to call `GAMEFM.DLL` an HMI driver; it is Miles'.) Both are one-object LX
"DLLs". The API's `DLL_load` reads the file, copies its object to the start of a block it
allocates and applies the fixups there, then calls the driver through the function table its
first dword points at.

## How it runs here

- `run_lift.py` lays each driver out as `DLL_load` does, at a base of its own (`GAMEFM.DLL` at
  0x08000000, `GAMEDG.DLL` at 0x08100000), with pcrecomp's `tools/le/ail32.py`, and lifts it
  with the program: the API's function table and the interrupt handlers the digital driver
  installs are its entries (71 and 45 functions).
- The host wraps each program's `DLL_load` (`DLL_LOAD` in `run_lift.py`; `synd_dll_load` in
  `src/runtime/main.c`): handed one of those two files, it loads it at that base instead of in a
  block of its own, so the game's calls reach the lifted code, and checks the result is the
  image that was lifted (`[synd] sound driver N laid out at ...`).
- pcrecomp's `sb.c` is the card: a Sound Blaster Pro at 220h, IRQ 7, DMA 1, its FM chip on
  ymfm's OPL3. The drivers needed two things of pcrecomp's DOS host: selector 0040h on the BIOS
  data area (the digital driver finds the CRTC's port there and waits on the retrace), and the
  PIC's in-service register (its IRQ 7 handler checks for a spurious interrupt before it counts
  one; without it the card's detection fails with "Sound hardware not found").

`--mute` (or `PCRECOMP_MUTE=1`) opens no sound device, `--wav FILE` writes the mix, and the
presenter's Mute item silences it. `--nosound` takes the card off the bus and passes the game its
own `/s`; a headless run does the same unless `--wav` asks for the sound.

## Checking it

`SB_LOG=1` traces the DSP's commands, the interrupts and the FM writes a second. Two runs,
headless on netlab, the mix written with `--wav`:

```
set SB_LOG=1
build\intro.exe --headless --seconds 200 --wav intro.wav
build\syndicate.exe --nointro --headless --seconds 125 --wav game.wav --mailbox mbx
```

- **The intro** (134 s, to its own end): FM writes every second of it and 75 DSP blocks (its
  sounds at 5,000 to 20,000 Hz); RMS 2,000 to 19,000 from 2 s to the end, silent only for the
  first two seconds. Its spectrogram shows the music's note lines under the percussion, and the
  effects' sweeps and hits. It is loud: 0.5% of its samples clip, mostly where the effects and
  the music peak together (125-128 s).
- **Syndicate**, driven through the mailbox: silent on the title (as the game is), each menu click
  a sound (RMS 3,000 to 9,000), the mission's music from the moment it starts (FM note lines,
  RMS 1,000 to 2,500), and the pistol's shots over it (RMS up to 6,800) where `rclick` fires.
  78 DSP blocks in all.
- **American Revolt** (`main`): both drivers load, and its menus click (9 DSP blocks).
