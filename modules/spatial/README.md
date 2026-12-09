# F. Spatial (hex map and routing)

| | |
|---|---|
| Namespace | `td::spatial` |
| Classes (per diagram) | 23 |
| Depends on | B `td::defs` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

HexGrid, HexLayout (cell to plane), RoutePlanner (shortest route on the road).

Tests: `tests/`, run with `ctest --test-dir build`.
