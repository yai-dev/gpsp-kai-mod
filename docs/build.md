# Build guide

The supported build path is Docker. Host PSP toolchains are easy to break on a
modern Linux system, mostly because the old SDK assumptions do not match current
glibc and GCC setups.

## Commands

Clean generated files:

```sh
./scripts/build-docker.sh make clean
```

Inspect the build commands without compiling:

```sh
./scripts/build-docker.sh make -n
```

Build the PSP package:

```sh
./scripts/build-docker.sh make
```

Open a shell in the same container:

```sh
./scripts/build-docker.sh sh
```

## Targets

The top-level `Makefile` owns the normal workflow.

```text
make prx             Build the three PRX modules
make eboot           Build PRX modules, bump VERSION, and build EBOOT.PBP
make package-assets  Copy runtime configuration and fonts into dist/
make package         Build everything needed for dist/
make clean           Remove build/ and dist/
```

`make` defaults to `make package`.

`src/psp/Makefile` can still be called directly for PSP-specific work, but the
top-level Makefile is the safer entry point.

## Outputs

```text
build/generated/     Generated PRX import stubs
build/prx/           Built PRX modules
build/psp/           EBOOT objects and temporary PSP build files
dist/                Files copied to the PSP game directory
```

`build/` and `dist/` are ignored by Git.

## Build count

A full `make` increments `BUILD_COUNT` in `VERSION` before building
`EBOOT.PBP`. Restore `VERSION` before committing if the build was only a local
verification run.

## Current warnings

The project builds with modern PSPDEV, but GCC reports many warnings in the old
code. Most are about fixed-size buffers, unused variables, macro bodies, and
null checks against global arrays.

Treat warning cleanup as a separate task. Do not mix it with file moves or build
system changes.

## Runtime files

The generated `dist/` directory contains:

```text
EBOOT.PBP
SystemButtons.prx
dvemgr.prx
homehook.prx
cfg/
font/
game_config.txt
```

The emulator also expects `gba_bios.bin` beside `EBOOT.PBP` at runtime. Do not
commit that file.
