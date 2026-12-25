/**
 * NEURONiK — vista del cajon ENVOLVENTES (parte de envelopeViews.js).
 * Cuerpo del CAJON: un bloque por envolvente con SU curva encima de sus knobs.
 */

import { createEnvelopeCurve } from '@abdsynths/shared/components';
import { realFromNormalized } from '../../contracts/paramValue.js';

import { ENV1_SOURCE, ENV2_SOURCE, envRoutesFromSnapshot, routeRow } from './envelopeRoutes.js';

/**
 * Cuerpo del CAJON: un bloque por envolvente con SU curva encima de sus knobs.
 * @returns {{ element: HTMLElement, paint: Function, blockOf: Function,
 *   needleFor: Function, setRouteOpener: Function, destroy: Function, claimBlocks: Function }}
 */
export function createDrawerBlocks({ envControls, ids, routeControls = [], onTelemetry = null }) {
  const controlsById = Object.fromEntries(envControls.concat(routeControls).map((control) => [control.id, control]));

  const element = document.createElement('div');
  element.className = 'env-blocks';

  const blocks = [];
  const blockOf = new Map();

  let openRoute = null;
  let lastParameters = {};

  const stopTelemetry = typeof onTelemetry === 'function'
    ? onTelemetry((frame) => {
      const envelopes = Array.isArray(frame?.envelopes) ? frame.envelopes : [];
      blocks[0]?.curve.setLevel(envelopes[0]);
      blocks[1]?.curve.setLevel(envelopes[1]);
    })
    : null;

  for (const identity of [
    { prefix: 'env', label: 'ENV 1' },
    { prefix: 'filter', label: 'ENV 2' },
  ]) {
    const curve = createEnvelopeCurve({
      controls: envControls,
      prefix: identity.prefix,
      dataset: 'drawer-envelope',
      label: '',
      title: `Curva de la envolvente ${identity.label.replace('ENV ', '')}`,
      aria: `Curva ADSR de la envolvente ${identity.label.replace('ENV ', '')}`,
      toReal: realFromNormalized,
    });

    const bar = document.createElement('div');
    bar.className = 'env-block__bar';

    const title = document.createElement('span');
    title.className = 'env-block__title';
    title.textContent = identity.label;

    const goto = document.createElement('button');
    goto.type = 'button';
    goto.className = 'env-block__goto';
    goto.textContent = 'IR A LA RUTA';
    goto.disabled = true;
    goto.addEventListener('click', () => {
      const sourceIndex = identity.prefix === 'env' ? ENV1_SOURCE : ENV2_SOURCE;
      const routes = envRoutesFromSnapshot(controlsById, lastParameters, sourceIndex);
      if (routes.length > 0) openRoute?.(routes[0].slot);
    });

    bar.append(title, goto);

    const block = document.createElement('div');
    block.className = 'env-block';
    block.dataset.envelope = identity.prefix;
    block.append(bar, curve.element);

    const routeList = document.createElement('div');
    routeList.className = 'env-block__routes';
    block.append(routeList);

    const knobs = document.createElement('div');
    knobs.className = 'env-block__knobs';
    block.append(knobs);

    element.append(block);
    blocks.push({
      prefix: identity.prefix,
      curve,
      routeList,
      knobs,
      goto,
      sourceIndex: identity.prefix === 'env' ? ENV1_SOURCE : ENV2_SOURCE,
    });

    for (const id of ids) {
      if (id.startsWith(identity.prefix)) blockOf.set(id, knobs);
    }
  }

  return {
    element,
    blockOf,

    claimBlocks() {
      for (const block of blocks) block.knobs.textContent = '';
      return blockOf;
    },

    paint(parameters) {
      lastParameters = parameters ?? {};

      for (const block of blocks) {
        block.curve.paint(lastParameters);
        const routes = envRoutesFromSnapshot(controlsById, lastParameters, block.sourceIndex);

        block.routeList.textContent = '';

        if (routes.length === 0) {
          const empty = document.createElement('span');
          empty.className = 'env-route env-route--empty';
          empty.textContent = 'sin ruta en la matriz';
          block.routeList.append(empty);
        } else {
          for (const route of routes) block.routeList.append(routeRow(route, (slot) => openRoute?.(slot)));
        }

        if (routes.length > 0) {
          block.goto.disabled = false;
          block.goto.title = `RUTA ${routes.map((route) => route.slot).join(', ')}: abrir en la MATRIZ DE MODULACIÓN`;
        } else {
          block.goto.disabled = true;
          block.goto.title = 'Sin ruta de esta envolvente en la matriz';
        }
      }
    },

    setRouteOpener(opener) {
      openRoute = typeof opener === 'function' ? opener : null;
    },

    needleFor(prefix) {
      return blocks.find((block) => block.prefix === prefix)?.curve ?? null;
    },

    destroy() {
      stopTelemetry?.();
      for (const block of blocks) block.curve.destroy();
      element.textContent = '';
    },
  };
}
