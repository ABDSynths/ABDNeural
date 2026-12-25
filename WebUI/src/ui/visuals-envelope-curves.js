/**
 * NEURONiK — vista de curvas de envolvente (ficha ENVOLVENTES, lienzo).
 */

import { createEnvelopeCurves } from './envelopeViews.js';

export function createEnvelopeCurvesView({ controls, routeControls = [], onTelemetry = null, onOpenRoute = null }) {
  const curves = createEnvelopeCurves({ controls, routeControls, onTelemetry });
  curves.setRouteOpener(onOpenRoute);
  return curves;
}
