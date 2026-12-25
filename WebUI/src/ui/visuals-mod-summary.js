/**
 * NEURONiK — vista de resumen de matriz de modulación (lienzo).
 */

import { createModSummary } from './modSummary.js';

export function createModSummaryView({ controls, onTelemetry = null, onOpenRoute = null }) {
  const summary = createModSummary({ controls, onTelemetry });
  summary.setRouteOpener(onOpenRoute);
  return summary;
}
