# Project history

`gpsp-kai-mod` descends from gameplaySP, a Game Boy Advance emulator originally
written for handheld and embedded targets. UO gpSP kai is a PSP-focused fork of
that emulator.

The imported source tree matches the historical UO gpSP kai release label:

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

## Lineage

```text
gameplaySP
UO gpSP
UO gpSP kai
gpsp-kai-mod
```

The code still follows the PSP version's runtime model: `EBOOT.PBP` starts the
emulator, PRX modules provide PSP-side support code, and text configuration
files tune video, directories, and per-game behavior.

The project release version is separate from the historical gpSP kai label.
Project releases start at `v0.0.1`.

## License

The source is distributed under the GNU GPL. Keep the root `LICENSE` file with
source distributions.

Some bundled runtime assets and helper code came from the historical PSP tree.
See [Third-party notes](third-party.md) for the notices kept with this
repository.

## Historical material

Old release notes, installer instructions, and non-build documentation remain
available through Git history. The active documentation in `docs/` describes the
current repository layout and build process.
