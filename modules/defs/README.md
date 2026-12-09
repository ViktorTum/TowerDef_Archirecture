# B. Definitions

| | |
|---|---|
| Namespace | `td::defs` |
| Classes (per diagram) | 55 |
| Depends on | A `td::core` |
| Status | **done** |
| Spec | `docs/design/B_definitions_detailed.md` |

Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

StructureType, EnemyType, LevelDefinition (with WaveDefinition), GameProject; typed ids (StructureId, EnemyId, LevelId).

Tests: `tests/`, run with `ctest --test-dir build`.
