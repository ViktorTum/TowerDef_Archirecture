# I. Simulation Engine

| | |
|---|---|
| Namespace | `td::engine` |
| Classes (per diagram) | 35 |
| Depends on | H `td::commands`, E `td::mechanics`, C `td::validation` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

SimulationEngine (one fixed step per call), EngineConfig (checks the project and prepares everything once), phases: wave spawn, movement, towers, death, end condition. The same commands on the same ticks always give the same game.

Tests: `tests/`, run with `ctest --test-dir build`.
