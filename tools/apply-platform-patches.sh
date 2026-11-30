#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf 'Usage: %s --check|--apply\n' "${0##*/}" >&2
    exit 2
}

[[ $# == 1 && ( $1 == --check || $1 == --apply ) ]] || usage
mode=$1
device=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
top=$(cd -- "$device/../../.." && pwd -P)
series=$device/patches/lineage-23.2

repos=()
patches=()
failed=0
while IFS=$'\t' read -r repo revision patch; do
    [[ -n $repo && $repo != \#* ]] || continue
    project=$top/$repo
    patch_file=$series/$patch
    actual=$(git -C "$project" rev-parse --verify HEAD 2>/dev/null) || actual=
    if [[ $actual != "$revision" ]]; then
        printf 'Wrong base for %s: expected %s, got %s\n' \
            "$repo" "$revision" "${actual:-missing checkout}" >&2
        failed=1
        continue
    fi
    if git -C "$project" apply --reverse --check "$patch_file" 2>/dev/null; then
        printf 'Already applied: %s\n' "$repo"
    elif git -C "$project" apply --check --whitespace=error "$patch_file"; then
        printf 'Ready: %s\n' "$repo"
        repos+=("$project")
        patches+=("$patch_file")
    else
        failed=1
    fi
done < "$series/series.tsv"

((failed == 0)) || exit 1
if [[ $mode == --apply ]]; then
    for i in "${!repos[@]}"; do
        git -C "${repos[i]}" apply --whitespace=error "${patches[i]}"
        printf 'Applied: %s\n' "${repos[i]#"$top/"}"
    done
fi
