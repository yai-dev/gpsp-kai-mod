#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
image="${PSPDEV_DOCKER_IMAGE:-pspdev/pspdev:latest}"

if [[ $# -eq 0 ]]; then
  set -- make
fi

docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp \
  -e PSPDEV=/usr/local/pspdev \
  -v "${repo_root}:/work" \
  -w /work \
  "${image}" \
  sh -c 'export PATH="${PSPDEV}/bin:${PATH}"; exec "$@"' sh "$@"
