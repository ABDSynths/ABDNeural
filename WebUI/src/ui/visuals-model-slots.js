/**
 * NEURONiK — vista de detalle de cajón de MODELOS (espectral + ranuras).
 */

import { createModelSlots } from './modelSlots.js';
import { createSpectral } from './spectral.js';
import { CORNER_KEYBOARD_HINT } from './xyPad.js';

export function createModelSlotsView({ controls, ids = [], onLoad = null, onForget = null, onTelemetry = null }) {
  const slots = createModelSlots({ onLoad, onForget });
  const spectral = createSpectral({ onFrame: onTelemetry });
  const element = document.createElement('div');
  element.className = 'model-block model-block--drawer';
  element.append(spectral.element, slots.element);
  const help = document.createElement('details');
  help.className = 'model-help';
  const helpSummary = document.createElement('summary');
  helpSummary.textContent = 'Gestos del pad XY';
  const helpList = document.createElement('ul');
  const helpItems = [
    ['Pad', 'arrastrar = mover el punto (morphX/morphY); con Shift, movimiento relativo a 1/10'],
    ['Aro (morphZ)', 'arrastrar = girar hasta el valor; con Shift, fino 1/10 por el camino corto'],
    ['Aro (teclado)', 'flechas = ±1% · RePag/AvPag = ±10% · Inicio/Fin = 0/100% (con foco en el aro)'],
    ['Esquinas A–D', `pulsar una ranura cargada abre el cajón de MODELOS en esa ranura (${CORNER_KEYBOARD_HINT} con foco)`],
  ];
  for (const [term, description] of helpItems) {
    const item = document.createElement('li');
    const strong = document.createElement('strong');
    strong.textContent = `${term}: `;
    item.append(strong, document.createTextNode(description));
    helpList.append(item);
  }
  help.append(helpSummary, helpList);
  element.append(help);
  return {
    element,
    paint(parameters, state) { slots.paint(parameters, state); },
    destroy() { spectral.destroy(); slots.destroy(); help.remove(); },
  };
}
