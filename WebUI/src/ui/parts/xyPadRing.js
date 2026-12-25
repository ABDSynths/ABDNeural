/**
 * NEURONiK — anillo morph-Z (parte de xyPad.js).
 */

import { MORPH_IDS, LAYER_IDS, Z_STEP, Z_PAGE, FINE_SCALE } from './xyPadState.js';

export function ringSvg() {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('viewBox', '0 0 100 100');
  svg.innerHTML = `
    <circle class="zring-track" cx="50" cy="50" r="47"></circle>
    <circle class="zring-hit"   cx="50" cy="50" r="47"></circle>
    <circle class="zring-fill"  cx="50" cy="50" r="47" pathLength="100"
            transform="rotate(-90 50 50)"></circle>
    <circle class="zring-mod"   cx="50" cy="50" r="47" pathLength="100"
            transform="rotate(-90 50 50)" stroke-dasharray="0 100"></circle>`;
  return svg;
}

export function setupRing(s) {
  const ring = document.createElement('div');
  ring.className = 'xy-pad__zring';
  ring.tabIndex = 0;
  ring.setAttribute('role', 'slider');
  ring.setAttribute('aria-label', 'Morph Z');
  ring.setAttribute('aria-valuemin', '0');
  ring.setAttribute('aria-valuemax', '1');
  ring.setAttribute('aria-valuenow', '0');
  ring.setAttribute('aria-valuetext', 'Morph Z 0%');

  const svg = ringSvg();
  ring.appendChild(svg);
  s.element.appendChild(ring);

  const zFill = svg.querySelector('.zring-fill');
  const zModFill = svg.querySelector('.zring-mod');

  ring.title = 'Arrastrar = girar · Shift = fino (1/10)';

  s.ring = ring;
  s.svg = svg;
  s.zFill = zFill;
  s.zModFill = zModFill;

  return { ring, svg, zFill, zModFill };
}

export function renderZ(s) {
  s.zFill.setAttribute('stroke-dasharray', `${s.zValue * 100} 100`);

  const snap = (v) => Math.round(v * 100);
  const baseInt = Math.max(0, Math.min(100, snap(s.zValue)));
  const spanInt = Math.min(100, Math.abs(snap(s.zMod)));
  const startInt = s.zMod < 0
    ? (((baseInt - spanInt) % 100) + 100) % 100
    : baseInt;

  s.zModFill.setAttribute('stroke-dashoffset', `${-startInt}`);
  s.zModFill.setAttribute('stroke-dasharray', `${spanInt} 100`);

  s.ring.setAttribute('aria-valuenow', `${s.zValue}`);
  s.ring.setAttribute('aria-valuetext', `Morph Z ${Math.round(s.zValue * 100)}%`);

  const effective = Math.min(1, Math.max(0, s.zValue + s.zMod));
  s.zEffective.textContent = `· Z ${Math.round(effective * 100)}%`;
}

export function setZ(s, value, notify = false) {
  s.zValue = Math.min(1, Math.max(0, Number.isFinite(value) ? value : 0));
  renderZ(s);

  if (notify) {
    s.onEdit?.(MORPH_IDS.z, s.zValue, 'end');
    for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'end');
  }
}

export function setZMod(s, modAmount) {
  const amount = Number(modAmount);
  s.zMod = Number.isFinite(amount) ? Math.min(1, Math.max(-1, amount)) : 0;
  renderZ(s);
}

export function applyRingPointer(s, event) {
  const rect = s.svg.getBoundingClientRect();
  const dx = event.clientX - (rect.left + rect.width / 2);
  const dy = event.clientY - (rect.top + rect.height / 2);

  let v = Math.atan2(dx, -dy) / (2 * Math.PI);
  if (v < 0) v += 1;

  setZ(s, v);
  s.onEdit?.(MORPH_IDS.z, s.zValue, 'change');
  for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'change');
}

export function setupRingEvents(s) {
  const { svg, ring } = s;

  svg.addEventListener('pointerdown', (event) => {
    s.zDragging = true;
    try { svg.setPointerCapture(event.pointerId); } catch { /* jsdom */ }
    ring.focus({ preventScroll: true });
    s.onEdit?.(MORPH_IDS.z, s.zValue, 'begin');
    for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'begin');
    applyRingPointer(s, event);
  });

  svg.addEventListener('pointermove', (event) => {
    if (s.zDragging) applyRingPointer(s, event);
  });

  let zFineActive = false;
  let zFineAnchor = null;

  function pointerAngle(event) {
    const rect = s.svg.getBoundingClientRect();
    const dx = event.clientX - (rect.left + rect.width / 2);
    const dy = event.clientY - (rect.top + rect.height / 2);
    let v = Math.atan2(dx, -dy) / (2 * Math.PI);
    return v < 0 ? v + 1 : v;
  }

  ring.addEventListener('pointermove', (event) => {
    if (!s.zDragging || !event.shiftKey) return;
    if (!zFineActive) {
      zFineActive = true;
      zFineAnchor = { angle: pointerAngle(event), z: s.zValue };
    }
    event.stopImmediatePropagation();
    let delta = pointerAngle(event) - zFineAnchor.angle;
    if (delta > 0.5) delta -= 1;
    else if (delta < -0.5) delta += 1;
    setZ(s, zFineAnchor.z + delta * FINE_SCALE);
    s.onEdit?.(MORPH_IDS.z, s.zValue, 'change');
    for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'change');
  }, true);

  const endZFine = () => { zFineActive = false; };
  ring.addEventListener('pointerup', endZFine, true);
  ring.addEventListener('pointercancel', endZFine, true);

  const endZDrag = () => {
    if (!s.zDragging) return;
    s.zDragging = false;
    s.onEdit?.(MORPH_IDS.z, s.zValue, 'end');
    for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'end');
  };

  svg.addEventListener('pointerup', endZDrag);
  svg.addEventListener('pointercancel', endZDrag);

  ring.addEventListener('keydown', (event) => {
    const moves = {
      ArrowUp: Z_STEP,
      ArrowRight: Z_STEP,
      ArrowDown: -Z_STEP,
      ArrowLeft: -Z_STEP,
      PageUp: Z_PAGE,
      PageDown: -Z_PAGE,
    };

    if (event.key in moves) {
      setZ(s, s.zValue + moves[event.key]);
    } else if (event.key === 'Home') {
      setZ(s, 0);
    } else if (event.key === 'End') {
      setZ(s, 1);
    } else {
      return;
    }

    if (s.zValue !== s.lastZ) {
      s.lastZ = s.zValue;
      s.onEdit?.(MORPH_IDS.z, s.zValue, 'end');
      for (const id of LAYER_IDS) s.onEdit?.(id, s.zValue, 'end');
    }
    event.preventDefault();
  });

  renderZ(s);
}
