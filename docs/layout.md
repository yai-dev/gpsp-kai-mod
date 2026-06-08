# Repository layout

The repository uses a small set of top-level directories. Keep new files inside
these boundaries unless the build needs a different shape.

```text
src/          Source files compiled for the emulator
include/      Headers used by the emulator source
assets/       Runtime fonts and EBOOT images
scripts/      Host-side scripts for repeatable workflows
config/       Build settings and runtime configuration templates
tools/        Small maintenance tools
docs/         Developer documentation
build/        Generated build output, ignored by Git
dist/         Generated PSP package output, ignored by Git
```

## Source

`src/` contains C and assembly files. `src/psp/` contains PSP-specific Makefiles
and PRX sources.

`include/` contains project headers. Do not add new headers under `src/`.

## Runtime inputs

`config/runtime/` and `assets/runtime/` are copied into `dist/` by the package
target. These files are source inputs even though the PSP reads them at runtime.

`assets/eboot/` contains images used by `pack-pbp`.

## Generated output

`build/` contains object files, generated PRX import stubs, PRX modules, and
temporary EBOOT files.

`dist/` contains the package layout intended for the PSP game directory.

Do not commit either directory.
