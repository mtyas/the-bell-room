// Pure pointer state for grabbing and shaking bells with mouse/touch.
export class BellGestures {
  constructor({ strike, grab, move, release, canPlay = () => true }) {
    Object.assign(this, { strike, grab, move, release, canPlay });
    this.pointers = new Map();
  }

  down(id, bell, x, y, time, pressure = 0.8) {
    if (!this.canPlay() || this.pointers.has(id) || this.pointers.size >= 2 ||
        [...this.pointers.values()].some(p => p.bell === bell)) {
      return false;
    }
    const used = new Set([...this.pointers.values()].map(p => p.hand));
    let hand = bell % 4 < 2 ? 0 : 1;
    if (used.has(hand)) hand = 1 - hand;
    this.pointers.set(id, { bell, hand, x, y, originX: x, originY: y, path: 0, last: time });
    this.grab(bell, hand);
    this.strike(bell, pressure);
    return true;
  }

  motion(id, x, y, time) {
    const p = this.pointers.get(id);
    if (!p) return;
    const dx = x - p.x;
    const dy = y - p.y;
    const step = Math.hypot(dx, dy);
    p.x = x;
    p.y = y;
    if (step >= 0.75) p.path += Math.min(step, 60);
    this.move(p.bell, Math.max(-100, Math.min(100, x - p.originX)), Math.max(-100, Math.min(100, y - p.originY)), dx, dy);
    if (p.path >= 14 && time - p.last >= 95) {
      this.strike(p.bell, Math.min(1, 0.48 + p.path / 95));
      p.path = 0;
      p.last = time;
    }
  }

  up(id) {
    const p = this.pointers.get(id);
    if (!p) return;
    this.release(p.bell, p.hand);
    this.pointers.delete(id);
  }

  clear() {
    for (const id of [...this.pointers.keys()]) this.up(id);
  }
}
