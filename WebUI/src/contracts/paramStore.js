/**
 * NEURONiK — Vanilla store: generated contract + bridge transport + gesture
 * protocol (fachada). Re-exporta desde contracts/parts/paramStore-*.js.
 * Mantiene la API pública exacta.
 *
 * PORTADO de `WebPilot/lib/useParameterControls.js` (el hook React del piloto).
 * El hook era el PEGAMENTO, no la UI: cargaba los view-models del contrato,
 * guardaba el estado normalizado y exponía los handlers que empujan por el
 * bridge con el protocolo de gestos. Esa lógica es la misma en vainilla; lo que
 * desaparece es `useState`/`useMemo`/`useRef` y en su lugar hay un único objeto
 * de estado inmutable, `getState()` y `subscribe()`.
 *
 * Value model: state and wire are ALWAYS parameter-normalised 0..1 (the value
 * the APVTS reports). The shared controls take that same 0..1 as their own
 * value (it drives rotation/position), so no double conversion happens on the
 * way in or out — skew lives in the NormalisableRange mapping, only display
 * formatting needs real units (contracts/paramValue.js).
 *
 * Lifecycle: `start()` connects to the host (pageLoaded + requestState +
 * listPresets), `dispose()` removes every listener. Without a host the store
 * works in LOCAL MODE: `available: false` and every send is a no-op.
 */

import {
  PILOT_PARAMETER_IDS,
} from './parameters.js';

import {
  latestTelemetry, onTelemetry,
} from '../bridge/telemetry.js';

import { createStoreState, LOCAL_MORPH_Z_ROUTE } from './parts/paramStore-state.js';
import { createEditHandlers } from './parts/paramStore-edits.js';
import { createModelHandlers } from './parts/paramStore-models.js';
import { createMorphRouteHandlers } from './parts/paramStore-morphRoute.js';
import { createBridgeActionHandlers } from './parts/paramStore-bridge.js';
import { createMidiHandlers } from './parts/paramStore-midi.js';
import { createLifecycleHandlers } from './parts/paramStore-lifecycle.js';

export { LOCAL_MORPH_Z_ROUTE };

export function createParameterStore({ ids = PILOT_PARAMETER_IDS, scope = globalThis } = {}) {
  const transportRef = { current: null };

  const { setState, getState, subscribe } = createStoreState({ ids, scope });

  const {
    userEditListeners,
    pushParameter,
    handleChange,
    handleGesture,
    onUserEdit,
    setDraggingId,
    getDraggingId,
  } = createEditHandlers({ getState, setState, ids, transportRef });

  const {
    loadModel,
    loadLocalModel,
    forgetLocalModel,
    setLocalModelReady,
    seedLocalModels,
    restoreLocalModels,
  } = createModelHandlers({ getState, setState, transportRef, ids });

  const {
    choiceNormalizedOf,
    localRouteParameters,
    seedLocalMorphZRoute,
    setLocalMorphRoute,
  } = createMorphRouteHandlers({ getState, setState, transportRef, ids });

  const {
    listPresets,
    loadPreset,
    savePreset,
    randomize,
  } = createBridgeActionHandlers({ getState, setState, transportRef });

  const {
    sendMidiNoteOn,
    sendMidiNoteOff,
    sendMidiPitchBend,
    sendMidiModWheel,
    sendMidiPanic,
    sendMidiCcLearn,
    sendMidiCcClear,
    sendMidiCcReset,
    sendMidiMessage,
  } = createMidiHandlers({ transportRef });

  const {
    start,
    dispose,
  } = createLifecycleHandlers({
    getState, setState, scope, transportRef, ids, sendMidiMessage,
  });

  // EDITS DE USUARIO (pub/sub fuera del estado): pushParameter es la UNICA
  // puerta por la que pasa un edit de usuario (celdas, pad, aro, LCD) — los
  // cambios nativos (host, automatizacion) entran por onParameterChanged y
  // NUNCA disparan esto. El LCD superior lo usa para su preview de parametro.

  return {
    ids,
    getState,
    subscribe,
    /** Edits de usuario (pushParameter): el preview del LCD vive aqui. */
    onUserEdit,
    /** Telemetria en tiempo real (fuera del ciclo setState): ver bridge/telemetry.js. */
    onTelemetry,
    /** Ultimo frame recibido, o null antes del primero (visuales que montan tarde). */
    latestTelemetry,
    start,
    dispose,
    pushParameter,
    handleChange,
    handleGesture,
    listPresets,
    loadPreset,
    savePreset,
    randomize,
    loadModel,
    loadLocalModel,
    forgetLocalModel,
    seedLocalModels,
    restoreLocalModels,
    seedLocalMorphZRoute,
    setLocalMorphRoute,
    setLocalModelReady,
    sendMidiNoteOn,
    sendMidiNoteOff,
    sendMidiPitchBend,
    sendMidiModWheel,
    sendMidiPanic,
    sendMidiCcLearn,
    sendMidiCcClear,
    sendMidiCcReset,
    sendMidiMessage,
  };
}
