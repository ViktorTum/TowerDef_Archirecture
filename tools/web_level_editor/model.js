'use strict';
const TD = (() => {
  const version = 1,
    format = 'tower-defence-workbench',
    max = 40;
  const terrains = {
    grass: { name: 'Земля', fill: '#e5e9dd' },
    road: { name: 'Дорога', fill: '#c8c0ad' },
    pad: { name: 'Место башни', fill: '#c8d6cb' },
    blocked: { name: 'Препятствие', fill: '#aeb6a9' },
  };
  const types = { shooter: 'Стрелковая', barricade: 'Баррикада', spawner: 'Постановщик юнитов' };
  const id = () => Date.now().toString(36) + '-' + Math.random().toString(36).slice(2, 10);
  const key = (x, y) => x + ',' + y;
  const own = (o, k) => Object.prototype.hasOwnProperty.call(o, k);
  const obj = (o) => o && typeof o === 'object' && !Array.isArray(o);
  const isId = (s) => typeof s === 'string' && /^[a-zA-Z0-9][a-zA-Z0-9_-]{0,80}$/.test(s);
  const str = (s, n) => (typeof s === 'string' ? s.slice(0, n) : '');
  const sprite = (s) =>
    typeof s === 'string' &&
    s.length < 520000 &&
    /^data:image\/(png|jpeg|webp|gif);base64,[a-z0-9+/=]+$/i.test(s)
      ? s
      : '';
  function empty(name) {
    return { format, version, id: id(), name, maps: [], towers: [], sprites: {}, lastMapId: null };
  }
  function newMap(name, w, h) {
    return { id: id(), name, width: w, height: h, cells: {} };
  }
  function tower(type) {
    return {
      id: id(),
      name: '',
      type,
      sprite: '',
      properties:
        type === 'shooter'
          ? {
              cost: 50,
              range: 2.2,
              interval: 0.5,
              damage: 18,
              splash: false,
              radius: 1,
              projectileSpeed: 8,
              effect: '',
              features: '',
              projectileSprite: '',
              impactSprite: '',
            }
          : type === 'barricade'
            ? {
                cost: 30,
                hp: 150,
                features: '',
                hasUnit: false,
                unitName: '',
                unitHp: 35,
                unitDamage: 5,
                unitSprite: '',
              }
            : {
                cost: 80,
                hp: 125,
                unitName: 'Страж',
                unitHp: 35,
                unitDamage: 5,
                spawnInterval: 5,
                unitCount: 1,
                unitSprite: '',
                features: '',
              },
    };
  }
  function sample() {
    const p = empty('Северный перевал');
    p.id = 'demo';
    p.towers = [
      ['shooter', 'Дозорная башня'],
      ['barricade', 'Деревянная баррикада'],
      ['spawner', 'Караульная хижина'],
    ].map(([t, n]) => ({ ...tower(t), id: 'demo-' + t, name: n }));
    const m = newMap('Северный перевал', 15, 10);
    m.id = 'north-pass';
    const route = [
      [0, 5],
      [1, 5],
      [2, 5],
      [3, 5],
      [3, 4],
      [4, 4],
      [5, 4],
      [6, 4],
      [7, 4],
      [8, 4],
      [8, 5],
      [9, 5],
      [10, 5],
      [11, 5],
      [11, 6],
      [12, 6],
      [13, 6],
      [14, 6],
    ];
    route.forEach(([x, y]) => {
      m.cells[key(x, y)] = { terrain: 'road' };
    });
    m.cells[key(0, 5)].marker = 'spawn';
    m.cells[key(14, 6)].marker = 'base';
    for (const [x, y] of [
      [2, 4],
      [4, 3],
      [6, 5],
      [8, 3],
      [10, 6],
      [12, 5],
    ])
      m.cells[key(x, y)] = { terrain: 'pad' };
    for (const [x, y] of [
      [1, 1],
      [2, 1],
      [3, 1],
      [1, 2],
      [13, 2],
      [12, 2],
      [12, 3],
      [2, 8],
      [3, 8],
      [3, 9],
      [7, 9],
      [13, 8],
    ])
      m.cells[key(x, y)] = { terrain: 'blocked' };
    [
      [2, 4, 0],
      [7, 4, 1],
      [12, 5, 2],
    ].forEach(([x, y, i]) => {
      m.cells[key(x, y)].towerId = p.towers[i].id;
    });
    p.maps = [m, newMap('Лесная тропа', 10, 7)];
    p.lastMapId = m.id;
    return p;
  }
  function inMap(m, x, y) {
    return (
      Number.isInteger(x) && Number.isInteger(y) && x >= 0 && y >= 0 && x < m.width && y < m.height
    );
  }
  function readCell(m, x, y) {
    return m.cells[key(x, y)] || { terrain: 'grass' };
  }
  function setCell(m, x, y, c) {
    const k = key(x, y);
    if (c.terrain === 'grass' && !c.towerId && !c.marker) delete m.cells[k];
    else m.cells[k] = c;
  }
  function neighbors(m, x, y) {
    const d = y % 2 ? 1 : -1;
    return [
      [x - 1, y],
      [x + 1, y],
      [x, y - 1],
      [x + d, y - 1],
      [x, y + 1],
      [x + d, y + 1],
    ].filter(([a, b]) => inMap(m, a, b));
  }
  function placement(m, x, y, t) {
    if (!t || !inMap(m, x, y)) return { ok: false, reason: 'Выбери башню и клетку.' };
    const cell = readCell(m, x, y),
      g = cell.terrain;
    if (cell.marker) return { ok: false, reason: 'Точку входа или базы нельзя занимать.' };
    if (t.type === 'shooter') {
      return g === 'pad'
        ? { ok: true, destructible: false }
        : { ok: false, reason: 'Стрелковая башня ставится только на место башни.' };
    }
    if (t.type === 'barricade') {
      return g === 'road'
        ? { ok: true, destructible: true }
        : { ok: false, reason: 'Баррикада ставится только на дорогу.' };
    }
    if (g === 'road') return { ok: true, destructible: true, spawnAt: [x, y] };
    if (g !== 'blocked') {
      const at = neighbors(m, x, y).find(([a, b]) => readCell(m, a, b).terrain === 'road');
      if (at) return { ok: true, destructible: false, spawnAt: at };
    }
    return { ok: false, reason: 'Постановщик ставится на дорогу либо рядом с ней.' };
  }
  function validatePlacements(p, m, points = null) {
    const ts = new Map(p.towers.map((t) => [t.id, t]));
    const keys = points ? points.map(([x, y]) => key(x, y)) : Object.keys(m.cells);
    for (const k of keys) {
      const c = m.cells[k];
      if (!c?.towerId) continue;
      const [x, y] = k.split(',').map(Number),
        t = ts.get(c.towerId);
      if (!t) return 'На карте есть ссылка на отсутствующую башню.';
      const v = placement(m, x, y, t);
      if (!v.ok) return 'Клетка ' + x + ':' + y + '. ' + v.reason;
    }
    return '';
  }
  function resize(p, m, w, h) {
    const cropped = Object.keys(m.cells).filter((k) => {
      const [x, y] = k.split(',').map(Number);
      return x >= w || y >= h;
    });
    const result = {
      ...m,
      width: w,
      height: h,
      cells: Object.fromEntries(Object.entries(m.cells).filter(([k]) => !cropped.includes(k))),
    };
    return { map: result, cropped: cropped.length, error: validatePlacements(p, result) };
  }
  function cleanProps(type, input) {
    const defaults = tower(type).properties,
      out = { ...defaults };
    for (const [k, v] of Object.entries(defaults)) {
      if (k.endsWith('Sprite')) out[k] = sprite(input?.[k]);
      else if (typeof v === 'number')
        out[k] = Number.isFinite(input?.[k]) && input[k] >= 0 ? input[k] : v;
      else if (typeof v === 'boolean') out[k] = input?.[k] === true;
      else out[k] = str(input?.[k], 500);
    }
    return out;
  }
  function parse(raw) {
    if (
      !obj(raw) ||
      raw.format !== format ||
      raw.version !== version ||
      !str(raw.name, 100).trim() ||
      !Array.isArray(raw.maps) ||
      !Array.isArray(raw.towers)
    )
      throw Error('Это не проект этого редактора (формат Tower Defence v1).');
    if (raw.maps.length > 60 || raw.towers.length > 120)
      throw Error('Слишком много карт или башен.');
    const p = empty(str(raw.name, 100).trim());
    if (isId(raw.id)) p.id = raw.id;
    for (const k of Object.keys(terrains)) {
      const v = sprite(raw.sprites?.[k]);
      if (v) p.sprites[k] = v;
    }
    const ts = new Set(),
      ms = new Set();
    for (const t of raw.towers) {
      if (!obj(t) || !isId(t.id) || !own(types, t.type) || ts.has(t.id) || !str(t.name, 100).trim())
        throw Error('Некорректное описание башни.');
      ts.add(t.id);
      p.towers.push({
        id: t.id,
        type: t.type,
        name: str(t.name, 100).trim(),
        sprite: sprite(t.sprite),
        properties: cleanProps(t.type, t.properties),
      });
    }
    for (const m of raw.maps) {
      if (
        !obj(m) ||
        !isId(m.id) ||
        ms.has(m.id) ||
        !str(m.name, 100).trim() ||
        !Number.isInteger(m.width) ||
        !Number.isInteger(m.height) ||
        Math.min(m.width, m.height) < 1 ||
        Math.max(m.width, m.height) > max ||
        !obj(m.cells)
      )
        throw Error('Некорректное описание гекс-карты.');
      const v = { ...newMap(str(m.name, 100).trim(), m.width, m.height), id: m.id };
      ms.add(m.id);
      for (const [k, c] of Object.entries(m.cells)) {
        if (!/^\d{1,2},\d{1,2}$/.test(k) || !obj(c) || !own(terrains, c.terrain))
          throw Error('Некорректная клетка карты.');
        const [x, y] = k.split(',').map(Number);
        if (
          !inMap(v, x, y) ||
          k !== key(x, y) ||
          (c.towerId && !ts.has(c.towerId)) ||
          (c.marker && (!['spawn', 'base'].includes(c.marker) || c.terrain !== 'road'))
        )
          throw Error('Некорректная позиция клетки, точки или башни.');
        setCell(v, x, y, {
          terrain: c.terrain,
          ...(c.towerId ? { towerId: c.towerId } : {}),
          ...(c.marker ? { marker: c.marker } : {}),
        });
      }
      const error = validatePlacements(p, v);
      if (error) throw Error(v.name + ': ' + error);
      p.maps.push(v);
    }
    p.lastMapId = ms.has(raw.lastMapId) ? raw.lastMapId : null;
    return p;
  }
  function exportProject(p) {
    const copy = JSON.parse(JSON.stringify(p)),
      ts = new Map(copy.towers.map((t) => [t.id, t]));
    for (const m of copy.maps)
      for (const [k, c] of Object.entries(m.cells))
        if (c.towerId) {
          const [x, y] = k.split(',').map(Number),
            v = placement(m, x, y, ts.get(c.towerId));
          c.destructible = v.destructible;
          if (v.spawnAt) c.spawnAt = v.spawnAt;
        }
    return copy;
  }
  return {
    id,
    key,
    own,
    format,
    version,
    max,
    types,
    terrains,
    sprite,
    empty,
    newMap,
    tower,
    sample,
    inMap,
    readCell,
    setCell,
    neighbors,
    placement,
    validatePlacements,
    resize,
    parse,
    exportProject,
  };
})();
if (typeof module !== 'undefined') module.exports = TD;
