// The preset browser: categories, stars, the last used ones, the player's own, and a search over names and descriptions.

const $ = id => document.getElementById(id);
const make = (tag, className, text) => Object.assign(document.createElement(tag), { className, textContent: text ?? '' });
const star = '<svg class="icon" viewBox="0 0 20 20" aria-hidden="true"><path d="M10 3l2.100 4.500 4.900.6-3.600 3.400.9 4.900L10 14l-4.300 2.400.9-4.900L3 8.100l4.900-.6z"/></svg>';
const FIRST = 'Version 1', EVERYTHING = 'All presets', STARRED = 'Favourites', RECENT = 'Last used', OWN = 'My presets';

export function setUpPresets({ invokeNative, controls, applyAll, open, close, isOpen }) {
  let presets = [], favourites = new Set(), recent = [];
  let current = '0', section = EVERYTHING, words = [];
  const command = (...args) => invokeNative('command', ...args);
  const byId = id => presets.find(p => p.id === id);

  function setLibrary(library) {
    if (!library) return;
    // The latest ones come first
    presets = [...library.presets.filter(p => p.category !== FIRST), ...library.presets.filter(p => p.category === FIRST)];
    favourites = new Set(library.favourites);
    recent = library.recent;
    draw();
  }
  const refresh = async () => setLibrary(await command('presets'));

  const matches = p => words.every(word => `${p.name} ${p.category} ${p.note}`.toLowerCase().includes(word));
  const inSection = (which = section) => which === EVERYTHING ? presets
    : which === STARRED ? presets.filter(p => favourites.has(p.id))
    : which === RECENT ? recent.map(byId).filter(Boolean)
    : which === OWN ? presets.filter(p => p.own)
    : presets.filter(p => p.category === which);
  const shown = () => inSection().filter(matches);

  function say(text) { $('presetMessage').textContent = text || ''; }

  async function load(id) {
    const values = await invokeNative('loadPreset', id);
    if (values) {
      current = id;
      applyAll({ ...values, _currentPreset: id });
      recent = [id, ...recent.filter(r => r !== id)].slice(0, 20);
      say('');
    } else if (values === null) current = id; // in a browser, without the plugin
    else {
      say('That preset is no longer there.');
      await refresh();
    }
    draw();
  }

  /** Through what the browser shows, if the current preset is in there. Otherwise through all of them */
  function step(by) {
    let list = shown();
    if (section === RECENT || !list.some(p => p.id === current)) list = presets;
    if (!list.length) return;
    const at = list.findIndex(p => p.id === current);
    load(list[(at + by + list.length) % list.length].id);
  }
  function loadRandom() {
    const others = shown().filter(p => p.id !== current);
    if (others.length) load(others[Math.floor(Math.random() * others.length)].id);
  }

  function setFavourite(p, on) {
    if (on) favourites.add(p.id); else favourites.delete(p.id);
    command('favourite', `${p.category}/${p.name}`, on);
    draw();
  }

  // ================================================================ Drawing
  function draw() {
    const now = byId(current);
    $('presetName').textContent = now?.name ?? current.replace(/^.*\//, '').replace(/\.bellpreset$/, '');
    if (!isOpen()) return;

    const categories = [...new Set(presets.map(p => p.category))].filter(c => c !== OWN);
    if (![EVERYTHING, STARRED, RECENT, OWN].includes(section) && !categories.includes(section)) section = EVERYTHING;
    const entry = name => {
      const count = inSection(name).filter(matches).length;
      const b = make('button', `section${name === section ? ' active' : ''}${count ? '' : ' none'}`);
      b.append(make('span', '', name), make('em', '', count));
      b.onclick = () => { section = name; draw(); $('presetList').scrollTop = 0; };
      return b;
    };
    $('presetSections').replaceChildren(...[EVERYTHING, STARRED, RECENT, OWN].map(entry), make('i', 'line'), ...categories.map(entry));

    const list = shown();
    $('presetList').replaceChildren(...list.map(p => {
      const row = make('div', `preset${p.id === current ? ' active' : ''}`);
      row.setAttribute('role', 'option');
      row.setAttribute('aria-selected', String(p.id === current));
      const text = make('div', 'preset-text');
      const title = make('b', '', p.name);
      if (section !== p.category) title.append(make('em', '', p.category));
      text.append(title, make('span', '', p.note || (p.own ? 'One of yours' : '')));
      const favourite = make('button', `star${favourites.has(p.id) ? ' on' : ''}`);
      favourite.innerHTML = star;
      favourite.setAttribute('aria-label', favourites.has(p.id) ? 'Remove from the favourites' : 'Add to the favourites');
      favourite.onclick = e => { e.stopPropagation(); setFavourite(p, !favourites.has(p.id)); };
      row.append(text);
      if (p.own) {
        const more = make('button', 'more', '⋯');
        more.setAttribute('aria-label', 'Rename or remove');
        more.onclick = e => { e.stopPropagation(); const r = more.getBoundingClientRect(); menu(p, r.left, r.bottom); };
        row.append(more);
      }
      row.append(favourite);
      row.onclick = () => load(p.id);
      row.ondblclick = () => close();
      row.addEventListener('contextmenu', e => { e.preventDefault(); e.stopPropagation(); menu(p, e.clientX, e.clientY); });
      return row;
    }));
    if (!list.length) $('presetList').append(make('p', 'empty', words.length ? 'Nothing here matches the search.'
      : section === STARRED ? 'Click the star of a preset to keep it here.' : section === OWN ? 'Save a sound below and it appears here.' : 'Nothing here yet.'));
    $('presetCategories').replaceChildren(...[OWN, ...new Set(presets.filter(p => p.own && p.category !== OWN).map(p => p.category))].map(c => new Option(c, c)));
  }

  // ================================================================ The player's own presets
  function menu(p, x, y) {
    const items = [[favourites.has(p.id) ? 'Remove from the favourites' : 'Add to the favourites', () => setFavourite(p, !favourites.has(p.id))]];
    if (p.own) items.push(
      ['Rename…', () => ask({ question: 'New name', value: p.name, yes: 'Rename', action: async name => { say(await command('renamePreset', p.id, name)); await refresh(); } })],
      ['Move to the bin…', () => ask({ question: `Move “${p.name}” to the bin?`, yes: 'Move to the bin', action: async () => { say(await command('removePreset', p.id)); await refresh(); } })]);
    items.push(['Show my presets folder', () => command('presetFolder')]);
    controls.showMenu(x, y, items);
  }

  /** A question over the save line: with a text to type if there is a value */
  function ask({ question, value, yes, action }) {
    const box = $('presetAsk'), input = make('input', 'text');
    const finish = go => { box.hidden = true; $('presetSave').hidden = false; if (go) action(input.value); };
    const ok = make('button', 'btn', yes), no = make('button', 'btn', 'Cancel');
    ok.onclick = () => finish(true);
    no.onclick = () => finish(false);
    box.replaceChildren(make('span', '', question), ...(value === undefined ? [] : [input]), ok, no);
    box.hidden = false;
    $('presetSave').hidden = true;
    if (value !== undefined) {
      input.value = value;
      input.focus();
      input.select();
      input.onkeydown = e => { e.stopPropagation(); if (e.key === 'Enter') finish(true); if (e.key === 'Escape') finish(false); };
    } else ok.focus();
  }

  async function save() {
    const name = $('saveName').value.trim(), category = $('saveCategory').value.trim(), note = $('saveNote').value;
    if (!name) { say('Please give the preset a name.'); $('saveName').focus(); return; }
    const write = async () => {
      const problem = await command('savePreset', name, category, note);
      await refresh();
      if (problem) return say(problem);
      const saved = presets.find(p => p.own && p.name.toLowerCase() === name.toLowerCase() && p.category === (category || OWN));
      if (saved) current = saved.id;
      section = category || OWN;
      draw();
      $('presetList').querySelector('.active')?.scrollIntoView({ block: 'nearest' });
      say('Saved.');
    };
    if (await command('presetExists', name, category)) ask({ question: `Replace your preset “${name}”?`, yes: 'Replace', action: write });
    else write();
  }

  async function show(toSave) {
    open();
    say('');
    draw();
    await refresh();
    const now = byId(current);
    if (toSave) {
      $('saveName').value = now?.own ? now.name : '';
      $('saveCategory').value = now?.own ? now.category : OWN;
      $('saveNote').value = now?.own ? now.note : '';
      $('saveName').focus();
    }
    $('presetList').querySelector('.active')?.scrollIntoView({ block: 'center' });
  }

  $('presetBtn').onclick = () => isOpen() ? close() : show(false);
  $('savePresetBtn').onclick = () => show(true);
  $('prevPreset').onclick = () => step(-1);
  $('nextPreset').onclick = () => step(1);
  $('randomPresetBtn').onclick = loadRandom;
  $('closePresets').onclick = close;
  $('saveBtn').onclick = save;
  for (const id of ['saveName', 'saveCategory', 'saveNote']) $(id).addEventListener('keydown', e => { e.stopPropagation(); if (e.key === 'Enter') save(); if (e.key === 'Escape') e.target.blur(); });
  $('presetSearch').addEventListener('input', () => { words = $('presetSearch').value.toLowerCase().split(/\s+/).filter(Boolean); draw(); });
  window.addEventListener('keydown', e => {
    if (!isOpen() || (e.target.matches('input') && e.target.id !== 'presetSearch')) return;
    if (e.key === 'Escape') { if (words.length) { $('presetSearch').value = ''; words = []; draw(); } else close(); }
    else if (e.key === 'ArrowDown') step(1);
    else if (e.key === 'ArrowUp') step(-1);
    else return;
    e.preventDefault();
    requestAnimationFrame(() => $('presetList').querySelector('.active')?.scrollIntoView({ block: 'nearest' }));
  });

  return {
    setLibrary,
    setCurrent(id) { current = String(id); draw(); },
    getCurrent: () => current
  };
}
