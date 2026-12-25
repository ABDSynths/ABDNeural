/**
 * NEURONiK — fábrica de vistas de ficha: convierte el catálogo (SECTION_VISUALS)
 * en la vista ya montada. Coordina los submódulos de ui/.
 */

import { createEnvelopeCurvesView } from './visuals-envelope-curves.js';
import { createEnvelopeBlocksView } from './visuals-envelope-blocks.js';
import { createFxModulesView } from './visuals-fx-modules.js';
import { createModSummaryView } from './visuals-mod-summary.js';
import { createModelXyView } from './visuals-model-xy.js';
import { createModelSlotsView } from './visuals-model-slots.js';

export function createVisual(visualId, controls, options = {}) {
  switch (visualId) {
    case 'envelope-curves':
      return createEnvelopeCurvesView({
        controls, routeControls: options.routeControls ?? [],
        onTelemetry: options.onTelemetry ?? null, onOpenRoute: options.onOpenRoute ?? null,
      });
    case 'envelope-blocks':
      return createEnvelopeBlocksView({
        controls, ids: options.ids ?? [], routeControls: options.routeControls ?? [],
        onTelemetry: options.onTelemetry ?? null, onOpenRoute: options.onOpenRoute ?? null,
      });
    case 'fx-modules':
      return createFxModulesView({ controls: options.controls ?? controls });
    case 'mod-summary':
      return createModSummaryView({
        controls, onTelemetry: options.onTelemetry ?? null, onOpenRoute: options.onOpenRoute ?? null,
      });
    case 'model-xy':
      return createModelXyView({
        controls, onEdit: options.onEdit ?? null, onTelemetry: options.onTelemetry ?? null,
        onCornerClick: options.onCornerClick ?? null,
      });
    case 'model-slots':
      return createModelSlotsView({
        onLoad: options.onLoad ?? null, onForget: options.onForget ?? null,
        onTelemetry: options.onTelemetry ?? null,
      });
    default:
      return null;
  }
}
