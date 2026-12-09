#!/usr/bin/env bash
# Run in Git Bash. Adds missing starter files only; never overwrites files.
set -euo pipefail
if [[ $# -ne 1 || ! -d "$1" ]]; then
  printf 'Usage: bash apply-pack.sh /d/GameDev/ProjectFPS\n' >&2
  exit 2
fi
pack=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
project=$(cd -- "$1" && pwd)
shopt -s nullglob
projects=("$project"/*.uproject)
if [[ ${#projects[@]} -ne 1 || ! -f "${projects[0]:-}" || ! -d "$project/Source" ]]; then
  printf 'Expected exactly one .uproject and a Source directory. Create a C++ Unreal project first.\n' >&2
  exit 2
fi
files=(.gitignore .gitattributes .editorconfig .vscode/extensions.json .github/pull_request_template.md README.md Docs/SETUP_TH.md Docs/TEAM_WORKFLOW_TH.md Docs/ROADMAP_TH.md Docs/BUG_REPORT_TEMPLATE.md Docs/ASSET_REGISTER.csv)
for relative in "${files[@]}"; do
  src="$pack/ProjectFiles/$relative"
  [[ -f "$src" ]] || { printf 'Missing pack file: %s\n' "$relative" >&2; exit 1; }
done
for relative in "${files[@]}"; do
  src="$pack/ProjectFiles/$relative"
  dest="$project/$relative"
  parent=$(dirname -- "$dest")
  if [[ -L "$parent" || ( -e "$parent" && ! -d "$parent" ) ]]; then
    printf 'SKIP (parent conflict): %s\n' "$relative"
  elif [[ -e "$dest" || -L "$dest" ]]; then
    if [[ -f "$dest" && ! -L "$dest" ]] && cmp -s -- "$src" "$dest"; then
      printf 'OK (already present): %s\n' "$relative"
    else
      printf 'SKIP (existing; merge manually): %s\n' "$relative"
    fi
  else
    mkdir -p -- "$parent"
    # noclobber also protects a file created by another process after the check.
    (set -o noclobber; cat -- "$src" > "$dest")
    printf 'ADD: %s\n' "$relative"
  fi
done
printf '\nDone. Review any SKIP messages before git add. Read Docs/SETUP_TH.md.\n'
