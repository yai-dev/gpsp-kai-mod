# Contributing

This repository is still close to the old PSP codebase. Keep changes small and
easy to verify.

## Before committing

Run the Docker build unless the change is documentation only:

```sh
./scripts/build-docker.sh make clean
./scripts/build-docker.sh make
git diff --check
```

`VERSION` stores the project release version. Do not change it unless the commit
is preparing a release.

## Layout rules

- Put C and assembly source files in `src/`.
- Put project headers in `include/`.
- Put build settings and runtime configuration templates in `config/`.
- Put runtime assets in `assets/`.
- Put reusable maintenance scripts in `scripts/`.
- Put small source controlled tools in `tools/`.
- Keep generated files out of source directories.
- Keep build output in `build/` and PSP package output in `dist/`.

## Text rules

- Write project documentation in English.
- Store text files as UTF-8 unless a runtime format requires something else.
- Use English comments in source files, Makefiles, scripts, and configuration.
- Do not add BIOS files, ROMs, save data, local logs, or IDE metadata.

## Change boundaries

Separate mechanical cleanup from behavior changes. A path move, warning cleanup,
and emulator fix should usually be three commits.

## Releases

Releases are created from `v*` tags. The tag must match `PROJECT_VERSION` in
`VERSION`; for example, `PROJECT_VERSION = 0.0.1` must be released as
`v0.0.1`.
