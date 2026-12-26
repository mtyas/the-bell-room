// Every number and switch the window shows: its range (the plugin sends its own, which win), its unit and what it does.

const noteNames = ['C', 'C♯', 'D', 'E♭', 'E', 'F', 'F♯', 'G', 'A♭', 'A', 'B♭', 'B'];

export const noteName = note => `${noteNames[((note % 12) + 12) % 12]}${Math.floor(note / 12) - 1}`;

/** "C#4", "Db4", "C♯4" or "61" */
export function parseNote(text) {
  const m = /^\s*([a-g])\s*([#♯b♭]?)\s*(-?\d+)\s*$/i.exec(text);
  if (!m) return parseFloat(text);
  const step = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 }[m[1].toLowerCase()];
  return (Number(m[3]) + 1) * 12 + step + (m[2] === '#' || m[2] === '♯' ? 1 : m[2] ? -1 : 0);
}

const p = (label, min, max, def, unit, places, skew, help) => ({ label, min, max, def, unit, places, skew, help, step: 0 });

export const params = {
  master_gain: p('Output', 0, 100, 78, '%', 0, 1, 'The level of the whole instrument.'),

  shake_rate: p('Rate', 1.5, 22, 7.5, 'Hz', 1, 0.55, 'How fast the bell is shaken.'),
  shake_max_count: p('Shakes', 1, 16, 8, '', 0, 1, 'How many strokes the hardest key press gives. Softer keys give fewer.'),
  shake_intensity: p('Strength', 0, 100, 75, '%', 0, 1, 'How hard the hand shakes: louder strokes, and more of them.'),
  shake_humanize: p('Humanize', 0, 100, 22, '%', 0, 1, 'Small differences in time and force from stroke to stroke.'),
  shake_taper: p('Taper', -100, 50, -35, '%', 0, 1, 'Whether the strokes fade away (below zero) or build up (above zero).'),
  hand_damp: p('Hand Damp', 0, 100, 15, '%', 0, 1, 'How firmly the hand stops the bell when the key goes up.'),

  strike_hardness: p('Hardness', 0, 100, 50, '%', 0, 1, 'Moves the recordings from the soft take to the hard one.'),
  sample_mix: p('Recordings', 0, 100, 60, '%', 0, 1, 'The balance between the recorded bells and the bell model.'),
  sample_pitch_offset: p('Rec. Pitch', -12, 12, 0, 'st', 2, 1, 'Tunes the recordings against the bell model.'),
  sample_decay: p('Rec. Decay', 0.15, 10, 4.5, 's', 2, 0.45, 'How long the recordings ring.'),
  base_octave: p('Octave', -2, 2, 0, '', 0, 1, 'Moves the whole instrument by octaves.'),

  inharmonicity: p('Stretch', 0.5, 1.8, 1, '×', 2, 1, 'Pulls the partials apart (above 1) or together (below 1).'),
  tierce_tune: p('Tierce', -1, 1, 0, '', 2, 1, 'Turns the third of the bell from minor to major.'),
  hum_level: p('Hum', 0, 150, 35, '%', 0, 1, 'The deep note an octave under the bell.'),
  brightness: p('Brightness', 0, 100, 55, '%', 0, 1, 'The level of all the upper partials.'),
  warble_depth: p('Warble', 0, 100, 25, '%', 0, 1, 'The slow beating of a bell that is not perfectly round.'),
  warble_rate: p('Warble Rate', 0.2, 12, 2.4, 'Hz', 1, 0.5, 'How fast the warble beats.'),
  modal_decay: p('Bell Decay', 0.15, 12, 4.2, 's', 2, 0.45, 'How long the bell model rings.'),
  hf_damp: p('High Damp', 0, 100, 45, '%', 0, 1, 'How much sooner the upper partials die away.'),
  pitch_drop: p('Droop', -50, 50, -8, 'ct', 0, 1, 'A bend in pitch at the moment of the strike.'),

  clapper_level: p('Impact', 0, 100, 35, '%', 0, 1, 'How hard the clapper bites: from a soft touch to a sharp edge at the front of the note.'),
  attack_ms: p('Attack', 0.2, 600, 2, 'ms', 1, 0.3, 'How slowly the sound swells in.'),
  jingle_amount: p('Shimmer', 0, 100, 12, '%', 0, 1, 'High, silvery partials above the strike.'),
  sympathy: p('Sympathy', 0, 100, 20, '%', 0, 1, 'The metal of the room ringing along.'),

  filter_cutoff: p('Cutoff', 150, 20000, 16000, 'Hz', 0, 0.3, 'Where the filter starts to work.'),
  filter_res: p('Resonance', 0, 90, 10, '%', 0, 1, 'A peak at the cutoff.'),
  filter_tilt: p('Tilt', -100, 100, 30, '%', 0, 1, 'Above zero the highs rise and the lows sink, below zero the other way round. The cutoff is the middle of the seesaw.'),
  filter_vel: p('Velocity', 0, 100, 35, '%', 0, 1, 'How far a hard strike opens the filter, or tips the tilt. The green line shows the last strike.'),
  saturation: p('Drive', 0, 100, 10, '%', 0, 1, 'Warm brass overtones.'),
  stereo_width: p('Width', 0, 150, 100, '%', 0, 1, 'How wide the bells stand across the table.'),

  reverb_mix: p('Room Mix', 0, 100, 35, '%', 0, 1, 'How much of the space you hear.'),
  reverb_size: p('Size', 10, 100, 55, '%', 0, 1, 'The size of the room, from a parlour of 6 metres to a hall of 18.'),
  reverb_decay: p('Decay', 0.3, 12, 2.4, 's', 1, 0.4, 'How long the room answers.'),
  reverb_damp: p('Damping', 0, 100, 40, '%', 0, 1, 'How much the room swallows the highs.'),
  reverb_predelay: p('Pre-delay', 0, 80, 12, 'ms', 0, 1, 'The gap before the room answers.'),
  reverb_shimmer: p('Oct. Shimmer', 0, 100, 0, '%', 0, 1, 'An octave above, floating in the tail of the room.'),

  doppler_amount: p('Swing', 0, 100, 28, '%', 0, 1, 'How far the ringing bell swings towards the microphone and back.'),
  doppler_rate: p('Swing Rate', 0.3, 8, 2.2, 'Hz', 1, 0.5, 'How fast it swings.'),
  doppler_mix: p('Pitch ↔ Level', -100, 100, 0, '%', 0, 1, 'Left: the swing bends the pitch. Right: it moves the loudness.'),

  mic_distance: p('Mic Distance', 0.2, 6, 1.35, 'm', 2, 0.6, 'How far the microphones stand from the bells.'),
  mic_far: p('Beyond 6 m', 0, 15, 0, 'm', 1, 0.6, 'How much farther than 6 metres the microphones go, as far as the room allows.'),
  mic_pan: p('Mic Side', -1, 1, 0, '', 2, 1, 'Left or right of the table.'),
  mic_height: p('Mic Height', 0.3, 3.5, 1.5, 'm', 2, 1, 'How high the microphones hang.'),

  size_tracking: p('Size', 0, 100, 0, '%', 0, 1, 'Big bells ring longer and are struck by a heavier, slower clapper.'),
  symp_bells: p('Answering', 0, 100, 0, '%', 0, 1, 'The other bells on the table ring along when their note is in the sound.'),
  ring_gap: p('Bell Gap', 60, 800, 220, 'ms', 0, 0.6, 'The time from one bell to the next.'),
  ring_tenor: { ...p('Tenor', 36, 84, 60, '', 0, 1, 'The lowest bell. The others climb a major scale above it.'), note: true },
  ring_striking: p('Uneven', 0, 100, 15, '%', 0, 1, 'How unevenly the ringers strike.')
};

const partialNames = ['Hum', 'Prime', 'Tierce', 'Quint', 'Nominal', 'Upper', 'High', 'Air'];
[35, 100, 42, 39, 18, 13, 9, 6].forEach((def, i) => {
  params[`partial_${i + 1}`] = p(partialNames[i], 0, 150, def, '%', 0, 1, `The level of partial ${i + 1}.`);
});

/** { id: [min, max, step, default, skew] } from the plugin */
export function useRanges(ranges) {
  for (const [id, [min, max, step, def, skew]] of Object.entries(ranges || {}))
    if (params[id]) Object.assign(params[id], { min, max, step, def, skew });
}

const clamp = (v, a, b) => Math.max(a, Math.min(b, v));

/** 0 to 1, as the plugin and the host count it */
export function toNorm(id, value) {
  const { min, max, skew } = params[id];
  return Math.pow(clamp((value - min) / (max - min), 0, 1), skew);
}

export function fromNorm(id, norm) {
  const { min, max, skew } = params[id];
  return tidy(id, min + (max - min) * Math.pow(clamp(norm, 0, 1), 1 / skew));
}

/** Inside the range, and rounded to what the read-out can show */
export function tidy(id, value) {
  const { min, max, step, places } = params[id];
  const size = value > 1000 ? 10 : Math.max(step, 10 ** -places);
  return clamp(Number((Math.round(value / size) * size).toFixed(4)), min, max);
}

export function format(id, value) {
  const s = params[id];
  if (s.note) return noteName(Math.round(value));
  if (id === 'filter_cutoff' && value >= 1000) return `${(value / 1000).toFixed(value >= 10000 ? 1 : 2)} kHz`;
  if (id === 'mic_pan') return Math.abs(value) < 0.005 ? 'centre' : `${Math.round(Math.abs(value) * 100)} ${value < 0 ? 'L' : 'R'}`;
  if (id === 'base_octave') return value > 0 ? `+${Math.round(value)}` : `${Math.round(value) || 0}`;
  let text = value.toFixed(s.places);
  if (!/[1-9]/.test(text)) text = text.replace('-', '');
  if (s.min < 0 && value > 0 && /[1-9]/.test(text)) text = `+${text}`;
  return s.unit ? `${text}${s.unit === '×' ? '' : ' '}${s.unit}` : text;
}

/** What someone typed. NaN if it can't be read */
export function parse(id, text) {
  const s = params[id];
  const plain = text.trim().replace(',', '.').replace('−', '-');
  if (s.note) return parseNote(plain);
  if (id === 'mic_pan') {
    if (/^c/i.test(plain)) return 0;
    const side = /l/i.test(plain) ? -1 : 1;
    const n = parseFloat(plain.replace(/[lr\s]/gi, ''));
    return Math.abs(n) > 1 || /[lr]/i.test(plain) ? side * n / 100 : n;
  }
  const n = parseFloat(plain);
  if (s.unit === 'Hz' && /k/i.test(plain)) return n * 1000;
  if (s.unit === 'ms' && /\ds|\d\s+s/i.test(plain)) return n * 1000;
  if (s.unit === 's' && /ms/i.test(plain)) return n / 1000;
  return n;
}
