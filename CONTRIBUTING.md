# Contributing

Issues and pull requests are welcome.

## The one rule

**Nothing from the game goes in the repository.** No game files (the `.EXE`s,
`GEODATA\`, `MAPS\`, `SOUND\`, saves), no lifted C (`src/recomp/gen/`), no
function catalog (`analysis/`), nothing from `work/` or `data/`, no
disassembly listings. The tool ships; its output is made on each person's
machine from their own copy. `.gitignore` covers the usual paths; check
`git status` before you commit anyway. Screenshots of the game running are
fine.

## Where your code comes from

Contributions must be your own work or MIT-compatible. Nothing from FreeSynd
(GPL-2) or any other Syndicate reimplementation: this project lifts Bullfrog's
own programs, and code or tables read out of those projects would make it
theirs. No cracks and no patched executables either: the lift pins the
binaries by SHA-1.

## Testing

See [docs/testing.md](docs/testing.md). Run headless; never run the original
executables.
