# Architecture Decision Records

## Index

- [0001: Standalone repository with pull-only upstream sync](0001-standalone-repo-pull-only-upstream.md)
- [0002: Namespace macro isolation via `love=love::internal`](0002-namespace-macro-love-internal.md)
- [0003: Raw typed pointer object model](0003-raw-pointer-object-model.md)
- [0004: Loop-based C API with unrolled `love.run`](0004-loop-based-c-api-unrolled-love-run.md)
- [0005: Dual-form enums (`_enum`/`_str`) and C11 `_Generic`](0005-enum-dual-form-enum-str-generic.md)
- [0006: Keep upstream LÖVE code style](0006-keep-upstream-code-style.md)
- [0007: Git history and contribution workflow follow upstream](0007-git-history-follows-upstream.md)

## Template

```markdown
# NNNN: Short Title

- **Status:** Accepted
- **Sources:** `docs/...`

## Context

What problem or constraint motivates this decision.

## Decision

What was chosen.

## Consequences

Trade-offs, invariants, and follow-up obligations.
```
