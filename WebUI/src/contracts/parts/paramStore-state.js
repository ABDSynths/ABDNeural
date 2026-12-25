/**
 * NEURONiK — estado inicial del store (parte de paramStore.js).
 * LOCAL_MORPH_Z_ROUTE, forma del estado, setState/getState/subscribe.
 */

import {
  PILOT_PARAMETER_IDS, contractSummary, defaultNormalizedState,
  describePilotControls, getDescriptor, validateNormalizedState,
} from '../parameters.js';

/**
 * MODO LOCAL: la ruta de la matriz que hace BAILAR el anillo del pad sin host.
 * Slot 3 (LFO 2 -> Morph Z), siembra solo si el slot sigue virgen.
 */
export const LOCAL_MORPH_Z_ROUTE = {
  slot: 3,
  source: 'LFO 2',
  destination: 'Morph Z',
  amount: 1.0,
};

/**
 * Los tres ids de la fila que gobierna el conmutador, o null si el store no los posee.
 */
export function localRouteIds(state) {
  const { slot } = LOCAL_MORPH_Z_ROUTE;
  const routeIds = {
    sourceId: `mod${slot}Source`,
    destinationId: `mod${slot}Destination`,
    amountId: `mod${slot}Amount`,
  };

  return Object.values(routeIds).every((id) => id in state.parameters)
    ? routeIds
    : null;
}

/**
 * Los labels de LFO que la tabla de fuentes ofrece (LFO 1, LFO 2...):
 * la lista del conmutador sale del CONTRATO, no de una constante escrita a mano.
 */
export function localRouteSources(state) {
  const routeIds = localRouteIds(state);
  if (!routeIds) return [];

  const choices = getDescriptor(routeIds.sourceId)?.choices ?? [];
  return choices.filter((label) => /^LFO \d/.test(label));
}

/**
 * Crea el estado compartido del store y sus primitivas.
 * @returns {{ state, setState, getState, subscribe }}
 */
export function createStoreState({ ids = PILOT_PARAMETER_IDS, scope = globalThis } = {}) {
  const controls = describePilotControls(ids);
  const summary = contractSummary(ids);
  const listeners = new Set();

  let state = {
    controls,
    summary,
    parameters: defaultNormalizedState(ids),
    contractErrors: [],
    changeCount: 0,
    bridgeAvailable: false,
    snapshotVersion: 0,
    presetState: { presets: [], current: '' },
    presetError: null,
    midiState: { held: [], pitchBend: 0, modWheel: 0 },
    models: null,
    modelError: null,
    modelNotice: null,
    midiCcMappings: null,
    localModelReady: false,
    localMorphRoute: {
      enabled: true,
      source: LOCAL_MORPH_Z_ROUTE.source,
      sources: [],
    },
  };

  state = {
    ...state,
    localMorphRoute: { ...state.localMorphRoute, sources: localRouteSources(state) },
    contractErrors: validateNormalizedState(ids, state.parameters),
  };

  const setState = (patch) => {
    state = { ...state, ...patch };
    for (const listener of listeners) listener(state);
  };

  const getState = () => state;

  function subscribe(listener) {
    listeners.add(listener);
    listener(state);
    return () => listeners.delete(listener);
  }

  return { state, setState, getState, subscribe };
}
