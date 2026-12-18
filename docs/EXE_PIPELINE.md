# Из level.json в .exe

Из конфига уровня получается отдельное приложение с нашим ядром внутри. Это игра:
строим башни, отбиваемся от волн.

```
levels/level.json -> tools/build_exe.sh -> Godot (экспорт) -> dist/
                                                              TowerDefence.exe
                                                              TowerDefence.pck
                                                              td_godot.dll
```

`TowerDefence.exe` это движок Godot, в `.pck` лежат скрипт и `level.json`, а
`td_godot.dll` это наше ядро.

## Как это работает в игре

`scripts/main.gd` создаёт `TdGame` (класс из `td_godot.dll`) и отдаёт ему `level.json`.
Если уровень неверный, в окне будет список проблем. Если всё в порядке, каждый кадр
скрипт говорит ядру, сколько прошло времени (`update`), берёт снимок мира (`get_snapshot`)
и рисует его. Клик по клетке отправляет ядру команду `build`. Правил игры в скрипте нет,
они все в ядре.

Управление: клик строит выбранную башню, клавиши 1-9 выбирают башню, R начинает уровень заново.

## Что где

| Путь | Что это |
|---|---|
| levels/level.json | уровень |
| modules/api/ | вход в движок, класс GameSession |
| godot/src/ | перевод между Godot и C++ (TdGame) |
| godot/project/ | проект Godot: сцена, скрипт, пресет экспорта |
| tools/build_exe.sh | сборка одной командой |

## Как собрать (Windows, MSYS2 UCRT64)

Один раз:
1. Нужны Python 3 (для godot-cpp) и Godot 4.3 или новее.
2. Установить шаблоны экспорта той же версии, что и Godot (Editor -> Manage Export Templates).
3. Собрать ядро:

```
cmake -S . -B build -G Ninja -DTD_BUILD_GODOT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target td_godot
```

Получится `godot/project/bin/td_godot.dll`.

Потом каждый раз:

```
GODOT="C:/путь/к/Godot_..._console.exe" tools/build_exe.sh levels/level.json
```

То же самое руками: скопировать уровень в `godot/project/level.json` и выполнить
`godot --headless --path godot/project --export-release "Windows Desktop" <полный путь>/dist/TowerDefence.exe`.

## Что проверено

На Linux с Godot 4.3: тесты всех модулей, загрузка расширения, целая партия через скрипт
(постройка башен, ход времени, победа), сцена с эмуляцией клика. Не проверено: экспорт
.exe под Windows с этой версией игры.
