import { BellScene } from './scene.js';
import { BellGestures } from './gestures.js';
import { setUpTower } from './tower.js';

const colors = [
  '#c96156', '#d28c42', '#c5ac45', '#7e9c57', '#539b90', '#619bbd', '#8782b4', '#b77d99',
  '#d99082', '#d4a66a', '#b9b95a', '#83a883', '#6bb4bd', '#7f91cf', '#ab8fc7', '#d590b3'
];
const scaleMidiC5 = [72, 74, 76, 77, 79, 81, 83, 84, 86, 88, 89, 91, 93, 95, 96, 98];
const noteNames = ['C', 'C♯', 'D', 'E♭', 'E', 'F', 'F♯', 'G', 'A♭', 'A', 'B♭', 'B'];
const tuningNames = ['EQUAL TEMPERAMENT', 'JUST INTONATION', 'PYTHAGOREAN', 'QUARTER-COMMA MEANTONE', 'SEPTIMAL JUST'];

// Native JUCE 8 bridge
const hasJuce = !!(window.__JUCE__ && window.__JUCE__.backend);
const pendingPromises = new Map();
let nextPromiseId = 0;

if (hasJuce) {
  window.__JUCE__.backend.addEventListener('__juce__complete', ({ promiseId, result }) => {
    const p = pendingPromises.get(promiseId);
    if (p) {
      pendingPromises.delete(promiseId);
      p.resolve(result);
    }
  });
}

function invokeNative(name, ...args) {
  if (!hasJuce) return Promise.resolve(null);
  const promiseId = nextPromiseId++;
  const promise = new Promise((resolve) => pendingPromises.set(promiseId, { resolve }));
  window.__JUCE__.backend.emitEvent('__juce__invoke', { name, params: args, resultId: promiseId });
  return promise;
}

const state = {
  params: {},
  presets: [],
  currentPreset: 0,
  knobs: new Map()
};

function bellMidiNote(bellIdx) {
  return scaleMidiC5[bellIdx % scaleMidiC5.length];
}

function noteName(note) {
  return `${noteNames[((note % 12) + 12) % 12]}${Math.floor(note / 12) - 1}`;
}

function formatKnobValue(val, step, unit, format) {
  if (format === 'note') return noteName(Math.round(val));
  const decimals = step < 0.05 ? 2 : step < 1 ? 1 : 0;
  const num = Number(val).toFixed(decimals);
  return unit ? `${num} ${unit}` : num;
}

function setParamLocalAndHost(id, val, notifyHost = true) {
  state.params[id] = val;
  if (notifyHost) invokeNative('setParam', id, val);
  syncUIElement(id, val);
}

// Build interactive brass rotary knobs
function initKnobs() {
  document.querySelectorAll('.knob-slot').forEach(slot => {
    const id = slot.dataset.param;
    const label = slot.dataset.label;
    const min = parseFloat(slot.dataset.min);
    const max = parseFloat(slot.dataset.max);
    const step = parseFloat(slot.dataset.step);
    const def = parseFloat(slot.dataset.def);
    const unit = slot.dataset.unit || '';
    const format = slot.dataset.format;

    const wrap = document.createElement('div');
    wrap.className = 'knob-widget';
    wrap.innerHTML = `
      <svg class="knob-svg" viewBox="0 0 48 48">
        <circle cx="24" cy="24" r="19" fill="none" stroke="rgba(255,255,255,0.09)" stroke-width="3.5"
          stroke-dasharray="89.5 120" stroke-dashoffset="-15" transform="rotate(135 24 24)" stroke-linecap="round"/>
        <circle class="knob-arc" cx="24" cy="24" r="19" fill="none" stroke="#e4be6f" stroke-width="3.5"
          stroke-dasharray="0 120" transform="rotate(135 24 24)" stroke-linecap="round"/>
        <circle cx="24" cy="24" r="14" fill="#1a2620" stroke="rgba(228,190,111,0.4)" stroke-width="1.2"/>
        <line class="knob-needle" x1="24" y1="24" x2="24" y2="12" stroke="#ffecc3" stroke-width="2" stroke-linecap="round"/>
      </svg>
      <span class="knob-title">${label}</span>
      <span class="knob-val">${formatKnobValue(def, step, unit, format)}</span>
    `;
    slot.replaceWith(wrap);

    const arc = wrap.querySelector('.knob-arc');
    const needle = wrap.querySelector('.knob-needle');
    const valEl = wrap.querySelector('.knob-val');

    const updateVisual = (v) => {
      const norm = Math.max(0, Math.min(1, (v - min) / (max - min)));
      const arcLen = norm * 89.5;
      arc.setAttribute('stroke-dasharray', `${arcLen} 120`);
      const angle = -135 + norm * 270;
      needle.setAttribute('transform', `rotate(${angle} 24 24)`);
      valEl.textContent = formatKnobValue(v, step, unit, format);
    };

    state.knobs.set(id, { min, max, step, def, unit, updateVisual });
    state.params[id] = def;
    updateVisual(def);

    let dragging = false;
    let startY = 0;
    let startNorm = 0;

    wrap.addEventListener('pointerdown', e => {
      if (e.button !== 0) return;
      e.preventDefault();
      dragging = true;
      startY = e.clientY;
      const cur = state.params[id] ?? def;
      startNorm = (cur - min) / (max - min);
      wrap.setPointerCapture(e.pointerId);
      invokeNative('beginGesture', id);
    });

    wrap.addEventListener('pointermove', e => {
      if (!dragging) return;
      const dy = startY - e.clientY;
      const sens = e.shiftKey ? 450 : 165;
      const norm = Math.max(0, Math.min(1, startNorm + dy / sens));
      let val = min + norm * (max - min);
      val = Math.round(val / step) * step;
      val = Math.max(min, Math.min(max, val));
      setParamLocalAndHost(id, val, true);
    });

    const endDrag = () => {
      if (!dragging) return;
      dragging = false;
      invokeNative('endGesture', id);
    };
    wrap.addEventListener('pointerup', endDrag);
    wrap.addEventListener('pointercancel', endDrag);
    wrap.addEventListener('dblclick', () => {
      invokeNative('beginGesture', id);
      setParamLocalAndHost(id, def, true);
      invokeNative('endGesture', id);
    });
    wrap.addEventListener('wheel', e => {
      e.preventDefault();
      const dir = e.deltaY < 0 ? 1 : -1;
      const cur = state.params[id] ?? def;
      const delta = (max - min) * (e.shiftKey ? 0.01 : 0.04) * dir;
      let val = Math.round((cur + delta) / step) * step;
      val = Math.max(min, Math.min(max, val));
      invokeNative('beginGesture', id);
      setParamLocalAndHost(id, val, true);
      invokeNative('endGesture', id);
    }, { passive: false });
  });
}

// Interactive 8-Partial Harmonic Sculptor Canvas
const partialLabels = ['Hum', 'Prime', 'Tierce', 'Quint', 'Super5', 'Upper', 'Shim', 'Air'];
const partialCanvas = document.getElementById('partialCanvas');
const pCtx = partialCanvas.getContext('2d');
let draggingPartial = -1;

function drawPartials() {
  const w = partialCanvas.width;
  const h = partialCanvas.height;
  pCtx.clearRect(0, 0, w, h);

  // Grid lines
  pCtx.strokeStyle = 'rgba(255,255,255,0.06)';
  pCtx.lineWidth = 1;
  for (const frac of [0.33, 0.66]) {
    const y = h - 22 - (h - 32) * frac;
    pCtx.beginPath();
    pCtx.moveTo(8, y);
    pCtx.lineTo(w - 8, y);
    pCtx.stroke();
  }

  const slotW = (w - 20) / 8;
  for (let i = 0; i < 8; i++) {
    const id = `partial_${i + 1}`;
    const val = state.params[id] ?? 50;
    const norm = Math.max(0, Math.min(1, val / 150));
    const barW = slotW - 14;
    const barH = Math.max(3, norm * (h - 34));
    const x = 10 + i * slotW + 7;
    const y = h - 22 - barH;

    const grad = pCtx.createLinearGradient(0, y, 0, h - 22);
    grad.addColorStop(0, '#ffe39c');
    grad.addColorStop(1, '#7c5d26');
    pCtx.fillStyle = grad;
    pCtx.beginPath();
    pCtx.roundRect(x, y, barW, barH, [4, 4, 0, 0]);
    pCtx.fill();

    pCtx.fillStyle = '#dce2d9';
    pCtx.font = '10px ui-monospace, monospace';
    pCtx.textAlign = 'center';
    pCtx.fillText(partialLabels[i], x + barW / 2, h - 6);

    pCtx.fillStyle = '#e4be6f';
    pCtx.fillText(`${Math.round(val)}%`, x + barW / 2, Math.max(11, y - 4));
  }
}

function updatePartialFromPointer(e) {
  const rect = partialCanvas.getBoundingClientRect();
  const x = (e.clientX - rect.left) * (partialCanvas.width / rect.width);
  const y = (e.clientY - rect.top) * (partialCanvas.height / rect.height);
  const slotW = (partialCanvas.width - 20) / 8;
  const idx = draggingPartial >= 0 ? draggingPartial : Math.max(0, Math.min(7, Math.floor((x - 10) / slotW)));
  const norm = Math.max(0, Math.min(1, (partialCanvas.height - 22 - y) / (partialCanvas.height - 34)));
  const val = Math.round(norm * 150);
  setParamLocalAndHost(`partial_${idx + 1}`, val, true);
  drawPartials();
  return idx;
}

partialCanvas.addEventListener('pointerdown', e => {
  e.preventDefault();
  partialCanvas.setPointerCapture(e.pointerId);
  const rect = partialCanvas.getBoundingClientRect();
  const x = (e.clientX - rect.left) * (partialCanvas.width / rect.width);
  const slotW = (partialCanvas.width - 20) / 8;
  draggingPartial = Math.max(0, Math.min(7, Math.floor((x - 10) / slotW)));
  invokeNative('beginGesture', `partial_${draggingPartial + 1}`);
  updatePartialFromPointer(e);
});
partialCanvas.addEventListener('pointermove', e => {
  if (draggingPartial >= 0) updatePartialFromPointer(e);
});
const endPartial = () => {
  if (draggingPartial >= 0) {
    invokeNative('endGesture', `partial_${draggingPartial + 1}`);
    draggingPartial = -1;
  }
};
partialCanvas.addEventListener('pointerup', endPartial);
partialCanvas.addEventListener('pointercancel', endPartial);

// Bind Pill Groups & Selects
function bindPillGroup(containerId, paramId) {
  const el = document.getElementById(containerId);
  if (!el) return;
  el.querySelectorAll('.pill').forEach(btn => {
    btn.addEventListener('click', () => {
      const v = parseInt(btn.dataset.val, 10);
      invokeNative('beginGesture', paramId);
      setParamLocalAndHost(paramId, v, true);
      invokeNative('endGesture', paramId);
    });
  });
}

function bindSelect(selectId, paramId) {
  const sel = document.getElementById(selectId);
  if (!sel) return;
  sel.addEventListener('change', () => {
    invokeNative('beginGesture', paramId);
    setParamLocalAndHost(paramId, parseInt(sel.value, 10), true);
    invokeNative('endGesture', paramId);
  });
}

// 3D Stage Setup
const bellGrid = document.getElementById('bellGrid');
for (let i = 0; i < 16; i++) {
  const btn = document.createElement('button');
  btn.className = 'bell';
  btn.style.setProperty('--bell-color', colors[i]);
  btn.innerHTML = `<span class="bell-label"><b>${i + 1}</b><span class="pitch"></span></span>`;
  bellGrid.append(btn);
}
const bellButtons = [...bellGrid.querySelectorAll('.bell')];

let room = null;
const stage = document.getElementById('stage');

const gestures = new BellGestures({
  strike: (bellIdx, vel) => {
    room?.strike(bellIdx, vel);
    const midi = bellMidiNote(bellIdx);
    const activeBell = gestures.pointers.size && [...gestures.pointers.values()].some(p => p.bell === bellIdx);
    if (activeBell && room?.bells[bellIdx]?.energy > 0.72) {
      invokeNative('guiShake', bellIdx, midi, vel);
    } else {
      invokeNative('guiNoteOn', bellIdx, midi, vel);
    }
  },
  grab: (bellIdx, hand) => {
    room?.grab(bellIdx, hand);
  },
  move: (...args) => room?.move(...args),
  release: (bellIdx, hand) => {
    room?.release(bellIdx, hand);
    invokeNative('guiNoteOff', bellIdx, bellMidiNote(bellIdx));
  }
});

bellButtons.forEach((btn, n) => {
  btn.addEventListener('pointerdown', e => {
    if (e.button !== 0 && e.pointerType === 'mouse') return;
    e.preventDefault();
    const vel = e.shiftKey ? 0.35 : 0.85;
    if (gestures.down(e.pointerId, n, e.clientX, e.clientY, e.timeStamp, vel)) {
      try { btn.setPointerCapture(e.pointerId); } catch {}
    }
  });
  btn.addEventListener('pointermove', e => {
    if (gestures.pointers.has(e.pointerId)) {
      e.preventDefault();
      gestures.motion(e.pointerId, e.clientX, e.clientY, e.timeStamp);
    }
  });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
    btn.addEventListener(type, e => gestures.up(e.pointerId));
  }
  btn.addEventListener('contextmenu', e => e.preventDefault());
});

// Orbit & Zoom on empty stage
const camPointers = new Map();
stage.addEventListener('pointerdown', e => {
  if (!room || e.target.closest('.bell')) return;
  if (e.button !== 0 && e.button !== 2) return;
  e.preventDefault();
  camPointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
  try { stage.setPointerCapture(e.pointerId); } catch {}
});
stage.addEventListener('pointermove', e => {
  const prev = camPointers.get(e.pointerId);
  if (!prev) return;
  room?.orbit((prev.x - e.clientX) * 0.006, (e.clientY - prev.y) * 0.004);
  camPointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
});
for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
  stage.addEventListener(type, e => camPointers.delete(e.pointerId));
}
stage.addEventListener('wheel', e => {
  e.preventDefault();
  room?.zoom(Math.exp(-e.deltaY * 0.0015));
}, { passive: false });
stage.addEventListener('contextmenu', e => e.preventDefault());

try {
  room = new BellScene(stage, bellButtons, colors, (msg) => {
    document.getElementById('statusText').textContent = msg;
  });
} catch {
  document.getElementById('statusText').textContent = '2D Fallback Mode';
}

// Page Tabs
const tabStage = document.getElementById('tabStage');
const tabForge = document.getElementById('tabForge');
const tabTower = document.getElementById('tabTower');
const tabAbout = document.getElementById('tabAbout');
const pageStage = document.getElementById('pageStage');
const pageForge = document.getElementById('pageForge');
const pageTower = document.getElementById('pageTower');
const pageAbout = document.getElementById('pageAbout');

function showPage(which) {
  const isStage = which === 'stage';
  const isForge = which === 'forge';
  const isTower = which === 'tower';
  const isAbout = which === 'about';
  tabStage.classList.toggle('active', isStage);
  tabForge.classList.toggle('active', isForge);
  tabTower.classList.toggle('active', isTower);
  tabAbout.classList.toggle('active', isAbout);
  for (const tab of [tabStage, tabForge, tabTower, tabAbout]) tab.setAttribute('aria-selected', String(tab.classList.contains('active')));
  pageStage.classList.toggle('active', isStage);
  pageForge.classList.toggle('active', isForge);
  pageTower.classList.toggle('active', isTower);
  pageAbout.classList.toggle('active', isAbout);
  room?.setVisible(isStage);
  if (isStage) setTimeout(() => room?.resize(), 20);
  else if (isForge) { drawPartials(); drawMicRoom(); }
  else if (isTower) tower.draw();
}
tabStage.onclick = () => showPage('stage');
tabForge.onclick = () => showPage('forge');
tabTower.onclick = () => showPage('tower');
tabAbout.onclick = () => showPage('about');

document.querySelectorAll('[data-url]').forEach(btn => {
  btn.addEventListener('click', () => {
    const url = btn.dataset.url;
    if (!url) return;
    if (hasJuce) invokeNative('openExternalUrl', url);
    else window.open(url, '_blank', 'noopener,noreferrer');
  });
});

// Audition Keyboard on Bell Forge Page
const auditionKeys = document.getElementById('auditionKeys');
for (let i = 0; i < 13; i++) {
  const midi = 60 + i;
  const pc = midi % 12;
  const isSharp = [1, 3, 6, 8, 10].includes(pc);
  const oct = Math.floor(midi / 12) - 1;
  const key = document.createElement('button');
  key.className = `aud-key ${isSharp ? 'sharp' : ''}`;
  key.textContent = `${noteNames[pc]}${oct}`;
  key.addEventListener('pointerdown', e => {
    e.preventDefault();
    key.classList.add('active');
    invokeNative('guiNoteOn', i % 8, midi, e.shiftKey ? 0.35 : 0.88);
  });
  const rel = () => {
    if (!key.classList.contains('active')) return;
    key.classList.remove('active');
    invokeNative('guiNoteOff', i % 8, midi);
  };
  key.addEventListener('pointerup', rel);
  key.addEventListener('pointerleave', rel);
  key.addEventListener('pointercancel', rel);
  auditionKeys.append(key);
}

const auditionShakeBtn = document.getElementById('auditionShakeBtn');
let shakeAudTimer = 0;
auditionShakeBtn.addEventListener('pointerdown', e => {
  e.preventDefault();
  auditionShakeBtn.classList.add('active');
  invokeNative('guiNoteOn', 0, 72, 0.96);
  shakeAudTimer = setInterval(() => invokeNative('guiShake', 0, 72, 0.85), 140);
});
const stopAudShake = () => {
  if (!auditionShakeBtn.classList.contains('active')) return;
  auditionShakeBtn.classList.remove('active');
  clearInterval(shakeAudTimer);
  invokeNative('guiNoteOff', 0, 72);
};
auditionShakeBtn.addEventListener('pointerup', stopAudShake);
auditionShakeBtn.addEventListener('pointerleave', stopAudShake);
auditionShakeBtn.addEventListener('pointercancel', stopAudShake);

// Visual material sync helper
function updateBellVisualMaterial() {
  const matIdx = Math.round(state.params.material_preset ?? 0);
  const bankIdx = Math.round(state.params.sample_bank ?? 0);
  const sampleMix = state.params.sample_mix ?? 60;
  let style = 'brass';
  if (sampleMix > 75) {
    style = bankIdx === 1 ? 'crystal' : bankIdx === 2 ? 'bronze' : 'brass';
  } else {
    const map = ['brass', 'crystal', 'bronze', 'brass', 'tibetan_gold', 'sleigh_silver', 'tibetan_gold', 'sleigh_silver', 'dark_iron', 'celestial'];
    style = map[matIdx] || 'brass';
  }
  const bellSet = Math.round(state.params.bell_set ?? 0);
  if (bellSet > 0) style = ['brass', 'bronze', 'bronze', 'brass', 'crystal', 'sleigh_silver', 'dark_iron', 'tibetan_gold'][bellSet - 1];
  if ((state.params.reverb_shimmer ?? 0) > 40) style = 'celestial';
  room?.setBellAppearance(style);
}

function updateBellLabels() {
  const oct = Math.round(state.params.base_octave ?? 0);
  const tuning = Math.round(state.params.tuning_mode ?? 0);
  bellButtons.forEach((btn, idx) => {
    const midi = bellMidiNote(idx) + oct * 12;
    const name = `${noteNames[((midi % 12) + 12) % 12]}${Math.floor(midi / 12) - 1}`;
    btn.querySelector('.pitch').textContent = name;
  });
  document.getElementById('tuningReadout').textContent = `${tuningNames[tuning] || 'EQUAL'} · OCT ${oct >= 0 ? '+' + oct : oct}`;
}

function syncUIElement(id, val) {
  if (state.knobs.has(id)) {
    state.knobs.get(id).updateVisual(val);
  }

  const pillMap = {
    shake_source: 'shakeSourcePills',
    shake_algo: 'shakeAlgoPills',
    sample_bank: 'sampleBankPills',
    clapper_type: 'clapperPills',
    filter_mode: 'filterModePills',
    bell_set: 'bellSetPills',
    technique: 'techniquePills'
  };
  if (pillMap[id]) {
    const intVal = Math.round(val);
    document.querySelectorAll(`#${pillMap[id]} .pill`).forEach(p => {
      p.classList.toggle('active', parseInt(p.dataset.val, 10) === intVal);
    });
  }

  if (id === 'shake_div') document.getElementById('syncDivSelect').value = String(Math.round(val));
  if (id === 'material_preset') document.getElementById('materialSelect').value = String(Math.round(val));
  if (id === 'mic_config') { document.getElementById('micConfigSelect').value = String(Math.round(val)); drawMicRoom(); }
  if (id === 'room_surface') { document.getElementById('roomSurfaceSelect').value = String(Math.round(val)); drawMicRoom(); }
  if (id === 'mic_distance' || id === 'mic_pan' || id === 'mic_height' || id === 'reverb_size') drawMicRoom();
  if (id === 'tuning_mode') { document.getElementById('tuningSelect').value = String(Math.round(val)); updateBellLabels(); }
  if (id === 'base_octave') updateBellLabels();
  if (id === 'voice_limit') document.getElementById('voiceLimitSelect').value = String(Math.round(val));
  if (id === 'shake_sync') document.getElementById('syncToggle').classList.toggle('active', val >= 0.5);
  if (id === 'limiter_on') {
    const btn = document.getElementById('limiterToggle');
    const on = val >= 0.5;
    btn.classList.toggle('active', on);
    btn.textContent = on ? 'LIMITER ON' : 'LIMITER OFF';
  }
  if (id === 'sample_mix') {
    document.getElementById('sampleMixSlider').value = String(val);
    document.getElementById('sampleMixReadout').textContent = `${Math.round(val)}% SAMPLE`;
  }
  if (id === 'bell_count') {
    const choice = Math.round(val);
    document.querySelectorAll('#bellCountGroup .seg-btn').forEach(b => {
      b.classList.toggle('active', parseInt(b.dataset.count, 10) === choice);
    });
    room?.setBellCount(choice === 1 ? 12 : choice === 2 ? 16 : 8);
  }
  if (id === 'lighting') {
    const light = Math.round(val);
    const btn = document.getElementById('lightBtn');
    btn.textContent = light === 1 ? '🕯' : '☀';
    btn.classList.toggle('active', light === 1);
    room?.setLighting(light);
  }
  tower.sync(id, val);
  if (id.startsWith('partial_')) drawPartials();
  if (id === 'bell_set' || id === 'material_preset' || id === 'sample_bank' || id === 'sample_mix' || id === 'reverb_shimmer') {
    updateBellVisualMaterial();
  }
}

function applyAllParams(paramsObj) {
  for (const [id, val] of Object.entries(paramsObj)) {
    if (id === '_currentPreset') {
      state.currentPreset = Math.round(val);
      document.getElementById('presetSelect').value = String(state.currentPreset);
      continue;
    }
    state.params[id] = val;
    syncUIElement(id, val);
  }
  drawPartials();
  drawMicRoom();
  updateBellLabels();
  updateBellVisualMaterial();
}

// Interactive 2D Virtual Room & Microphone Placement Pad
const micCanvas = document.getElementById('micRoomCanvas');
const micCtx = micCanvas.getContext('2d');
let draggingMic = false;

function drawMicRoom() {
  if (!micCtx) return;
  const w = micCanvas.width;
  const h = micCanvas.height;
  micCtx.clearRect(0, 0, w, h);

  const dist = state.params.mic_distance ?? 1.35;
  const pan = state.params.mic_pan ?? 0.0;
  const height = state.params.mic_height ?? 1.5;
  const cfg = Math.round(state.params.mic_config ?? 1);
  const surf = Math.round(state.params.room_surface ?? 0);
  const sizePct = state.params.reverb_size ?? 55;

  // Room surface tint
  const surfColors = ['#18241d', '#1c2228', '#1b211d', '#221b1e'];
  micCtx.fillStyle = surfColors[surf] || '#18241d';
  micCtx.fillRect(6, 6, w - 12, h - 12);

  // Outer room walls (shrink slightly visually as room size grows so user feels scale)
  micCtx.strokeStyle = 'rgba(228, 190, 111, 0.45)';
  micCtx.lineWidth = 1.5;
  micCtx.strokeRect(6, 6, w - 12, h - 12);

  // Subtle floor grid
  micCtx.strokeStyle = 'rgba(255,255,255,0.05)';
  micCtx.lineWidth = 1;
  for (let gx = 1; gx < 4; gx++) {
    const x = 6 + ((w - 12) * gx) / 4;
    micCtx.beginPath(); micCtx.moveTo(x, 6); micCtx.lineTo(x, h - 6); micCtx.stroke();
  }
  for (let gy = 1; gy < 3; gy++) {
    const y = 6 + ((h - 12) * gy) / 3;
    micCtx.beginPath(); micCtx.moveTo(6, y); micCtx.lineTo(w - 6, y); micCtx.stroke();
  }

  // Oak Bell Table at top center
  const srcX = w * 0.5;
  const srcY = 20;
  micCtx.fillStyle = '#5c3f26';
  micCtx.strokeStyle = '#c49b56';
  micCtx.fillRect(srcX - 30, srcY - 8, 60, 14);
  micCtx.strokeRect(srcX - 30, srcY - 8, 60, 14);
  micCtx.fillStyle = '#ffe5a8';
  micCtx.beginPath();
  micCtx.arc(srcX, srcY, 3.5, 0, Math.PI * 2);
  micCtx.fill();

  // Mic XY coordinates inside pad
  const padX = 16 + ((pan + 1) * 0.5) * (w - 32);
  const distNorm = Math.max(0, Math.min(1, (dist - 0.2) / 5.8));
  const padY = 30 + distNorm * (h - 44);

  // Early reflection rays (Left wall, Right wall, Back wall)
  micCtx.strokeStyle = 'rgba(130, 210, 165, 0.22)';
  micCtx.setLineDash([3, 3]);
  const rays = [
    [6, (srcY + padY) * 0.5],
    [w - 6, (srcY + padY) * 0.5],
    [(srcX + padX) * 0.5, h - 6]
  ];
  for (const [wx, wy] of rays) {
    micCtx.beginPath();
    micCtx.moveTo(srcX, srcY);
    micCtx.lineTo(wx, wy);
    micCtx.lineTo(padX, padY);
    micCtx.stroke();
  }
  micCtx.setLineDash([]);

  // Direct sound line
  micCtx.strokeStyle = 'rgba(228, 190, 111, 0.72)';
  micCtx.lineWidth = 1.4;
  micCtx.beginPath();
  micCtx.moveTo(srcX, srcY);
  micCtx.lineTo(padX, padY);
  micCtx.stroke();

  // Stereo mic capsules icon
  const capSpread = cfg === 0 ? 3 : cfg === 2 ? 12 : 7;
  micCtx.fillStyle = '#e4be6f';
  micCtx.strokeStyle = '#141c18';
  micCtx.lineWidth = 1.2;
  for (const dx of [-capSpread, capSpread]) {
    micCtx.beginPath();
    micCtx.arc(padX + dx, padY, 4.2, 0, Math.PI * 2);
    micCtx.fill();
    micCtx.stroke();
  }

  document.getElementById('micReadout').textContent =
    `${dist.toFixed(2)} m · X ${pan >= 0 ? '+' : ''}${pan.toFixed(2)} · H ${height.toFixed(2)} m · ${Math.round(sizePct)}%`;
}

function updateMicFromPointer(e) {
  const rect = micCanvas.getBoundingClientRect();
  const nx = Math.max(0, Math.min(1, (e.clientX - rect.left - 12) / Math.max(10, rect.width - 24)));
  const ny = Math.max(0, Math.min(1, (e.clientY - rect.top - 24) / Math.max(10, rect.height - 34)));
  const pan = Math.round((nx * 2 - 1) * 100) / 100;
  const dist = Math.round((0.2 + ny * 5.8) * 100) / 100;
  setParamLocalAndHost('mic_pan', pan, true);
  setParamLocalAndHost('mic_distance', dist, true);
  drawMicRoom();
}

micCanvas.addEventListener('pointerdown', e => {
  e.preventDefault();
  draggingMic = true;
  micCanvas.setPointerCapture(e.pointerId);
  invokeNative('beginGesture', 'mic_pan');
  invokeNative('beginGesture', 'mic_distance');
  updateMicFromPointer(e);
});
micCanvas.addEventListener('pointermove', e => {
  if (draggingMic) updateMicFromPointer(e);
});
const endMicDrag = () => {
  if (!draggingMic) return;
  draggingMic = false;
  invokeNative('endGesture', 'mic_pan');
  invokeNative('endGesture', 'mic_distance');
};
micCanvas.addEventListener('pointerup', endMicDrag);
micCanvas.addEventListener('pointercancel', endMicDrag);
micCanvas.addEventListener('dblclick', () => {
  invokeNative('beginGesture', 'mic_pan');
  invokeNative('beginGesture', 'mic_distance');
  setParamLocalAndHost('mic_pan', 0.0, true);
  setParamLocalAndHost('mic_distance', 1.35, true);
  invokeNative('endGesture', 'mic_pan');
  invokeNative('endGesture', 'mic_distance');
  drawMicRoom();
});
micCanvas.addEventListener('wheel', e => {
  e.preventDefault();
  const cur = state.params.mic_height ?? 1.5;
  const next = Math.max(0.3, Math.min(3.5, Math.round((cur + (e.deltaY < 0 ? 0.1 : -0.1)) * 20) / 20));
  invokeNative('beginGesture', 'mic_height');
  setParamLocalAndHost('mic_height', next, true);
  invokeNative('endGesture', 'mic_height');
}, { passive: false });

// Wire controls
const tower = setUpTower({ state, invokeNative, setParam: setParamLocalAndHost, applyAllParams, noteName, setLowPower: on => room?.setLowPower(on) });
initKnobs();
bindPillGroup('techniquePills', 'technique');
bindSelect('ringMethodSelect', 'ring_method');
bindSelect('ringStartSelect', 'ring_start');
bindSelect('ringDivSelect', 'ring_div');
bindSelect('spaceSelect', 'space');
bindPillGroup('shakeSourcePills', 'shake_source');
bindPillGroup('shakeAlgoPills', 'shake_algo');
bindPillGroup('sampleBankPills', 'sample_bank');
bindPillGroup('clapperPills', 'clapper_type');
bindPillGroup('filterModePills', 'filter_mode');
bindSelect('syncDivSelect', 'shake_div');
bindSelect('materialSelect', 'material_preset');
bindSelect('tuningSelect', 'tuning_mode');
bindSelect('voiceLimitSelect', 'voice_limit');
bindSelect('micConfigSelect', 'mic_config');
bindSelect('roomSurfaceSelect', 'room_surface');

document.getElementById('syncToggle').onclick = () => {
  const next = (state.params.shake_sync ?? 0) >= 0.5 ? 0 : 1;
  invokeNative('beginGesture', 'shake_sync');
  setParamLocalAndHost('shake_sync', next, true);
  invokeNative('endGesture', 'shake_sync');
};

document.getElementById('limiterToggle').onclick = () => {
  const next = (state.params.limiter_on ?? 1) >= 0.5 ? 0 : 1;
  invokeNative('beginGesture', 'limiter_on');
  setParamLocalAndHost('limiter_on', next, true);
  invokeNative('endGesture', 'limiter_on');
};

const sampleMixSlider = document.getElementById('sampleMixSlider');
sampleMixSlider.addEventListener('pointerdown', () => invokeNative('beginGesture', 'sample_mix'));
sampleMixSlider.addEventListener('input', () => setParamLocalAndHost('sample_mix', parseFloat(sampleMixSlider.value), true));
sampleMixSlider.addEventListener('pointerup', () => invokeNative('endGesture', 'sample_mix'));

document.querySelectorAll('#bellCountGroup .seg-btn').forEach(btn => {
  btn.onclick = () => {
    invokeNative('beginGesture', 'bell_count');
    setParamLocalAndHost('bell_count', parseInt(btn.dataset.count, 10), true);
    invokeNative('endGesture', 'bell_count');
  };
});

document.getElementById('lightBtn').onclick = () => {
  const next = Math.round(state.params.lighting ?? 0) === 1 ? 0 : 1;
  invokeNative('beginGesture', 'lighting');
  setParamLocalAndHost('lighting', next, true);
  invokeNative('endGesture', 'lighting');
};

document.getElementById('resetCamBtn').onclick = () => room?.resetView();
// Undo, redo and A/B. The new values come back with paramsSync
const undoBtn = document.getElementById('undoBtn');
const redoBtn = document.getElementById('redoBtn');
const compareBtn = document.getElementById('compareBtn');
undoBtn.onclick = () => invokeNative('command', 'undo');
redoBtn.onclick = () => invokeNative('command', 'redo');
compareBtn.onclick = () => invokeNative('command', 'compare');
compareBtn.addEventListener('contextmenu', async e => {
  e.preventDefault();
  const copyTo = compareBtn.children[0].classList.contains('on') ? 'B' : 'A';
  await invokeNative('command', 'copyToOther');
  document.getElementById('statusText').textContent = `Copied to ${copyTo}`;
});
window.addEventListener('keydown', e => {
  if (!(e.metaKey || e.ctrlKey) || e.altKey || e.target.matches('input[type="text"], input[type="number"], textarea')) return;
  const key = e.key.toLowerCase();
  if (key !== 'z' && key !== 'y') return;
  e.preventDefault();
  invokeNative('command', key === 'y' || e.shiftKey ? 'redo' : 'undo');
});
function showHistory({ canUndo, canRedo, showsB }) {
  undoBtn.disabled = !canUndo;
  redoBtn.disabled = !canRedo;
  compareBtn.children[0].classList.toggle('on', !showsB);
  compareBtn.children[1].classList.toggle('on', !!showsB);
}

document.getElementById('panicBtn').onclick = () => invokeNative('panic');

// Preset bar
const presetSelect = document.getElementById('presetSelect');
presetSelect.addEventListener('change', async () => {
  const idx = parseInt(presetSelect.value, 10);
  state.currentPreset = idx;
  const updated = await invokeNative('loadPreset', idx);
  if (updated) applyAllParams(updated);
});
document.getElementById('prevPreset').onclick = async () => {
  if (!state.presets.length) return;
  const idx = (state.currentPreset - 1 + state.presets.length) % state.presets.length;
  state.currentPreset = idx;
  presetSelect.value = String(idx);
  const updated = await invokeNative('loadPreset', idx);
  if (updated) applyAllParams(updated);
};
document.getElementById('nextPreset').onclick = async () => {
  if (!state.presets.length) return;
  const idx = (state.currentPreset + 1) % state.presets.length;
  state.currentPreset = idx;
  presetSelect.value = String(idx);
  const updated = await invokeNative('loadPreset', idx);
  if (updated) applyAllParams(updated);
};
document.getElementById('randomBellBtn').onclick = async () => {
  const updated = await invokeNative('randomizeBell');
  if (updated) applyAllParams(updated);
};

// Listen for 60Hz DSP telemetry & host automation
if (hasJuce) {
  window.__JUCE__.backend.addEventListener('dspState', data => {
    if (!data) return;
    room?.syncFromDSP(data.bells);
    tower.live(data);
    showHistory(data);

    if (data.bells) {
      for (let i = 0; i < bellButtons.length && i < data.bells.length; i++) {
        bellButtons[i].classList.toggle('ringing', !!data.bells[i].held || (data.bells[i].energy || 0) > 0.1);
      }
    }
    document.getElementById('modBar').style.width = `${Math.round((data.modWheel || 0) * 100)}%`;
    document.getElementById('atBar').style.width = `${Math.round((data.polyAT || 0) * 100)}%`;
    document.getElementById('voiceCount').textContent = String(data.voices || 0);
    document.getElementById('meterL').style.width = `${Math.min(100, Math.round((data.peakL || 0) * 105))}%`;
    document.getElementById('meterR').style.width = `${Math.min(100, Math.round((data.peakR || 0) * 105))}%`;
  });

  window.__JUCE__.backend.addEventListener('extras', extras => tower.setExtras(extras));

  window.__JUCE__.backend.addEventListener('paramsSync', changes => {
    if (changes) applyAllParams(changes);
  });
}

// Initial hydration
(async function boot() {
  const init = await invokeNative('getInitialState');
  if (init && init.presets) {
    state.presets = init.presets;
    presetSelect.innerHTML = '';
    for (const p of init.presets) {
      presetSelect.add(new Option(p.name, String(p.index)));
    }
    state.currentPreset = init.currentPreset || 0;
    presetSelect.value = String(state.currentPreset);
  }
  if (!init || !init.presets) {
    presetSelect.innerHTML = '<option value="0">Classic Bell Room (Vel Shake)</option>';
  }
  tower.setExtras(init?.extras);
  if (init && init.params) {
    applyAllParams(init.params);
  } else {
    drawPartials();
    drawMicRoom();
    updateBellLabels();
  }

  // Optional URL query params for deterministic preview/screenshot capture
  const qp = new URLSearchParams(window.location.search);
  const reqPage = qp.get('page');
  if (reqPage === 'forge' || reqPage === 'about' || reqPage === 'tower' || reqPage === 'stage') {
    showPage(reqPage);
  }
  if (qp.get('demo') === '1') {
    document.getElementById('modBar').style.width = '64%';
    document.getElementById('atBar').style.width = '42%';
    document.getElementById('voiceCount').textContent = '3';
    document.getElementById('meterL').style.width = '58%';
    document.getElementById('meterR').style.width = '54%';
    setTimeout(() => {
      if (!room) return;
      room.grab(1, 0);
      room.grab(6, 1);
      room.strike(1, 0.95);
      room.strike(6, 0.90);
      room.move(1, 24, -10, 14, 0);
      room.move(6, -22, 8, -12, 0);
      room.animate(performance.now());
    }, 1200);
  }
})();
