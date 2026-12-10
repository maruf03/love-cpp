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
	commits="$(git rev-list --no-merges "$base..HEAD" --not upstream/main)"
else
	commits="$(git rev-list --no-merges "$base..HEAD")"
fi

if [[ -z "$commits" ]]; then
	echo "PASS: No non-merge commits in range $base..HEAD"
	exit 0
fi

subject_regex='^[A-Za-z0-9_./+-]+: [a-z0-9]'
dependabot_subject_regex='^CI: [Bb]ump '
conventional_bad_regex='^(feat|fix|chore)(\([^)]+\))?!?:|^[A-Za-z0-9_./+-]+\([^)]+\)!?:|^[A-Za-z0-9_./+-]+!:'
failed=0

while IFS= read -r sha; do
	[[ -z "$sha" ]] && continue
	subject="$(git show -s --format=%s "$sha")"
	author="$(git show -s --format=%an "$sha")"
	if [[ ${#subject} -gt 72 ]]; then
		echo "ERROR: Commit $sha subject exceeds 72 chars (${#subject}): $subject" >&2
		failed=1
	fi
	if [[ "$subject" == *. ]]; then
		echo "ERROR: Commit $sha subject must not end with a period: $subject" >&2
		failed=1
	fi
	if [[ "$author" == "dependabot[bot]" ]]; then
		if [[ ! "$subject" =~ $dependabot_subject_regex && ! "$subject" =~ $subject_regex ]]; then
			echo "ERROR: Dependabot commit $sha subject must match 'CI: Bump ...' or 'area: lowercase description': $subject" >&2
			failed=1
		fi
	elif [[ ! "$subject" =~ $subject_regex ]]; then
		echo "ERROR: Commit $sha subject must match 'area: lowercase description': $subject" >&2
		failed=1
	fi
	if [[ "$subject" =~ $conventional_bad_regex ]]; then
		echo "ERROR: Commit $sha uses disallowed Conventional Commits prefix: $subject" >&2
		failed=1
	fi
done <<< "$commits"

if [[ "$failed" -ne 0 ]]; then
	exit 1
fi

echo "PASS: Commit style check passed ($base..HEAD)"
