# Provenance

This repository is based on UO gpSP kai, a historical PSP fork of gameplaySP.
The bundled release notes identify the current tree as:

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

The original source lineage is documented in:

- `assets/archive/documents/readme_original.txt`
- `assets/archive/documents/readme_jp.txt`
- `assets/archive/release-notes/readme_kai_jp.html`

The project is distributed under the GNU GPL. Keep root `LICENSE` with source
distributions.

## Historical Payload

The tree contains source code, runtime assets, bundled documentation, font tools,
and historical PSP release material. Generated PRX stubs and local PRX binaries
are produced by the Docker build and are not tracked as source.

Local metadata such as `.svn/`, Eclipse project files, and editor directories is
not part of the modern repository baseline.

## Baseline Strategy

Recommended first commits:

1. Import the historical source and assets.
2. Add repository hygiene files and provenance documentation.
3. Add Docker-based PSPDEV build entry points.
4. Fix build-system issues that do not change emulator behavior.
5. Only then start source-level modernization.
