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
  const kindOf = (d) => d.kind ?? 'tower';
  const kinds = { shooter: 'tower', barricade: 'barricade', spawner: 'spawner' };
  const pictures = {
    shooter: { projectile: 'projectileSprite', impact: 'impactSprite' },
    barricade: { unit: 'unitSprite' },
    spawner: { unit: 'unitSprite' },
  };
  const usable = (s) => /^data:image\/(png|jpeg|webp);base64,/.test(TD.sprite(s));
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
    validateRules(x);
    if (!isObject(x.structures) || !Object.keys(x.structures).length)
      err('Добавь хотя бы одну башню.');
    if (Object.keys(x.structures).length > 120) err('Слишком много типов башен.');
    for (const [k, d] of Object.entries(x.structures)) validateStructure(k, d);
    if (
      TD.own(x, 'placed') &&
      (!Array.isArray(x.placed) ||
        x.placed.some(
          (c) =>
            !isObject(c) ||
            !TD.own(x.structures, c.id) ||
            !Number.isInteger(c.q) ||
            !Number.isInteger(c.r) ||
            !TD.inMap({ width: w, height: h }, ...toOffset([c.q, c.r])),
        ))
    )
      err('Проверь расставленные на карте башни.');
    return x;
  }
  function validateStructure(k, d) {
    const bad = () =>
      err(
        'Проверь параметры башни ' +
          k +
          ': ID, цену, здоровье, урон, интервалы и скорость снаряда.',
      );
    if (!safeId(k) || !isObject(d) || !integer(d.cost, 1)) bad();
    const kind = kindOf(d);
    if (kind === 'barricade') {
      if (
        !real(d.hp, 0, true) ||
        (TD.own(d, 'unitHp') &&
          !positiveFields(d, [
            ['unitHp', 0, 'strict'],
            ['unitDamage', 0, 'strict'],
          ]))
      )
        bad();
    } else if (kind === 'spawner') {
      if (
        !positiveFields(d, [
          ['hp', 0, 'strict'],
          ['unitHp', 0, 'strict'],
          ['unitDamage', 0, 'strict'],
          ['unitCount', 1, 'int'],
          ['spawnInterval', 0.05],
        ])
      )
        bad();
    } else if (
      kind !== 'tower' ||
      !positiveFields(d, [
        ['range', 0, 'strict'],
        ['damage', 0, 'strict'],
        ['interval', 0.05],
      ]) ||
      (TD.own(d, 'projectileSpeed') && !real(d.projectileSpeed, 0)) ||
      (TD.own(d, 'splashRadius') && !real(d.splashRadius, 0, true))
    )
      bad();
  }
  function validateRules(x) {
    if (
      !positiveFields(x.economy, [
        ['startCoins', 0, 'int'],
        ['goalHealth', 1, 'int'],
      ])
    )
      err('В экономике нужны целые монеты (от 0) и жизни базы (от 1).');
    if (!isObject(x.enemies) || !Object.keys(x.enemies).length)
      err('Уровню нужен хотя бы один тип врага.');
    for (const [k, d] of Object.entries(x.enemies)) {
      if (
        !safeId(k) ||
        !positiveFields(d, [
          ['health', 0, 'strict'],
          ['speed', 0, 'strict'],
          ['reward', 0, 'int'],
        ]) ||
        (TD.own(d, 'damage') && !real(d.damage, 0, true))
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
  function rules(m) {
    const x = m.rules ?? m.engineLevel ?? defaults();
    return copy({ economy: x.economy, enemies: x.enemies, waves: x.waves });
  }
  function towerFrom(id, d) {
    const type = Object.keys(kinds).find((k) => kinds[k] === kindOf(d)),
      base = TD.tower(type),
      images = d.images ?? {};
    const q = { ...base.properties, cost: d.cost };
    if (type === 'shooter')
      Object.assign(q, {
        damage: d.damage,
        range: d.range,
        interval: d.interval,
        projectileSpeed: d.projectileSpeed ?? 0,
        splash: TD.own(d, 'splashRadius'),
        radius: d.splashRadius ?? q.radius,
      });
    else if (type === 'barricade')
      Object.assign(q, {
        hp: d.hp,
        hasUnit: TD.own(d, 'unitHp'),
        unitHp: d.unitHp ?? q.unitHp,
        unitDamage: d.unitDamage ?? q.unitDamage,
      });
    else
      Object.assign(q, {
        hp: d.hp,
        unitHp: d.unitHp,
        unitDamage: d.unitDamage,
        unitCount: d.unitCount,
        spawnInterval: d.spawnInterval,
      });
    for (const [from, to] of Object.entries(pictures[type])) q[to] = TD.sprite(images[from]);
    return {
      ...base,
      name: id,
      engineId: id,
      engineSkin: typeof d.sprite === 'string' && skins.includes(d.sprite) ? d.sprite : '',
      sprite: TD.sprite(images.body),
      properties: q,
    };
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
    p.towers = Object.entries(x.structures).map(([id, d]) => towerFrom(id, d));
    for (const item of x.placed ?? []) {
      const [col, row] = toOffset([item.q, item.r]),
        t = p.towers.find((t) => t.engineId === item.id),
        cell = { ...TD.readCell(m, col, row), towerId: t.id };
      if (t.type === 'shooter') cell.terrain = 'pad';
      TD.setCell(m, col, row, cell);
    }
    for (const k of ['grass', 'road']) {
      const v = TD.sprite(x.sprites?.[k]);
      if (v) p.sprites[k] = v;
    }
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
    for (const c of Object.values(m.cells))
      if (c.terrain === 'blocked' || (c.terrain === 'pad' && !c.towerId))
        skips.add('площадки и препятствия (в игре строить можно на любой клетке вне дороги)');
    if (p.sprites.pad || p.sprites.blocked) skips.add('картинки площадок и препятствий');
    const coords = route.cells,
      a = TD.key(...route.first),
      b = TD.key(...route.last),
      set = new Set(coords.map((c) => TD.key(...c)));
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
    Object.assign(level, rules(m));
    const picture = (into, key, value) => {
      if (!value) return;
      if (usable(value)) into[key] = value;
      else skips.add('картинки GIF (загрузи их заново)');
    };
    const entries = [],
      used = new Set(),
      ids = new Map();
    for (const t of p.towers) {
      const q = t.properties,
        kind = kinds[t.type];
      if (q.effect || q.features) skips.add('тексты «эффект» и «особенности»');
      const id = t.engineId || kind + '_' + t.id.replace(/[^a-z0-9]/gi, '_').toLowerCase();
      if (!safeId(id) || used.has(id)) err('У башен должны быть разные игровые ID: ' + id);
      used.add(id);
      ids.set(t.id, id);
      const old =
        TD.own(level.structures, id) && kindOf(level.structures[id]) === kind
          ? level.structures[id]
          : {};
      const d = { ...old, cost: q.cost };
      delete d.images;
      if (t.type === 'shooter') {
        Object.assign(d, {
          range: q.range,
          damage: q.damage,
          interval: q.interval,
          projectileSpeed: q.projectileSpeed,
        });
        if (q.splash) d.splashRadius = q.radius;
        else delete d.splashRadius;
        if (t.engineSkin) d.sprite = t.engineSkin;
        else if (typeof d.sprite === 'string' && skins.includes(d.sprite)) delete d.sprite;
        if (
          original &&
          TD.own(original.structures, id) &&
          !TD.own(original.structures[id], 'projectileSpeed') &&
          q.projectileSpeed === 0
        )
          delete d.projectileSpeed;
      } else {
        Object.assign(d, { kind, hp: q.hp });
        if (t.type === 'spawner')
          Object.assign(d, {
            unitHp: q.unitHp,
            unitDamage: q.unitDamage,
            unitCount: q.unitCount,
            spawnInterval: q.spawnInterval,
          });
        else if (q.hasUnit) Object.assign(d, { unitHp: q.unitHp, unitDamage: q.unitDamage });
        else {
          delete d.unitHp;
          delete d.unitDamage;
        }
      }
      const images = {};
      picture(images, 'body', t.sprite);
      for (const [to, from] of Object.entries(pictures[t.type])) picture(images, to, q[from]);
      if (Object.keys(images).length) d.images = images;
      entries.push([id, d]);
    }
    level.structures = Object.fromEntries(entries);
    const inner = route.path.slice(1, -1),
      onInner = (x, y) => inner.some((c) => c[0] === x && c[1] === y);
    const placed = [];
    for (const [k, c] of Object.entries(m.cells)) {
      if (!c.towerId) continue;
      const [x, y] = k.split(',').map(Number),
        t = p.towers.find((t) => t.id === c.towerId);
      const beside = c.terrain !== 'road' && TD.neighbors(m, x, y).some((n) => onInner(...n));
      if (
        (t.type === 'barricade' && !onInner(x, y)) ||
        (t.type === 'spawner' && !onInner(x, y) && !beside)
      )
        err(
          'Клетка ' +
            x +
            ':' +
            y +
            '. ' +
            t.name +
            ' должна стоять на пути врагов (не на входе и не на базе).',
        );
      const [q, r] = toAxial([x, y]);
      placed.push({ id: ids.get(t.id), q, r });
    }
    if (placed.length) level.placed = placed;
    else delete level.placed;
    const terrain = {};
    for (const k of ['grass', 'road']) picture(terrain, k, p.sprites[k]);
    if (Object.keys(terrain).length) level.sprites = terrain;
    else delete level.sprites;
    return { level: validate(level), skips: [...skips] };
  }
  function recover(raw, p) {
    for (const [i, t] of p.towers.entries()) {
      const from = raw.towers[i];
      if (safeId(from.engineId)) t.engineId = from.engineId;
      if (skins.includes(from.engineSkin)) t.engineSkin = from.engineSkin;
    }
    for (const [i, m] of p.maps.entries()) {
      if (raw.maps[i].engineLevel) m.engineLevel = copy(validate(raw.maps[i].engineLevel));
      if (raw.maps[i].rules) m.rules = copy(validateRules(raw.maps[i].rules));
    }
    return p;
  }
  return {
    imports,
    exports,
    validate,
    validateRules,
    rules,
    recover,
    skins,
    toAxial,
    toOffset,
    routeStatus,
  };
})();
if (typeof module !== 'undefined') module.exports = EngineLevel;
