/**
 * NEURONiK — rutas y utilidades de la ficha ENVOLVENTES (parte de envelopeViews.js).
 */

import { choiceIndexFromNormalized, displayText, realFromNormalized } from '../../contracts/paramValue.js';

/** Ids de los slots de la matriz (orden del reparto): la vista los cruza sola. */
export const MATRIX_ROUTE_IDS = [
  'mod1Source', 'mod1Destination', 'mod1Amount',
  'mod2Source', 'mod2Destination', 'mod2Amount',
  'mod3Source', 'mod3Destination', 'mod3Amount',
  'mod4Source', 'mod4Destination', 'mod4Amount',
];

/** Indice de opcion de las fuentes ENV en el contrato generado (choices:
 * Off, LFO 1, LFO 2, Pitch Bend, Mod Wheel, Aftertouch, ENV 1, ENV 2). */
export const ENV1_SOURCE = 6;
export const ENV2_SOURCE = 7;

/**
 * El amount de una ruta como porcentaje con signo (+100%).
 */
export function formatEnvAmount(realAmount) {
  const value = Number.isFinite(realAmount) ? realAmount : 0;
  return `${value >= 0 ? '+' : ''}${Math.round(value * 100)}%`;
}

/**
 * Las rutas de la matriz que tocan a UNA envolvente, desde el snapshot
 * normalizado y los view-models de los doce campos.
 */
export function envRoutesFromSnapshot(controlsById, parameters, sourceIndex) {
  const routes = [];

  for (let index = 0; index < MATRIX_ROUTE_IDS.length; index += 3) {
    const [sourceId, destinationId, amountId] = MATRIX_ROUTE_IDS.slice(index, index + 3);
    const source = controlsById[sourceId];
    const destination = controlsById[destinationId];
    const amount = controlsById[amountId];

    if (!source || !destination || !amount) continue;

    const sourceNormalized = parameters[sourceId] ?? 0;
    if (choiceIndexFromNormalized(source, sourceNormalized) !== sourceIndex) continue;

    routes.push({
      slot: index / 3 + 1,
      destination,
      destinationNormalized: parameters[destinationId] ?? 0,
      amount,
      amountNormalized: parameters[amountId] ?? 0,
    });
  }

  return routes;
}

/**
 * La fila de UNA ruta: destino -> amount, con el mismo vocabulario del resumen.
 * Es un boton: pulsarla abre el cajon de la MATRIZ en su slot.
 */
export function routeRow(route, onOpenRoute) {
  const row = document.createElement('button');
  row.type = 'button';
  row.className = 'env-route';
  row.dataset.envRoute = route.destination.id;
  row.dataset.slot = String(route.slot);
  row.title = `RUTA ${route.slot}: abrir en la MATRIZ DE MODULACIÓN`;
  row.setAttribute('aria-label', `Ruta ${route.slot} de ENV: ${row.title}`);
  row.addEventListener('click', () => onOpenRoute?.(route.slot));

  const destination = document.createElement('span');
  destination.className = 'env-route__destination';
  destination.textContent = displayText(route.destination, realFromNormalized(route.destination, route.destinationNormalized));

  const arrow = document.createElement('span');
  arrow.className = 'env-route__arrow';
  arrow.textContent = '→';

  const amount = document.createElement('span');
  amount.className = 'env-route__amount';
  amount.textContent = formatEnvAmount(realFromNormalized(route.amount, route.amountNormalized));

  row.append(destination, arrow, amount);

  return row;
}
