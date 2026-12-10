#!/usr/bin/env bash
set -euo pipefail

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
if git rev-parse --verify upstream/main >/dev/null 2>&1; then
	commits="$(git rev-list "$base..HEAD" --not upstream/main)"
else
	commits="$(git rev-list "$base..HEAD")"
fi

if [[ -z "$commits" ]]; then
	echo "PASS: No commits in range $base..HEAD"
	exit 0
fi

banned_regex='(co-authored-by|generated with|claude|anthropic|copilot|chatgpt|gemini)'
failed=0

while IFS= read -r sha; do
	[[ -z "$sha" ]] && continue
	body="$(git show -s --format=%B "$sha")"
	filtered_body="$(echo "$body" | sed -E 's/CLAUDE\.md//gI; s/\.claude\/settings\.local\.json//gI')"
	if echo "$filtered_body" | grep -qiE "$banned_regex"; then
		echo "ERROR: Commit $sha contains disallowed attribution text:" >&2
		echo "$filtered_body" | grep -iE "$banned_regex" >&2
		failed=1
	fi
done <<< "$commits"

if [[ "$failed" -ne 0 ]]; then
	exit 1
fi

echo "PASS: No attribution text found ($base..HEAD)"
