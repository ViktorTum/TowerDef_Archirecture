# G. Simulation State

| | |
|---|---|
| Namespace | `td::state` |
| Classes (per diagram) | 30 |
| Depends on | F `td::spatial` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

Enemy (moves along a route), PlacedStructure, GameState (time, coins, lives, enemies, towers, outcome, hash), RenderSnapshot (frozen copy for drawing).

Tests: `tests/`, run with `ctest --test-dir build`.
