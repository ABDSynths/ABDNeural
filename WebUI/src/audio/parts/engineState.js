/**
 * NEURONiK — estado del motor de audio (parte de audioWorkletEngine.js).
 * Contiene todo el estado de modulo compartido por los demas submódulos.
 */

export const audioEngineState = {
  status: 'idle', // idle | loading | ready | error | unsupported | blocked
  error: null,
  sampleRate: 0,
  voices: 0,
  paramsFieldCount: 0,
  unreachableFieldIds: [],
};

let listeners = [];

export function notify() {
  for (const listener of listeners) listener(audioEngineState);
}

export function onAudioEngineChange(listener) {
  listener(audioEngineState);
  listeners.push(listener);

  return () => {
    const index = listeners.indexOf(listener);
    if (index >= 0) listeners.splice(index, 1);
  };
}

const morphZModListeners = [];

export function onWorkletMorphZ(listener) {
  morphZModListeners.push(listener);
  return () => {
    const index = morphZModListeners.indexOf(listener);
    if (index >= 0) morphZModListeners.splice(index, 1);
  };
}

const morphState = { x: 0.5, y: 0.5, z: 0.0, z2: 0.0, z3: 0.0 };

const voicesListeners = [];

export function onWorkletVoices(listener) {
  voicesListeners.push(listener);
  return () => {
    const index = voicesListeners.indexOf(listener);
    if (index >= 0) voicesListeners.splice(index, 1);
  };
}

const envelopeLevelListeners = [];

export function onWorkletEnvelopeLevels(listener) {
  envelopeLevelListeners.push(listener);
  return () => {
    const index = envelopeLevelListeners.indexOf(listener);
    if (index >= 0) envelopeLevelListeners.splice(index, 1);
  };
}

let context = null;
let node = null;

export function getNode() { return node; }
export function setNode(n) { node = n; }
export function getContext() { return context; }
export function setContext(c) { context = c; }

export function getMorphState() { return morphState; }
export function getVoicesListeners() { return voicesListeners; }
export function getEnvelopeLevelListeners() { return envelopeLevelListeners; }
export function getMorphZModListeners() { return morphZModListeners; }
