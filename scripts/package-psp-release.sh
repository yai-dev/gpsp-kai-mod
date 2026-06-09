#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
version_file="${repo_root}/VERSION"
variant="${1:-default}"
dist_dir="${DIST_DIR:-${repo_root}/dist}"
archive_dir="${ARCHIVE_DIR:-${repo_root}/archives}"

project_version="$(sed -n 's/^PROJECT_VERSION[[:space:]]*=[[:space:]]*//p' "${version_file}")"

if [[ -z "${project_version}" ]]; then
  echo "PROJECT_VERSION not found in VERSION" >&2
  exit 1
fi

if [[ ! "${project_version}" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
  echo "PROJECT_VERSION must use MAJOR.MINOR.PATCH: ${project_version}" >&2
  exit 1
fi

required_paths=(
  "EBOOT.PBP"
  "systembutton.prx"
  "dvemgr.prx"
  "homehook.prx"
  "game_config.txt"
  "cfg"
  "font"
  "GBA/CFG/rom_names.txt"
)

for path in "${required_paths[@]}"; do
  if [[ ! -e "${dist_dir}/${path}" ]]; then
    echo "Missing package input: ${dist_dir}/${path}" >&2
    exit 1
  fi
done

mkdir -p "${archive_dir}"

archive_base="gpsp-kai-mod-v${project_version}-${variant}"
archive_path="${archive_dir}/${archive_base}.tar.gz"
work_dir="$(mktemp -d "${TMPDIR:-/tmp}/gpsp-kai-mod-package.XXXXXX")"
package_root="${work_dir}/PSP/GAME/gpsp-kai-mod"

cleanup() {
  rm -rf "${work_dir}"
}
trap cleanup EXIT

mkdir -p "${package_root}"

cp "${dist_dir}/EBOOT.PBP" "${package_root}/"
cp "${dist_dir}/systembutton.prx" "${package_root}/"
cp "${dist_dir}/dvemgr.prx" "${package_root}/"
cp "${dist_dir}/homehook.prx" "${package_root}/"
cp "${dist_dir}/game_config.txt" "${package_root}/"
cp -R "${dist_dir}/cfg" "${package_root}/cfg"
cp -R "${dist_dir}/font" "${package_root}/font"
mkdir -p \
  "${package_root}/GBA/ROM" \
  "${package_root}/GBA/SAV" \
  "${package_root}/GBA/CFG" \
  "${package_root}/GBA/SS" \
  "${package_root}/GBA/CHT" \
  "${package_root}/GBA/BIOS"
cp "${dist_dir}/GBA/CFG/rom_names.txt" "${package_root}/GBA/CFG/rom_names.txt"
cp "${repo_root}/README.md" "${package_root}/"
cp "${repo_root}/LICENSE" "${package_root}/"
cp "${repo_root}/CHANGELOG.md" "${package_root}/"

cat > "${package_root}/BUILD_INFO.txt" <<EOF
Package: gpsp-kai-mod
Version: v${project_version}
Variant: ${variant}
Commit: $(git -C "${repo_root}" rev-parse --short HEAD 2>/dev/null || echo unknown)
Worktree: $(if git -C "${repo_root}" diff --quiet --ignore-submodules HEAD -- 2>/dev/null; then echo clean; else echo dirty; fi)
Built: $(date -u +%Y-%m-%dT%H:%M:%SZ)
EOF

tar -C "${work_dir}" -czf "${archive_path}" PSP
echo "${archive_path}"
