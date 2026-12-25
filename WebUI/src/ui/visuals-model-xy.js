/**
 * NEURONiK — vista del pad XY (ficha MODELOS, lienzo).
 */

import { createXyPad } from './xyPad.js';
import { MOD_DESTINATIONS } from '../../generated/parameters.generated.js';

export function createModelXyView({ controls, onEdit = null, onTelemetry = null, onCornerClick = null }) {
  const MORPH_Z_TARGET = MOD_DESTINATIONS.findIndex((d) => d?.parameterId === 'morphZ');
  let cornerOpener = null;
  const pad = createXyPad({ onEdit, onTelemetry, onCornerClick: (slot) => cornerOpener?.(slot) });
  const stopTelemetry = onTelemetry && MORPH_Z_TARGET >= 0
    ? onTelemetry((frame) => {
      const modulation = Array.isArray(frame?.modulation) ? frame.modulation : [];
      const contribution = modulation[MORPH_Z_TARGET];
      if (typeof contribution === 'number') pad.setZMod(contribution);
    })
    : null;
  return {
    element: pad.element,
    paint(parameters, state) { pad.paint(parameters, state); },
    setZMod(mod) { pad.setZMod(mod); },
    setCornerOpener(opener) { cornerOpener = opener; },
    destroy() { stopTelemetry?.(); pad.destroy(); },
  };
}
