#!/usr/bin/env bash
set -euo pipefail

if [[ -n "$(git status --porcelain)" ]]; then
	echo "ERROR: Working tree is dirty. Commit or stash changes first." >&2
	exit 1
fi

current_branch="$(git symbolic-ref --short HEAD 2>/dev/null || true)"
if [[ -z "$current_branch" || "$current_branch" == "main" ]]; then
	echo "ERROR: Refusing to run on 'main' or detached HEAD. Switch to a branch first." >&2
	exit 1
fi

git fetch upstream main

if git merge-base --is-ancestor upstream/main HEAD; then
	echo "Already up to date with upstream/main."
	exit 0
fi

sync_branch="sync/upstream-$(date -u +%Y-%m-%d)"
if [[ "$current_branch" != "$sync_branch" ]]; then
	if git rev-parse --verify "$sync_branch" >/dev/null 2>&1; then
		git checkout "$sync_branch"
	else
		git checkout -b "$sync_branch"
	fi
fi

git merge --no-edit upstream/main
