/**
 * NEURONiK — createFxModules: un módulo por hueco del rack.
 */

import { FX_CATALOG } from '../../generated/fx-catalog.generated.js';
import { buildModule } from './fxModules-builder.js';

export function createFxModules({ controls = [] } = {}) {
  const controlsById = new Map(controls.map((control) => [control.id, control]));
  const element = document.createElement('div');
  element.className = 'fx-modules';
  element.dataset.fxModules = 'true';
  const modules = [];
  for (let slot = 1; slot <= FX_CATALOG.numSlots; slot += 1) {
    const module = buildModule(slot, controlsById);
    modules.push(module);
    element.append(module.element);
  }
  return {
    element,
    claimBlocks() {
      const claimed = new Map();
      for (const module of modules) {
        for (const [id, host] of module.hosts) claimed.set(id, host);
      }
      return claimed;
    },
    paint(parameters = {}) {
      for (const module of modules) module.paint(parameters);
    },
  };
}
