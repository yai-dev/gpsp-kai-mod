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
make eboot           Build PRX modules and EBOOT.PBP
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

## Version

`VERSION` stores the project release version. Release archive names use that
value. Local builds do not modify `VERSION`.

Release tags must match the version exactly:

```text
PROJECT_VERSION = 0.0.1
tag: v0.0.1
```

## Build variants

GitHub release builds produce these variants:

```text
default     Default PSP build
adhoc       Enables WLAN and ad hoc support
c-core      Uses the C implementation of the ARM CPU core
no-extmem   Disables the extra memory path
debug       Enables debug code
```

Build a local variant by passing Make variables through the Docker wrapper:

```sh
./scripts/build-docker.sh make USE_ADHOC=1
./scripts/build-docker.sh make USE_C_CORE=1
./scripts/build-docker.sh make USE_EXT_MEM=0
./scripts/build-docker.sh make USE_DEBUG=1
./scripts/build-docker.sh make ENABLE_PACING_LOG=1
```

Create a local tar.gz package after a successful build:

```sh
./scripts/package-psp-release.sh default
```

The package is written under `archives/`.

Each archive contains the PSP install path:

```text
PSP/GAME/gpsp-kai-mod/
```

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

The emulator expects `gba_bios.bin` in `GBA/BIOS/` at runtime. Do not commit
that file.

`GBA/CFG/rom_names.txt` is optional at runtime. Use it when a ROM needs a
non-ASCII menu name while keeping the actual ROM filename ASCII-safe:

```text
ascii_filename.gba=UTF-8 display name
```
