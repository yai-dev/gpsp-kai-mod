#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
version_file="${repo_root}/VERSION"
tag_name="${1:-${GITHUB_REF_NAME:-}}"

project_version="$(sed -n 's/^PROJECT_VERSION[[:space:]]*=[[:space:]]*//p' "${version_file}")"
project_version_major="$(sed -n 's/^PROJECT_VERSION_MAJOR[[:space:]]*=[[:space:]]*//p' "${version_file}")"
project_version_minor="$(sed -n 's/^PROJECT_VERSION_MINOR[[:space:]]*=[[:space:]]*//p' "${version_file}")"
project_version_patch="$(sed -n 's/^PROJECT_VERSION_PATCH[[:space:]]*=[[:space:]]*//p' "${version_file}")"

if [[ -z "${project_version}" ]]; then
  echo "PROJECT_VERSION not found in VERSION" >&2
  exit 1
fi

if [[ ! "${project_version}" =~ ^([0-9]+)\.([0-9]+)\.([0-9]+)$ ]]; then
  echo "PROJECT_VERSION must use MAJOR.MINOR.PATCH: ${project_version}" >&2
  exit 1
fi

if [[ "${project_version_major}" != "${BASH_REMATCH[1]}" ||
      "${project_version_minor}" != "${BASH_REMATCH[2]}" ||
      "${project_version_patch}" != "${BASH_REMATCH[3]}" ]]; then
  echo "PROJECT_VERSION components do not match PROJECT_VERSION" >&2
  exit 1
fi

if [[ -z "${tag_name}" ]]; then
  echo "${project_version}"
  exit 0
fi

expected_tag="v${project_version}"

if [[ "${tag_name}" != "${expected_tag}" ]]; then
  echo "Tag ${tag_name} does not match VERSION project version ${expected_tag}" >&2
  exit 1
fi

echo "${project_version}"
