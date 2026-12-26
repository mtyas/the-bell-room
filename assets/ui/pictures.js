// The pictures of the sound. Each one is drawn from the same sums as the engine, and can be edited by dragging.
import { params, toNorm, fromNorm, format } from './params.js';
import { clamp } from './controls.js';

const gold = '#d3b06a', goldSoft = 'rgba(211, 176, 106, 0.16)', green = '#83b49d', greenSoft = 'rgba(131, 180, 157, 0.14)';
const grid = 'rgba(236, 229, 214, 0.07)', faint = '#7f8c83', ink = '#d9d3c4';
const font = u => `${1.05 * u}px "Segoe UI", system-ui, -apple-system, sans-serif`;
// What each clapper adds at the front, as in Striker.h: how long it touches the metal and how long its own knock lasts, in seconds
const clappers = [[0.00085, 0.016], [0.00036, 0.012], [0.0048, 0.026], [0.0018, 0.020], [0.00045, 0.007, 0.017, 0.55], null];
const impactGain = x => x <= 0.35 ? x : 0.35 + (x - 0.35) * (1 + 2.6 * (x - 0.35));
const divisions = [1, 1 / 2, 1 / 3, 1 / 4, 1 / 6, 1 / 8];

// Until the plugin sends its own: handbell brass
const handbell = { ratios: [0.5, 1, 1.198, 2, 2.76, 4.07, 5.43, 6.8], amps: [0.28, 1, 0.24, 0.42, 0.22, 0.14, 0.09, 0.06], tierce: true };

export function setUpPictures({ state, controls }) {
  const $ = id => document.getElementById(id);
  const v = id => state.params[id] ?? params[id]?.def ?? 0;
  const choice = id => Math.round(state.params[id] ?? 0);
  const { set, makePicture } = controls;

  // What sounds at the moment
  const live = { lastStrike: -1e9, noteStart: -1e9, velocity: 0.8, sounding: false, mod: 0, touch: 0, bpm: 120 };
  let materials = [handbell], bellSets = [];

  const line = (g, x0, y0, x1, y1) => { g.beginPath(); g.moveTo(x0, y0); g.lineTo(x1, y1); g.stroke(); };
  const write = (g, text, x, y, align = 'left', colour = faint) => { g.textAlign = align; g.fillStyle = colour; g.fillText(text, x, y); };
  const since = now => (now - live.lastStrike) / 1000;

  // ================================================================ The strokes of one key press
  const drive = () => {
    const source = choice('shake_source');
    return source === 2 ? live.mod : source === 3 ? live.touch : source === 4 ? Math.max(live.mod, live.touch) : 0;
  };

  /** [seconds, force] of every stroke, as ShakingEngine would play them with a perfectly steady hand */
  function strokes() {
    const source = choice('shake_source'), algorithm = choice('shake_algo'), strength = v('shake_intensity') / 100;
    const force = live.velocity, held = drive();
    const list = [[0, force]];
    const technique = choice('technique');
    if (source === 0 || technique > 1) return { list, span: 1.5 };

    // The wheel at rest: the picture shows what two thirds of it would do
    const level = source > 1 ? (held > 0.04 ? held : source === 4 ? 0 : 0.66) : 0;
    const steady = level > 0 && strength > 0.02;
    let burst = 0;
    if (!steady && force >= 0.2 && strength >= 0.05 && v('shake_max_count') > 1)
      burst = Math.round(Math.pow(clamp((force - 0.18) / 0.82, 0, 1), 1.2) * (v('shake_max_count') - 1) * strength);
    if (!steady && !burst) return { list, span: 1.5 };

    const hertz = choice('shake_sync') ? clamp(live.bpm, 30, 300) / 60 / divisions[choice('shake_div')] : v('shake_rate');
    const base = 1 / clamp(hertz, 0.5, 45);
    const most = steady ? 1e9 : burst;
    const span = steady ? Math.max(1.5, base * 12) : 1e9;
    const push = (steady ? level : force) * strength;

    if (algorithm === 1) {
      // The bell follows the wrist, the clapper swings inside it and bounces off the rim
      const dt = 1 / 4000;
      let phase = 0, bell = 0.35 * force, bellV = 0, clap = 0, clapV = -1.6 * force, rest = 0.045, burstPush = force, count = 0;
      const speed = 1 / Math.max(0.03, base) * (0.65 + 0.9 * push);
      for (let t = 0; t < Math.min(span, 5) && count < most; t += dt) {
        phase += 2 * Math.PI * speed * dt;
        if (!steady) burstPush *= Math.exp(-1.1 * dt);
        const torque = (steady ? level : burstPush) * strength;
        const acc = 420 * (Math.sin(phase) * (0.28 + 0.55 * torque) - bell) - 18 * bellV;
        bellV += acc * dt;
        bell += bellV * dt;
        clapV += (-120 * clap - 3.2 * clapV - 0.85 * acc) * dt;
        clap += clapV * dt;
        rest -= dt;
        const apart = clap - bell, relative = Math.abs(clapV - bellV);
        if (Math.abs(apart) >= 0.24 && rest <= 0 && relative > 0.35) {
          clap = bell + Math.sign(apart) * 0.225;
          clapV = bellV - (clapV - bellV) * 0.56;
          list.push([t, clamp(0.18 + 0.11 * relative + 0.35 * torque, 0.12, 1)]);
          rest = 0.032;
          ++count;
        }
      }
      return { list, span: steady ? span : 0, steady, burst };
    }

    const rateScale = source > 1 ? 0.55 + 1.15 * clamp(steady ? push : force, 0, 1) : 1;
    const gap = n => {
      let t = base / rateScale;
      if (algorithm === 3) t *= clamp(1.35 - 0.85 * Math.min(1, burst ? n / burst : n / 10), 0.35, 1.5);
      else if (algorithm === 0 && burst) t *= 1 + 0.32 * n / burst;
      return Math.max(0.024, t);
    };
    let t = gap(0);
    for (let n = 1; n <= most && t < span && n < 200; ++n) {
      let hit = steady ? clamp(0.2 + 0.78 * level * strength, 0.1, 1)
                       : clamp(force * clamp(1 + v('shake_taper') / 100 * n / Math.max(1, burst), 0.15, 1.35) * (0.72 + 0.28 * strength), 0.1, 1);
      const next = gap(n);
      const second = clamp((steady ? clamp(0.22 + 0.72 * push, 0.12, 1) : force * (0.65 + 0.25 * push)) * 0.78, 0.1, 1);
      if (algorithm === 0 && n % 2 === 1) hit *= 0.8;
      list.push([t, clamp(hit, 0.08, 1)]);
      if (algorithm === 4 && (steady || n < most)) list.push([t + Math.max(0.025, next * 0.28), second]);
      t += next;
    }
    return { list, span: steady ? span : 0, steady, burst };
  }

  let shakeSpan = 1.5;
  const shake = makePicture($('shakePicture'), {
    tip: 'The strokes of one key press. Drag the first grip sideways for the rate and up for the strength; the last one for the number of strokes and the taper.',
    ids: ['shake_rate', 'shake_intensity', 'shake_max_count', 'shake_taper'],
    animated: () => performance.now() - live.noteStart < 4000,
    draw(g, w, h, u, now) {
      const { list, span, steady, burst } = strokes();
      const left = 1.2 * u, right = w - 1.4 * u, top = 2.4 * u, bottom = h - 2 * u;
      const last = list[list.length - 1][0];
      const target = span || Math.max(0.6, last * 1.18);
      // The view doesn't jump about while a grip is dragged
      if (!controls.dragging || last > shakeSpan * 0.97) shakeSpan = Math.max(target, controls.dragging ? shakeSpan : 0);
      const X = t => left + (right - left) * t / shakeSpan, Y = f => bottom - (bottom - top) * f;
      g.font = font(u);

      const step = [0.1, 0.25, 0.5, 1, 2, 5].find(s => (right - left) * s / shakeSpan > 5 * u) || 5;
      g.strokeStyle = grid;
      g.lineWidth = 1;
      for (let t = 0; t <= shakeSpan + 1e-6; t += step) {
        line(g, X(t), top - 0.6 * u, X(t), bottom);
        if (X(t) < right - 2 * u) write(g, t ? `${Number(t.toFixed(2))} s` : '0', X(t), h - 0.6 * u, t ? 'center' : 'left');
      }
      line(g, left, bottom, right, bottom);

      const idle = controls.isIdle('shake_rate') && !choice('shake_sync');
      const age = (now - live.noteStart) / 1000;
      list.forEach(([t, f], i) => {
        if (X(t) > right + 1) return;
        const lit = age >= t && age < t + 0.35 ? 1 - (age - t) / 0.35 : 0;
        const x = X(t), y = Y(f);
        // A short ring after each stroke
        g.beginPath();
        g.moveTo(x, bottom);
        g.lineTo(x, y);
        const tail = Math.min(1.6 * u, (X(list[i + 1]?.[0] ?? shakeSpan) - x) * 0.9);
        g.quadraticCurveTo(x + tail * 0.25, bottom - (bottom - y) * 0.25, x + tail, bottom);
        g.fillStyle = `rgba(211, 176, 106, ${0.18 + 0.5 * lit})`;
        g.fill();
        g.strokeStyle = lit ? '#f3e2b8' : gold;
        g.lineWidth = 0.2 * u;
        line(g, x, bottom, x, y);
      });
      if (age < shakeSpan) {
        g.strokeStyle = 'rgba(236, 229, 214, 0.4)';
        g.lineWidth = 1;
        line(g, X(age), top - 0.6 * u, X(age), bottom);
      }

      const source = choice('shake_source');
      const note = choice('technique') > 1 ? 'This technique strikes once' : source === 0 ? 'One strike for each key' :
        steady ? `${(list.length - 1) / span < 100 ? (Math.max(1, list.length - 1) / span).toFixed(1) : ''} strokes a second at ${Math.round((drive() > 0.04 ? drive() : 0.66) * 100)}% ${['', '', 'mod wheel', 'aftertouch', 'wheel or aftertouch'][source]}` :
        `${burst || 0} ${burst === 1 ? 'shake' : 'shakes'} after a key at ${Math.round(live.velocity * 100)}% velocity`;
      write(g, note, right, 1.4 * u, 'right', ink);
      if (idle || list.length < 2) return [];

      const first = list[1], end = list[list.length - 1];
      const fromX = x => (x - left) / (right - left) * shakeSpan;
      const count = Math.max(1, burst || 1);
      return [
        {
          x: X(first[0]), y: Y(first[1]), ids: choice('shake_sync') ? ['shake_intensity'] : ['shake_rate', 'shake_intensity'],
          drag(x, y) {
            if (!choice('shake_sync')) {
              const ratio = Math.max(0.02, fromX(x)) / Math.max(0.02, strokes().list[1]?.[0] || first[0]);
              set('shake_rate', v('shake_rate') / clamp(ratio, 0.5, 2));
            }
            const wanted = clamp((bottom - y) / (bottom - top), 0, 1);
            const now = strokes().list[1]?.[1] ?? 0.1;
            set('shake_intensity', clamp(v('shake_intensity') + (wanted - now) * 90, 6, 100));
          }
        },
        {
          x: X(end[0]), y: Y(end[1]), hidden: steady || list.length < 3, ids: steady || list.length < 3 ? [] : ['shake_max_count', 'shake_taper'], colour: green,
          drag(x, y) {
            if (steady) return;
            const wanted = fromX(x) / Math.max(0.02, strokes().list.at(-1)[0]);
            const strength = Math.pow(clamp((live.velocity - 0.18) / 0.82, 0.05, 1), 1.2) * v('shake_intensity') / 100;
            if (Math.abs(wanted - 1) > 0.5 / count) set('shake_max_count', clamp(Math.round(count * wanted / Math.max(0.05, strength)) + 1, 2, 16));
            if (choice('shake_algo') !== 1) {
              const level = clamp((bottom - y) / (bottom - top), 0.02, 1) / Math.max(0.05, live.velocity * (0.72 + 0.28 * v('shake_intensity') / 100));
              set('shake_taper', (level - 1) * 100);
            }
          }
        }
      ].filter(grip => grip.ids.length);
    }
  });

  // ================================================================ The partials of the bell
  const spec = () => {
    const setIndex = choice('bell_set');
    return (setIndex > 0 ? bellSets[setIndex - 1] : materials[choice('material_preset')]) || handbell;
  };
  function bellPartials() {
    const s = spec(), stretch = v('inharmonicity'), tierce = v('tierce_tune');
    return s.ratios.slice(0, 8).map((r, k) => {
      let ratio = r;
      if (k === 2 && s.tierce) ratio += (tierce < 0 ? (1.148 - ratio) * -tierce : (1.298 - ratio) * tierce);
      else if (k > 0) ratio = Math.pow(ratio, stretch);
      let gain = v(`partial_${k + 1}`) / 100;
      if (k === 0) gain = Math.max(gain, 0.1) * (0.4 + 0.9 * v('hum_level') / 100);
      if (k >= 2) gain *= 0.45 + 1.15 * v('brightness') / 100;
      if (k >= 3) gain *= 0.55 + 0.65 * live.velocity;
      const decay = Math.max(0.06, v('modal_decay') / Math.pow(Math.max(1, ratio), 0.25 + v('hf_damp') / 100 * 1.15));
      return { ratio, level: s.amps[k] * gain, decay };
    });
  }

  const partials = makePicture($('partialPicture'), {
    tip: 'The first eight partials. Drag a bar for its level. The green mark shows how loud the partial really is, with the material, the brightness and the last strike.',
    ids: Array.from({ length: 8 }, (_, i) => `partial_${i + 1}`),
    animated: () => live.sounding,
    pick: (x, y, [w]) => clamp(Math.floor(x / w * 8), 0, 7),
    draw(g, w, h, u, now) {
      const top = 2.3 * u, bottom = h - 3.1 * u, slot = w / 8;
      const list = bellPartials(), age = since(now);
      const loudest = Math.max(0.001, ...list.map(p => p.level));
      g.font = font(u);
      g.strokeStyle = grid;
      g.lineWidth = 1;
      for (const f of [1 / 3, 2 / 3, 1]) line(g, 0, bottom - (bottom - top) * f, w, bottom - (bottom - top) * f);
      return list.map((p, k) => {
        const id = `partial_${k + 1}`, n = v(id) / 150, x = (k + 0.5) * slot, half = Math.min(slot * 0.32, 2.2 * u);
        const y = bottom - (bottom - top) * n;
        const glow = live.sounding && age >= 0 ? Math.exp(-4.6 * age / p.decay) : 0;
        g.fillStyle = `rgba(211, 176, 106, ${0.26 + 0.6 * glow})`;
        g.beginPath();
        g.roundRect(x - half, y, 2 * half, Math.max(1.5, bottom - y), [0.3 * u, 0.3 * u, 0, 0]);
        g.fill();
        // What is heard, on a scale of 40 dB
        const heard = clamp(1 + Math.log10(Math.max(1e-4, p.level / loudest)) / 2, 0, 1);
        const yh = bottom - (bottom - top) * heard;
        g.strokeStyle = green;
        g.lineWidth = 0.18 * u;
        line(g, x - half - 0.35 * u, yh, x + half + 0.35 * u, yh);
        write(g, params[id].label, x, h - 1.7 * u, 'center', ink);
        write(g, `× ${p.ratio.toFixed(2)}`, x, h - 0.45 * u, 'center');
        write(g, `${Math.round(v(id))}`, x, 1.4 * u, 'center', gold);
        return { x, y, ids: [id], hidden: true, drag: (_, yy) => set(id, clamp((bottom - yy) / (bottom - top), 0, 1) * 150) };
      });
    }
  });

  // ================================================================ How the sound rises and dies away
  const from = 0.0005, to = 14;
  const ring = makePicture($('ringPicture'), {
    tip: 'How one strike rises and dies away, from half a millisecond to 14 seconds. Drag the grips for the attack, the impact and the two decays.',
    ids: ['attack_ms', 'clapper_level', 'sample_decay', 'modal_decay'],
    animated: () => live.sounding,
    draw(g, w, h, u, now) {
      const left = 0.8 * u, right = w - 0.8 * u, top = 2.4 * u, bottom = h - 2 * u;
      const X = t => left + (right - left) * Math.log(clamp(t, from, to) / from) / Math.log(to / from);
      const T = x => from * Math.exp(clamp((x - left) / (right - left), 0, 1) * Math.log(to / from));
      const Y = a => bottom - (bottom - top) * a;
      g.font = font(u);
      g.strokeStyle = grid;
      g.lineWidth = 1;
      for (const [t, text] of [[0.001, '1 ms'], [0.01, '10 ms'], [0.1, '0.1 s'], [1, '1 s'], [10, '10 s']]) {
        line(g, X(t), top - 0.6 * u, X(t), bottom);
        write(g, text, X(t), h - 0.6 * u, 'center');
      }
      line(g, left, bottom, right, bottom);

      const bowed = choice('clapper_type') === 5, attack = v('attack_ms');
      const rise = Math.max(from, (bowed ? Math.max(30, attack) : attack > 4 ? attack : 0.35) / 1000);
      const mix = v('sample_mix') / 100;
      const tails = [
        ['sample_decay', mix, gold, goldSoft, 0.12],
        ['modal_decay', 1 - mix * 0.72, green, greenSoft, 0.45]
      ];
      const level = (t, decay, loud) => loud * Math.min(1, t / rise) * Math.exp(-4.6 * Math.max(0, t - rise) / decay);
      const age = since(now);
      const grips = [];
      // An attack shorter than 4 ms is all the same to the engine: a clean strike
      const xa = X(Math.max(attack / 1000, from));
      g.strokeStyle = 'rgba(236, 229, 214, 0.2)';
      g.setLineDash([0.3 * u, 0.3 * u]);
      line(g, xa, top, xa, bottom);
      g.setLineDash([]);
      grips.push({ x: xa, y: top, ids: ['attack_ms'], drag: x => set('attack_ms', T(x) * 1000) });
      for (const [id, loud, colour, soft, remains] of tails) {
        if (loud < 0.004) continue;
        const decay = v(id);
        g.beginPath();
        g.moveTo(left, bottom);
        for (let x = left; x <= right; x += 2) g.lineTo(x, Y(level(T(x), decay, loud)));
        g.lineTo(right, bottom);
        g.fillStyle = soft;
        g.fill();
        g.strokeStyle = colour;
        g.lineWidth = 0.17 * u;
        g.stroke();
        // Each grip sits at its own height, so that two equal decays can still be told apart
        const part = -Math.log(remains) / 4.6;
        grips.push({ x: X(rise + decay * part), y: Y(loud * remains), colour, ids: [id], drag: x => set(id, Math.max(0.01, T(x) - rise) / part) });
        if (live.sounding && age > from && age < to) {
          g.beginPath();
          g.arc(X(age), Y(level(age, decay, loud)), 0.38 * u, 0, 2 * Math.PI);
          g.fillStyle = colour;
          g.fill();
        }
      }
      // The clapper's own knock
      const clapper = clappers[choice('clapper_type')];
      if (clapper) {
        const [contact, length, hopAt, hop] = clapper, height = impactGain(v('clapper_level') / 100) / impactGain(1);
        const knock = t => t < 0 ? 0 : height * Math.min(1, t / contact) * Math.exp(-3 * Math.max(0, t - contact) / length);
        g.beginPath();
        for (let x = left; x <= right; x += 1.5) {
          const t = T(x), y = Y(knock(t) + (hopAt ? hop * knock(t - hopAt) + hop * hop * knock(t - hopAt * (1 + hop)) : 0));
          x === left ? g.moveTo(x, y) : g.lineTo(x, y);
        }
        g.strokeStyle = ink;
        g.lineWidth = 0.17 * u;
        g.stroke();
        g.lineTo(right, bottom);
        g.lineTo(left, bottom);
        g.fillStyle = 'rgba(236, 229, 214, 0.1)';
        g.fill();
        grips.push({
          x: X(contact), y: Y(height), colour: ink, ids: ['clapper_level'],
          drag(_, y) {
            const gain = clamp((bottom - y) / (bottom - top), 0, 1) * impactGain(1);
            // The other way round through impactGain
            const over = gain - 0.35;
            set('clapper_level', 100 * (over <= 0 ? gain : 0.35 + (Math.sqrt(1 + 4 * 2.6 * over) - 1) / (2 * 2.6)));
          }
        });
      }
      g.textAlign = 'right';
      write(g, 'Bell model', right, 1.4 * u, 'right', green);
      if (mix > 0.004) write(g, 'Recordings', right - g.measureText('Bell model').width - 1.4 * u, 1.4 * u, 'right', gold);
      write(g, 'Attack', left, 1.4 * u);
      if (clapper) write(g, 'Impact', left + g.measureText('Attack').width + 1.4 * u, 1.4 * u, 'left', ink);
      return grips;
    }
  });

  // ================================================================ The swinging bell
  let swingPhase = 0, swingTime = 0;
  const swingNow = () => {
    // Two techniques swing in their own way
    const technique = choice('technique');
    if (technique === 9) return { amount: Math.max(v('doppler_amount') / 100, 0.9), rate: 0.55, mix: 0.35 };
    if (technique === 10) return { amount: Math.max(v('doppler_amount') / 100, 0.75), rate: 1.7, mix: -0.2 };
    return { amount: v('doppler_amount') / 100, rate: v('doppler_rate'), mix: v('doppler_mix') / 100 };
  };
  const swing = makePicture($('swingPicture'), {
    tip: 'Two seconds of the swing: gold is the pitch, green the loudness. Drag the grip sideways for the rate and up for the amount.',
    ids: ['doppler_amount', 'doppler_rate', 'doppler_mix'],
    animated: () => live.sounding && v('doppler_amount') > 0.2,
    draw(g, w, h, u, now) {
      const { amount, rate, mix } = swingNow();
      const vib = mix <= 0 ? 1 - 0.4 * mix : 1 - mix, trem = mix >= 0 ? 1 + 0.4 * mix : 1 + mix;
      const cents = 1731 * 0.00055 * amount * vib * 2 * Math.PI * rate;
      const decibels = 20 * Math.log10(1 + amount * trem * 0.22);
      if (swingTime) swingPhase += (now - swingTime) / 1000 * rate * 2 * Math.PI;
      swingTime = live.sounding ? now : 0;

      const bellWidth = Math.min(w * 0.28, 9 * u), left = bellWidth + 1.2 * u, right = w - 0.8 * u, top = 2.6 * u, bottom = h - 2 * u, middle = (top + bottom) / 2;
      // The bell, seen from the side
      const angle = 0.65 * amount * Math.sin(swingPhase + (live.sounding ? 0 : Math.PI / 2));
      const size = Math.min(bellWidth * 0.36, (bottom - top) * 0.4);
      g.save();
      g.translate(bellWidth / 2 + 0.2 * u, top + 0.2 * u);
      g.strokeStyle = 'rgba(236, 229, 214, 0.14)';
      g.lineWidth = 1;
      g.beginPath();
      g.arc(0, 0, size * 1.95, Math.PI / 2 - 0.65 * amount, Math.PI / 2 + 0.65 * amount);
      g.stroke();
      g.rotate(angle);
      g.beginPath();
      g.moveTo(-size * 0.2, size * 0.2);
      g.quadraticCurveTo(-size * 0.55, size * 0.35, -size * 0.6, size);
      g.quadraticCurveTo(-size * 0.66, size * 1.45, -size, size * 1.7);
      g.lineTo(size, size * 1.7);
      g.quadraticCurveTo(size * 0.66, size * 1.45, size * 0.6, size);
      g.quadraticCurveTo(size * 0.55, size * 0.35, size * 0.2, size * 0.2);
      g.closePath();
      g.fillStyle = goldSoft;
      g.strokeStyle = gold;
      g.lineWidth = 0.16 * u;
      g.fill();
      g.stroke();
      g.beginPath();
      g.arc(-Math.tan(angle) * size * 0.5, size * 1.82, size * 0.17, 0, 2 * Math.PI);
      g.fillStyle = gold;
      g.fill();
      g.restore();

      g.font = font(u);
      g.strokeStyle = grid;
      g.lineWidth = 1;
      line(g, left, middle, right, middle);
      for (let t = 0; t <= 2; t += 0.5) {
        const x = left + (right - left) * t / 2;
        line(g, x, top, x, bottom);
        write(g, t ? `${t} s` : '0', x, h - 0.6 * u, t === 2 ? 'right' : t ? 'center' : 'left');
      }
      const half = (bottom - top) / 2;
      const wave = (height, phase, colour) => {
        g.beginPath();
        for (let x = left; x <= right; x += 2) {
          const y = middle - half * height * Math.sin(2 * Math.PI * rate * (x - left) / (right - left) * 2 + phase);
          x === left ? g.moveTo(x, y) : g.lineTo(x, y);
        }
        g.strokeStyle = colour;
        g.lineWidth = 0.17 * u;
        g.stroke();
      };
      // Loudest when nearest; the pitch bends a quarter of a swing earlier
      wave(amount * trem / 1.4, -Math.PI / 2, green);
      wave(amount * vib / 1.4, 0, gold);
      write(g, `± ${decibels.toFixed(1)} dB`, right, 1.4 * u, 'right', green);
      write(g, `± ${cents.toFixed(cents < 10 ? 1 : 0)} ct`, right - 7.5 * u, 1.4 * u, 'right', gold);
      if (choice('technique') > 8) return [];
      const ny = v('doppler_amount') / 100, nx = toNorm('doppler_rate', v('doppler_rate'));
      return [{
        x: left + (right - left) * nx, y: bottom - (bottom - top) * ny, ids: ['doppler_amount', 'doppler_rate'],
        drag(x, y) {
          set('doppler_amount', clamp((bottom - y) / (bottom - top), 0, 1) * 100);
          set('doppler_rate', fromNorm('doppler_rate', (x - left) / (right - left)));
        }
      }];
    }
  });

  // ================================================================ The filter
  /** In decibels */
  function filterGain(hertz, cutoff) {
    const mode = choice('filter_mode');
    const q = 0.65 + v('filter_res') / 100 * 5, r = hertz / cutoff, bottom = Math.hypot(1 - r * r, r / q);
    const top = mode === 0 ? 1 : mode === 1 ? r : r * r;
    return 20 * Math.log10(Math.max(1e-4, top / bottom));
  }
  const effectiveCutoff = () => clamp(v('filter_cutoff') * (1 + v('filter_vel') / 100 * live.velocity * 1.4), 80, 21600);
  /** How far it leans, up above the cutoff and down below it: as getTiltDecibels in the engine */
  const lean = velocity => clamp(v('filter_tilt') * 0.15 + v('filter_vel') / 100 * (velocity - 0.6) * 10, -18, 18);
  function tiltGain(hertz, decibels) {
    const up = Math.pow(10, decibels / 20), r = hertz / Math.min(21600, v('filter_cutoff') * up), k = 1 / up - up;
    return 20 * Math.log10(Math.hypot(up + k / (1 + r * r), k * r / (1 + r * r)));
  }

  const filter = makePicture($('filterPicture'), {
    tip: 'The filter. Drag the grip sideways for the cutoff and up for the resonance. The green curve is where the last strike opened it.',
    ids: ['filter_cutoff', 'filter_res'],
    draw(g, w, h, u) {
      const tilt = choice('filter_mode') === 3;
      const left = 0.4 * u, right = w - 0.4 * u, top = 0.8 * u, bottom = h - 2 * u;
      const X = f => left + (right - left) * Math.log(f / 100) / Math.log(210), F = x => 100 * Math.pow(210, clamp((x - left) / (right - left), 0, 1));
      const [highest, range] = tilt ? [20, 40] : [18, 48];
      const Y = db => top + (bottom - top) * clamp((highest - db) / range, 0, 1);
      g.font = font(u);
      g.lineWidth = 1;
      g.strokeStyle = grid;
      for (const [f, text] of [[200, '200'], [500, '500'], [1000, '1k'], [2000, '2k'], [5000, '5k'], [10000, '10k'], [20000, '20k']]) {
        line(g, X(f), top, X(f), bottom);
        write(g, text, X(f), h - 0.6 * u, f === 20000 ? 'right' : 'center');
      }
      for (const db of tilt ? [12, 0, -12] : [0, -12, -24]) line(g, left, Y(db), right, Y(db));
      /** Filled down to "floor" */
      const curve = (gain, colour, fill, width, floor = bottom) => {
        g.beginPath();
        for (let x = left; x <= right; x += 2) x === left ? g.moveTo(x, Y(gain(F(x)))) : g.lineTo(x, Y(gain(F(x))));
        g.strokeStyle = colour;
        g.lineWidth = width * u;
        g.stroke();
        if (!fill) return;
        g.lineTo(right, floor);
        g.lineTo(left, floor);
        g.fillStyle = fill;
        g.fill();
      };
      const cutoff = v('filter_cutoff');
      if (tilt) {
        // A seesaw around the cutoff
        const usual = lean(0.6);
        if (v('filter_vel') > 0.5) curve(f => tiltGain(f, lean(live.velocity)), green, null, 0.13);
        curve(f => tiltGain(f, usual), gold, goldSoft, 0.19, Y(0));
        const turn = (y, side) => set('filter_tilt', side * (highest - range * (y - top) / (bottom - top)) / 0.15);
        const low = tiltGain(100, usual), high = tiltGain(21000, usual), sign = db => `${db > 0 ? '+' : ''}${db.toFixed(1).replace(/^-0\.0$/, '0.0')} dB`;
        write(g, sign(low), left + 1.6 * u, Y(0) + (low < 0 ? -0.8 : 1.7) * u);
        write(g, sign(high), right - 1.6 * u, Y(0) + (high < 0 ? -0.8 : 1.7) * u, 'right');
        const help = 'Drag the middle sideways for the cutoff, and either end up or down for the tilt. The green curve is the last strike.';
        return [
          { x: X(cutoff), y: Y(0), ids: ['filter_cutoff'], help, drag: x => set('filter_cutoff', F(x)) },
          { x: right - 0.7 * u, y: Y(high), ids: ['filter_tilt'], help, drag: (_, y) => turn(y, 1) },
          { x: left + 0.7 * u, y: Y(low), ids: ['filter_tilt'], help, drag: (_, y) => turn(y, -1) }
        ];
      }
      if (v('filter_vel') > 0.5) curve(f => filterGain(f, effectiveCutoff()), green, null, 0.13);
      curve(f => filterGain(f, cutoff), gold, goldSoft, 0.19);
      return [{
        x: X(cutoff), y: Y(20 * Math.log10(0.65 + v('filter_res') / 20)), ids: ['filter_res', 'filter_cutoff'],
        drag(x, y) {
          set('filter_cutoff', F(x));
          set('filter_res', (Math.pow(10, (18 - 48 * (y - top) / (bottom - top)) / 20) - 0.65) * 20);
        }
      }];
    }
  });

  // ================================================================ The room from above, and the height of the microphones
  const surfaces = [['#241f18', '#6b5636'], ['#1c2124', '#66727a'], ['#211e1b', '#7a6a4c'], ['#221a1d', '#6d4a55']];
  let corner = null;
  const roomPicture = makePicture($('roomPicture'), {
    tip: 'The room from above. Drag the microphones anywhere, the corner for the size of the room, and the strip on the right for their height.',
    ids: ['mic_distance', 'mic_far', 'mic_pan', 'mic_height', 'reverb_size'],
    draw(g, w, h, u) {
      const strip = 5.6 * u, areaW = w - strip - 1.6 * u, areaH = h - 3.2 * u;
      const size = v('reverb_size') / 100, wide = 5 + 13 * size, deep = 6.5 + 15.5 * size, high = 3.2 + 7.8 * size;
      // The largest room just fits. Smaller ones are drawn a little larger than true, so that there is space to work in
      const full = Math.min(areaW / 18, areaH / 22);
      const scale = Math.min(areaW / wide, areaH / deep, full * (1 + 1.1 * (1 - size)));
      const rw = wide * scale, rh = deep * scale, x0 = 0.8 * u + (areaW - rw) / 2, y0 = 0.6 * u, cx = x0 + rw / 2;
      const M = (x, y) => [cx + x * scale, y0 + y * scale];
      const [floor, wall] = surfaces[choice('room_surface')] || surfaces[0];
      g.font = font(u);
      g.fillStyle = floor;
      g.fillRect(x0, y0, rw, rh);
      g.strokeStyle = grid;
      g.lineWidth = 1;
      for (let m = 2; m < deep; m += 2) line(g, x0, y0 + m * scale, x0 + rw, y0 + m * scale);
      for (let m = 2; m < wide / 2; m += 2) for (const s of [-1, 1]) line(g, cx + s * m * scale, y0, cx + s * m * scale, y0 + rh);
      g.strokeStyle = wall;
      g.lineWidth = 0.35 * u;
      g.strokeRect(x0, y0, rw, rh);

      const halfW = wide / 2 - 0.35;
      const mic = [clamp(v('mic_pan') * halfW, -halfW, halfW), clamp(1 + v('mic_distance') + v('mic_far'), 1.65, deep - 0.35)];
      const [bx, by] = M(0, 1), [mx, my] = M(...mic);
      g.strokeStyle = 'rgba(131, 180, 157, 0.3)';
      g.lineWidth = 1;
      g.setLineDash([0.35 * u, 0.35 * u]);
      const bounce = (wx, wy) => { g.beginPath(); g.moveTo(bx, by); g.lineTo(...M(wx, wy)); g.lineTo(mx, my); g.stroke(); };
      // Where the first echoes really touch the walls
      const hit = side => { const a = wide / 2, b = Math.abs(side * wide / 2 - mic[0]); return 1 + (mic[1] - 1) * a / (a + b); };
      bounce(-wide / 2, hit(-1));
      bounce(wide / 2, hit(1));
      bounce(mic[0] * (deep - 1) / ((deep - 1) + (deep - mic[1])), deep);
      g.setLineDash([]);
      g.strokeStyle = gold;
      g.lineWidth = 0.14 * u;
      line(g, bx, by, mx, my);

      // The table, and a ring for every strike
      const tw = Math.max(1.6 * scale, 3 * u), th = Math.max(0.8 * scale, 1.2 * u);
      g.fillStyle = '#5a4026';
      g.fillRect(bx - tw / 2, by - th / 2, tw, th);
      g.strokeStyle = '#a98a52';
      g.lineWidth = 1;
      g.strokeRect(bx - tw / 2, by - th / 2, tw, th);
      g.fillStyle = gold;
      for (const s of [-1, 0, 1]) { g.beginPath(); g.arc(bx + s * tw * 0.27, by, 0.28 * u, 0, 2 * Math.PI); g.fill(); }

      const spread = [0.35, 0.6, 1.1, 0.35, 0.7][choice('mic_config')] * u;
      g.fillStyle = ink;
      for (const s of [-1, 1]) { g.beginPath(); g.arc(mx + s * spread, my - 1.05 * u, 0.3 * u, 0, 2 * Math.PI); g.fill(); }

      write(g, `${wide.toFixed(0)} × ${deep.toFixed(0)} × ${high.toFixed(0)} m`, x0, h - 0.5 * u);
      const away = Math.hypot(mic[0], mic[1] - 1);
      if (rw > 16 * u) write(g, `mics ${away.toFixed(1)} m away`, x0 + rw, h - 0.5 * u, 'right');

      // The height
      const sx = w - strip / 2 + 0.4 * u, sTop = 1.6 * u, sBottom = h - 3.4 * u, yh = sBottom - (sBottom - sTop) * (v('mic_height') - 0.3) / 3.2;
      g.strokeStyle = 'rgba(236, 229, 214, 0.16)';
      g.lineWidth = 0.2 * u;
      line(g, sx, sTop, sx, sBottom);
      g.strokeStyle = gold;
      line(g, sx, yh, sx, sBottom);
      // The table top stands at 1.5 m
      const table = sBottom - (sBottom - sTop) * 1.2 / 3.2;
      g.strokeStyle = '#a98a52';
      line(g, sx - 1 * u, table, sx + 1 * u, table);
      write(g, format('mic_height', v('mic_height')), sx, h - 1.75 * u, 'center', gold);
      write(g, 'height', sx, h - 0.5 * u, 'center');
      return [
        {
          // The distance goes on where its first control ends, at 6 metres
          x: mx, y: my, ids: ['mic_pan', 'mic_far', 'mic_distance'],
          wheel: e => (e.deltaY < 0 ? v('mic_distance') >= 6 : v('mic_far') > 0) ? 'mic_far' : 'mic_distance',
          drag(x, y) {
            const metres = clamp((y - y0) / scale - 1, 0.2, deep - 1.35);
            set('mic_pan', (x - cx) / scale / halfW);
            set('mic_distance', Math.min(6, metres));
            set('mic_far', Math.max(0, metres - 6));
          }
        },
        { x: sx, y: yh, ids: ['mic_height'], drag: (_, y) => set('mic_height', 0.3 + clamp((sBottom - y) / (sBottom - sTop), 0, 1) * 3.2) },
        {
          x: x0 + rw, y: y0 + rh, colour: green, ids: ['reverb_size'], jump: false, help: params.reverb_size.help,
          start(x, y) { corner = { x, y, size: v('reverb_size') }; },
          drag(x, y) { set('reverb_size', corner.size + (x - corner.x + y - corner.y) / (0.35 * u)); }
        }
      ];
    }
  });

  const uses = [
    [shake, /^(shake_|technique|hand_damp)/], [partials, /^(partial_|material|bell_set|inharm|tierce|hum|bright|modal|hf_)/],
    [ring, /^(attack|sample_|modal|clapper_|bell_set)/], [swing, /^(doppler|technique)/], [filter, /^filter/], [roomPicture, /^(mic_|room_|reverb_size)/]
  ];

  return {
    setBells(list, sets) { if (list?.length) materials = list; if (sets?.length) bellSets = sets; controls.touchPictures(); },
    hasTierce: () => !!spec().tierce,
    sync(id) { for (const [picture, test] of uses) if (test.test(id)) picture.touch(); },

    /** Many times a second while something sounds */
    live({ strike, note, velocity, sounding, mod, touch, bpm }) {
      const now = performance.now();
      if (strike) live.lastStrike = now;
      if (note) live.noteStart = now;
      if (velocity) live.velocity = velocity;
      const moved = velocity || Math.abs(mod - live.mod) > 0.004 || Math.abs(touch - live.touch) > 0.004 || (bpm && Math.abs(bpm - live.bpm) > 0.01) || sounding !== live.sounding;
      Object.assign(live, { sounding, mod, touch, bpm: bpm || live.bpm });
      if (moved) controls.touchPictures();

      // The rings on the knobs show where the sound really is
      const opened = sounding && v('filter_vel') > 0.5, tilts = choice('filter_mode') === 3;
      controls.live('filter_cutoff', opened && !tilts ? effectiveCutoff() : null);
      controls.live('filter_tilt', opened && tilts ? clamp(lean(live.velocity) / 0.15, -100, 100) : null);
      const pushed = drive() > 0.04 && !choice('shake_sync');
      controls.live('shake_rate', sounding && pushed ? v('shake_rate') * (0.55 + 1.15 * drive() * v('shake_intensity') / 100) : null);
      const turn = swingNow();
      controls.live('doppler_amount', sounding && turn.amount > 0.01 && choice('technique') < 9 ? v('doppler_amount') * (0.5 + 0.5 * Math.sin(swingPhase)) : null);
    }
  };
}
