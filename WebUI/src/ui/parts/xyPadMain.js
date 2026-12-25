/**
 * NEURONiK — createXyPad: el pad XY del bloque MODEL (parte principal de xyPad.js).
 * Orquesta los submódulos de ui/parts/xyPad-*.js.
 */

import { createXyPadState } from './xyPadState.js';
import { createPadElementAndInstance, setupReadoutRow } from './xyPadElement.js';
import { setupDivergence, paintDivergence } from './xyPadDivergence.js';
import { setupFineDrag } from './xyPadFine.js';
import { setupCorners, paintCorners } from './xyPadCorners.js';
import { setupRing, setZ, setZMod, setupRingEvents } from './xyPadRing.js';

/**
 * El pad XY del bloque MODEL: morphX/morphY dibujados, con los nombres de los
 * modelos A–D en las esquinas. (Ver documentacion completa en xyPad.js.)
 */
export function createXyPad({ onEdit = null, onTelemetry = null, onCornerClick = null } = {}) {
  const s = createXyPadState({ onEdit, onTelemetry, onCornerClick });

  const { element, pad } = createPadElementAndInstance(s);
  setupReadoutRow(s);
  setupDivergence(s);
  setupFineDrag(s, pad.pad);
  setupCorners(s);
  setupRing(s);
  setupRingEvents(s);

  return {
    element,
    pad,
    setZMod: (mod) => setZMod(s, mod),

    paint(parameters, state) {
      paintCorners(s, state?.models ?? null);

      if (!s.zDragging) {
        setZ(s, parameters?.morphZ ?? 0);
        s.lastZ = s.zValue;
      }

      if (!s.dragging) {
        s.pad.setValue({ x: parameters?.morphX ?? 0, y: parameters?.morphY ?? 0 });
        s.last = { x: parameters?.morphX ?? 0, y: parameters?.morphY ?? 0 };
      }

      if (s.dragging || s.zDragging) return;

      paintDivergence(s, { x: parameters?.morphX ?? 0, y: parameters?.morphY ?? 0 });
    },

    destroy() {
      s.stopTelemetry?.();
      pad.destroy();
      element.textContent = '';
    },
  };
}
