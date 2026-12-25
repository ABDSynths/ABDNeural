/**
 * NEURONiK — vista de bloques de envolvente (ficha ENVOLVENTES, cajón).
 */

import { createEnvelopeBlocks } from './envelopeViews.js';

export function createEnvelopeBlocksView({ controls, ids = [], routeControls = [], onTelemetry = null, onOpenRoute = null }) {
  const blocks = createEnvelopeBlocks({ controls, ids, routeControls, onTelemetry });
  blocks.setRouteOpener(onOpenRoute);
  return blocks;
}
