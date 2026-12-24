// The Tower page: bell sets, change ringing, the user's own sounds, tuning and settings.
const $ = id => document.getElementById(id);

// In the order of the "ring_method" parameter
const methods = ['Off', 'Rounds on 6', 'Rounds on 8', 'Plain Hunt on 6', 'Plain Hunt on 8', 'Plain Bob Doubles', 'Plain Bob Minor',
  'Plain Bob Triples', 'Plain Bob Major', 'Plain Bob Royal', 'Plain Bob Maximus', 'Grandsire Doubles', 'Grandsire Triples',
  'Grandsire Caters', 'Stedman Doubles', 'Stedman Triples', 'Kent Treble Bob Minor', 'Kent Treble Bob Major',
  'Cambridge Surprise Minor', 'Cambridge Surprise Major', 'London Surprise Minor', 'Yorkshire Surprise Major', 'Bristol Surprise Major'];

export function setUpTower({ state, invokeNative, setParam, applyAllParams, noteName, setLowPower }) {
  let extras = null;
  let course = [];
  let courseMethod = -1;
  let liveRow = 0;
  let ringing = false;

  const command = async (...args) => {
    const answer = await invokeNative('command', ...args);
    if (typeof answer === 'string') $('towerMessage').textContent = answer;
    return answer;
  };

  const set = (id, value) => {
    invokeNative('beginGesture', id);
    setParam(id, value, true);
    invokeNative('endGesture', id);
  };

  methods.forEach((name, i) => $('ringMethodSelect').add(new Option(name, String(i))));

  document.querySelectorAll('#bellSetPills .pill').forEach(pill => {
    pill.onclick = async () => {
      setParam('bell_set', parseInt(pill.dataset.val, 10), false);
      await command('bellSet', parseInt(pill.dataset.val, 10)); // the page hears about the other changes by itself
    };
  });

  const toggles = { techniqueKeysToggle: 'technique_keys', ringSyncToggle: 'ring_sync' };
  for (const [button, id] of Object.entries(toggles)) $(button).onclick = () => set(id, (state.params[id] ?? 0) >= 0.5 ? 0 : 1);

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
    return Array.from({ length: 16 }, (_, n) => {
      for (let i = n % 2; i + 1 < row.length; i += 2) [row[i], row[i + 1]] = [row[i + 1], row[i]];
      return row.join('');
    });
  }

  function draw() {
    const canvas = $('courseCanvas');
    const box = canvas.parentElement;
    const w = box.clientWidth, h = box.clientHeight;
    if (!w || !h) return;
    const ratio = window.devicePixelRatio || 1;
    if (canvas.width !== Math.round(w * ratio) || canvas.height !== Math.round(h * ratio)) {
      canvas.width = Math.round(w * ratio);
      canvas.height = Math.round(h * ratio);
    }
    const g = canvas.getContext('2d');
    g.setTransform(ratio, 0, 0, ratio, 0, 0);
    g.clearRect(0, 0, w, h);
    g.textAlign = 'center';
    if (!course.length) {
      g.fillStyle = '#7b6f55';
      g.font = 'italic 13px Georgia, serif';
      g.fillText('Choose a method to see it written out', w / 2, h / 2);
      return;
    }

    const bells = course[0].length;
    const rounds = '1234567890ET'.slice(0, bells);
    const rows = [rounds, ...course];
    const line = 12, step = 9.5;
    const perColumn = Math.max(4, Math.floor((h - 14) / line));
    const columnWidth = bells * step + 20;
    const columns = Math.max(1, Math.floor((w - 8) / columnWidth));
    const page = perColumn * columns;
    // Neighbouring pages share a row, so that no line breaks off
    const first = Math.floor(liveRow / page) * page;
    g.font = '10px ui-monospace, monospace';

    for (let c = 0; c < columns; c++) {
      const x0 = 14 + c * columnWidth, from = first + c * perColumn;
      const shown = rows.slice(from, from + perColumn + 1);
      const place = (bell, r) => [x0 + shown[r].indexOf(bell) * step, 14 + r * line];
      for (let r = 0; r < Math.min(perColumn, shown.length); r++) {
        if (ringing && from + r === liveRow) {
          g.fillStyle = 'rgba(214, 160, 50, 0.42)';
          g.fillRect(x0 - 7, 4 + r * line, bells * step + 5, line);
        }
        g.fillStyle = '#3d382c';
        [...shown[r]].forEach((bell, i) => { if (bell !== '1' && bell !== '2') g.fillText(bell, x0 + i * step, 17 + r * line); });
      }
      for (const [bell, colour] of [['1', '#c0392b'], ['2', '#2457a6']]) {
        g.strokeStyle = colour;
        g.lineWidth = bell === '1' ? 1.2 : 1.9;
        g.beginPath();
        for (let r = 0; r < shown.length; r++) {
          const [x, y] = place(bell, r);
          r ? g.lineTo(x, y) : g.moveTo(x, y);
        }
        g.stroke();
      }
    }
  }
  new ResizeObserver(draw).observe($('courseCanvas').parentElement);

  // ---- The user's own sounds
  const sounds = { loadBellsBtn: 'loadBells', clearBellsBtn: 'clearBells', clearSpaceBtn: 'clearSpace', loadTuningBtn: 'loadTuning' };
  for (const [button, name] of Object.entries(sounds)) $(button).onclick = () => command(name);
  $('loadSpaceBtn').onclick = async () => {
    const answer = await command('loadSpace');
    if (answer === '' && extras?.userSpace) set('space', 5);
  };

  function showBells(bells) {
    $('userBellList').replaceChildren(...bells.map((bell, i) => {
      const item = document.createElement('div');
      item.className = 'user-bell';
      const name = document.createElement('span');
      name.textContent = bell.name || `Bell ${i + 1}`;
      name.title = `${name.textContent}${bell.layers > 1 ? ' (soft and hard)' : ''}`;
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
  const flip = (button, key) => { $(button).onclick = () => settings({ [key]: !extras?.settings?.[key] }); };
  flip('mpeToggle', 'mpe');
  flip('lowPowerToggle', 'lowPower3D');
  flip('separateToggle', 'separateOutputs');
  $('mpeRange').onchange = () => settings({ mpeRange: Number($('mpeRange').value) });
  $('bendRange').onchange = () => settings({ bendRange: Number($('bendRange').value) });
  $('scaleSelect').onchange = () => command('tuning', $('scaleSelect').value);
  $('mtsToggle').onclick = () => command('followMts', !extras?.followsMts);
  const port = () => Math.min(65535, Math.max(1024, Math.round(Number($('phonePort').value) || 9000)));
  $('phoneToggle').onclick = () => settings({ sensorPort: extras?.settings?.sensorPort ? 0 : port() });
  $('phonePort').onchange = () => { if (extras?.settings?.sensorPort) settings({ sensorPort: port() }); };

  function setExtras(next) {
    extras = next || { settings: {}, scales: ['Just (5-limit)', 'Pythagorean'], userBells: [], addresses: [] };
    const s = extras.settings || {};
    const scale = $('scaleSelect');
    const names = ['Standard', ...(extras.scales || [])];
    const current = extras.tuningName || 'Standard';
    if (!names.includes(current)) names.push(current);
    scale.replaceChildren(...names.map(n => new Option(n, n)));
    scale.value = current;
    $('mtsToggle').classList.toggle('active', !!extras.followsMts);
    $('mtsToggle').textContent = extras.mtsConnected ? 'MTS-ESP ●' : 'MTS-ESP';
    $('mpeToggle').classList.toggle('active', !!s.mpe);
    $('lowPowerToggle').classList.toggle('active', !!s.lowPower3D);
    $('separateToggle').classList.toggle('active', !!s.separateOutputs);
    if (s.mpeRange) $('mpeRange').value = s.mpeRange;
    if (s.bendRange !== undefined) $('bendRange').value = s.bendRange;
    $('phoneToggle').classList.toggle('active', !!s.sensorPort);
    if (s.sensorPort) $('phonePort').value = s.sensorPort;
    $('phoneHint').textContent = s.sensorPort
      ? `Send OSC to ${(extras.addresses || [])[0] || 'this computer'}, port ${s.sensorPort}`
      : 'Shake with a phone app that sends its motion sensor over OSC';
    $('spaceName').textContent = extras.userSpace || '';
    showBells(extras.userBells || []);
    setLowPower(!!s.lowPower3D);
  }

  let shownTechnique = -1;
  function showTechnique(index) {
    if (index === shownTechnique) return;
    shownTechnique = index;
    document.querySelectorAll('#techniquePills .pill').forEach(p => {
      const on = parseInt(p.dataset.val, 10) === index;
      p.classList.toggle('active', on);
      if (on) $('techniqueHint').textContent = `${p.textContent}: ${p.title.charAt(0).toLowerCase()}${p.title.slice(1)}.`;
    });
  }

  return {
    setExtras,
    draw,

    /** A parameter has a new value */
    sync(id, value) {
      const selects = { ring_method: 'ringMethodSelect', ring_start: 'ringStartSelect', ring_div: 'ringDivSelect', space: 'spaceSelect' };
      if (selects[id]) $(selects[id]).value = String(Math.round(value));
      if (id === 'ring_method') loadCourse(Math.round(value));
      if (id === 'technique') showTechnique(Math.round(value));
      for (const [button, param] of Object.entries(toggles)) if (param === id) $(button).classList.toggle('active', value >= 0.5);
    },

    /** Many times a second, from the plugin */
    live(data) {
      const now = !!data.ringBells;
      const row = data.ringRow || 0;
      if (now !== ringing || row !== liveRow) {
        ringing = now;
        liveRow = row;
        $('ringReadout').textContent = now ? `${data.ringBells}${row ? `  ·  row ${row} of ${course.length}` : '  ·  rounds'}` : 'Rings by itself, a different order every time';
        if ($('pageTower').classList.contains('active')) draw();
      }
      // The keyboard may have picked another technique than the control
      if (data.technique !== undefined) {
        showTechnique(data.technique);
      }
    }
  };
}
