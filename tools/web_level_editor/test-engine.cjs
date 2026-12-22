'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
global.TD = require('./model.js');
const E = require('./engine-level.js');
const directory = process.argv[2] || path.join(__dirname, '../../levels');
let n = 0;
for (const name of fs.readdirSync(directory).filter((name) => /^level.*\.json$/.test(name))) {
  const raw = JSON.parse(fs.readFileSync(path.join(directory, name), 'utf8'));
  const p = E.imports(raw);
  const decoded = JSON.parse(JSON.stringify(TD.exportProject(p)));
  const restored = E.recover(decoded, TD.parse(decoded));
  assert.deepEqual(E.exports(restored, restored.maps[0]), { level: raw, skips: [] }, name);
  const m = p.maps[0];
  const b = TD.readCell(m, ...E.toOffset(raw.map.road[0]));
  assert.equal(b.marker, 'spawn');
  p.towers[0].properties.damage += 2;
  const exported = E.exports(p, m).level;
  assert.equal(
    Object.values(exported.structures)[0].damage,
    Object.values(raw.structures)[0].damage + 2,
  );
  assert.deepEqual(exported.economy, raw.economy);
  assert.deepEqual(exported.enemies, raw.enemies);
  assert.deepEqual(exported.waves, raw.waves);
  if (process.env.TD_TEST_EXPORT)
    fs.writeFileSync(path.join(process.env.TD_TEST_EXPORT, name), JSON.stringify(exported));
  n++;
}
assert.ok(n > 0, 'Expected at least one level fixture');
const p = TD.sample();
const { level, skips } = E.exports(p, p.maps[0]);
assert.deepEqual(
  Object.values(level.structures).map((d) => d.kind ?? 'tower'),
  ['tower', 'barricade', 'spawner'],
);
assert.equal(level.placed.length, 3);
assert.ok(skips.some((s) => s.startsWith('площадки')));
const b = TD.empty('Blank');
assert.throws(() => E.exports(b, TD.newMap('missing road', 8, 8)));
console.log(
  n +
    ' levels round-tripped; edits, coordinate conversion, all structure kinds and warnings verified',
);

const grid = TD.newMap('Путь', 8, 6);
assert.equal(E.routeStatus(grid).state, 'pending');
TD.setCell(grid, 1, 1, { terrain: 'road', marker: 'spawn' });
TD.setCell(grid, 3, 1, { terrain: 'road', marker: 'base' });
assert.equal(E.routeStatus(grid).state, 'bad');
assert.throws(() => E.exports(p, grid), /Нет пути/);
TD.setCell(grid, 2, 1, { terrain: 'road' });
assert.deepEqual(E.routeStatus(grid).path, [
  [1, 1],
  [2, 1],
  [3, 1],
]);
TD.setCell(grid, 7, 5, { terrain: 'road' });
assert.deepEqual(E.routeStatus(grid).isolated, [[7, 5]]);
assert.equal(E.routeStatus(grid).state, 'warn');
assert.throws(() => E.exports(p, grid), /отдельно/);
TD.setCell(grid, 7, 5, { terrain: 'grass' });
TD.setCell(grid, 2, 1, { terrain: 'blocked' });
TD.setCell(grid, 2, 0, { terrain: 'road' });
TD.setCell(grid, 3, 0, { terrain: 'road' });
assert.deepEqual(E.routeStatus(grid).path, [
  [1, 1],
  [2, 0],
  [3, 0],
  [3, 1],
]);
TD.setCell(grid, 2, 0, { terrain: 'road', marker: 'spawn' });
assert.match(E.routeStatus(grid).message, /Оставь ровно один/);
console.log(
  'Route checks passed: missing endpoints, break, shortest path, isolated road, detour and duplicate start',
);

const fixture = JSON.parse(fs.readFileSync(path.join(directory, 'level.json'), 'utf8'));
const tower = Object.values(fixture.structures)[0];
tower.cost = 0;
assert.throws(() => E.validate(fixture), /башни/);
tower.cost = 123456;
tower.sprite = 'cannon';
delete tower.projectileSpeed;
delete fixture.waves[0].delay;
const saved = TD.exportProject(E.imports(fixture));
const restored = E.recover(saved, TD.parse(saved));
assert.deepEqual(E.exports(restored, restored.maps[0]).level, fixture);
fixture.economy.startCoins = 1000000001;
assert.throws(() => E.validate(fixture), /экономике/);
fixture.economy.startCoins = 100;
fixture.waves[0].enemy = [fixture.waves[0].enemy];
assert.throws(() => E.validate(fixture), /волны/);
console.log(
  'Cost, optional fields, saved project, sprite, integer limits and enemy references verified',
);

const png = 'data:image/png;base64,iVBORw0KGgo=';
const full = E.imports(level);
full.sprites.grass = png;
full.towers[0].sprite = png;
full.towers[0].properties.splash = true;
full.maps[0].rules = {
  economy: { startCoins: 500, goalHealth: 3 },
  enemies: { boss: { health: 900, speed: 0.5, reward: 100, damage: 25, image: png } },
  waves: [{ enemy: 'boss', count: 2, interval: 3, delay: 1 }],
};
const first = E.exports(full, full.maps[0]).level;
assert.equal(first.economy.startCoins, 500);
assert.equal(first.enemies.boss.damage, 25);
assert.equal(first.sprites.grass, png);
assert.equal(Object.values(first.structures)[0].images.body, png);
assert.equal(Object.values(first.structures)[0].splashRadius, 1);
const reloaded = JSON.parse(JSON.stringify(TD.exportProject(full)));
const back = E.recover(reloaded, TD.parse(reloaded));
assert.deepEqual(E.exports(back, back.maps[0]).level, first);
const again = E.imports(first);
assert.deepEqual(E.exports(again, again.maps[0]).level, first);
assert.throws(
  () => E.validateRules({ ...first, waves: [{ enemy: 'nobody', count: 1, interval: 1 }] }),
  /волны/,
);
console.log(
  'Enemies, waves, economy, images, splash and placed structures survive export and import',
);
if (process.env.TD_TEST_EXPORT)
  fs.writeFileSync(path.join(process.env.TD_TEST_EXPORT, 'sample.json'), JSON.stringify(level));
