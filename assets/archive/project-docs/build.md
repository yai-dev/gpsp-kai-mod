# Build Notes

The supported build environment for this modernization workspace is the PSPDEV
Docker image:

```text
pspdev/pspdev:latest
```

The local host PSP toolchain may be incompatible with the host glibc. Use Docker
for reproducible builds instead of invoking host `psp-gcc` directly.

## Commands

Clean generated outputs:

```sh
./scripts/build-docker.sh make clean
```

Dry-run the top-level build:

```sh
./scripts/build-docker.sh make -n
```

Run the full top-level build:

```sh
./scripts/build-docker.sh make
```

Run a subdirectory build:

```sh
./scripts/build-docker.sh make -C src/psp
./scripts/build-docker.sh make -C src/psp/prx/dvemgr
```

Open a shell in the container:

```sh
./scripts/build-docker.sh sh
```

## Side Effects

The historical top-level `make` target incremented `build_count.inc` through
`counter.pl`. In this modernization workspace the build count lives in
`VERSION`, and the top-level Makefile performs the increment with POSIX shell
logic so the Docker image does not need Perl. A full build also creates and
copies PSP build artifacts.
Use `make -n` for command inspection when you do not want those side effects.

Generated PRX stubs are staged under `build/generated/`, PRX binaries under
`build/prx/`, and main EBOOT intermediates under `build/psp/`. The local PSP
package output is assembled under `dist/`. These directories are ignored by Git.
Generated PRX stubs and local PRX binaries are not tracked in `src/`; run the
top-level build to recreate them.

## Verified State

The top-level Docker build has been verified with `pspdev/pspdev:latest`,
`psp-gcc (GCC) 15.1.1 20250425`, and GNU Make 4.4.1.

The build completes, but the old codebase emits many warnings from modern GCC,
especially around macro bodies, unused variables, fixed-size path buffers, and
legacy null checks against global arrays. Treat warning cleanup as a separate
modernization pass.

## Runtime Files

The default top-level build copies `EBOOT.PBP`, PRX modules, `cfg/`, `font/`,
and `game_config.txt` into `dist/`. Copy the contents of `dist/` to the PSP
game directory.

The emulator also requires `gba_bios.bin` next to `EBOOT.PBP` at runtime. It is
not included in this repository and should not be committed.
