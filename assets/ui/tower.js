// The Tower page: bell sets, change ringing, the user's own sounds, tuning and settings.
import { noteName } from './params.js';
import { rem } from './controls.js';

const $ = id => document.getElementById(id);

// In the order of the "ring_method" parameter
const methods = ['Off', 'Rounds on 6', 'Rounds on 8', 'Plain Hunt on 6', 'Plain Hunt on 8', 'Plain Bob Doubles', 'Plain Bob Minor',
  'Plain Bob Triples', 'Plain Bob Major', 'Plain Bob Royal', 'Plain Bob Maximus', 'Grandsire Doubles', 'Grandsire Triples',
  'Grandsire Caters', 'Stedman Doubles', 'Stedman Triples', 'Kent Treble Bob Minor', 'Kent Treble Bob Major',
  'Cambridge Surprise Minor', 'Cambridge Surprise Major', 'London Surprise Minor', 'Yorkshire Surprise Major', 'Bristol Surprise Major'];

export function setUpTower({ state, invokeNative, controls, showBells, idle, applyAll, setLowPower }) {
  let extras = { settings: {}, scales: [], userBells: [], addresses: [] };
  let course = [], courseMethod = -1, liveRow = 0, ringing = false;

  const command = async (...args) => {
    const answer = await invokeNative('command', ...args);
    if (typeof answer === 'string') $('towerMessage').textContent = answer;
    return answer;
  };

  methods.forEach((name, i) => $('ringMethod').add(new Option(name, String(i))));

  // A set of bells changes many controls at once, so the plugin does it. The new values come back by themselves
  const sets = [...$('bellSet').querySelectorAll('button')];
  $('bellSet').setAttribute('role', 'radiogroup');
  sets.forEach(button => {
    button.setAttribute('role', 'radio');
    button.onclick = () => {
      const index = Number(button.dataset.val);
      applyAll({ bell_set: index });
      command('bellSet', index);
    };
    if (button.title) { const text = button.title; button.removeAttribute('title'); controls.addTip(button, () => ({ title: button.textContent, text })); }
  });

  // ---- The method written out, with the lines that ringers learn
  async function loadCourse(method) {
    if (method === courseMethod) return;
    courseMethod = method;
    const rows = method > 0 ? await invokeNative('command', 'course', method) : [];
    if (method !== courseMethod) return; // another one was picked in the meantime
    course = Array.isArray(rows) ? rows : preview(method);
    draw();
  }

  // Without the plugin around it (in a browser), plain hunting stands in for every method
  function preview(method) {
    if (method < 1) return [];
    const row = [...'12345678'];
    return Array.from({ length: 112 }, (_, n) => {
      for (let i = n % 2; i + 1 < row.length; i += 2) [row[i], row[i + 1]] = [row[i + 1], row[i]];
      return row.join('');
    });
  }

  const canvas = $('courseCanvas');
  function draw() {
    const w = canvas.clientWidth, h = canvas.clientHeight;
    if (!w || !h) return;
    const ratio = window.devicePixelRatio || 1, W = Math.round(w * ratio), H = Math.round(h * ratio), u = rem();
    if (canvas.width !== W || canvas.height !== H) { canvas.width = W; canvas.height = H; }
    const g = canvas.getContext('2d');
    g.setTransform(ratio, 0, 0, ratio, 0, 0);
    g.clearRect(0, 0, w, h);
    g.textAlign = 'center';
    if (!course.length) {
      g.fillStyle = '#8b978e';
      g.font = `italic ${1.5 * u}px Georgia, serif`;
      g.fillText('Choose a method and the bells ring it by themselves,', w / 2, h / 2 - 1.1 * u);
      g.fillText('written out here row by row.', w / 2, h / 2 + 1.1 * u);
      return;
    }

    const bells = course[0].length, rows = ['1234567890ET'.slice(0, bells), ...course];
    const line = 1.55 * u, step = 1.2 * u, columnWidth = bells * step + 2.6 * u;
    const perColumn = Math.max(4, Math.floor((h - 1.6 * u) / line)), columns = Math.max(1, Math.floor((w - 1.4 * u) / columnWidth));
    const page = perColumn * columns, first = Math.floor(liveRow / page) * page;
    const shownColumns = Math.min(columns, Math.ceil((rows.length - first) / perColumn));
    const margin = (w - shownColumns * columnWidth + 1.4 * u) / 2 + step / 2;
    g.font = `${1.15 * u}px ui-monospace, Menlo, Consolas, monospace`;
    g.lineJoin = 'round';

    for (let c = 0; c < shownColumns; c++) {
      const x0 = margin + c * columnWidth, from = first + c * perColumn;
      const shown = rows.slice(from, from + perColumn + 1); // columns share a row, so that no line breaks off
      const y = r => 1.7 * u + r * line;
      for (let r = 0; r < Math.min(perColumn, shown.length); r++) {
        const now = ringing && from + r === liveRow;
        if (now) {
          g.fillStyle = 'rgba(211, 176, 106, 0.28)';
          g.beginPath();
          g.roundRect(x0 - step * 0.75, y(r) - line * 0.76, (bells + 0.5) * step, line, 0.3 * u);
          g.fill();
        }
        g.fillStyle = now ? '#ece5d6' : '#8b978e';
        [...shown[r]].forEach((bell, i) => { if (bell !== '1' && bell !== '2') g.fillText(bell, x0 + i * step, y(r)); });
      }
      for (const [bell, colour, width] of [['1', '#c4705f', 0.14], ['2', '#7fa6c4', 0.2]]) {
        g.strokeStyle = colour;
        g.lineWidth = width * u;
        g.beginPath();
        shown.forEach((row, r) => g[r ? 'lineTo' : 'moveTo'](x0 + row.indexOf(bell) * step, y(r) - 0.38 * u));
        g.stroke();
      }
    }
  }
  new ResizeObserver(draw).observe(canvas);
  controls.addTip(canvas, () => ({ title: '', text: course.length ? 'The method on paper: the red line is the treble, the blue one bell 2.' : '' }));

  // ---- The user's own sounds
  for (const [button, name] of Object.entries({ loadBellsBtn: 'loadBells', clearBellsBtn: 'clearBells', loadTuningBtn: 'loadTuning' })) $(button).onclick = () => command(name);
  $('loadSpaceBtn').onclick = async () => {
    if (extras.userSpace) return command('clearSpace');
    const answer = await command('loadSpace');
    if (answer === '') loadedSpace = true;
    chooseSpace();
  };
  // The name of the new space and the answer to the click can come in either order
  let loadedSpace = false;
  function chooseSpace() {
    if (!loadedSpace || !extras.userSpace) return;
    loadedSpace = false;
    controls.change('space', 5);
  }

  function showOwnBells(bells) {
    $('clearBellsBtn').disabled = !bells.length;
    if (!bells.length) {
      const p = document.createElement('p');
      p.textContent = 'Load recordings of your own bells and they take the place of the built-in ones. Names like “Bell C5 soft” and “Bell C5 hard” tell the note and the force.';
      $('userBellList').replaceChildren(p);
      return;
    }
    $('userBellList').replaceChildren(...bells.map((bell, i) => {
      const item = document.createElement('div');
      item.className = 'user-bell';
      const name = document.createElement('span');
      name.textContent = bell.name || `Bell ${i + 1}`;
      controls.addTip(name, () => ({ title: name.textContent, text: bell.layers > 1 ? 'A soft and a hard take.' : 'One take.' }));
      const note = document.createElement('b');
      note.textContent = noteName(Math.round(bell.root));
      const move = (text, by) => {
        const b = document.createElement('button');
        b.textContent = text;
        b.setAttribute('aria-label', `${name.textContent}: recorded a semitone ${by > 0 ? 'higher' : 'lower'}`);
        b.onclick = () => command('bellRoot', i, bell.root + by);
        return b;
      };
      item.append(name, move('−', -1), note, move('+', 1));
      return item;
    }));
  }

  // ---- Settings
  const settings = values => command('settings', values);
  const flip = (button, key) => { $(button).onclick = () => settings({ [key]: !extras.settings?.[key] }); };
  flip('mpeToggle', 'mpe');
  flip('lowPowerToggle', 'lowPower3D');
  flip('separateToggle', 'separateOutputs');
  $('mpeRange').onchange = () => settings({ mpeRange: Number($('mpeRange').value) });
  $('bendRange').onchange = () => settings({ bendRange: Number($('bendRange').value) });
  $('scaleSelect').onchange = () => command('tuning', $('scaleSelect').value);
  $('mtsToggle').onclick = () => command('followMts', !extras.followsMts);
  const port = () => Math.min(65535, Math.max(1024, Math.round(Number($('phonePort').value) || 9000)));
  $('phoneToggle').onclick = () => settings({ sensorPort: extras.settings?.sensorPort ? 0 : port() });
  $('phonePort').onchange = () => { if (extras.settings?.sensorPort) settings({ sensorPort: port() }); };

  function setExtras(next) {
    extras = next || { settings: {}, scales: ['Just (5-limit)', 'Pythagorean'], userBells: [], addresses: [] };
    const s = extras.settings || {}, current = extras.tuningName || 'Standard';
    const names = ['Standard', ...(extras.scales || [])];
    if (!names.includes(current)) names.push(current);
    $('scaleSelect').replaceChildren(...names.map(n => new Option(n === 'Standard' ? 'Standard (Bell Forge)' : n, n)));
    $('scaleSelect').value = current;
    const on = (id, value) => { $(id).classList.toggle('active', !!value); $(id).setAttribute('aria-pressed', String(!!value)); };
    on('mtsToggle', extras.followsMts);
    $('mtsToggle').textContent = extras.mtsConnected ? 'MTS-ESP: connected' : 'MTS-ESP';
    on('mpeToggle', s.mpe);
    on('lowPowerToggle', s.lowPower3D);
    on('separateToggle', s.separateOutputs);
    on('phoneToggle', s.sensorPort);
    $('mpeRange').parentElement.classList.toggle('dim', !s.mpe);
    if (s.mpeRange) $('mpeRange').value = s.mpeRange;
    if (s.bendRange !== undefined) $('bendRange').value = s.bendRange;
    if (s.sensorPort) $('phonePort').value = s.sensorPort;
    $('phoneHint').textContent = s.sensorPort ? `Send OSC to ${(extras.addresses || [])[0] || 'this computer'}` : 'A phone app sends its motion sensor over OSC';
    $('spaceName').textContent = extras.userSpace || '';
    $('loadSpaceBtn').textContent = extras.userSpace ? 'Remove' : 'Load…';
    showOwnBells(extras.userBells || []);
    setLowPower(!!s.lowPower3D);
    chooseSpace();
  }
  controls.addTip($('loadSpaceBtn'), () => ({ title: '', text: extras.userSpace ? `Takes “${extras.userSpace}” out of the project.` : 'Loads a recording of a space (an impulse response).' }));

  let shownTechnique = -1;
  function showTechnique(index) {
    if (index === shownTechnique) return;
    shownTechnique = index;
    controls.showChoice('technique', index);
    const button = $('technique').querySelector(`[data-val="${index}"]`);
    if (button) $('techniqueHint').textContent = `${button.dataset.help}.`;
  }

  return {
    setExtras, draw,
    tuningName: () => extras.tuningName || 'Standard',
    hasOwnBells: () => (extras.userBells || []).length > 0,
    hasOwnSpace: () => !!extras.userSpace,

    /** A parameter has a new value */
    sync(id, value) {
      if (id === 'ring_method') loadCourse(Math.round(value));
      if (id === 'technique') showTechnique(Math.round(value));
      if (id === 'bell_set') sets.forEach(b => {
        const on = Number(b.dataset.val) === Math.round(value);
        b.classList.toggle('active', on);
        b.setAttribute('aria-checked', String(on));
      });
    },

    /** Many times a second, from the plugin */
    live(data) {
      const now = !!data.ringBells, row = data.ringRow || 0;
      if (now !== ringing || row !== liveRow) {
        ringing = now;
        liveRow = row;
        $('ringReadout').textContent = now ? (row ? `${data.ringBells}  ·  row ${row} of ${course.length}` : `${data.ringBells}  ·  rounds`) : '';
        draw();
      }
      // A key switch may have picked another technique than the control
      if (data.technique !== undefined) showTechnique(data.technique);
    }
  };
}
