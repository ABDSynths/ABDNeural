/**
 * NEURONiK — divergencia pagina <-> nativo en la fila de readout (parte de xyPad.js).
 */

import { DIVERGENCE_EPSILON } from './xyPadState.js';

export function setupDivergence(s) {
  s.stopTelemetry = typeof s.onTelemetry === 'function'
    ? s.onTelemetry((frame) => {
      const morph = Array.isArray(frame?.morph) ? frame.morph : [];
      if (typeof morph[0] !== 'number' || typeof morph[1] !== 'number') return;
      s.nativeMorph = [morph[0], morph[1]];
      paintDivergence(s, s.pad.getValue());
    })
    : null;
}

export function paintDivergence(s, pageValue) {
  if (s.nativeMorph === null) {
    delete s.readoutRow.dataset.divergent;
    return;
  }

  const divergent = Math.abs(pageValue.x - s.nativeMorph[0]) > DIVERGENCE_EPSILON
    || Math.abs(pageValue.y - s.nativeMorph[1]) > DIVERGENCE_EPSILON;

  s.readoutRow.dataset.divergent = String(divergent);
  s.readoutRow.title = divergent
    ? `DIVERGENCIA con el motor: p\u00e1gina ${Math.round(pageValue.x * 100)}/${Math.round(pageValue.y * 100)}%, nativo ${Math.round(s.nativeMorph[0] * 100)}/${Math.round(s.nativeMorph[1] * 100)}%`
    : '';
}
