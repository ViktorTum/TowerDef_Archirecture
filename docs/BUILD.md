# Сборка и тесты

Нужны компилятор с C++17 (GCC, Clang или MSVC) и CMake 3.20+. При первой настройке
нужен интернет: CMake скачивает Catch2 и nlohmann/json.

## Windows, MSYS2 UCRT64

```bash
cd /d/Progs/Develope/TowerDefence/TowerDef_Archirecture
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Без Ninja можно взять `-G "MinGW Makefiles"`. Для Visual Studio:

```
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## Опции

| Опция | По умолчанию | Что делает |
|---|---|---|
| TD_BUILD_TESTS | ON | собирает тесты |
| TD_WARNINGS_AS_ERRORS | OFF | предупреждения компилятора становятся ошибками |
| TD_BUILD_GODOT | OFF | собирает расширение для Godot, см. EXE_PIPELINE.md |

## Тесты

У каждого модуля свой исполняемый файл `td_<модуль>_tests`, в ctest он идёт одной
записью `td_<модуль>`. Отдельные тесты можно посмотреть и запустить так:

```
build/modules/core/td_core_tests --list-tests
build/modules/core/td_core_tests "[hash]"
```

Названия тестов английские: в консоли Windows русские иногда ломаются.
