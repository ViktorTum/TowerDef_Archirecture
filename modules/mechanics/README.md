# E. Mechanics and Plugins

| | |
|---|---|
| Namespace | `td::mechanics` |
| Classes (per diagram) | 44 |
| Depends on | A `td::core` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

IMechanic, IDamageMechanic, built-in HitscanFire and SingleTargetDamage, MechanicRegistry (new mechanics are added by registering them).

Tests: `tests/`, run with `ctest --test-dir build`.
