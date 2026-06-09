# gpsp-kai-mod

`gpsp-kai-mod` is a PSP build of UO gpSP kai, a Game Boy Advance emulator based
on gameplaySP.

The emulator runs GBA software on PSP hardware and uses the original gpSP kai
runtime layout: an `EBOOT.PBP`, a small set of PRX modules, runtime
configuration files, and bitmap font assets.

The current source tree is based on:

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

The project release version starts at `v0.0.1` and is stored in `VERSION`.

## Runtime package

A successful build creates a PSP package in `dist/`:

```text
EBOOT.PBP
systembutton.prx
dvemgr.prx
homehook.prx
cfg/
font/
GBA/BIOS/
GBA/CHT/
GBA/CFG/rom_names.txt
GBA/ROM/
GBA/SAV/
GBA/SS/
game_config.txt
```

Copy those files to `ms0:/PSP/GAME/gpsp-kai-mod/`. The emulator also needs a
legally sourced `gba_bios.bin` in `GBA/BIOS/`. That file is not part of this
repository.

ROM files should use ASCII-safe filenames. To show a friendlier name in the ROM
browser, add a UTF-8 mapping to `GBA/CFG/rom_names.txt`:

```text
zelda_minish_cap_cn.gba=塞尔达传说 - 缩小帽
```

The left side is the actual filename opened by the PSP filesystem. The right
side is only used as the menu display name.

GitHub release builds publish tar.gz packages named like:

```text
gpsp-kai-mod-v0.0.1-default.tar.gz
gpsp-kai-mod-v0.0.1-adhoc.tar.gz
gpsp-kai-mod-v0.0.1-c-core.tar.gz
gpsp-kai-mod-v0.0.1-no-extmem.tar.gz
gpsp-kai-mod-v0.0.1-debug.tar.gz
```

Each archive expands into a PSP-ready path:

```text
PSP/GAME/gpsp-kai-mod/
```

## Build

Use the PSPDEV Docker image through the wrapper script:

```sh
./scripts/build-docker.sh make clean
./scripts/build-docker.sh make
```

The build writes all intermediate files to `build/` and assembles the PSP
package in `dist/`.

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
