/**
 * NEURONiK — vista de módulos de efecto (ficha EFECTOS, cajón).
 */

import { createFxModules } from './fxModules.js';

export function createFxModulesView({ controls }) {
  return createFxModules({ controls });
}
