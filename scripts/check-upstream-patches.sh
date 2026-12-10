#!/usr/bin/env bash
set -euo pipefail

# Skip on upstream sync branches
branch="${GITHUB_HEAD_REF:-${GITHUB_REF_NAME:-$(git symbolic-ref --short HEAD 2>/dev/null || true)}}"
if [[ "$branch" == sync/upstream-* ]]; then
	echo "Skipping upstream patch check on sync branch: $branch"
	exit 0
fi

# Skip on post-merge push when HEAD is a merge commit from upstream/main
if git rev-parse --verify upstream/main >/dev/null 2>&1 \
	&& git rev-parse --verify HEAD^2 >/dev/null 2>&1 \
	&& git merge-base --is-ancestor HEAD^2 upstream/main; then
	echo "Skipping upstream patch check on upstream merge commit"
	exit 0
fi

resolve_base() {
	if [[ $# -ge 1 && -n "$1" ]]; then
		echo "$1"
		return
	fi
	if [[ -n "${GITHUB_BASE_REF:-}" ]] && git rev-parse --verify "origin/${GITHUB_BASE_REF}" >/dev/null 2>&1; then
		git merge-base "origin/${GITHUB_BASE_REF}" HEAD
		return
	fi
	if [[ -n "${GITHUB_EVENT_BEFORE:-}" && "${GITHUB_EVENT_BEFORE}" != "0000000000000000000000000000000000000000" ]]; then
		echo "${GITHUB_EVENT_BEFORE}"
		return
	fi
	if git rev-parse --verify main >/dev/null 2>&1; then
		local head_sha main_sha
		head_sha="$(git rev-parse HEAD)"
		main_sha="$(git rev-parse main)"
		if [[ "$head_sha" != "$main_sha" ]]; then
			git merge-base main HEAD
			return
		fi
	fi
	git rev-parse HEAD~1
}

base="$(resolve_base "${1:-}")"
changed_files="$(git diff --name-only "$base"..HEAD)"

if [[ -z "$changed_files" ]]; then
	echo "PASS: No changed files in range $base..HEAD"
	exit 0
fi

has_upstream_ref=0
if git rev-parse --verify upstream/main >/dev/null 2>&1; then
	has_upstream_ref=1
fi

upstream_regex='^(src/modules/|src/common/|src/libraries/|src/love\.cpp$|CMakeLists\.txt$|platform/|testing/|extra/|readme\.md$|license\.txt$|\.gitattributes$|\.gitignore$|\.github/)'
failed=0

while IFS= read -r file; do
	[[ -z "$file" ]] && continue
	is_upstream=0
	if [[ "$has_upstream_ref" -eq 1 ]]; then
		if git cat-file -e "upstream/main:${file}" 2>/dev/null; then
			is_upstream=1
		fi
	elif [[ "$file" =~ $upstream_regex ]]; then
		is_upstream=1
	fi

	if [[ "$is_upstream" -eq 1 ]]; then
		if ! grep -Eq "^\| \`${file}\` \|" UPSTREAM_PATCHES.md; then
			echo "ERROR: Upstream file '$file' modified without an entry in UPSTREAM_PATCHES.md" >&2
			failed=1
		fi
	fi
done <<< "$changed_files"

if [[ "$failed" -ne 0 ]]; then
	exit 1
fi

echo "PASS: All upstream path checks passed ($base..HEAD)"
