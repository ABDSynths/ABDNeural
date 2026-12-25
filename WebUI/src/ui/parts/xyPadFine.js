/**
 * NEURONiK — arrastre fino (Shift = 1/10) del pad y del aro (parte de xyPad.js).
 */

import { FINE_SCALE, MORPH_IDS, LAYER_IDS } from './xyPadState.js';

export function setupFineDrag(s, padSurface) {
  const clamp01 = (value) => Math.min(1, Math.max(0, value));

  s.element.addEventListener('pointermove', (event) => {
    if (!s.dragging || !event.shiftKey) return;
    if (!s.fineActive) {
      s.fineActive = true;
      s.fineAnchor = { x: s.pad.getValue().x, y: s.pad.getValue().y, px: event.clientX, py: event.clientY };
    }
    event.stopImmediatePropagation();
    const rect = padSurface.getBoundingClientRect();
    const x = clamp01(s.fineAnchor.x + ((event.clientX - s.fineAnchor.px) / rect.width) * FINE_SCALE);
    const y = clamp01(s.fineAnchor.y - ((event.clientY - s.fineAnchor.py) / rect.height) * FINE_SCALE);
    s.pad.setValue({ x, y }, true);
  }, true);

  const endFineDrag = () => { s.fineActive = false; };
  s.element.addEventListener('pointerup', endFineDrag, true);
  s.element.addEventListener('pointercancel', endFineDrag, true);
}
