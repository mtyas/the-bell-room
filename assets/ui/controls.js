// Knobs, pictures you can drag, tooltips, typed values and the right-click menu. All of them work the same way:
// drag to change (Shift for fine steps), double-click for the usual value, wheel to nudge, click a number to type.
import { params, toNorm, fromNorm, tidy, format, parse } from './params.js';

export const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
export const rem = () => parseFloat(getComputedStyle(document.documentElement).fontSize);

export function makeControls({ state, invokeNative, setParam }) {
  const knobs = new Map();
  const reasons = new Map(); // id -> why it does nothing at the moment

  // ---- Gestures: one drag is one step to undo
  const open = new Map();
  const begin = id => { open.set(id, (open.get(id) || 0) + 1); invokeNative('beginGesture', id); };
  const end = id => {
    if (!open.get(id)) return;
    open.set(id, open.get(id) - 1);
    invokeNative('endGesture', id);
  };
  const set = (id, value) => {
    const next = params[id] ? tidy(id, value) : value;
    if (next !== state.params[id]) setParam(id, next);
  };
  /** A change in one go */
  const change = (id, value) => { begin(id); set(id, value); end(id); };

  // Many small turns of the wheel belong together
  const wheeling = new Map();
  function nudge(id, amount) {
    if (wheeling.has(id)) clearTimeout(wheeling.get(id)); else begin(id);
    wheeling.set(id, setTimeout(() => { wheeling.delete(id); end(id); }, 450));
    const now = state.params[id] ?? params[id].def;
    let next = fromNorm(id, toNorm(id, now) + amount);
    // A step too small to see still moves by the smallest one
    if (next === now) next = now + Math.sign(amount) * Math.max(params[id].step, 10 ** -params[id].places);
    set(id, next);
  }
  const wheel = (id, e) => nudge(id, (e.deltaY < 0 ? 1 : -1) * (e.shiftKey ? 0.005 : 0.025));

  // ---- Tooltip
  const tip = document.createElement('div');
  tip.className = 'tip';
  tip.setAttribute('role', 'tooltip');
  document.body.append(tip);
  let tipTimer = 0, tipFor = null;

  function hideTip() {
    clearTimeout(tipTimer);
    tip.classList.remove('shown');
    tipFor = null;
  }
  function placeTip(element) {
    const r = element.getBoundingClientRect(), t = tip.getBoundingClientRect();
    const x = clamp(r.left + r.width / 2 - t.width / 2, 6, innerWidth - t.width - 6);
    const above = r.top - t.height - 8;
    tip.style.left = `${x}px`;
    tip.style.top = `${above > 6 ? above : Math.min(r.bottom + 8, innerHeight - t.height - 6)}px`;
  }
  function showTip(element) {
    const { title, text } = element.tipText();
    if (!title && !text) return;
    tip.replaceChildren();
    if (title) tip.append(Object.assign(document.createElement('b'), { textContent: title }));
    if (text) tip.append(Object.assign(document.createElement('span'), { textContent: text }));
    tip.classList.add('shown');
    placeTip(element);
    tipFor = element;
  }
  /** text() gives { title, text } at the moment it is shown */
  function addTip(element, text) {
    element.tipText = text;
    element.addEventListener('pointerenter', () => { clearTimeout(tipTimer); tipTimer = setTimeout(() => showTip(element), 550); });
    element.addEventListener('pointerleave', hideTip);
    element.addEventListener('pointerdown', hideTip);
  }
  const paramTip = id => () => {
    const s = params[id], why = reasons.get(id);
    return { title: `${s.label}  ${format(id, state.params[id] ?? s.def)}`, text: why ? `${s.help} No effect now: ${why}.` : s.help };
  };

  // ---- Right-click menu
  const menu = document.createElement('div');
  menu.className = 'menu';
  menu.setAttribute('role', 'menu');
  document.body.append(menu);
  const closeMenu = () => menu.classList.remove('shown');
  document.addEventListener('pointerdown', e => { if (!menu.contains(e.target)) closeMenu(); }, true);
  window.addEventListener('blur', closeMenu);
  function showMenu(x, y, items) {
    hideTip();
    menu.replaceChildren(...items.map(([name, action]) => {
      const b = document.createElement('button');
      b.textContent = name;
      b.setAttribute('role', 'menuitem');
      b.onclick = () => { closeMenu(); action(); };
      return b;
    }));
    menu.classList.add('shown');
    menu.style.left = `${Math.min(x, innerWidth - menu.offsetWidth - 6)}px`;
    menu.style.top = `${Math.min(y, innerHeight - menu.offsetHeight - 6)}px`;
  }
  const paramMenu = (ids, anchor) => e => {
    e.preventDefault();
    e.stopPropagation();
    const items = [];
    for (const id of ids) items.push([`Type ${ids.length > 1 ? params[id].label : 'a value'}…`, () => typeValue(id, anchor(id))]);
    items.push([ids.length > 1 ? 'Reset all' : `Reset to ${format(ids[0], params[ids[0]].def)}`, () => ids.forEach(id => change(id, params[id].def))]);
    showMenu(e.clientX, e.clientY, items);
  };

  // ---- Typed values
  function typeValue(id, anchor) {
    hideTip();
    const r = anchor.getBoundingClientRect();
    const box = document.createElement('input');
    box.type = 'text';
    box.className = 'type-box';
    box.setAttribute('aria-label', params[id].label);
    box.value = format(id, state.params[id] ?? params[id].def);
    const width = Math.max(r.width, 7 * rem());
    Object.assign(box.style, { left: `${clamp(r.left + r.width / 2 - width / 2, 4, innerWidth - width - 4)}px`, top: `${clamp(r.top + r.height / 2 - 1.2 * rem(), 4, innerHeight - 3 * rem())}px`, width: `${width}px` });
    document.body.append(box);
    box.focus();
    box.select();
    let done = false;
    const close = keep => {
      if (done) return;
      done = true;
      const value = parse(id, box.value);
      box.remove();
      if (keep && Number.isFinite(value)) change(id, value);
    };
    box.addEventListener('keydown', e => {
      e.stopPropagation();
      if (e.key === 'Enter') close(true);
      if (e.key === 'Escape') close(false);
    });
    box.addEventListener('blur', () => close(true));
  }

  // ---- Knobs
  const arcLength = 270 / 360 * 2 * Math.PI * 19;
  function makeKnob(slot) {
    const id = slot.dataset.param, s = params[id];
    const small = slot.classList.contains('small');
    const knob = document.createElement('div');
    knob.className = `knob${small ? ' small' : ''}`;
    knob.innerHTML = `
      <svg viewBox="0 0 48 48" aria-hidden="true">
        <circle class="k-track" cx="24" cy="24" r="19" stroke-dasharray="${arcLength} 200" transform="rotate(135 24 24)"/>
        <path class="k-arc"/><path class="k-live"/>
        <circle class="k-body" cx="24" cy="24" r="13.5"/>
        <line class="k-mark" x1="24" y1="19" x2="24" y2="12.5"/>
      </svg>
      <span class="k-name"></span><button class="k-value" tabindex="-1"></button>`;
    knob.querySelector('.k-name').textContent = slot.dataset.label || s.label;
    knob.tabIndex = 0;
    knob.setAttribute('role', 'slider');
    knob.setAttribute('aria-label', s.label);
    slot.replaceWith(knob);
    const arc = knob.querySelector('.k-arc'), live = knob.querySelector('.k-live'), mark = knob.querySelector('.k-mark'), value = knob.querySelector('.k-value');

    const point = (n, r) => {
      const a = (135 + 270 * n) * Math.PI / 180;
      return `${(24 + r * Math.cos(a)).toFixed(2)} ${(24 + r * Math.sin(a)).toFixed(2)}`;
    };
    const path = (a, b, r) => {
      const [lo, hi] = a < b ? [a, b] : [b, a];
      return hi - lo < 0.002 ? '' : `M${point(lo, r)}A${r} ${r} 0 ${(hi - lo) * 270 > 180 ? 1 : 0} 1 ${point(hi, r)}`;
    };
    let shownLive = null;
    const view = {
      knob, value,
      show(v) {
        const n = toNorm(id, v), zero = s.min < 0 ? toNorm(id, 0) : 0;
        arc.setAttribute('d', path(zero, n, 19));
        mark.setAttribute('transform', `rotate(${-135 + 270 * n} 24 24)`);
        value.textContent = format(id, v);
        knob.setAttribute('aria-valuetext', value.textContent);
        if (shownLive !== null) { const l = shownLive; shownLive = null; view.live(l); }
      },
      /** Where the sound really is at the moment, or null */
      live(v) {
        if (v === shownLive) return;
        shownLive = v;
        live.setAttribute('d', v === null ? '' : path(toNorm(id, state.params[id] ?? s.def), toNorm(id, v), 22.6));
      }
    };
    if (!knobs.has(id)) knobs.set(id, []);
    knobs.get(id).push(view);
    view.show(state.params[id] ?? s.def);

    let drag = null, moved = false;
    knob.addEventListener('pointerdown', e => {
      if (e.button !== 0) return;
      e.preventDefault();
      knob.focus({ preventScroll: true });
      drag = { y: e.clientY, x: e.clientX, norm: toNorm(id, state.params[id] ?? s.def), onValue: e.target === value };
      moved = false;
      knob.setPointerCapture(e.pointerId);
    });
    knob.addEventListener('pointermove', e => {
      if (!drag) return;
      const way = (drag.y - e.clientY) + (e.clientX - drag.x);
      if (!moved) {
        if (Math.abs(way) < 2) return;
        moved = true;
        begin(id);
        knob.classList.add('held');
      }
      drag.norm = clamp(drag.norm + way / (e.shiftKey ? 1400 : 190), 0, 1);
      drag.y = e.clientY;
      drag.x = e.clientX;
      set(id, fromNorm(id, drag.norm));
    });
    const stop = e => {
      if (!drag) return;
      const { onValue } = drag;
      drag = null;
      knob.classList.remove('held');
      if (moved) end(id);
      else if (onValue && e.type === 'pointerup') typeValue(id, value);
    };
    knob.addEventListener('pointerup', stop);
    knob.addEventListener('pointercancel', stop);
    knob.addEventListener('dblclick', e => { if (e.target !== value) change(id, s.def); });
    knob.addEventListener('wheel', e => { e.preventDefault(); wheel(id, e); }, { passive: false });
    knob.addEventListener('contextmenu', paramMenu([id], () => value));
    knob.addEventListener('keydown', e => {
      const by = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key];
      if (by) { e.preventDefault(); nudge(id, by * (e.shiftKey ? 0.002 : 0.01)); }
      if (e.key === 'Enter') { e.preventDefault(); typeValue(id, value); }
    });
    addTip(knob, paramTip(id));
  }

  // ---- A picture with grips. draw(g, w, h) paints it and returns its grips:
  //      { x, y, ids, drag(x, y, e) }. Whatever they set, the picture follows.
  const pictures = [];
  function makePicture(canvas, { draw, pick, ids = [], tip: tipText, animated = () => false }) {
    let grips = [], hover = -1, held = null, dirty = true, wasMoving = false;
    const g = canvas.getContext('2d');
    const size = () => [canvas.clientWidth, canvas.clientHeight];
    const at = e => { const r = canvas.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
    const nearest = (x, y) => {
      let best = -1, far = 2.4 * rem();
      grips.forEach((grip, i) => {
        const d = Math.hypot(grip.x - x, grip.y - y);
        if (d < far) { far = d; best = i; }
      });
      return best;
    };

    const picture = {
      canvas,
      touch() { dirty = true; },
      /** Once a frame */
      frame(now) {
        const moving = animated();
        if (!dirty && !moving && !wasMoving) return;
        const [w, h] = size();
        if (!w || !h) return;
        dirty = false;
        wasMoving = moving;
        const ratio = window.devicePixelRatio || 1;
        const W = Math.round(w * ratio), H = Math.round(h * ratio);
        if (canvas.width !== W || canvas.height !== H) { canvas.width = W; canvas.height = H; }
        g.setTransform(ratio, 0, 0, ratio, 0, 0);
        g.clearRect(0, 0, w, h);
        grips = draw(g, w, h, rem(), now) || [];
        const active = held ? held.index : hover;
        grips.forEach((grip, i) => {
          if (grip.hidden) return;
          const r = (i === active ? 0.72 : 0.55) * rem();
          g.beginPath();
          g.arc(grip.x, grip.y, r, 0, 2 * Math.PI);
          g.fillStyle = i === active ? '#f3ead6' : '#141a17';
          g.fill();
          g.lineWidth = 0.18 * rem();
          g.strokeStyle = grip.colour || '#d3b06a';
          g.stroke();
        });
      }
    };
    pictures.push(picture);
    new ResizeObserver(() => picture.touch()).observe(canvas);

    const drag = e => {
      let [x, y] = at(e);
      if (e.shiftKey) {
        // Fine: a sixth of the way
        held.fine ??= { x, y, fromX: held.x, fromY: held.y };
        x = held.fine.fromX + (x - held.fine.x) / 6;
        y = held.fine.fromY + (y - held.fine.y) / 6;
      } else held.fine = null;
      held.x = x;
      held.y = y;
      held.grip.drag(x, y);
      picture.touch();
    };
    canvas.addEventListener('pointerdown', e => {
      if (e.button !== 0) return;
      e.preventDefault();
      const [x, y] = at(e);
      let index = nearest(x, y);
      if (index < 0 && pick) index = pick(x, y, size());
      const grip = grips[index];
      if (!grip) return;
      held = { index, grip, x, y };
      canvas.setPointerCapture(e.pointerId);
      grip.start?.(x, y);
      grip.ids.forEach(begin);
      canvas.classList.add('held');
      if (grip.jump !== false) drag(e);
    });
    canvas.addEventListener('pointermove', e => {
      if (held) return drag(e);
      const [x, y] = at(e);
      let i = nearest(x, y);
      if (i < 0 && pick) i = pick(x, y, size());
      if (i !== hover) { hover = i; canvas.style.cursor = i < 0 ? 'default' : 'grab'; picture.touch(); }
    });
    const stop = () => {
      if (!held) return;
      held.grip.ids.forEach(end);
      held = null;
      canvas.classList.remove('held');
      picture.touch();
    };
    canvas.addEventListener('pointerup', stop);
    canvas.addEventListener('pointercancel', stop);
    canvas.addEventListener('pointerleave', () => { if (hover >= 0) { hover = -1; picture.touch(); } });
    const under = e => {
      const [x, y] = at(e);
      let i = nearest(x, y);
      if (i < 0 && pick) i = pick(x, y, size());
      return grips[i];
    };
    canvas.addEventListener('dblclick', e => (under(e)?.ids || []).forEach(id => change(id, params[id].def)));
    canvas.addEventListener('wheel', e => {
      e.preventDefault();
      const grip = under(e);
      if (grip) wheel(grip.wheel?.(e) || grip.ids[grip.ids.length - 1], e);
    }, { passive: false });
    canvas.addEventListener('contextmenu', e => paramMenu(under(e)?.ids || ids, () => canvas)(e));
    addTip(canvas, () => {
      const grip = grips[hover];
      return grip ? { title: grip.ids.map(id => `${params[id].label} ${format(id, state.params[id] ?? params[id].def)}`).join('  ·  '), text: grip.help || tipText } : { title: '', text: tipText };
    });
    return picture;
  }

  // ---- Buttons in a row, and lists: one parameter each
  const choices = new Map();
  function bindChoice(container, id) {
    const buttons = [...container.querySelectorAll('[data-val]')];
    container.setAttribute('role', 'radiogroup');
    buttons.forEach(b => {
      b.setAttribute('role', 'radio');
      b.addEventListener('click', () => change(id, Number(b.dataset.val)));
      if (b.title) { const text = b.title; b.dataset.help = text; b.removeAttribute('title'); addTip(b, () => ({ title: b.textContent, text })); }
    });
    addChoice(id, container, v => buttons.forEach(b => {
      const on = Number(b.dataset.val) === v;
      b.classList.toggle('active', on);
      b.setAttribute('aria-checked', String(on));
    }));
  }
  function bindSelect(select, id) {
    select.addEventListener('change', () => change(id, Number(select.value)));
    addChoice(id, select.closest('.field') || select, v => { select.value = String(v); });
  }
  function bindToggle(button, id) {
    button.addEventListener('click', () => change(id, (state.params[id] ?? 0) >= 0.5 ? 0 : 1));
    addChoice(id, button, v => { button.classList.toggle('active', v >= 0.5); button.setAttribute('aria-pressed', String(v >= 0.5)); });
  }
  function addChoice(id, element, show) {
    if (!choices.has(id)) choices.set(id, []);
    choices.get(id).push({ element, show });
  }

  return {
    begin, end, set, change, addTip, makePicture, bindChoice, bindSelect, bindToggle, showMenu, hideTip,
    makeKnobs() { document.querySelectorAll('.knob-slot').forEach(makeKnob); },

    /** A value has changed, here or in the host */
    sync(id, value) {
      for (const k of knobs.get(id) || []) k.show(value);
      for (const c of choices.get(id) || []) c.show(Math.round(value));
      if (tipFor) showTip(tipFor);
    },
    showChoice(id, value) { for (const c of choices.get(id) || []) c.show(value); },
    live(id, value) { for (const k of knobs.get(id) || []) k.live(value); },

    /** { id: why } for everything that can't be heard at the moment */
    setIdle(idle) {
      reasons.clear();
      for (const [id, why] of Object.entries(idle)) reasons.set(id, why);
      for (const [id, views] of knobs) for (const v of views) v.knob.classList.toggle('idle', reasons.has(id));
      for (const [id, list] of choices) for (const c of list) c.element.classList.toggle('idle', reasons.has(id));
    },
    isIdle: id => reasons.has(id),
    get dragging() { return [...open.values()].some(n => n > 0); },
    touchPictures() { pictures.forEach(p => p.touch()); },
    frame(now) { for (const p of pictures) if (p.canvas.offsetParent) p.frame(now); }
  };
}
