# TowerDef_Archirecture

Учебный проект по архитектуре: движок tower defence на C++, графика на Godot.

Юзкейсы: https://docs.google.com/document/d/14dmkfYIk-DKgIMEXb8qH0HUuyWjLxLvM_sp_XbCfvzk/edit?tab=t.0

Сборка и тесты (CMake 3.20+, Ninja):

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
```

Расширение для Godot: добавить `-DTD_BUILD_GODOT=ON`, цель `td_godot`.

Сборка .exe: `GODOT=<путь к godot> tools/build_exe.sh levels/level.json`.

Редактор уровней: `python3 tools/web_level_editor/launch.py`.
