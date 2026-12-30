#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
libwally_dir="$repo_root/external/libwally-core"
patch_file="$repo_root/patches/libwally/0001-cmake-allow-nested-build.patch"

if git -C "$libwally_dir" apply --unidiff-zero --reverse --check "$patch_file" >/dev/null 2>&1; then
    exit 0
fi

git -C "$libwally_dir" apply --unidiff-zero --check "$patch_file"
git -C "$libwally_dir" apply --unidiff-zero "$patch_file"
