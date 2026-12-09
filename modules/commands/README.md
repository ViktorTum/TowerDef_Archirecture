# H. Commands

| | |
|---|---|
| Namespace | `td::commands` |
| Classes (per diagram) | 22 |
| Depends on | G `td::state` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

Command (interface), BuildCommand, CommandProcessor (queue, applied at the start of a tick, rejected commands are reported).

Tests: `tests/`, run with `ctest --test-dir build`.
