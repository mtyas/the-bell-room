import { BellScene } from './scene.js';
import { BellGestures } from './gestures.js';
import { setUpTower } from './tower.js';
import { params, useRanges, noteName } from './params.js';
import { makeControls, clamp, rem } from './controls.js';
import { setUpPictures } from './pictures.js';
import { setUpPresets } from './presets.js';
import { setUpRecorder } from './recorder.js';

const $ = id => document.getElementById(id);
const all = selector => [...document.querySelectorAll(selector)];

// ---- The whole window is drawn for 1220 x 780 and grows and shrinks from there
function fit() {
  const scale = clamp(Math.min(innerWidth / 1220, innerHeight / 780), 0.6, 2.5);
  document.documentElement.style.fontSize = `${(10 * scale).toFixed(3)}px`;
}
fit();
window.addEventListener('resize', fit);

// ---- The plugin around the page. In a browser the page runs without it
const hasJuce = !!(window.__JUCE__ && window.__JUCE__.backend);
const waiting = new Map();
let nextPromiseId = 0;
if (hasJuce) {
  window.__JUCE__.backend.addEventListener('__juce__complete', ({ promiseId, result }) => {
    waiting.get(promiseId)?.(result);
    waiting.delete(promiseId);
  });
}
function invokeNative(name, ...args) {
  if (!hasJuce) return Promise.resolve(null);
  const promiseId = nextPromiseId++;
  const promise = new Promise(resolve => waiting.set(promiseId, resolve));
  window.__JUCE__.backend.emitEvent('__juce__invoke', { name, params: args, resultId: promiseId });
  return promise;
}

const state = { params: {} };
for (const [id, p] of Object.entries(params)) state.params[id] = p.def;
for (const id of ['shake_algo', 'shake_sync', 'bell_count', 'lighting', 'sample_bank', 'material_preset', 'tuning_mode', 'clapper_type', 'filter_mode', 'room_surface', 'space', 'bell_set', 'technique', 'technique_keys', 'ring_method', 'ring_sync'])
  state.params[id] = 0;
Object.assign(state.params, { shake_source: 1, shake_div: 3, voice_limit: 2, limiter_on: 1, mic_config: 1, ring_start: 1, ring_div: 3 });

function setParam(id, value) {
  state.params[id] = value;
  invokeNative('setParam', id, value);
  sync(id, value);
}

const controls = makeControls({ state, invokeNative, setParam });
const pictures = setUpPictures({ state, controls });

// ---- The bells on the table, as in BellRoomSynth::mapMidiNoteToBellIndex
const tableNotes = [72, 74, 76, 77, 79, 81, 83, 84, 86, 88, 89, 91, 93, 95, 96, 98];
const bellCount = () => [8, 12, 16][Math.round(state.params.bell_count ?? 0)] || 8;

// ================================================================ The room
const bellButtons = Array.from({ length: 16 }, (_, i) => {
  const button = document.createElement('button');
  button.className = 'bell';
  button.tabIndex = -1;
  button.innerHTML = '<span class="bell-label"></span>';
  button.setAttribute('aria-label', `Bell ${i + 1}`);
  $('bellGrid').append(button);
  return button;
});

let room = null;
const stage = $('stage');
const gestures = new BellGestures({
  strike(bell, velocity) {
    const again = room?.bells[bell]?.energy > 0.72 && [...gestures.pointers.values()].some(p => p.bell === bell);
    room?.strike(bell, velocity);
    invokeNative(again ? 'guiShake' : 'guiNoteOn', bell, tableNotes[bell], velocity);
  },
  grab: (bell, hand) => room?.grab(bell, hand),
  move: (...args) => room?.move(...args),
  release(bell, hand) {
    room?.release(bell, hand);
    invokeNative('guiNoteOff', bell, tableNotes[bell]);
  }
});
bellButtons.forEach((button, n) => {
  button.addEventListener('pointerdown', e => {
    if (e.button !== 0 && e.pointerType === 'mouse') return;
    e.preventDefault();
    if (gestures.down(e.pointerId, n, e.clientX, e.clientY, e.timeStamp, e.shiftKey ? 0.35 : 0.85))
      try { button.setPointerCapture(e.pointerId); } catch {}
  });
  button.addEventListener('pointermove', e => { if (gestures.pointers.has(e.pointerId)) gestures.motion(e.pointerId, e.clientX, e.clientY, e.timeStamp); });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) button.addEventListener(type, e => gestures.up(e.pointerId));
});

const lookers = new Map();
stage.addEventListener('pointerdown', e => {
  if (!room || e.target.closest('.bell, .stage-tools') || (e.button !== 0 && e.button !== 2)) return;
  e.preventDefault();
  lookers.set(e.pointerId, { x: e.clientX, y: e.clientY });
  try { stage.setPointerCapture(e.pointerId); } catch {}
});
stage.addEventListener('pointermove', e => {
  const last = lookers.get(e.pointerId);
  if (!last) return;
  room?.orbit((last.x - e.clientX) * 0.006, (e.clientY - last.y) * 0.004);
  lookers.set(e.pointerId, { x: e.clientX, y: e.clientY });
});
for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) stage.addEventListener(type, e => lookers.delete(e.pointerId));
stage.addEventListener('wheel', e => { e.preventDefault(); room?.zoom(Math.exp(-e.deltaY * 0.0015)); }, { passive: false });
document.addEventListener('contextmenu', e => { if (!e.target.closest('input')) e.preventDefault(); });

try {
  room = new BellScene(stage, bellButtons);
} catch {
  stage.classList.remove('scene-ready');
}
$('resetCamBtn').onclick = () => room?.resetView();

function showBells() {
  const octave = Math.round(state.params.base_octave ?? 0);
  bellButtons.forEach((button, i) => {
    button.querySelector('.bell-label').textContent = `${i + 1}  ·  ${noteName(tableNotes[i] + octave * 12)}`;
    if (!room) button.hidden = i >= bellCount();
  });
  const tuning = tower.tuningName();
  $('tuningReadout').textContent = tuning !== 'Standard' ? tuning : ['Equal temperament', 'Just intonation', 'Pythagorean tuning', 'Quarter-comma meantone', 'Septimal just'][Math.round(state.params.tuning_mode ?? 0)];
}

function showMetal() {
  const set = Math.round(state.params.bell_set ?? 0), bank = Math.round(state.params.sample_bank ?? 0);
  let style = ['brass', 'crystal', 'bronze', 'brass', 'tibetan_gold', 'sleigh_silver', 'tibetan_gold', 'sleigh_silver', 'dark_iron', 'celestial'][Math.round(state.params.material_preset ?? 0)];
  if (state.params.sample_mix > 75) style = ['brass', 'crystal', 'bronze'][bank];
  if (set > 0) style = ['brass', 'bronze', 'bronze', 'brass', 'crystal', 'sleigh_silver', 'dark_iron', 'tibetan_gold'][set - 1];
  if (state.params.reverb_shimmer > 40) style = 'celestial';
  room?.setBellAppearance(style || 'brass');
}

// ================================================================ Pages
const pages = { stage: $('pageStage'), forge: $('pageForge'), tower: $('pageTower'), presets: $('pagePresets'), about: $('pageAbout') };
let page = 'stage', pageBefore = 'stage';
function showPage(which, tell = true) {
  if (!pages[which]) return;
  if (page !== 'presets') pageBefore = page;
  page = which;
  for (const [name, element] of Object.entries(pages)) element.classList.toggle('active', name === which);
  all('.tabs button').forEach(tab => {
    tab.classList.toggle('active', tab.dataset.page === which);
    tab.setAttribute('aria-selected', String(tab.dataset.page === which));
  });
  $('keys').classList.toggle('shown', which === 'forge' || which === 'tower' || which === 'presets');
  $('presetBtn').classList.toggle('active', which === 'presets');
  room?.setVisible(which === 'stage');
  if (which === 'stage') requestAnimationFrame(() => room?.resize());
  controls.touchPictures();
  tower.draw();
  if (tell && which !== 'presets') invokeNative('command', 'page', which);
}
all('.tabs button').forEach(tab => { tab.onclick = () => showPage(tab.dataset.page); });
all('[data-url]').forEach(link => {
  link.onclick = () => hasJuce ? invokeNative('openExternalUrl', link.dataset.url) : window.open(link.dataset.url, '_blank', 'noopener,noreferrer');
});

// ================================================================ The keyboard under the Forge and the Tower
const keyboard = $('keyboard'), lowest = 48, highest = 96;
const isBlack = note => [1, 3, 6, 8, 10].includes(note % 12);
const whites = Array.from({ length: highest - lowest + 1 }, (_, i) => lowest + i).filter(n => !isBlack(n));
const keys = new Map();
for (let note = lowest; note <= highest; ++note) {
  const key = document.createElement('div'), width = 100 / whites.length, before = whites.filter(n => n < note).length;
  key.className = `key${isBlack(note) ? ' black' : ''}`;
  key.style.left = `${isBlack(note) ? (before - 0.3) * width : before * width}%`;
  key.style.width = `${isBlack(note) ? 0.6 * width : width}%`;
  if (note % 12 === 0) key.textContent = noteName(note);
  keyboard.append(key);
  keys.set(note, key);
}
const fingers = new Map();
function press(e) {
  const r = keyboard.getBoundingClientRect(), x = clamp((e.clientX - r.left) / r.width, 0, 0.9999), y = clamp((e.clientY - r.top) / r.height, 0, 1);
  const at = x * whites.length;
  let note = whites[Math.floor(at)];
  if (y < 0.6) for (const n of [note - 1, note + 1]) {
    if (!keys.has(n) || !isBlack(n)) continue;
    if (Math.abs(at - whites.filter(w => w < n).length) < 0.3) note = n;
  }
  if (fingers.get(e.pointerId) === note) return;
  lift(e);
  fingers.set(e.pointerId, note);
  invokeNative('guiKey', note, isBlack(note) ? 0.4 + 0.6 * y / 0.6 : 0.3 + 0.7 * y);
  if (!hasJuce) keys.get(note).classList.add('lit');
}
function lift(e) {
  const note = fingers.get(e.pointerId);
  if (note === undefined) return;
  fingers.delete(e.pointerId);
  invokeNative('guiKey', note, 0);
  if (!hasJuce) keys.get(note).classList.remove('lit');
}
keyboard.addEventListener('pointerdown', e => { if (e.button === 0) { keyboard.setPointerCapture(e.pointerId); press(e); } });
keyboard.addEventListener('pointermove', e => { if (fingers.has(e.pointerId)) press(e); });
keyboard.addEventListener('pointerup', lift);
keyboard.addEventListener('pointercancel', lift);
controls.addTip(keyboard, () => ({ title: 'Try the sound', text: 'Lower on a key is louder.' }));

let shaking = 0;
$('shakeKey').addEventListener('pointerdown', e => {
  if (e.button !== 0) return;
  $('shakeKey').setPointerCapture(e.pointerId);
  $('shakeKey').classList.add('active');
  invokeNative('guiNoteOn', 0, 72, 0.96);
  clearInterval(shaking);
  shaking = setInterval(() => invokeNative('guiShake', 0, 72, 0.85), 140);
});
for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) $('shakeKey').addEventListener(type, () => {
  if (!shaking) return;
  clearInterval(shaking);
  shaking = 0;
  $('shakeKey').classList.remove('active');
  invokeNative('guiNoteOff', 0, 72);
});
controls.addTip($('shakeKey'), () => ({ title: '', text: 'Shakes the C5 bell for as long as you hold the button.' }));

// ================================================================ Controls
const tower = setUpTower({ state, invokeNative, controls, showBells: () => showBells(), idle: () => showIdle(), applyAll, setLowPower: on => room?.setLowPower(on) });
controls.makeKnobs();
const recorder = setUpRecorder({ invokeNative, controls });
const presets = setUpPresets({ invokeNative, controls, applyAll, open: () => showPage('presets'), close: () => showPage(pageBefore), isOpen: () => page === 'presets' });
const rows = {
  shakeSource: 'shake_source', shakeAlgo: 'shake_algo', bellCount: 'bell_count', lighting: 'lighting', sampleBank: 'sample_bank',
  clapperType: 'clapper_type', filterMode: 'filter_mode', technique: 'technique'
};
for (const [element, id] of Object.entries(rows)) controls.bindChoice($(element), id);
// A tilt turns around the middle of the sound, a filter works from its edge: the cutoff goes to where it is of use, and back.
// Together with the choice itself it is one step to undo
let edge = 16000;
$('filterMode').addEventListener('click', e => {
  const to = Number(e.target.closest('[data-val]')?.dataset.val ?? -1), from = Math.round(state.params.filter_mode ?? 0);
  if (to < 0 || to === from) return;
  controls.begin('filter_cutoff');
  if (to === 3 && state.params.filter_cutoff > 5000) { edge = state.params.filter_cutoff; controls.set('filter_cutoff', 1000); }
  else if (from === 3 && to === 0 && state.params.filter_cutoff === 1000) controls.set('filter_cutoff', edge);
}, true);
$('filterMode').addEventListener('click', () => controls.end('filter_cutoff'));
const lists = {
  shakeDiv: 'shake_div', materialSelect: 'material_preset', tuningSelect: 'tuning_mode', voiceLimit: 'voice_limit', micConfig: 'mic_config', roomSurface: 'room_surface',
  spaceSelect: 'space', ringMethod: 'ring_method', ringStart: 'ring_start', ringDiv: 'ring_div'
};
for (const [element, id] of Object.entries(lists)) controls.bindSelect($(element), id);
const switches = { shakeSync: 'shake_sync', limiter: 'limiter_on', ringSync: 'ring_sync', techniqueKeys: 'technique_keys' };
for (const [element, id] of Object.entries(switches)) controls.bindToggle($(element), id);

const mixSlider = $('sampleMixSlider');
mixSlider.addEventListener('pointerdown', () => controls.begin('sample_mix'));
mixSlider.addEventListener('pointerup', () => controls.end('sample_mix'));
mixSlider.addEventListener('input', () => controls.set('sample_mix', Number(mixSlider.value)));
mixSlider.addEventListener('dblclick', () => controls.change('sample_mix', params.sample_mix.def));

const tips = {
  shakeSync: 'One stroke for every division of the host’s tempo.', ringSync: 'One bell for every division of the host’s tempo.',
  limiter: 'Glues the bells together and keeps the peaks below full level.', resetCamBtn: 'Back to the first view of the room.', techniqueKeys: 'The keys C0 to A♯0 choose the technique and make no sound.',
  presetBtn: 'Opens the preset browser.', savePresetBtn: 'Keeps this sound as a preset of your own.', randomPresetBtn: 'Picks one of the presets in this list.',
  randomBellBtn: 'Forges a new bell. Undo brings the old one back.', undoBtn: 'Undo (Ctrl or Cmd + Z)', redoBtn: 'Redo (Ctrl or Cmd + Shift + Z)',
  compareBtn: 'Switches between two versions of the sound. Right-click copies this one to the other.', panicBtn: 'All sound off.',
  sampleMixSlider: 'The balance between the bell model and the recordings. Double-click for the usual value.', mtsToggle: 'Follows an MTS-ESP tuning master when one is running.',
  mpeToggle: 'Each note bends and shakes on its own.', phoneToggle: 'Listens for OSC messages from your network while this is on.', separateToggle: 'Off: every bell plays through the main output.',
  modPill: 'The mod wheel.', atPill: 'The strongest pressure on any key.'
};
for (const [id, text] of Object.entries(tips)) controls.addTip($(id), () => ({ title: '', text }));

/** What can't be heard at the moment is drawn faint, and its tooltip says why */
function showIdle() {
  const p = state.params, c = id => Math.round(p[id] ?? 0), idle = {};
  const off = (why, ...ids) => ids.forEach(id => { idle[id] ??= why; });
  const technique = c('technique'), source = c('shake_source');
  const shaking = ['shake_rate', 'shake_max_count', 'shake_intensity', 'shake_humanize', 'shake_taper', 'shake_algo', 'shake_div', 'shake_sync'];
  if (technique > 1) off('the technique on the Tower page strikes only once', 'shake_source', ...shaking);
  if (source === 0) off('every key gives a single strike', ...shaking);
  if (source === 2 || source === 3) off('the shaking lasts as long as the wheel or the pressure', 'shake_max_count', 'shake_taper');
  if (c('shake_algo') === 1) off('the pendulum finds its own force', 'shake_taper');
  if (c('shake_sync')) off('the rate follows the host', 'shake_rate'); else off('Sync is off', 'shake_div');
  if (technique === 1) off('Let Vibrate never damps', 'hand_damp');
  if (p.sample_mix < 0.5) off('the recordings are turned down', 'strike_hardness', 'sample_pitch_offset', 'sample_decay', 'sample_bank');
  if (tower.hasOwnBells()) off('your own recordings are playing', 'sample_bank');
  if (c('bell_set') > 0) off('the set of bells on the Tower page brings its own partials', 'material_preset');
  if (!pictures.hasTierce()) off('these bells have no tierce', 'tierce_tune');
  if (tower.tuningName() !== 'Standard') off('a scale is loaded on the Tower page', 'tuning_mode');
  if (p.warble_depth < 0.1) off('Warble is at zero', 'warble_rate');
  if (technique > 8) off('the technique swings in its own way', 'doppler_rate', 'doppler_mix');
  if (p.doppler_amount < 0.2) off('Swing is at zero', 'doppler_rate', 'doppler_mix');
  const tail = ['reverb_decay', 'reverb_damp', 'reverb_predelay', 'reverb_shimmer'];
  if (c('space') > 0 && (c('space') < 5 || tower.hasOwnSpace())) off('the recorded space has its own tail', ...tail);
  if (p.reverb_mix < 0.1) off('Room Mix is at zero', ...tail);
  if (!c('ring_method')) off('no method is chosen', 'ring_start', 'ring_gap', 'ring_tenor', 'ring_striking', 'ring_sync', 'ring_div');
  if (c('ring_sync')) off('the bells follow the host', 'ring_gap'); else off('Sync is off', 'ring_div');
  $('resonanceKnob').hidden = c('filter_mode') === 3;
  $('tiltKnob').hidden = c('filter_mode') !== 3;
  controls.setIdle(idle);
}

function sync(id, value, many = false) {
  controls.sync(id, value);
  pictures.sync(id);
  tower.sync(id, value);
  if (id === 'sample_mix') mixSlider.value = String(value);
  if (id === 'bell_count') room?.setBellCount(bellCount());
  if (id === 'lighting') room?.setLighting(Math.round(value));
  if (many) return;
  if (id === 'base_octave' || id === 'tuning_mode' || id === 'bell_count') showBells();
  if (/^(bell_set|material_preset|sample_bank|sample_mix|reverb_shimmer)$/.test(id)) showMetal();
  showIdle();
}

function applyAll(values) {
  for (const [id, value] of Object.entries(values)) {
    if (id === '_currentPreset') {
      presets.setCurrent(value);
      continue;
    }
    state.params[id] = value;
    sync(id, value, true);
  }
  showBells();
  showMetal();
  showIdle();
}

// ---- Undo, redo, A and B. The new values come back with paramsSync
$('undoBtn').onclick = () => invokeNative('command', 'undo');
$('redoBtn').onclick = () => invokeNative('command', 'redo');
$('compareBtn').onclick = () => invokeNative('command', 'compare');
$('compareBtn').addEventListener('contextmenu', e => {
  const other = $('compareBtn').children[0].classList.contains('on') ? 'B' : 'A';
  controls.showMenu(e.clientX, e.clientY, [[`Copy this sound to ${other}`, () => invokeNative('command', 'copyToOther')]]);
});
window.addEventListener('keydown', e => {
  if (!(e.metaKey || e.ctrlKey) || e.altKey || e.target.matches('input')) return;
  const key = e.key.toLowerCase();
  if (key !== 'z' && key !== 'y') return;
  e.preventDefault();
  invokeNative('command', key === 'y' || e.shiftKey ? 'redo' : 'undo');
});
$('panicBtn').onclick = () => invokeNative('panic');

$('randomBellBtn').onclick = async () => {
  const values = await invokeNative('randomizeBell');
  if (values) applyAll(values);
};
// ================================================================ What the plugin tells, up to sixty times a second
const strikes = new Array(16).fill(-1), wasHeld = new Array(16).fill(false);
let lit = new Set(), soundingUntil = 0, levels = [0, 0];
function onLive(data) {
  const now = performance.now();
  let struck = false, noteOn = false, velocity = 0;
  const nowLit = new Set();
  data.bells.forEach((bell, i) => {
    const [count, held, force, energy, note] = bell;
    if (strikes[i] >= 0 && count > strikes[i]) {
      struck = true;
      velocity = Math.max(velocity, force);
      if (!wasHeld[i]) noteOn = true;
    }
    strikes[i] = count;
    wasHeld[i] = !!held;
    if (held || energy > 0.25) nowLit.add(note);
    bellButtons[i].classList.toggle('ringing', !!held || energy > 0.1);
  });
  for (const note of lit) if (!nowLit.has(note)) keys.get(note)?.classList.remove('lit');
  for (const note of nowLit) keys.get(note)?.classList.add('lit');
  lit = nowLit;
  if (data.voices > 0) soundingUntil = now + 250;

  room?.syncFromDSP(data.bells.map(([count, held, vel, energy, midi]) => ({ strikes: count, held, vel, energy, midi })));
  tower.live(data);
  recorder.live(data);
  // The strokes of the picture belong to a key press, so its force stays until the next one
  pictures.live({ strike: struck, note: noteOn, velocity: noteOn ? velocity : 0, sounding: now < soundingUntil, mod: data.modWheel, touch: data.polyAT, bpm: data.bpm });
  $('undoBtn').disabled = !data.canUndo;
  $('redoBtn').disabled = !data.canRedo;
  $('compareBtn').children[0].classList.toggle('on', !data.showsB);
  $('compareBtn').children[1].classList.toggle('on', !!data.showsB);
  $('modBar').style.transform = `scaleX(${clamp(data.modWheel, 0, 1)})`;
  $('atBar').style.transform = `scaleX(${clamp(data.polyAT, 0, 1)})`;
  $('voiceCount').textContent = data.voices;
  levels = [data.peakL, data.peakR].map((peak, i) => Math.max(peak, levels[i] * 0.88));
  // In decibels, from -48 to 0
  [$('meterL'), $('meterR')].forEach((meter, i) => {
    meter.style.setProperty('--level', `${clamp(100 + 100 / 48 * 20 * Math.log10(Math.max(1e-5, levels[i])), 0, 100).toFixed(1)}%`);
  });
}

if (hasJuce) {
  const { backend } = window.__JUCE__;
  backend.addEventListener('dspState', data => { if (data) onLive(data); });
  backend.addEventListener('extras', extras => { tower.setExtras(extras); recorder.setSettings(extras?.settings); showBells(); showIdle(); });
  backend.addEventListener('paramsSync', values => { if (values) applyAll(values); });
}

let lastFrame = 0;
(function frame(now) {
  lastFrame = performance.now();
  controls.frame(now);
  requestAnimationFrame(frame);
})(performance.now());
// Some hosts give a covered window no frames at all: the pictures still follow, a little slower
setInterval(() => { if (performance.now() - lastFrame > 250) controls.frame(performance.now()); }, 125);

(async function boot() {
  const query = new URLSearchParams(location.search);
  const start = await invokeNative('getInitialState');
  useRanges(start?.ranges);
  pictures.setBells(start?.materials, start?.bellSets);
  presets.setLibrary(start?.library || await (await fetch('./demo-presets.json').catch(() => null))?.json().catch(() => null) || { presets: [{ id: '0', name: 'Classic Bell Room (Vel Shake)', category: 'Version 1', note: '' }], favourites: [], recent: [] });
  if (start?.version) $('version').textContent = start.version;
  tower.setExtras(start?.extras);
  recorder.setSettings(start?.extras?.settings);
  applyAll({ ...state.params, ...(start?.params || {}), _currentPreset: start?.currentPreset || '0' });
  const wanted = query.get('page') || start?.page;
  if (wanted && wanted !== 'stage') showPage(wanted, false);
  if (query.get('demo') === '1') demo();
  invokeNative('command', 'ready');
})();

/** In a browser: a C5 every few seconds, so that everything that moves can be seen */
function demo() {
  const count = new Array(16).fill(0), energy = new Array(16).fill(0);
  let t = 0;
  setInterval(() => {
    const beat = t++ % 240, on = beat < 150;
    if (beat < 60 && beat % 8 === 0) { count[0]++; energy[0] = 1; }
    energy[0] *= 0.95;
    onLive({
      bells: count.map((c, i) => [c, on && i === 0 ? 1 : 0, 0.8, energy[i], tableNotes[i]]), modWheel: 0, polyAT: 0, voices: on ? 1 : 0,
      peakL: energy[0] * 0.5, peakR: energy[0] * 0.4, bpm: 120, canUndo: true, canRedo: false, showsB: false, ringBells: '', ringRow: 0, take: [false, count[0], t / 60], asWritten: false
    });
  }, 16);
}
