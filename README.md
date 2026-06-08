# gpsp-kai-mod

`gpsp-kai-mod` is a maintenance branch of UO gpSP kai for the PSP.

The goal is modest: keep the old emulator buildable, make the repository easier
to work in, and avoid behavior changes until they are deliberate. The current
tree comes from the historical release identified as:

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

## Build

Use the PSPDEV Docker image through the wrapper script:

```sh
./scripts/build-docker.sh make clean
./scripts/build-docker.sh make
```

The build writes all intermediate files to `build/` and assembles the PSP
package in `dist/`.

`dist/` contains `EBOOT.PBP`, the PRX modules, `cfg/`, `font/`, and
`game_config.txt`. At runtime the emulator also needs a legally sourced
`gba_bios.bin` next to `EBOOT.PBP`. That file is not part of this repository.

## Repository layout

```text
src/          C and assembly source files, plus the PSP platform Makefile
include/      Project headers
assets/       Runtime fonts and EBOOT images
scripts/      Build and maintenance scripts
config/       Build settings and runtime configuration templates
tools/        Small maintenance tools kept in source control
docs/         Developer documentation
build/        Local build output, ignored by Git
dist/         Local PSP package output, ignored by Git
```

## Developer docs

- [Build guide](docs/build.md)
- [Repository layout](docs/layout.md)
- [Encoding and text policy](docs/encoding.md)
- [Project history](docs/history.md)
- [Third-party notes](docs/third-party.md)

See [CONTRIBUTING.md](CONTRIBUTING.md) before changing build behavior or moving
files.
