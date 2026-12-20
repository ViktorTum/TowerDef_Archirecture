# M. api

Вход для клиента.

Namespace: `td::api`. Зависит от: J, C.

EngineApi (то же на C++ типах) и GameSession (то же на простых данных, его вызывает Godot): загрузить уровень, построить башню, пройти время, получить снимок. Обёртка для Godot лежит в godot/src (класс TdGame).

Тесты в `tests/`, запуск: `ctest --test-dir build`.
