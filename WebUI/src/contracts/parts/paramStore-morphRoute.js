/**
 * NEURONiK — conmutador de ruta local del pad (parte de paramStore.js).
 * localRouteIds, choiceNormalizedOf, localRouteSources, localRouteParameters,
 * seedLocalMorphZRoute, setLocalMorphRoute.
 */

import {
  LOCAL_MORPH_Z_ROUTE, localRouteIds, localRouteSources,
} from './paramStore-state.js';
import {
  defaultNormalizedState, getDescriptor, toNormalized, validateNormalizedState,
} from '../parameters.js';

export function createMorphRouteHandlers({ getState, setState, transportRef, ids }) {
  /**
   * Un label de la tabla de un choice, en NORMALIZADO. -1 si la tabla ya no
   * lleva ese label: no se inventa un indice escrito a mano.
   */
  function choiceNormalizedOf(descriptor, label) {
    const index = descriptor?.choices?.indexOf(label) ?? -1;

    if (index < 0) return -1;

    return descriptor.choices.length > 1 ? index / (descriptor.choices.length - 1) : 0;
  }

  /**
   * Los PARAMETROS resultantes de escribir la fila del conmutador: la ruta
   * local del pad, o la fila VIRGEN. Devuelve null si no se puede escribir.
   */
  function localRouteParameters({ source, virgin = false }) {
    const current = getState();
    const routeIds = localRouteIds(current);

    if (!routeIds) return null;

    const { destination, amount } = LOCAL_MORPH_Z_ROUTE;
    let parameters = current.parameters;

    if (virgin) {
      parameters = {
        ...parameters,
        ...defaultNormalizedState([
          routeIds.sourceId,
          routeIds.destinationId,
          routeIds.amountId,
        ]),
      };
    } else {
      const sourceNormalized = choiceNormalizedOf(getDescriptor(routeIds.sourceId), source);
      const destinationNormalized = choiceNormalizedOf(
        getDescriptor(routeIds.destinationId),
        destination,
      );

      if (sourceNormalized <= 0 || destinationNormalized <= 0) return null;

      parameters = {
        ...parameters,
        [routeIds.sourceId]: sourceNormalized,
        [routeIds.destinationId]: destinationNormalized,
        [routeIds.amountId]: toNormalized(getDescriptor(routeIds.amountId), amount),
      };
    }

    return parameters;
  }

  /**
   * MODO LOCAL: encamina la ruta por defecto a Morph Z para que el anillo del pad
   * baile con el LFO sin host. Solo escribe si el slot sigue VIRGEN.
   * @returns {boolean} true si sembro la ruta.
   */
  function seedLocalMorphZRoute() {
    const current = getState();
    if (current.bridgeAvailable) return false;
    if (!current.localMorphRoute.enabled) return false;

    const routeIds = localRouteIds(current);

    if (!routeIds) return false;

    if (current.parameters[routeIds.sourceId] !== 0
        || current.parameters[routeIds.destinationId] !== 0)
      return false;

    const parameters = localRouteParameters({ source: current.localMorphRoute.source });

    if (!parameters) return false;

    setState({
      parameters,
      contractErrors: validateNormalizedState(ids, parameters),
    });

    return true;
  }

  /**
   * EL CONMUTADOR de la ficha MATRIZ: activa o desactiva la ruta local del pad y
   * dice QUE LFO la mueve. Es un gesto EXPLICITO del usuario.
   * @param {{enabled?: boolean, source?: string}} [next]
   * @returns {boolean} true si escribio la fila.
   */
  function setLocalMorphRoute(next = {}) {
    const current = getState();
    if (current.bridgeAvailable) return false;

    const enabled = next.enabled === undefined
      ? current.localMorphRoute.enabled
      : Boolean(next.enabled);
    const source = next.source === undefined ? current.localMorphRoute.source : next.source;

    if (enabled && !localRouteSources(current).includes(source)) return false;

    const parameters = localRouteParameters({ source, virgin: !enabled });

    if (!parameters) return false;

    setState({
      parameters,
      localMorphRoute: { ...current.localMorphRoute, enabled, source },
      contractErrors: validateNormalizedState(ids, parameters),
    });

    return true;
  }

  return {
    choiceNormalizedOf,
    localRouteParameters,
    seedLocalMorphZRoute,
    setLocalMorphRoute,
  };
}
