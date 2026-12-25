/**
 * NEURONiK — vista del lienzo ENVOLVENTES (parte de envelopeViews.js).
 * Cuerpo del LIENZO: una columna por envolvente (curva + sus rutas debajo).
 */

import { createEnvelopeCurve } from '@abdsynths/shared/components';
import { realFromNormalized } from '../../contracts/paramValue.js';

import { ENV1_SOURCE, ENV2_SOURCE, envRoutesFromSnapshot, routeRow } from './envelopeRoutes.js';

/**
 * Cuerpo del LIENZO: una columna por envolvente (curva + sus rutas debajo).
 * @returns {{ element: HTMLElement, paint: Function, setRouteOpener: Function,
 *   destroy: Function, needleFor: Function }}
 */
export function createCanvasCurves({ envControls, routeControls, onTelemetry }) {
  const controlsById = Object.fromEntries(envControls.concat(routeControls).map((control) => [control.id, control]));

  const element = document.createElement('div');
  element.className = 'env-curves';

  const columns = [];

  for (const identity of [
    { prefix: 'env', dataset: 'amp-envelope', label: 'ENV 1', title: 'Curva de la envolvente 1', aria: 'Curva ADSR de la envolvente 1' },
    { prefix: 'filter', dataset: 'filter-envelope', label: 'ENV 2', title: 'Curva de la envolvente 2', aria: 'Curva ADSR de la envolvente 2' },
  ]) {
    const curve = createEnvelopeCurve({
      controls: envControls,
      prefix: identity.prefix,
      dataset: identity.dataset,
      label: identity.label,
      title: identity.title,
      aria: identity.aria,
      captionClass: 'cell__label',
      toReal: realFromNormalized,
    });

    const column = document.createElement('div');
    column.className = 'env-curves__column';
    column.dataset.envelope = identity.prefix;
    column.append(curve.element);

    const routes = document.createElement('div');
    routes.className = 'env-curves__routes';
    column.append(routes);

    element.append(column);
    columns.push({ prefix: identity.prefix, curve, routes });
  }

  let openRoute = null;

  const stopTelemetry = typeof onTelemetry === 'function'
    ? onTelemetry((frame) => {
      const envelopes = Array.isArray(frame?.envelopes) ? frame.envelopes : [];
      columns[0]?.curve.setLevel(envelopes[0]);
      columns[1]?.curve.setLevel(envelopes[1]);
    })
    : null;

  return {
    element,

    paint(parameters) {
      for (const column of columns) {
        column.curve.paint(parameters);
        column.routes.textContent = '';

        const sourceIndex = column.prefix === 'env' ? ENV1_SOURCE : ENV2_SOURCE;
        const routes = envRoutesFromSnapshot(controlsById, parameters ?? {}, sourceIndex);

        if (routes.length === 0) {
          const empty = document.createElement('span');
          empty.className = 'env-route env-route--empty';
          empty.textContent = 'sin ruta en la matriz';
          column.routes.append(empty);
          continue;
        }

        for (const route of routes) column.routes.append(routeRow(route, (slot) => openRoute?.(slot)));
      }
    },

    needleFor(prefix) {
      return columns.find((column) => column.prefix === prefix)?.curve ?? null;
    },

    setRouteOpener(opener) {
      openRoute = typeof opener === 'function' ? opener : null;
    },

    destroy() {
      stopTelemetry?.();
      for (const column of columns) column.curve.destroy();
      element.textContent = '';
    },
  };
}
