/**
 * NEURONiK — bandas del lienzo con view-models resueltos (parte de app.js).
 * Convierte el reparto de `contracts/sections.js` en view-models del contrato.
 */

import { describeControl } from '../contracts/parameters.js';
import { createVisual } from '../ui/visuals.js';

/**
 * View-models de los parametros que pide la vista de DETALLE de un cajon.
 */
export function drawerVisualControls(visualSpec) {
  return visualSpec.parameterIds.map(describeControl).filter(Boolean);
}

/**
 * Las bandas del lienzo con sus controles ya resueltos contra el contrato.
 * Un id que no esta en el contrato se descarta en vez de pintar un control
 * con limites inventados.
 */
export function buildBands({
  BANDS, SECTION_VISUALS, SECTION_ACTIONS,
  store, localModelSlot, localModelInput,
}) {
  return BANDS.map((band) => band.map((section) => {
    const controls = section.ids.map(describeControl).filter(Boolean);

    const visualSpec = section.visual ? SECTION_VISUALS[section.visual] : null;
    const visualControls = visualSpec
      ? visualSpec.parameterIds.map(describeControl).filter(Boolean)
      : [];

    if (visualSpec && visualControls.length !== visualSpec.parameterIds.length) {
      console.warn(`visual "${visualSpec.id}": el catalogo pide id(s) que el contrato no tiene`);
    }

    const drawerVisualSpec = section.drawer?.visual
      ? SECTION_VISUALS[section.drawer.visual]
      : null;

    const routeControls = visualSpec?.id === 'envelope-curves' || drawerVisualSpec?.id === 'envelope-blocks'
      ? ['mod1Source', 'mod1Destination', 'mod1Amount',
         'mod2Source', 'mod2Destination', 'mod2Amount',
         'mod3Source', 'mod3Destination', 'mod3Amount',
         'mod4Source', 'mod4Destination', 'mod4Amount']
        .map(describeControl).filter(Boolean)
      : [];

    const drawerVisual = drawerVisualSpec
      ? createVisual(drawerVisualSpec.id, drawerVisualControls(drawerVisualSpec), {
        controls,
        onLoad: (slot) => store.loadModel(slot, {
          requestLocalFile: (nextSlot) => { localModelSlot = nextSlot; localModelInput.click(); },
        }),
        onForget: (slot) => store.forgetLocalModel(slot),
        onEdit: (id, value, phase) => store.pushParameter(id, value, phase),
        onTelemetry: store.onTelemetry,
        ids: section.ids,
        routeControls,
      })
      : null;

    return {
      ...section,
      controls,
      action: section.action ? SECTION_ACTIONS[section.action] ?? null : null,
      drawerVisual,
      visual: visualSpec
        ? createVisual(visualSpec.id, visualControls, {
          onLoad: (slot) => store.loadModel(slot, {
            requestLocalFile: (nextSlot) => { localModelSlot = nextSlot; localModelInput.click(); },
          }),
          onForget: (slot) => store.forgetLocalModel(slot),
          onEdit: (id, value, phase) => store.pushParameter(id, value, phase),
          onTelemetry: store.onTelemetry,
          routeControls,
        })
        : null,
    };
  }));
}
