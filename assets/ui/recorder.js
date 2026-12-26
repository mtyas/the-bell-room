// What the hands do on the stage, as notes: recorded here and dragged to a track, or sent out as it happens.

const $ = id => document.getElementById(id);

export function setUpRecorder({ invokeNative, controls }) {
  const command = (...args) => invokeNative('command', ...args);
  let recording = false, strokes = 0, sendsMidi = false, messageTimer = 0;

  function say(text) {
    clearTimeout(messageTimer);
    $('takeMessage').textContent = text || '';
    if (text) messageTimer = setTimeout(() => say(''), 5000);
  }

  $('recordBtn').onclick = () => { command('record', !recording); say(''); };
  $('clearTake').onclick = () => command('clearTake');
  $('saveTake').onclick = async () => say(await command('saveTake'));
  $('midiOut').onclick = () => command('settings', { midiOut: !sendsMidi });

  // The page only sees that the drag starts: from there the system carries the file
  const chip = $('dragTake');
  let from = null;
  chip.addEventListener('pointerdown', e => { if (e.button === 0) from = [e.clientX, e.clientY]; });
  window.addEventListener('pointermove', e => {
    if (!from || Math.hypot(e.clientX - from[0], e.clientY - from[1]) < 4) return;
    from = null;
    if (e.buttons & 1) command('dragTake').then(say);
  });
  window.addEventListener('pointerup', () => { from = null; });

  for (const [id, title, text] of [
    ['recordBtn', 'Record', 'Writes down every stroke that sounds, from the stage, the keys and the shaking. A new recording replaces the last one.'],
    ['dragTake', 'Drag this to a MIDI track', 'Every stroke is a note of its own. If your DAW was playing, drop it at the start of the bar in which the first stroke fell.'],
    ['saveTake', '', 'Saves the take as a MIDI file.'], ['clearTake', '', 'Forgets the take.'],
    ['midiOut', 'MIDI out', 'Sends every stroke out of the plugin as it sounds, so that your DAW can record it on another track.'],
    ['writtenPill', 'A take is playing', 'It already holds every stroke, so the plugin adds no shaking of its own. This ends with the take, or when playback stops.']
  ]) controls.addTip($(id), () => ({ title, text }));

  return {
    setSettings(settings) {
      sendsMidi = !!settings?.midiOut;
      $('midiOut').classList.toggle('active', sendsMidi);
      $('midiOut').setAttribute('aria-pressed', String(sendsMidi));
    },
    live({ take, asWritten }) {
      if (!take) return;
      const seconds = take[2];
      [recording, strokes] = take;
      $('recordBtn').classList.toggle('active', recording);
      $('recordBtn').setAttribute('aria-pressed', String(recording));
      $('recordBtn').lastElementChild.textContent = recording ? 'Stop' : 'Record';
      $('takeTools').hidden = !strokes && !recording;
      $('takeInfo').textContent = `${strokes} stroke${strokes === 1 ? '' : 's'}  ·  ${Math.floor(seconds / 60)}:${String(Math.round(seconds) % 60).padStart(2, '0')}`;
      for (const id of ['dragTake', 'saveTake', 'clearTake']) $(id).disabled = !strokes || recording;
      $('writtenPill').hidden = !asWritten;
    }
  };
}
