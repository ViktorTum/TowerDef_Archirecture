'use strict';
const $ = (q) => document.querySelector(q),
  E = (s) =>
    String(s ?? '').replace(
      /[&<>"']/g,
      (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c],
    );
const app = $('#app'),
  dlg = $('#dialog'),
  fileInput = $('#import'),
  storeKey = 'tower-defence-workbench-v1';
const tools = {
  inspect: 'Выбрать',
  grass: 'Земля',
  road: 'Дорога',
  pad: 'Место башни',
  blocked: 'Препятствие',
  spawn: 'Вход',
  base: 'База',
  place: 'Поставить',
  erase: 'Ластик',
};
const hints = {
  shooter: 'Только на место башни. В игре покупается на любой клетке вне дороги.',
  barricade: 'Только на дорогу; враги останавливаются и ломают её.',
  spawner: 'На дороге разрушаемый. Рядом с дорогой выпускает юнитов на соседнюю клетку дороги.',
};
let db = { projects: [], last: null },
  storageError = '',
  p = null,
  m = null,
  screen = 'home',
  tool = 'inspect',
  active = null,
  focus = null,
  past = [],
  future = [],
  stroke = null,
  timer = 0,
  zoom = 1;
try {
  const saved = JSON.parse(localStorage.getItem(storeKey) || 'null');
  if (saved?.projects instanceof Array)
    db = {
      projects: saved.projects.map((x) => EngineLevel.recover(x, TD.parse(x))),
      last: saved.last,
    };
} catch {
  storageError = 'Не удалось открыть локальные данные. Импортируй копию JSON.';
}
function setStatus() {
  const x = $('#save-status');
  if (x) {
    x.textContent = storageError || 'Сохраняется в браузере';
    x.classList.toggle('error', !!storageError);
  }
}
function save() {
  try {
    localStorage.setItem(storeKey, JSON.stringify(db));
    storageError = '';
  } catch {
    storageError = 'Не сохранилось в браузере. Скачай JSON.';
  }
  setStatus();
  return !storageError;
}
function toast(msg, err = false) {
  const t = $('#toast');
  t.hidden = false;
  t.textContent = msg;
  t.classList.toggle('error', err);
  clearTimeout(timer);
  timer = setTimeout(() => {
    t.hidden = true;
  }, 4200);
}
function remember() {
  db.last = p.id;
  save();
}
function openProject(proj) {
  p = proj;
  m = null;
  screen = 'maps';
  active = null;
  focus = null;
  past = [];
  future = [];
  remember();
  render();
}
function openMap(map) {
  m = map;
  screen = 'editor';
  p.lastMapId = m.id;
  remember();
  active = null;
  tool = 'inspect';
  focus = null;
  past = [];
  future = [];
  zoom = 1;
  window.scrollTo(0, 0);
  render();
}
function goHome() {
  screen = 'home';
  p = null;
  m = null;
  render();
}
function goMaps() {
  screen = 'maps';
  m = null;
  render();
}
function brand() {
  return '<span class="brand"><svg viewBox="0 0 32 32" fill="none" aria-hidden="true"><path d="M16 3 27 9.5V22L16 29 5 22V9.5Z" stroke="currentColor" stroke-width="2"/><path d="M11 21h10l-2-3v-6h2V9h-3v2h-4V9h-3v3h2v6Z" fill="currentColor"/></svg>Tower Defence</span>';
}
function header() {
  return (
    '<header class="bar"><div class="row">' +
    (p
      ? '<button class="flat" data-action="home" aria-label="Главный экран">Главная</button>'
      : '') +
    brand() +
    (p ? '<span class="crumb muted" title="' + E(p.name) + '">' + E(p.name) + '</span>' : '') +
    '</div><div class="row">' +
    (p
      ? '<span class="save-state" id="save-status"></span><button data-action="export">Скачать JSON проекта</button>'
      : '<small>Редактор проектов</small>') +
    '</div></header>'
  );
}
function heroGraphic() {
  let s = '';
  for (let j = 0; j < 4; j++)
    for (let i = 0; i < 8; i++) {
      const x = 29 + i * 47 + (j % 2) * 23.5,
        y = 27 + j * 40.7;
      const q = hexPoints(x, y, 26);
      s +=
        '<polygon points="' +
        q +
        '" fill="' +
        (j === 2 && i > 0 && i < 6 ? '#ccd5c8' : 'none') +
        '" stroke="currentColor"/>';
    }
  return (
    '<svg aria-hidden="true" viewBox="0 0 420 180">' +
    s +
    '<path d="M76 108H264l24-41h46" fill="none" stroke="#69816f" stroke-width="3"/><circle cx="76" cy="108" r="5" fill="#69816f"/><circle cx="334" cy="67" r="5" fill="#69816f"/></svg>'
  );
}
function render() {
  let html = header();
  if (screen === 'home') {
    const recent = db.projects.find((x) => x.id === db.last);
    html +=
      '<main class="home"><div class="hero"><div><h1>Редактор<br>Tower Defence</h1><p class="muted">Проекты, гекс-карты и башни. Изменения хранятся в этом браузере, проект можно скачать в JSON.</p></div><div class="hero-graphic">' +
      heroGraphic() +
      '</div></div><div class="choices">' +
      [
        ['new-project', '＋', 'Создать проект', 'Начать с пустого проекта.'],
        ['continue', '◷', 'Продолжить', recent ? recent.name : 'Открыть демо «Северный перевал».'],
        ['pick', '▤', 'Выбрать существующий', 'Открыть проект или игровой уровень JSON.'],
      ]
        .map(
          ([a, i, t, s]) =>
            '<button class="choice" data-action="' +
            a +
            '"><span class="ico" aria-hidden="true">' +
            i +
            '</span><strong>' +
            t +
            '</strong><small>' +
            E(s) +
            '</small></button>',
        )
        .join('') +
      '</div></main>';
  } else if (screen === 'maps') {
    html +=
      '<main class="content"><div class="row spread page-head"><div><h1>Карты</h1><p class="muted">' +
      (p.maps.length ? 'Выбери карту, чтобы открыть редактор.' : 'В проекте пока нет карт.') +
      '</p></div><button class="primary" data-action="new-map">＋ Добавить карту</button></div><div class="list">' +
      (p.maps
        .map(
          (x) =>
            '<div class="listrow"><button class="map-link" data-action="open-map" data-id="' +
            E(x.id) +
            '"><strong>' +
            E(x.name) +
            '</strong><small>' +
            x.width +
            ' × ' +
            x.height +
            ' гексов</small></button><button data-action="rename-map" data-id="' +
            E(x.id) +
            '">Название</button></div>',
        )
        .join('') || '<p class="empty">Новая карта появится здесь после создания.</p>') +
      '</div></main>';
  } else {
    html +=
      '<main class="editor"><section class="work" aria-label="Карта"><div class="top-tools"><button data-action="maps">К списку карт</button><button data-action="resize">Изменить размер</button><button data-action="rules">Враги и волны</button><button data-action="sprites">Спрайты карты</button><button data-action="export-level">Экспорт для игры</button><button data-action="zoom-out" aria-label="Уменьшить масштаб">−</button><button data-action="zoom-in" aria-label="Увеличить масштаб">＋</button><span class="map-title">' +
      E(m.name) +
      '</span></div><div class="map-holder" id="map-holder"><div id="grid-wrap"></div></div><div class="bottom-tools" id="tools"></div><div class="tile-detail map-info"><span id="tile-detail"></span><span class="route-status" id="route-status" role="status"></span></div></section><aside class="inspector" id="inspector"></aside></main>';
  }
  app.innerHTML = html;
  setStatus();
  if (screen === 'editor') {
    renderGrid();
    renderTools();
    renderInspector();
    detail();
  }
}
function hexPoints(x, y, r) {
  return Array.from({ length: 6 }, (_, i) => {
    const a = ((60 * i - 30) * Math.PI) / 180;
    return (x + r * Math.cos(a)).toFixed(2) + ',' + (y + r * Math.sin(a)).toFixed(2);
  }).join(' ');
}
const R = 22,
  D = Math.sqrt(3) * R;
function xy(x, y) {
  return [24 + (x + (y % 2) / 2) * D, 25 + y * 1.5 * R];
}
function renderGrid() {
  const wrap = $('#grid-wrap');
  if (!wrap || !m) return;
  const w = Math.ceil(50 + (m.width - 0.5) * D),
    h = Math.ceil(52 + (m.height - 1) * 1.5 * R);
  let s =
    '<svg class="grid' +
    (tool === 'inspect' ? '' : ' painting') +
    '" id="grid" viewBox="0 0 ' +
    w +
    ' ' +
    h +
    '" width="' +
    Math.round(w * zoom) +
    '" height="' +
    Math.round(h * zoom) +
    '" aria-label="Гексагональная карта">';
  for (let y = 0; y < m.height; y++)
    for (let x = 0; x < m.width; x++)
      s +=
        '<g class="hex' +
        (focus?.[0] === x && focus?.[1] === y ? ' current' : '') +
        '" id="g-' +
        x +
        '-' +
        y +
        '" data-x="' +
        x +
        '" data-y="' +
        y +
        '" role="button" tabindex="' +
        ((focus?.[0] === x && focus?.[1] === y) || (!focus && x === 0 && y === 0) ? '0' : '-1') +
        '" aria-label="Клетка ' +
        x +
        ':' +
        y +
        '">' +
        cellSvg(x, y) +
        '</g>';
  wrap.innerHTML = s + '<g id="route-layer" aria-hidden="true"></g></svg>';
  renderRoute();
}
function renderRoute() {
  const badge = $('#route-status'),
    layer = $('#route-layer');
  if (!badge || !layer) return;
  const r = EngineLevel.routeStatus(m);
  if (badge.textContent !== r.message) badge.textContent = r.message;
  badge.dataset.state = r.state;
  const dots = r.isolated
    .map((c) => {
      const [x, y] = xy(...c);
      return '<circle class="isolated-road" cx="' + (x + 10) + '" cy="' + (y - 10) + '" r="3"/>';
    })
    .join('');
  if (!r.path.length) {
    layer.innerHTML = dots;
    return;
  }
  const points = r.path.map((c) => xy(...c));
  for (const [from, to] of [
    [0, 1],
    [points.length - 1, points.length - 2],
  ]) {
    const f = points[from],
      t = points[to],
      z = 10 / Math.hypot(t[0] - f[0], t[1] - f[1]);
    points[from] = [f[0] + (t[0] - f[0]) * z, f[1] + (t[1] - f[1]) * z];
  }
  layer.innerHTML =
    '<polyline class="road-route" points="' +
    points.map((q) => q.map((v) => v.toFixed(2)).join(',')).join(' ') +
    '"/>' +
    dots;
}
function cellSvg(x, y) {
  const c = TD.readCell(m, x, y),
    [a, b] = xy(x, y),
    spec = TD.terrains[c.terrain],
    sprite = TD.sprite(p.sprites[c.terrain]);
  const tw = p.towers.find((t) => t.id === c.towerId),
    tSprite = TD.sprite(tw?.sprite);
  let s =
    '<title>' +
    E(
      [
        x + ':' + y,
        spec.name,
        tw?.name,
        c.marker === 'spawn' ? 'Вход' : c.marker === 'base' ? 'База' : '',
      ]
        .filter(Boolean)
        .join(' · '),
    ) +
    '</title>';
  s +=
    '<polygon points="' +
    hexPoints(a, b, R - 0.5) +
    '" style="fill:var(--tile-' +
    c.terrain +
    ',' +
    spec.fill +
    ')"/>';
  if (sprite)
    s +=
      '<image href="' +
      sprite +
      '" x="' +
      (a - 15) +
      '" y="' +
      (b - 15) +
      '" width="30" height="30"/>';
  else if (c.terrain === 'pad')
    s += '<circle cx="' + a + '" cy="' + b + '" r="7" stroke="#6c8575" fill="none"/>';
  if (c.marker)
    s +=
      '<circle cx="' +
      a +
      '" cy="' +
      b +
      '" r="9" fill="' +
      (c.marker === 'spawn' ? '#557562' : '#a16a52') +
      '"/><text x="' +
      a +
      '" y="' +
      (b + 4) +
      '" text-anchor="middle" fill="#fff" font-size="11">' +
      (c.marker === 'spawn' ? 'В' : 'Б') +
      '</text>';
  if (tw) {
    if (tSprite)
      s +=
        '<image href="' +
        tSprite +
        '" x="' +
        (a - 17) +
        '" y="' +
        (b - 17) +
        '" width="34" height="34"/>';
    else
      s +=
        '<circle cx="' +
        a +
        '" cy="' +
        b +
        '" r="12" fill="' +
        { shooter: '#415d50', barricade: '#9a6f53', spawner: '#606f7d' }[tw.type] +
        '"/><text x="' +
        a +
        '" y="' +
        (b + 4) +
        '" text-anchor="middle" fill="#fff" font-size="12" font-weight="700">' +
        { shooter: 'С', barricade: 'Б', spawner: 'Ю' }[tw.type] +
        '</text>';
  }
  return s;
}
function redraw(x, y) {
  const g = $('#g-' + x + '-' + y);
  if (g) g.innerHTML = cellSvg(x, y);
}
function renderTools() {
  const e = $('#tools');
  if (!e) return;
  e.innerHTML =
    Object.entries(tools)
      .map(
        ([v, n]) =>
          '<button data-action="tool" data-id="' +
          v +
          '" aria-pressed="' +
          (tool === v) +
          '">' +
          (TD.terrains[v]
            ? '<span class="swatch" style="--sw:' + TD.terrains[v].fill + '"></span>'
            : '') +
          n +
          '</button>',
      )
      .join('') +
    '<button data-action="undo" ' +
    (!past.length ? 'disabled' : '') +
    ' title="Ctrl+Z">Отменить</button><button data-action="redo" ' +
    (!future.length ? 'disabled' : '') +
    ' title="Ctrl+Shift+Z">Повторить</button>';
}
function renderInspector() {
  const e = $('#inspector');
  if (!e) return;
  const t = p.towers.find((x) => x.id === active);
  e.innerHTML =
    '<div class="row spread"><h2>Башни</h2><button class="primary" data-action="new-tower">＋ Добавить</button></div><small>Набор для всего проекта</small><p class="guide">' +
    (t ? E(hints[t.type]) : 'Выбери башню здесь, затем нажми на клетку.') +
    '</p><div class="tower-list">' +
    (p.towers
      .map(
        (t) =>
          '<div class="tower' +
          (active === t.id ? ' active' : '') +
          '"><button data-action="active-tower" data-id="' +
          E(t.id) +
          '" aria-pressed="' +
          (active === t.id) +
          '"><strong>' +
          (TD.sprite(t.sprite)
            ? '<img alt="" class="portrait" src="' + TD.sprite(t.sprite) + '">'
            : '') +
          E(t.name) +
          '</strong><small>' +
          TD.types[t.type] +
          '</small></button><button class="edit" data-action="edit-tower" data-id="' +
          E(t.id) +
          '">Изменить</button></div>',
      )
      .join('') || '<p class="muted">В проекте пока нет башен.</p>') +
    '</div>';
}
function detail(err = '') {
  const e = $('#tile-detail');
  if (!e) return;
  let parts = [m.width + ' × ' + m.height + ' гексов'];
  if (focus) {
    const [x, y] = focus,
      c = TD.readCell(m, x, y),
      t = p.towers.find((v) => v.id === c.towerId);
    parts.push('Клетка ' + x + ':' + y, TD.terrains[c.terrain].name);
    if (t) {
      const v = TD.placement(m, x, y, t);
      parts.push(t.name);
      if (v.destructible) parts.push('Разрушаемая');
      if (v.spawnAt) parts.push('Спавн ' + v.spawnAt.join(':'));
    }
  }
  e.textContent = err || parts.join(' · ');
  e.classList.toggle('note-error', !!err);
}
function chooseTool(name) {
  tool = name;
  $('#grid')?.classList.toggle('painting', name !== 'inspect');
  renderTools();
  detail();
}
function selectHex(x, y) {
  const old = focus && $('#g-' + focus[0] + '-' + focus[1]);
  old?.classList.remove('current');
  old?.setAttribute('tabindex', '-1');
  if (!focus && (x || y)) $('#g-0-0')?.setAttribute('tabindex', '-1');
  focus = [x, y];
  const g = $('#g-' + x + '-' + y);
  g?.classList.add('current');
  g?.setAttribute('tabindex', '0');
}
function snapshot() {
  return { width: m.width, height: m.height, cells: structuredClone(m.cells) };
}
function history(s) {
  past.push(s);
  if (past.length > 50) past.shift();
  future = [];
  renderTools();
}
function undo(redo = false) {
  const from = redo ? future : past,
    to = redo ? past : future;
  if (!from.length) return;
  const prev = from.pop(),
    old = snapshot();
  Object.assign(m, prev);
  const err = TD.validatePlacements(p, m);
  if (err) {
    Object.assign(m, old);
    from.push(prev);
    toast(err, true);
    return;
  }
  to.push(old);
  focus = null;
  save();
  renderGrid();
  renderTools();
  detail();
}
function editHex(x, y) {
  const k = TD.key(x, y);
  if (stroke?.seen.has(k)) return;
  stroke?.seen.add(k);
  selectHex(x, y);
  if (tool === 'inspect') {
    detail();
    return;
  }
  const old = TD.readCell(m, x, y),
    n = { ...old };
  if (TD.terrains[tool]) {
    n.terrain = tool;
    if (tool !== 'road') delete n.marker;
  } else if (tool === 'erase') {
    if (n.towerId) delete n.towerId;
    else if (n.marker) delete n.marker;
    else n.terrain = 'grass';
  } else if (tool === 'spawn' || tool === 'base') {
    if (n.terrain !== 'road' || n.towerId) {
      detail('Вход и база ставятся на свободную клетку дороги.');
      return;
    }
    n.marker = tool;
  } else {
    const t = p.towers.find((v) => v.id === active);
    if (n.towerId && n.towerId !== active) {
      detail('Клетка уже занята. Сними башню ластиком.');
      return;
    }
    const v = TD.placement(m, x, y, t);
    if (!v.ok) {
      detail(v.reason);
      return;
    }
    n.towerId = t.id;
  }
  if (JSON.stringify(old) === JSON.stringify(n)) {
    detail();
    return;
  }
  TD.setCell(m, x, y, n);
  const error = TD.validatePlacements(p, m, [[x, y], ...TD.neighbors(m, x, y)]);
  if (error) {
    TD.setCell(m, x, y, old);
    detail(error);
    return;
  }
  if (stroke) stroke.dirty = true;
  redraw(x, y);
  if (old.terrain !== n.terrain || old.marker !== n.marker) renderRoute();
  detail();
}
function beginStroke() {
  stroke = { before: snapshot(), seen: new Set(), dirty: false };
}
function endStroke() {
  if (!stroke) return;
  const s = stroke;
  stroke = null;
  if (s.dirty) {
    history(s.before);
    save();
  }
}
const field = (name, label, value = '', config = '') =>
  '<label class="field"><span>' +
  label +
  '</span><input name="' +
  name +
  '" value="' +
  E(value) +
  '" ' +
  config +
  '></label>';
const num = (n, l, v, min = 0, step = 'any') =>
  field(
    n,
    l,
    v,
    'type="number" min="' +
      min +
      '" ' +
      (n === 'cost' ? 'max="1000000000"' : '') +
      ' step="' +
      step +
      '" required',
  );
const area = (n, l, v) =>
  '<label class="field"><span>' +
  l +
  '</span><textarea name="' +
  n +
  '" maxlength="500">' +
  E(v) +
  '</textarea></label>';
const dim = (n, l, v) =>
  field(n, l, v, 'type="number" required min="1" max="' + TD.max + '" step="1"');
const check = (n, l, v) =>
  '<label class="check"><input type="checkbox" name="' +
  n +
  '" ' +
  (v ? 'checked' : '') +
  '> ' +
  l +
  '</label>';
function modal(title, body, submit, onSubmit) {
  if (dlg.open) dlg.close();
  dlg.innerHTML =
    '<form><div class="modal-head"><h2>' +
    E(title) +
    '</h2><button type="button" class="flat" data-close aria-label="Закрыть">✕</button></div>' +
    body +
    '<p class="note-error" role="status" id="form-error" hidden></p><div class="row modal-actions"><button type="button" data-close>Отмена</button>' +
    (submit ? '<button type="submit" class="primary">' + submit + '</button>' : '') +
    '</div></form>';
  const f = dlg.querySelector('form');
  f.addEventListener('submit', async (e) => {
    e.preventDefault();
    if (!onSubmit || f.dataset.busy) return;
    const b = f.querySelector('[type=submit]');
    try {
      f.dataset.busy = '1';
      if (b) b.disabled = true;
      const res = await onSubmit(new FormData(f), f);
      if (res !== false && dlg.contains(f) && dlg.open) dlg.close();
    } catch (e) {
      const line = f.querySelector('#form-error');
      line.hidden = false;
      line.textContent = e.message || String(e);
    } finally {
      delete f.dataset.busy;
      if (b) b.disabled = false;
    }
  });
  dlg.querySelectorAll('[data-close]').forEach((x) => (x.onclick = () => dlg.close()));
  dlg.showModal();
  return f;
}
function nameFrom(f) {
  const n = String(f.get('name') || '').trim();
  if (!n) throw Error('Введи название.');
  return n;
}
function newProject() {
  modal(
    'Новый проект',
    field(
      'name',
      'Название проекта',
      '',
      'required maxlength="100" placeholder="Например, Лесная оборона"',
    ) + '<small>Пустой проект без карт и башен.</small>',
    'Создать',
    (f) => {
      const n = TD.empty(nameFrom(f));
      db.projects.push(n);
      openProject(n);
    },
  );
}
function continueProject() {
  let v = db.projects.find((v) => v.id === db.last);
  if (!v) {
    v = db.projects.find((v) => v.id === 'demo');
    if (!v) {
      v = TD.sample();
      db.projects.push(v);
    }
  }
  openProject(v);
}
function pickProject() {
  modal(
    'Выбрать проект',
    '<div class="stack">' +
      (db.projects
        .map(
          (x) =>
            '<button type="button" data-pick="' +
            E(x.id) +
            '">' +
            E(x.name) +
            ' · ' +
            x.maps.length +
            ' карт</button>',
        )
        .join('') || '<p class="muted">Сохранённых проектов пока нет.</p>') +
      '<button type="button" data-import>Открыть файл JSON</button>' +
      (typeof LOCAL_LEVELS !== 'undefined' && LOCAL_LEVELS.length
        ? '<hr><small>Уровни из папки levels/</small>' +
          LOCAL_LEVELS.map(
            ([n], i) =>
              '<button type="button" data-engine-example="' + i + '">' + E(n) + '</button>',
          ).join('')
        : '') +
      '</div>',
    null,
  );
  dlg.querySelectorAll('[data-pick]').forEach(
    (b) =>
      (b.onclick = () => {
        dlg.close();
        openProject(db.projects.find((x) => x.id === b.dataset.pick));
      }),
  );
  dlg.querySelectorAll('[data-engine-example]').forEach(
    (b) =>
      (b.onclick = () => {
        try {
          const v = EngineLevel.imports(LOCAL_LEVELS[Number(b.dataset.engineExample)][1]);
          db.projects.push(v);
          dlg.close();
          openProject(v);
        } catch (e) {
          toast(e.message, true);
        }
      }),
  );
  dlg.querySelector('[data-import]').onclick = () => fileInput.click();
}
function editMapName(target = null) {
  modal(
    target ? 'Название карты' : 'Добавить карту',
    field('name', 'Название', target?.name || '', 'required maxlength="100"') +
      (target
        ? ''
        : '<div class="pair">' +
          dim('width', 'Ширина', 12) +
          dim('height', 'Высота', 8) +
          '</div>'),
    target ? 'Сохранить' : 'Создать',
    (f) => {
      const name = nameFrom(f);
      if (target) {
        target.name = name;
        save();
        render();
        return;
      }
      if (p.maps.length >= 60) throw Error('В проекте уже 60 карт.');
      const v = TD.newMap(name, Number(f.get('width')), Number(f.get('height')));
      p.maps.push(v);
      openMap(v);
    },
  );
}
function sizeMap() {
  const f = modal(
    'Размер карты',
    '<div class="pair">' +
      dim('width', 'Ширина', m.width) +
      dim('height', 'Высота', m.height) +
      '</div><small>Сетка закреплена за левым верхним углом. Обрезанные клетки можно вернуть кнопкой «Отменить».</small><p class="note-error" id="crop-note" hidden></p><label class="check" id="crop-confirm" hidden style="display:none"><input name="confirm" type="checkbox"> Обрезать заполненные клетки</label>',
    'Применить',
    (fd) => {
      const w = Number(fd.get('width')),
        h = Number(fd.get('height'));
      if (w === m.width && h === m.height) return;
      const r = TD.resize(p, m, w, h);
      if (r.error) throw Error('Сначала перемести башню: ' + r.error);
      if (r.cropped && !fd.has('confirm')) throw Error('Подтверди обрезку заполненных клеток.');
      const s = snapshot();
      Object.assign(m, r.map);
      focus = null;
      history(s);
      save();
      renderGrid();
      detail();
    },
  );
  const resizeWarning = () => {
    const r = TD.resize(p, m, Number(f.elements.width.value), Number(f.elements.height.value));
    const n = f.querySelector('#crop-note'),
      c = f.querySelector('#crop-confirm');
    n.hidden = !r.cropped;
    n.textContent = 'Будет обрезано заполненных клеток: ' + r.cropped;
    c.style.display = r.cropped ? 'flex' : 'none';
    c.hidden = !r.cropped;
    if (!r.cropped) f.elements.confirm.checked = false;
  };
  f.addEventListener('input', (e) => {
    if (['width', 'height'].includes(e.target.name)) resizeWarning();
  });
}
function spriteField(key, label, memo) {
  const image = TD.sprite(memo[key]);
  return (
    '<div class="field"><span>' +
    label +
    '</span><div class="sprite" data-sprite="' +
    key +
    '"><span class="thumbnail" aria-hidden="true">' +
    (image ? '<img alt="" src="' + image + '">' : '—') +
    '</span><input aria-label="' +
    label +
    '" type="file" accept="image/png,image/jpeg,image/webp,image/gif"><button type="button" data-clear ' +
    (!image ? 'disabled' : '') +
    '>Убрать</button></div></div>'
  );
}
function readSprite(file) {
  if (!file || !/^image\/(png|jpeg|webp|gif)$/.test(file.type) || file.size > 384 * 1024)
    return Promise.reject(Error('Спрайт: PNG, JPG, WebP или GIF, не больше 384 КБ.'));
  return new Promise((ok, no) => {
    const reader = new FileReader();
    reader.onload = () => {
      const data = TD.sprite(reader.result);
      if (!data) {
        no(Error('Не удалось прочитать картинку.'));
        return;
      }
      const im = new Image();
      im.onload = () => {
        const k = Math.min(1, 128 / Math.max(im.width, im.height)),
          c = document.createElement('canvas');
        c.width = Math.max(1, Math.round(im.width * k));
        c.height = Math.max(1, Math.round(im.height * k));
        c.getContext('2d').drawImage(im, 0, 0, c.width, c.height);
        ok(c.toDataURL('image/png'));
      };
      im.onerror = () => no(Error('Файл не является изображением.'));
      im.src = data;
    };
    reader.onerror = () => no(Error('Не удалось прочитать картинку.'));
    reader.readAsDataURL(file);
  });
}
function bindSprites(root, memo) {
  for (const el of root.querySelectorAll('[data-sprite]')) {
    const k = el.dataset.sprite,
      input = el.querySelector('input'),
      b = el.querySelector('button'),
      thumb = el.querySelector('.thumbnail');
    let serial = 0;
    const draw = () => {
      const v = TD.sprite(memo[k]);
      thumb.innerHTML = v ? '<img alt="" src="' + v + '">' : '—';
      b.disabled = !v;
    };
    b.onclick = () => {
      serial++;
      memo[k] = '';
      input.value = '';
      draw();
    };
    input.onchange = async () => {
      if (!input.files[0]) return;
      const mark = ++serial,
        f = input.form,
        submit = f.querySelector('[type=submit]');
      f.dataset.loading = String((Number(f.dataset.loading) || 0) + 1);
      if (submit) submit.disabled = true;
      try {
        const img = await readSprite(input.files[0]);
        if (serial === mark) {
          memo[k] = img;
          draw();
        }
      } catch (e) {
        if (serial === mark) {
          const l = f.querySelector('#form-error');
          l.hidden = false;
          l.textContent = e.message;
          input.value = '';
        }
      } finally {
        f.dataset.loading = String(Number(f.dataset.loading) - 1);
        if (!Number(f.dataset.loading) && submit) submit.disabled = false;
      }
    };
  }
}
function mapSprites() {
  const memo = { ...p.sprites };
  const f = modal(
    'Спрайты карты',
    '<p class="muted">Один спрайт для каждого типа клетки во всём проекте.</p><div class="fields">' +
      Object.entries(TD.terrains)
        .map(([k, v]) => spriteField(k, v.name, memo))
        .join('') +
      '</div>',
    'Сохранить',
    (_, f) => {
      if (Number(f.dataset.loading)) return false;
      p.sprites = Object.fromEntries(Object.entries(memo).filter(([, v]) => v));
      save();
      renderGrid();
      toast('Спрайты карты сохранены');
    },
  );
  bindSprites(f, memo);
}
function towerDialog(original = null) {
  let type = original?.type || 'shooter';
  let engineId = original?.engineId || '',
    engineSkin = original?.engineSkin || '';
  const byType = {},
    memo = { sprite: original?.sprite || '' };
  if (original) {
    byType[type] = { ...original.properties };
    for (const [k, v] of Object.entries(original.properties)) if (k.endsWith('Sprite')) memo[k] = v;
  }
  const form = modal(
    original ? 'Изменить башню' : 'Добавить башню',
    field('name', 'Название', original?.name || '', 'required maxlength="100"') +
      '<label class="field"><span>Тип башни</span><select name="type">' +
      Object.entries(TD.types)
        .map(
          ([k, v]) =>
            '<option value="' + k + '" ' + (k === type ? 'selected' : '') + '>' + v + '</option>',
        )
        .join('') +
      '</select></label><small id="tower-hint"></small>' +
      spriteField('sprite', 'Спрайт башни', memo) +
      '<div class="fields" id="tower-fields"></div>',
    'Сохранить',
    (formData, f) => {
      if (Number(f.dataset.loading)) return false;
      capture();
      const v = {
        ...(original || TD.tower(type)),
        type,
        name: nameFrom(formData),
        sprite: memo.sprite || '',
        properties: byType[type],
      };
      const id = String(formData.get('engineId') || '').trim();
      if (id && !/^[a-z0-9_]{1,80}$/.test(id))
        throw Error('Игровой ID: только строчные буквы a–z, цифры и подчёркивания.');
      if (id && p.towers.some((t) => t.id !== v.id && t.engineId === id))
        throw Error('Такой игровой ID уже есть.');
      v.engineId = id;
      v.engineSkin = type === 'shooter' ? String(formData.get('engineSkin') || '') : '';
      for (const k of Object.keys(v.properties))
        if (k.endsWith('Sprite')) v.properties[k] = memo[k] || '';
      if (!original && p.towers.length >= 120) throw Error('В проекте уже 120 башен.');
      const candidate = {
        ...p,
        towers: original ? p.towers.map((t) => (t.id === original.id ? v : t)) : [...p.towers, v],
      };
      for (const map of p.maps) {
        const err = TD.validatePlacements(candidate, map);
        if (err)
          throw Error(map.name + ': ' + err + ' Сними несовместимые экземпляры перед сменой типа.');
      }
      p.towers = candidate.towers;
      active = v.id;
      chooseTool('place');
      save();
      renderInspector();
      renderGrid();
      toast('Башня сохранена');
    },
  );
  function current() {
    return byType[type] ?? (byType[type] = TD.tower(type).properties);
  }
  function capture() {
    if (form.elements.engineId) engineId = form.elements.engineId.value;
    if (form.elements.engineSkin) engineSkin = form.elements.engineSkin.value;
    const v = current();
    for (const k of Object.keys(v)) {
      if (k.endsWith('Sprite')) continue;
      const el = form.elements.namedItem(k);
      if (el)
        v[k] =
          el.type === 'checkbox'
            ? el.checked
            : el.type === 'number'
              ? el.value !== ''
                ? Number(el.value)
                : v[k]
              : el.value;
    }
  }
  function idField() {
    return field(
      'engineId',
      'Игровой ID',
      engineId,
      'maxlength="80" placeholder="Автоматически, если пусто"',
    );
  }
  function drawForm() {
    const v = current(),
      pane = form.querySelector('#tower-fields');
    form.querySelector('#tower-hint').textContent = hints[type];
    if (type === 'shooter') {
      pane.innerHTML =
        idField() +
        '<label class="field"><span>Набор спрайтов в игре</span><select name="engineSkin"><option value="">По ID башни</option>' +
        EngineLevel.skins
          .map(
            (x) =>
              '<option value="' +
              x +
              '" ' +
              (x === engineSkin ? 'selected' : '') +
              '>' +
              x +
              '</option>',
          )
          .join('') +
        '</select></label><div class="pair">' +
        num('cost', 'Цена', v.cost, 1, '1') +
        num('range', 'Дальность', v.range, Number.MIN_VALUE) +
        '</div>' +
        num('interval', 'Интервал атаки, сек', v.interval, 0.05) +
        '<div class="pair">' +
        num('damage', 'Урон', v.damage, Number.MIN_VALUE) +
        num('projectileSpeed', 'Скорость снаряда (0 = мгновенно)', v.projectileSpeed, 0) +
        '</div>' +
        check('splash', 'Урон по области', v.splash) +
        '<div id="splash-fields">' +
        num('radius', 'Радиус сплэша, клетки', v.radius, 0.1) +
        '</div>' +
        field(
          'effect',
          'Эффект попадания',
          v.effect,
          'maxlength="500" placeholder="Например, замедление"',
        ) +
        area('features', 'Особенности', v.features) +
        spriteField('projectileSprite', 'Спрайт снаряда', memo) +
        spriteField('impactSprite', 'Спрайт попадания', memo);
    } else if (type === 'barricade') {
      pane.innerHTML =
        idField() +
        '<div class="pair">' +
        num('cost', 'Цена', v.cost, 1, '1') +
        num('hp', 'Прочность', v.hp, 1) +
        '</div>' +
        check('hasUnit', 'Юнит в заграждении', v.hasUnit) +
        '<div class="fields" id="unit-fields">' +
        field('unitName', 'Название юнита', v.unitName, 'maxlength="100"') +
        '<div class="pair">' +
        num('unitHp', 'Здоровье юнита', v.unitHp, 1) +
        num('unitDamage', 'Урон юнита', v.unitDamage) +
        '</div>' +
        spriteField('unitSprite', 'Спрайт юнита', memo) +
        '</div>' +
        area('features', 'Особенности', v.features);
    } else {
      pane.innerHTML =
        idField() +
        '<div class="pair">' +
        num('cost', 'Цена', v.cost, 1, '1') +
        num('hp', 'Прочность на дороге', v.hp, 1) +
        '</div>' +
        field('unitName', 'Кого выпускает', v.unitName, 'required maxlength="100"') +
        '<div class="pair">' +
        num('unitHp', 'Здоровье юнита', v.unitHp, 1) +
        num('unitDamage', 'Урон юнита', v.unitDamage) +
        '</div><div class="pair">' +
        num('spawnInterval', 'Интервал, сек', v.spawnInterval, 0.1) +
        num('unitCount', 'Юнитов за раз', v.unitCount, 1, '1') +
        '</div>' +
        spriteField('unitSprite', 'Спрайт юнита', memo) +
        area('features', 'Особенности', v.features);
    }
    const toggle = (field, id) => {
      const el = form.elements.namedItem(field),
        box = pane.querySelector(id);
      if (!el || !box) return;
      function sync() {
        box.hidden = !el.checked;
        box.style.display = el.checked ? '' : 'none';
        for (const x of box.querySelectorAll('input,button'))
          if (!x.matches('[data-clear]')) x.disabled = !el.checked;
      }
      el.addEventListener('change', sync);
      sync();
    };
    toggle('splash', '#splash-fields');
    toggle('hasUnit', '#unit-fields');
    bindSprites(pane, memo);
  }
  form.elements.type.onchange = () => {
    capture();
    type = form.elements.type.value;
    drawForm();
  };
  bindSprites(form, memo);
  drawForm();
}
function enemyBlock(key, id, d) {
  const dodge = d.dodge || { reaction: 1.4, distance: 0.4, cooldown: 1.5 };
  return (
    '<fieldset class="rule" data-enemy="' +
    key +
    '">' +
    field('id', 'ID врага (a–z, 0–9, _)', id, 'required maxlength="80"') +
    '<div class="pair">' +
    num('health', 'Здоровье', d.health, 1) +
    num('speed', 'Скорость, клеток/с', d.speed, 0.1) +
    '</div><div class="pair">' +
    num('reward', 'Монеты за убийство', d.reward, 0, '1') +
    num('damage', 'Урон по преградам', d.damage ?? 5, 0.1) +
    '</div>' +
    check('dodges', 'Уклоняется от снарядов', !!d.dodge) +
    '<div class="trio">' +
    num('reaction', 'Замечает за', dodge.reaction, 0.1) +
    num('distance', 'Шаг в сторону (до 0.45)', dodge.distance, 0.05) +
    num('cooldown', 'Пауза, с', dodge.cooldown, 0.1) +
    '</div>' +
    spriteField('image', 'Картинка врага', { image: d.image }) +
    '<button type="button" class="danger" data-remove>Убрать врага</button></fieldset>'
  );
}
function waveBlock(w) {
  return (
    '<div class="rule wave">' +
    field('enemy', 'ID врага', w.enemy, 'required list="enemy-ids"') +
    num('count', 'Сколько', w.count, 1, '1') +
    num('interval', 'Интервал, с', w.interval, 0.05) +
    num('delay', 'Старт, с', w.delay ?? 0, 0) +
    '<button type="button" class="danger" data-remove aria-label="Убрать волну">✕</button></div>'
  );
}
function rulesDialog() {
  const current = EngineLevel.rules(m),
    images = {};
  let serial = 0;
  const blocks = Object.entries(current.enemies)
    .map(([id, d]) => {
      const key = 'e' + serial++;
      images[key] = { image: d.image || '' };
      return enemyBlock(key, id, d);
    })
    .join('');
  const f = modal(
    'Враги и волны',
    '<div class="pair">' +
      num('startCoins', 'Стартовые монеты', current.economy.startCoins, 0, '1') +
      num('goalHealth', 'Жизни базы', current.economy.goalHealth, 1, '1') +
      '</div><h3>Враги</h3><div id="enemy-list" class="fields">' +
      blocks +
      '</div><button type="button" id="add-enemy">＋ Враг</button><h3>Волны</h3><div id="wave-list" class="fields">' +
      current.waves.map(waveBlock).join('') +
      '</div><button type="button" id="add-wave">＋ Волна</button><datalist id="enemy-ids"></datalist>',
    'Сохранить',
    (_, form) => {
      if (Number(form.dataset.loading)) return false;
      const value = (root, name) => root.querySelector('[name=' + name + ']').value.trim();
      const number = (root, name) => {
        const v = value(root, name);
        return v === '' ? NaN : Number(v);
      };
      const enemies = {};
      for (const el of form.querySelectorAll('[data-enemy]')) {
        const id = value(el, 'id');
        if (TD.own(enemies, id)) throw Error('Враг ' + id + ' указан дважды.');
        const old = TD.own(current.enemies, id) ? current.enemies[id] : {};
        const d = {
          ...old,
          health: number(el, 'health'),
          speed: number(el, 'speed'),
          reward: number(el, 'reward'),
          damage: number(el, 'damage'),
        };
        if (el.querySelector('[name=dodges]').checked)
          d.dodge = {
            reaction: number(el, 'reaction'),
            distance: number(el, 'distance'),
            cooldown: number(el, 'cooldown'),
          };
        else delete d.dodge;
        const image = images[el.dataset.enemy].image;
        if (image) d.image = image;
        else delete d.image;
        enemies[id] = d;
      }
      const waves = [...form.querySelectorAll('.wave')].map((el) => ({
        enemy: value(el, 'enemy'),
        count: number(el, 'count'),
        interval: number(el, 'interval'),
        delay: number(el, 'delay'),
      }));
      m.rules = EngineLevel.validateRules({
        economy: { startCoins: number(form, 'startCoins'), goalHealth: number(form, 'goalHealth') },
        enemies,
        waves,
      });
      save();
      toast('Настройки уровня сохранены');
    },
  );
  const ids = () => {
    f.querySelector('#enemy-ids').innerHTML = [...f.querySelectorAll('[data-enemy] [name=id]')]
      .map((x) => '<option value="' + E(x.value) + '">')
      .join('');
  };
  const bind = (el) => bindSprites(el, images[el.dataset.enemy]);
  f.querySelectorAll('[data-enemy]').forEach(bind);
  ids();
  f.addEventListener('input', ids);
  f.addEventListener('click', (e) => {
    const b = e.target.closest('[data-remove]');
    if (b) {
      b.closest('.rule').remove();
      ids();
    }
  });
  f.querySelector('#add-enemy').onclick = () => {
    const key = 'e' + serial++;
    images[key] = { image: '' };
    f.querySelector('#enemy-list').insertAdjacentHTML(
      'beforeend',
      enemyBlock(key, 'enemy_' + serial, { health: 30, speed: 1.2, reward: 15, damage: 5 }),
    );
    bind(f.querySelector('[data-enemy="' + key + '"]'));
    ids();
  };
  f.querySelector('#add-wave').onclick = () => {
    const last = [...f.querySelectorAll('[data-enemy] [name=id]')].pop();
    f.querySelector('#wave-list').insertAdjacentHTML(
      'beforeend',
      waveBlock({ enemy: last ? last.value : '', count: 5, interval: 1, delay: 10 }),
    );
  };
}
function downloadJson(value, name) {
  const data = JSON.stringify(value, null, 2),
    url = URL.createObjectURL(new Blob([data], { type: 'application/json' }));
  const a = document.createElement('a');
  a.href = url;
  a.download = (name.replace(/[^\p{L}\p{N}\s._-]/gu, '_').trim() || 'tower-defence') + '.json';
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 1200);
}
function exportJson() {
  downloadJson(TD.exportProject(p), p.name);
}
function exportLevel() {
  try {
    const { level, skips } = EngineLevel.exports(p, m);
    const more = skips.length
      ? '<p>Эта версия игры не читает следующие настройки. Они останутся в проекте редактора:</p><ul>' +
        skips.map((s) => '<li>' + E(s) + '</li>').join('') +
        '</ul>'
      : '';
    modal(
      'Экспорт уровня для игры',
      '<p>Будет скачан отдельный JSON в формате движка. Исходный файл не изменится.</p>' + more,
      'Скачать уровень',
      () => downloadJson(level, m.name + '-game'),
    );
  } catch (e) {
    modal('Проверь уровень', '<p class="note-error">' + E(e.message) + '</p>', null);
  }
}
fileInput.addEventListener('change', async () => {
  const f = fileInput.files[0];
  fileInput.value = '';
  if (!f) return;
  try {
    if (f.size > 20 * 1024 * 1024) throw Error('Файл больше 20 МБ.');
    const raw = JSON.parse((await f.text()).replace(/^\uFEFF/, ''));
    const v =
      raw.format === TD.format ? EngineLevel.recover(raw, TD.parse(raw)) : EngineLevel.imports(raw);
    if (db.projects.some((p) => p.id === v.id)) v.id = TD.id();
    db.projects.push(v);
    if (dlg.open) dlg.close();
    openProject(v);
    toast('Проект импортирован');
  } catch (e) {
    toast(e instanceof SyntaxError ? 'В файле ошибка синтаксиса JSON.' : e.message, true);
  }
});
app.addEventListener('click', (e) => {
  const b = e.target.closest('button[data-action]');
  if (!b) return;
  const id = b.dataset.id;
  switch (b.dataset.action) {
    case 'home':
      goHome();
      break;
    case 'maps':
      goMaps();
      break;
    case 'new-project':
      newProject();
      break;
    case 'continue':
      continueProject();
      break;
    case 'pick':
      pickProject();
      break;
    case 'new-map':
      editMapName();
      break;
    case 'open-map':
      openMap(p.maps.find((m) => m.id === id));
      break;
    case 'rename-map':
      editMapName(p.maps.find((m) => m.id === id));
      break;
    case 'resize':
      sizeMap();
      break;
    case 'sprites':
      mapSprites();
      break;
    case 'rules':
      rulesDialog();
      break;
    case 'export':
      exportJson();
      break;
    case 'export-level':
      exportLevel();
      break;
    case 'undo':
      undo();
      break;
    case 'redo':
      undo(true);
      break;
    case 'tool':
      chooseTool(id);
      break;
    case 'active-tower':
      active = id;
      chooseTool('place');
      renderInspector();
      break;
    case 'new-tower':
      towerDialog();
      break;
    case 'edit-tower':
      towerDialog(p.towers.find((t) => t.id === id));
      break;
    case 'zoom-out':
      zoom = Math.max(0.56, zoom - 0.14);
      renderGrid();
      break;
    case 'zoom-in':
      zoom = Math.min(1.84, zoom + 0.14);
      renderGrid();
      break;
  }
});
function editTarget(g) {
  editHex(Number(g.dataset.x), Number(g.dataset.y));
}
app.addEventListener('pointerdown', (e) => {
  const g = e.target.closest('.hex');
  if (!g || e.button !== 0) return;
  endStroke();
  if (tool !== 'inspect') beginStroke();
  editTarget(g);
});
document.addEventListener('pointermove', (e) => {
  if (!stroke || !(e.buttons & 1)) return;
  const g = document.elementFromPoint(e.clientX, e.clientY)?.closest('.hex');
  if (g) editTarget(g);
});
for (const evt of ['pointerup', 'pointercancel', 'blur']) window.addEventListener(evt, endStroke);
app.addEventListener('click', (e) => {
  const g = e.target.closest('.hex');
  if (g && e.detail === 0) {
    beginStroke();
    editTarget(g);
    endStroke();
  }
});
document.addEventListener('keydown', (e) => {
  if (screen !== 'editor' || dlg.open) return;
  if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') {
    e.preventDefault();
    undo(e.shiftKey);
    return;
  }
  const g = e.target.closest?.('.hex');
  if (!g) return;
  if (e.key === ' ' || e.key === 'Enter') {
    e.preventDefault();
    beginStroke();
    editTarget(g);
    endStroke();
    return;
  }
  const delta = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[
    e.key
  ];
  if (!delta) return;
  e.preventDefault();
  const x = Number(g.dataset.x) + delta[0],
    y = Number(g.dataset.y) + delta[1];
  if (TD.inMap(m, x, y)) {
    selectHex(x, y);
    $('#g-' + x + '-' + y)?.focus();
    detail();
  }
});
render();
