#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
version_file="${repo_root}/VERSION"
mode="changelog"
version=""

while [[ $# -gt 0 ]]; do
  case "$1" in
    --release-notes)
      mode="release-notes"
      shift
      ;;
    --version)
      version="$2"
      shift 2
      ;;
    *)
      echo "Unknown argument: $1" >&2
      exit 1
      ;;
  esac
done

if [[ -z "${version}" ]]; then
  version="$(sed -n 's/^PROJECT_VERSION[[:space:]]*=[[:space:]]*//p' "${version_file}")"
fi

if [[ -z "${version}" ]]; then
  echo "PROJECT_VERSION not found in VERSION" >&2
  exit 1
fi

tag="v${version}"
date_string="${CHANGELOG_DATE:-$(date -u +%Y-%m-%d)}"

if git rev-parse -q --verify "${tag}^{commit}" >/dev/null; then
  target_ref="${tag}"
else
  target_ref="HEAD"
fi

previous_tag="$(git describe --tags --abbrev=0 "${target_ref}^" 2>/dev/null || true)"

if [[ -n "${previous_tag}" ]]; then
  range="${previous_tag}..${target_ref}"
else
  range="${target_ref}"
fi

commits="$(git log --reverse --pretty=format:'- %s (%h)' "${range}")"

if [[ -z "${commits}" ]]; then
  commits="- No source changes recorded."
fi

if [[ "${mode}" == "release-notes" ]]; then
  printf '## %s\n\n%s\n' "${tag}" "${commits}"
else
  cat <<EOF
# Changelog

This changelog is generated from Git commit history.

## ${tag} - ${date_string}

${commits}
EOF
fi
