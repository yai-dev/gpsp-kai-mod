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
./scripts/build-docker.sh make -C gpsp
./scripts/build-docker.sh make -C prx/dvemgr
```

Open a shell in the container:

```sh
./scripts/build-docker.sh sh
```

## Side Effects

The historical top-level `make` target runs `counter.pl`, which increments
`build_count.inc`. In this modernization workspace the Makefile performs the
same increment with POSIX shell logic so the Docker image does not need Perl.
A full build also creates and copies PSP build artifacts.
Use `make -n` for command inspection when you do not want those side effects.

Generated PRX stubs are staged under `build/generated/`, PRX binaries under
`build/prx/`, and main EBOOT intermediates under `build/gpsp/`. The local
package output is copied to `obj/`. These directories are ignored by Git.
Historical generated files that already exist in `src/` and `gpsp/` are kept as
provenance payload until they can be removed in a separate cleanup pass.

## Verified State

The top-level Docker build has been verified with `pspdev/pspdev:latest`,
`psp-gcc (GCC) 15.1.1 20250425`, and GNU Make 4.4.1.

The build completes, but the old codebase emits many warnings from modern GCC,
especially around macro bodies, unused variables, fixed-size path buffers, and
legacy null checks against global arrays. Treat warning cleanup as a separate
modernization pass.

## Runtime Files

The emulator requires `gba_bios.bin` at runtime. It is not included in this
repository and should not be committed.
