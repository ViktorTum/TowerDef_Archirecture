# D. Persistence

| | |
|---|---|
| Namespace | `td::persistence` |
| Classes (per diagram) | 29 |
| Depends on | B `td::defs` |
| Status | **done** |


Dependency rule: this module may use only the modules it depends on (and, through them, everything below).
See `docs/ARCHITECTURE.md`.

## What is implemented

IFileSystem (LocalFileSystem, InMemoryFileSystem), ProjectSerializer (JSON, uses nlohmann/json), ProjectRepository.

Tests: `tests/`, run with `ctest --test-dir build`.
