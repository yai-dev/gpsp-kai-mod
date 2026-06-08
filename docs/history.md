# Project history

This repository is based on UO gpSP kai, a PSP fork of gameplaySP. The imported
tree matches the historical release label:

```text
UnOfficial gpSP kai 3.4 test 4 build 225
```

The repository keeps the original source lineage in Git history. Old release
notes and installer documents were removed from the active tree because they
were not used by the build, were mostly Japanese text, and described PSP-era
distribution paths that no longer match this project.

The source is distributed under the GNU GPL. Keep the root `LICENSE` file with
source distributions.

## Modernization policy

The project is being cleaned up in stages:

1. Keep a repeatable Docker build.
2. Keep generated files out of source directories.
3. Keep project documentation in English.
4. Convert comments and configuration text to UTF-8 English.
5. Change emulator behavior only in focused commits.

The old code has known compiler warnings. They are tracked as cleanup work, not
as proof that the current build is broken.
