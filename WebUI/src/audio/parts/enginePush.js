/**
 * NEURONiK — envio de mensajes al worklet (parte de audioWorkletEngine.js).
 * pushMorphToWorklet, pushParamsToWorklet, pushVoiceToWorklet y demas.
 */

import {
  gpFieldsFromState,
  voiceFieldsFromState,
} from '../../wasm/audioParams.js';

import {
  getNode,
  getMorphState,
} from './engineState.js';

const MORPH_IDS = { x: 'morphX', y: 'morphY', z: 'morphZ' };
const LAYER_IDS = ['morphZ2', 'morphZ3'];
const Z_STEP = 0.01;
const Z_PAGE = 0.1;

/**
 * Push the pad's morph (morphX, morphY, morphZ real units 0..1) to the
 * worklet — `neuronikSetVoiceMorph`. The page remembers the value for the
 * engine-switch re-apply.
 *
 * FASE 11.4: z2/z3 son el VOLUMEN de las capas 1 y 2.
 * undefined = sin cambio.
 */
export function pushMorphToWorklet(x, y, z = 0.0, z2, z3) {
  const morphState = getMorphState();
  morphState.x = x;
  morphState.y = y;
  morphState.z = z;
  if (z2 !== undefined) morphState.z2 = z2;
  if (z3 !== undefined) morphState.z3 = z3;

  const node = getNode();
  if (!node) return false;

  const message = { type: 'neuronik:morph', x, y, z };
  if (z2 !== undefined) message.z2 = z2;
  if (z3 !== undefined) message.z3 = z3;
  node.port.postMessage(message);
  return true;
}

/** Morph values last pushed (for the engine-switch re-apply). */
export function getWorkletMorph() {
  return { ...getMorphState() };
}

/** Push a full parameter snapshot (id -> normalised) to the worklet. */
export function pushParamsToWorklet(parameters) {
  const node = getNode();
  if (!node) return false;

  node.port.postMessage({
    type: 'neuronik:params',
    fields: gpFieldsFromState(parameters),
  });
  return true;
}

/**
 * Push the ADSR (the eight envelope knobs) to the worklet — `neuronik:voice`.
 * They are VoiceParams, not GlobalParams.
 */
export function pushVoiceToWorklet(parameters) {
  const node = getNode();
  if (!node) return false;

  node.port.postMessage({
    type: 'neuronik:voice',
    fields: voiceFieldsFromState(parameters),
  });
  return true;
}

/** Switch engine (0 = NEURONiK, 1 = Neurotik) in the worklet. */
export function pushEngineToWorklet(index) {
  const node = getNode();
  if (!node) return false;
  node.port.postMessage({ type: 'neuronik:engine', index });
  return true;
}

/**
 * Push the spectral model slots (preset timbre data) to the worklet.
 */
export function pushModelsToWorklet(slots) {
  const node = getNode();
  if (!node) return false;
  node.port.postMessage({ type: 'neuronik:models', slots });
  return true;
}

/** Forward one MIDI event (same shapes the bridge senders emit). */
export function pushMidiToWorklet(message) {
  const node = getNode();
  if (!node) return false;
  node.port.postMessage({ type: 'neuronik:midi', ...message });
  return true;
}

export function panicWorklet() {
  const node = getNode();
  if (!node) return false;
  node.port.postMessage({ type: 'neuronik:panic' });
  return true;
}
