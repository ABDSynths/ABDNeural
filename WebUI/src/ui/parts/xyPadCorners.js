/**
 * NEURONiK — esquinas clicables del pad XY (parte de xyPad.js).
 */

import { CORNER_SLOTS, CORNER_KEYBOARD_HINT, MORPH_IDS } from './xyPadState.js';
import { displayableName, MODEL_SLOT_LABELS } from '../modelSlots.js';

export function setupCorners(s) {
  const padSurface = s.pad.pad;
  padSurface.title = 'Arrastrar = mover · Shift = fino (1/10)';

  const cornerFrom = (event) => event.target?.closest?.('.abd-xypad__corner') ?? null;

  const blockCornerPress = (event) => {
    if (cornerFrom(event)) {
      event.stopPropagation();
      event.preventDefault();
    }
  };

  padSurface.addEventListener('pointerdown', blockCornerPress, true);

  padSurface.addEventListener('click', (event) => {
    const corner = cornerFrom(event);
    if (corner && s.onCornerClick) s.onCornerClick(CORNER_SLOTS[corner.dataset.corner] ?? 0);
  });

  padSurface.addEventListener('keydown', (event) => {
    if (event.key !== 'Enter' && event.key !== ' ') return;
    const corner = cornerFrom(event);
    if (corner && s.onCornerClick) {
      event.preventDefault();
      s.onCornerClick(CORNER_SLOTS[corner.dataset.corner] ?? 0);
    }
  });
}

export function paintCorners(s, models) {
  const entries = [0, 1, 2, 3].map((slot) => {
    const entry = Array.isArray(models)
      ? models.find((candidate) => candidate?.slot === slot)
      : null;
    return { name: displayableName(entry) ?? '', divergent: entry?.isValid === false };
  });
  const names = entries.map((entry) => entry.name);

  const key = names.join('\u0000');
  if (key === s.cornerKey) return;

  s.cornerKey = key;
  s.pad.setCorners(names);

  for (const corner of s.pad.pad.querySelectorAll('.abd-xypad__corner')) {
    const index = ['tl', 'tr', 'bl', 'br'].indexOf(corner.dataset.corner);
    const entry = entries[index] ?? { name: '', divergent: false };

    corner.dataset.divergent = String(entry.divergent === true);

    if (entry.name !== '') {
      corner.dataset.clickable = 'true';
      corner.setAttribute('role', 'button');
      corner.tabIndex = 0;
      corner.title = entry.divergent
        ? `"${corner.textContent}": el motor no ha podido cargar el fichero (¿movido o borrado?) · Clic: abrir MODELOS · ${CORNER_KEYBOARD_HINT}`
        : `Abrir MODELOS: ranura ${MODEL_SLOT_LABELS[index]} "${corner.textContent}" · ${CORNER_KEYBOARD_HINT}`;
    } else {
      delete corner.dataset.clickable;
      corner.removeAttribute('role');
      corner.removeAttribute('tabindex');
      corner.title = '';
    }
  }
}
