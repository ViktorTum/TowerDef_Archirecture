# TowerDef_Archirecture

Учебный проект по архитектуре: настраиваемый движок для игр в жанре tower defence. Правила и симуляция написаны на C++ и не зависят от графики, отрисовка и управление сделаны в Godot.

## Что умеет

- загружать уровень из JSON;
- строить башни, баррикады и лагеря с юнитами;
- отбивать волны врагов, в том числе уроном по области;
- редактировать карты, врагов и волны в веб-редакторе.

## Управление

| Действие | Клавиша |
|---|---|
| Построить | левая кнопка мыши |
| Выбрать постройку | 1–9 |
| Начать уровень заново | R |

## Сборка и тесты

Нужны компилятор с C++17, CMake 3.20+ и Ninja. При первой сборке нужен интернет: CMake скачает зависимости.

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

## Запуск игры

Нужен Godot 4.7.

### Windows (MSYS2 UCRT64)

Понадобятся Python 3 и шаблоны экспорта Godot.

```bash
cmake -S . -B build -G Ninja -DTD_BUILD_GODOT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target td_godot
GODOT="C:/путь/к/godot_console.exe" tools/build_exe.sh levels/level.json
```

Игра появится в `dist/TowerDefence.exe`.

### Linux

```bash
cmake -S . -B build/godot-linux -G Ninja -DTD_BUILD_GODOT=ON -DTD_BUILD_TESTS=OFF
cmake --build build/godot-linux --target td_godot

game_dir=$(mktemp -d)
cp -a godot/project/. "$game_dir/"
cp levels/level.json "$game_dir/level.json"
mkdir -p "$game_dir/.godot"
echo 'res://td_game.gdextension' > "$game_dir/.godot/extension_list.cfg"
godot --headless --path "$game_dir" --import
godot --path "$game_dir"
```

## Уровни

Примеры лежат в `levels/`. В `level_full.json` собраны все возможности сразу. Чтобы запустить другой уровень, подставьте его вместо `levels/level.json` в командах выше.

## Редактор уровней

```bash
python3 tools/web_level_editor/launch.py
```

Откроется на http://127.0.0.1:8765/. Кнопка «Экспорт для игры» сохраняет карту в формате, который читает игра. Тесты редактора: `node tools/web_level_editor/test-engine.cjs`.

## Структура

```
modules/   ядро на C++, по модулю на слой
godot/     проект Godot и расширение, которое подключает ядро
levels/    примеры уровней
tools/     сборка .exe и веб-редактор
```

| Модуль | Что делает |
|---|---|
| core | базовые типы |
| defs | описания башен, врагов и уровней |
| validation | проверка описаний |
| persistence | чтение и запись в JSON |
| mechanics | стрельба и урон |
| spatial | гексагональное поле и маршруты |
| state | состояние игры |
| commands | команды игрока |
| engine | шаг симуляции |
| campaign | кампания и игровая сессия |
| replay | запись и повтор партии |
| editor | инструменты разработчика |
| api | вход для клиента |
