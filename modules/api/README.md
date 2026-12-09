# M. Public API and Godot Integration

| | |
|---|---|
| Namespace | `td::api` (the Godot wrapper lives in `godot/`) |
| Depends on | `td::core` now; later the real engine |
| Status | **skeleton**: loads and checks a level, the rest is placeholders |

`GameSession` is the one entry point a client uses. `Dto.h` holds the plain data that
crosses the boundary (the level description, the placeholder snapshot).

`src/GameSession.cpp` only validates a level. Replacing it with the real engine changes
only that file. See `docs/EXE_PIPELINE.md`.
