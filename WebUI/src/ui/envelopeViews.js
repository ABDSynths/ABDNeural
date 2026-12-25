/**
 * NEURONiK — las DOS vistas de la ficha ENVOLVENTES (fachada).
 * Re-exporta todo desde ui/parts/envelope-*.js.
 * Mantiene la API pública exacta.
 */

export {
  MATRIX_ROUTE_IDS,
  ENV1_SOURCE,
  ENV2_SOURCE,
  formatEnvAmount,
  envRoutesFromSnapshot,
  routeRow,
} from './parts/envelopeRoutes.js';

export { createCanvasCurves } from './parts/envelopeCanvas.js';
export { createDrawerBlocks } from './parts/envelopeDrawer.js';

import { createCanvasCurves as _createCanvasCurves } from './parts/envelopeCanvas.js';
import { createDrawerBlocks as _createDrawerBlocks } from './parts/envelopeDrawer.js';

export function createEnvelopeCurves({ controls, routeControls = [], onTelemetry = null }) {
  return _createCanvasCurves({ envControls: controls, routeControls, onTelemetry });
}

export function createEnvelopeBlocks({ controls, ids = [], routeControls = [], onTelemetry = null }) {
  return _createDrawerBlocks({ envControls: controls, ids, routeControls, onTelemetry });
}
