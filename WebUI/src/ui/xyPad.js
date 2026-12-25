/**
 * NEURONiK — el pad XY del bloque MODEL (fachada).
 * Re-exporta todo desde ui/parts/xyPad-*.js.
 * Mantiene la API pública exacta.
 */

export const CORNER_KEYBOARD_HINT = 'Enter/Space';

export {
  MORPH_IDS,
  LAYER_IDS,
  Z_STEP,
  Z_PAGE,
  CORNER_SLOTS,
  DIVERGENCE_EPSILON,
  FINE_SCALE,
  createXyPadState,
} from './parts/xyPadState.js';

export {
  createPadElementAndInstance,
  setupReadoutRow,
} from './parts/xyPadElement.js';

export {
  setupDivergence,
  paintDivergence,
} from './parts/xyPadDivergence.js';

export { setupFineDrag } from './parts/xyPadFine.js';

export {
  setupCorners,
  paintCorners,
} from './parts/xyPadCorners.js';

export {
  ringSvg,
  setupRing,
  renderZ,
  setZ,
  setZMod,
  applyRingPointer,
  setupRingEvents,
} from './parts/xyPadRing.js';

export { createXyPad } from './parts/xyPadMain.js';
