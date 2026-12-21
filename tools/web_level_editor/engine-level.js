'use strict';
const EngineLevel = (() => {
  const defaults = () => ({
    version: 1,
    name: 'new_level',
    map: { width: 12, height: 8, road: [] },
    economy: { startCoins: 150, goalHealth: 10 },
    structures: {},
    enemies: { grunt: { health: 30, speed: 1.2, reward: 15 } },
    waves: [{ enemy: 'grunt', count: 6, interval: 1, delay: 0 }],
  });
  const toAxial = ([x, y]) => [x - Math.floor(y / 2), y];
  const toOffset = ([q, r]) => [q + Math.floor(r / 2), r];
  const copy = (x) => JSON.parse(JSON.stringify(x));
  const safeId = (x) => typeof x === 'string' && /^[a-z0-9_]{1,80}$/.test(x);
  const integer = (n, min, max = 1000000000) => Number.isInteger(n) && n >= min && n <= max;
  const real = (n, min, strict = false) => Number.isFinite(n) && (strict ? n > min : n >= min);
  const skins = ['arrow_tower', 'cannon', 'sniper', 'default'];
  const pair = (xy) => Array.isArray(xy) && xy.length === 2 && xy.every(Number.isInteger);
  const isObject = (x) => x !== null && typeof x === 'object' && !Array.isArray(x);
  const err = (s) => {
    throw Error(s);
  };
  function positiveFields(d, fields) {
    return (
      isObject(d) &&
      fields.every(([k, min, kind]) =>
        kind === 'int' ? integer(d[k], min) : real(d[k], min, kind === 'strict'),
      )
    );
  }
  // The same axial neighbor order as HexCoord::neighbors() in the game.
  const directions = [
    [1, 0],
    [1, -1],
    [0, -1],
    [-1, 0],
    [-1, 1],
    [0, 1],
  ];
  function walkRoad(road, first) {
    const todo = [first],
      parents = new Map([[TD.key(...first), null]]);
    for (let i = 0; i < todo.length; i++) {
      const here = todo[i],
        [q, r] = toAxial(here);
      for (const [dq, dr] of directions) {
        const next = toOffset([q + dq, r + dr]),
          k = TD.key(...next);
        if (road.has(k) && !parents.has(k)) {
          parents.set(k, here);
          todo.push(next);
        }
      }
    }
    return parents;
  }
  function routeStatus(m) {
    const road = new Set(),
      ends = { spawn: [], base: [] },
      cells = [];
    for (const [k, c] of Object.entries(m.cells)) {
      if (c.terrain !== 'road') continue;
      const cell = k.split(',').map(Number);
      road.add(k);
      cells.push(cell);
      if (c.marker === 'spawn' || c.marker === 'base') ends[c.marker].push(cell);
    }
    const empty = { path: [], isolated: [], cells };
    if (!ends.spawn.length && !ends.base.length)
      return { ...empty, state: 'pending', message: 'Поставь «Вход» и «Базу» на дороге.' };
    if (ends.spawn.length > 1 || ends.base.length > 1)
      return { ...empty, state: 'bad', message: 'Оставь ровно один вход и одну базу.' };
    if (!ends.spawn.length || !ends.base.length)
      return {
        ...empty,
        state: 'pending',
        message: ends.spawn.length ? 'Поставь «Базу» на дороге.' : 'Поставь «Вход» на дороге.',
      };
    const first = ends.spawn[0],
      last = ends.base[0],
      parents = walkRoad(road, first);
    const isolated = cells.filter((c) => !parents.has(TD.key(...c)));
    if (!parents.has(TD.key(...last)))
      return {
        ...empty,
        isolated,
        state: 'bad',
        message: 'Нет пути от входа до базы. Соедини дорогу.',
      };
    const path = [];
    for (let c = last; c; c = parents.get(TD.key(...c))) path.push(c);
    path.reverse();
    const length = path.length - 1,
      caption = 'Путь есть · переходов: ' + length;
    return {
      first,
      last,
      path,
      isolated,
      cells,
      state: isolated.length ? 'warn' : 'ok',
      message: isolated.length
        ? caption + ' · отдельно от дороги: ' + isolated.length + ' (экспорт не пройдёт)'
        : caption,
    };
  }
  function validate(x) {
    if (
      !isObject(x) ||
      x.version !== 1 ||
      typeof x.name !== 'string' ||
      !x.name.trim() ||
      x.name.length > 100
    )
      err('Нужны название уровня и version: 1.');
    const m = x.map,
      w = m?.width,
      h = m?.height;
    if (!integer(w, 3, 32) || !integer(h, 3, 32))
      err('Размер игрового уровня должен быть от 3 до 32 гексов по каждой стороне.');
    if (!Array.isArray(m.road) || m.road.length < 2 || !m.road.every(pair))
      err('Дорога должна содержать не меньше двух клеток [q,r].');
    const offsets = m.road.map(toOffset),
      coords = new Set(offsets.map((c) => TD.key(...c)));
    if (
      coords.size !== offsets.length ||
      offsets.some((c) => !TD.inMap({ width: w, height: h }, ...c))
    )
      err('Дорога содержит повтор или клетку за границами карты.');
    if (walkRoad(coords, offsets[0]).size !== coords.size)
      err('Соедини все клетки дороги в один маршрут.');
    if (
      !positiveFields(x.economy, [
        ['startCoins', 0, 'int'],
        ['goalHealth', 1, 'int'],
      ])
    )
      err('В экономике нужны целые монеты (от 0) и жизни базы (от 1).');
    if (!isObject(x.structures) || !Object.keys(x.structures).length)
      err('Добавь хотя бы одну стрелковую башню.');
    if (Object.keys(x.structures).length > 120) err('Слишком много типов башен.');
    for (const [k, d] of Object.entries(x.structures)) {
      if (
        !safeId(k) ||
        !positiveFields(d, [
          ['cost', 1, 'int'],
          ['range', 0, 'strict'],
          ['damage', 0, 'strict'],
          ['interval', 0.05],
        ]) ||
        (TD.own(d, 'projectileSpeed') && !real(d.projectileSpeed, 0))
      )
        err(
          'Проверь параметры башни ' +
            k +
            ': ID, цену, дальность, урон, интервал и скорость снаряда.',
        );
    }
    if (!isObject(x.enemies) || !Object.keys(x.enemies).length)
      err('Уровню нужен хотя бы один тип врага.');
    for (const [k, d] of Object.entries(x.enemies)) {
      if (
        !safeId(k) ||
        !positiveFields(d, [
          ['health', 0, 'strict'],
          ['speed', 0, 'strict'],
          ['reward', 0, 'int'],
        ])
      )
        err('Проверь параметры врага ' + k + '.');
      if (
        TD.own(d, 'dodge') &&
        (!positiveFields(d.dodge, [
          ['reaction', 0, 'strict'],
          ['distance', 0, 'strict'],
          ['cooldown', 0, 'strict'],
        ]) ||
          d.dodge.distance > 0.45)
      )
        err('Проверь параметры уклонения ' + k + '.');
    }
    if (
      !Array.isArray(x.waves) ||
      !x.waves.length ||
      x.waves.some(
        (d) =>
          !positiveFields(d, [
            ['count', 1, 'int'],
            ['interval', 0.05],
          ]) ||
          (TD.own(d, 'delay') && !real(d.delay, 0)) ||
          !safeId(d.enemy) ||
          !TD.own(x.enemies, d.enemy),
      )
    )
      err('Проверь волны: интервал от 0,05 с и существующий тип врага.');
    return x;
  }
  function imports(x) {
    validate(x);
    const p = TD.empty(x.name);
    const m = TD.newMap(x.name, x.map.width, x.map.height);
    m.engineLevel = copy(x);
    const spots = x.map.road.map(toOffset);
    for (const [i, [col, row]] of spots.entries()) {
      const c = { terrain: 'road' };
      if (i === 0) c.marker = 'spawn';
      if (i === spots.length - 1) c.marker = 'base';
      TD.setCell(m, col, row, c);
    }
    p.towers = Object.entries(x.structures).map(([id, d]) => ({
      ...TD.tower('shooter'),
      name: id,
      engineId: id,
      engineSkin: typeof d.sprite === 'string' && skins.includes(d.sprite) ? d.sprite : '',
      properties: {
        ...TD.tower('shooter').properties,
        damage: d.damage,
        projectileSpeed: d.projectileSpeed ?? 0,
        cost: d.cost,
        range: d.range,
        interval: d.interval,
      },
    }));
    p.maps = [m];
    p.lastMapId = m.id;
    return p;
  }
  function exports(p, m) {
    const original = m.engineLevel ? validate(m.engineLevel) : null;
    const level = original ? copy(original) : defaults();
    const route = routeStatus(m),
      skips = new Set();
    if (route.state !== 'ok') err(route.message);
    for (const c of Object.values(m.cells)) {
      if (c.terrain === 'pad' || c.terrain === 'blocked') skips.add('площадки и препятствия');
      if (c.towerId) skips.add('расстановка башен на карте');
    }
    if (Object.values(p.sprites).some(Boolean)) skips.add('пользовательские спрайты карты');
    const coords = route.cells,
      a = TD.key(...route.first),
      b = TD.key(...route.last),
      set = new Set(coords.map((c) => TD.key(...c)));
    // Retain original road order for a no-edit import/export; new paint is deterministic.
    const sorted = (original?.map.road ?? [])
      .map(toOffset)
      .concat(coords)
      .filter(([x, y]) => {
        const k = TD.key(x, y);
        if (k === a || k === b || !set.has(k)) return false;
        set.delete(k);
        return true;
      });
    level.name = m.name;
    level.map = {
      ...level.map,
      width: m.width,
      height: m.height,
      road: [route.first, ...sorted, route.last].map(toAxial),
    };
    const entries = [],
      used = new Set();
    for (const t of p.towers) {
      if (t.type !== 'shooter') {
        skips.add(TD.types[t.type]);
        continue;
      }
      const q = t.properties;
      if (q.splash || q.effect || q.features) skips.add('сплэш, эффекты и заметки о башнях');
      if (t.sprite || q.projectileSprite || q.impactSprite)
        skips.add('загруженные спрайты башен и снарядов');
      const id = t.engineId || 'tower_' + t.id.replace(/[^a-z0-9]/gi, '_').toLowerCase();
      if (!safeId(id) || used.has(id))
        err('У стрелковых башен должны быть разные игровые ID: ' + id);
      used.add(id);
      const d = {
        ...(TD.own(level.structures, id) ? level.structures[id] : {}),
        cost: q.cost,
        range: q.range,
        damage: q.damage,
        interval: q.interval,
        projectileSpeed: q.projectileSpeed,
      };
      if (t.engineSkin) d.sprite = t.engineSkin;
      else if (typeof d.sprite === 'string' && skins.includes(d.sprite)) delete d.sprite;
      if (
        original &&
        TD.own(original.structures, id) &&
        !TD.own(original.structures[id], 'projectileSpeed') &&
        q.projectileSpeed === 0
      )
        delete d.projectileSpeed;
      entries.push([id, d]);
    }
    level.structures = Object.fromEntries(entries);
    return { level: validate(level), skips: [...skips] };
  }
  function recover(raw, p) {
    for (const [i, t] of p.towers.entries()) {
      const from = raw.towers[i];
      if (safeId(from.engineId)) t.engineId = from.engineId;
      if (skins.includes(from.engineSkin)) t.engineSkin = from.engineSkin;
    }
    for (const [i, m] of p.maps.entries())
      if (raw.maps[i].engineLevel) m.engineLevel = copy(validate(raw.maps[i].engineLevel));
    return p;
  }
  return { imports, exports, validate, recover, skins, toAxial, toOffset, routeStatus };
})();
if (typeof module !== 'undefined') module.exports = EngineLevel;
