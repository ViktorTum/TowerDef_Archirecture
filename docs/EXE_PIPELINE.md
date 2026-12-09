# Скелет: из level.json в .exe

Игры пока нет. Задача скелета: показать, что из конфига получается отдельное приложение,
внутри которого работает наше ядро.

```
levels/level.json ──► tools/build_exe.sh ──► Godot (экспорт) ──► dist/
                                                                   TowerDefence.exe          (движок Godot)
                                                                   TowerDefence.pck          (скрипт + level.json)
                                                                   TowerDefence.console.exe  (то же, с консолью)
                                                                   td_godot.dll              (наше ядро)
```

При запуске `scripts/main.gd` создаёт `TdGame` (класс из `td_godot.dll`), загружает
`level.json`, вызывает ядро и выводит результат в окно и в консоль:
`Core is running. Level 'demo_level': 54 cells, road 18, ...`
Если уровень неверный, вместо этого выводится список проблем.

## Что где

| Путь | Что это |
|---|---|
| `levels/level.json` | уровень |
| `modules/api/` | дверь в движок: `GameSession`. Сейчас умеет загрузить и проверить уровень |
| `godot/src/` | переводчик Godot ↔ C++ (`TdGame`) |
| `godot/project/` | проект Godot: `project.godot`, `td_game.gdextension`, одна сцена, один скрипт, пресет экспорта |
| `tools/build_exe.sh` | сборка одной командой |

## Как собрать (Windows, MSYS2 UCRT64)

Один раз:
1. Нужен Python 3 (для godot-cpp) и Godot 4.3 или новее.
2. Установить шаблоны экспорта той же версии, что Godot: Editor → Manage Export Templates.
3. Собрать ядро:
```
cmake -S . -B build -G Ninja -DTD_BUILD_GODOT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target td_godot
```
(результат: `godot/project/bin/td_godot.dll`).

Каждый раз:
```
GODOT="C:/путь/к/Godot_..._console.exe" tools/build_exe.sh levels/level.json
```

Без скрипта то же самое руками: скопировать уровень в `godot/project/level.json` и выполнить
`godot --headless --path godot/project --export-release "Windows Desktop" <полный путь>/dist/TowerDefence.exe`.

## Что проверено

Linux, Godot 4.3: тесты (ядро и api), загрузка расширения, запуск сцены с верным и с неверным
уровнем, экспорт `.pck` с `level.json` внутри. **Не проверено**: экспорт `.exe` под Windows и
его запуск (нет шаблонов и Windows).
