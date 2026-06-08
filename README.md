# gpsp-kai-mod

This repository is a modernization workspace for UO gpSP kai, a PSP port/fork
of gameplaySP, a Game Boy Advance emulator.

The current imported tree corresponds to the historical release notes around
`UnOfficial gpSP kai 3.4 test 4 build 225`.

## Build

Use the PSPDEV Docker image:

```sh
./scripts/build-docker.sh make -n
./scripts/build-docker.sh make
```

The script mounts the repository at `/work` inside `pspdev/pspdev:latest` and
uses the PSPDEV toolchain from that container.

## Layout

- `src/`: emulator source code and PSP integration code.
- `prx/`: source for kernel PRX modules.
- `gpsp/`: main EBOOT build directory.
- `build/`: generated files and local build intermediates.
- `obj/`: final local PSP package output.
- `cfg/`, `font/`: runtime assets copied into `obj/`.
- `image/`: EBOOT image assets used at build time.
- `documents/`: historical user and technical documents.
- `Docs/`: historical third-party documentation bundled with the release.
- `game_config.txt`: per-game compatibility and performance database.

## Notes

This project requires a legal `gba_bios.bin` next to `EBOOT.PBP` at runtime.
That BIOS file is not included and should not be committed.

See `docs/provenance.md` and `docs/build.md` before changing build outputs or
moving historical assets.
