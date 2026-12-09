# C. Validation

| | |
|---|---|
| Namespace | `td::validation` |
| Classes (per diagram) | 24 |
| Depends on | B `td::defs` |
| Status | **done** |
| Spec | `docs/design/C_validation.md` (draft) |

Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

IValidator<T>, ValidationContext and validators for structures, enemies, levels and the whole project. Every problem is reported with a code and a field path.

Tests: `tests/`, run with `ctest --test-dir build`.
