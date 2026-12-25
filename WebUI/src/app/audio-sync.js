/**
 * NEURONiK — sincronizacion de audio (parte de app.js).
 * engineSnapshot, renderAudio, syncEngine.
 */

import { engineIndexFromNormalized } from '../wasm/audioParams.js';

/**
 * Crea la logica de sincronizacion de audio entre la pagina y el worklet.
 */
export function createAudioSync({
  panel, store, getDescriptor,
  pushEngineToWorklet, pushModelsToWorklet, pushMorphToWorklet,
  getWorkletMorph, pushParamsToWorklet, pushVoiceToWorklet,
  isAudioEngineReady,
}) {
  let engineSnapshot = { status: 'idle', error: null, sampleRate: 0, voices: 0 };
  let lastEngineIndex = -1;
  let lastLocalModels = null;
  let lastMorph = { x: null, y: null, z: null };

  const renderAudio = (owner) => panel.paintAudio({ owner, ...engineSnapshot });

  function syncEngine(state) {
    if (!isAudioEngineReady()) return;

    const index = engineIndexFromNormalized(
      state.parameters.engineType ?? 0, getDescriptor('engineType'));

    if (index !== lastEngineIndex) {
      lastEngineIndex = index;
      pushEngineToWorklet(index);

      if (state.models) pushModelsToWorklet(state.models);
      pushMorphToWorklet(
        getWorkletMorph().x, getWorkletMorph().y, getWorkletMorph().z,
        getWorkletMorph().z2, getWorkletMorph().z3,
      );
    }

    if (!state.bridgeAvailable) {
      if (state.models && state.models !== lastLocalModels) {
        lastLocalModels = state.models;
        pushModelsToWorklet(state.models);
      }

      const morphX = state.parameters.morphX;
      const morphY = state.parameters.morphY;
      const morphZ = state.parameters.morphZ ?? 0;
      const z2 = state.parameters.morphZ2 ?? 0;
      const z3 = state.parameters.morphZ3 ?? 0;
      const nextMorph = { x: morphX, y: morphY, z: morphZ, z2, z3 };

      if (morphX !== undefined && (nextMorph.x !== lastMorph.x
          || nextMorph.y !== lastMorph.y || nextMorph.z !== lastMorph.z
          || nextMorph.z2 !== lastMorph.z2 || nextMorph.z3 !== lastMorph.z3)) {
        lastMorph = nextMorph;
        pushMorphToWorklet(nextMorph.x, nextMorph.y, nextMorph.z, nextMorph.z2, nextMorph.z3);
      }
    }

    pushParamsToWorklet(state.parameters);
    pushVoiceToWorklet(state.parameters);
  }

  return {
    engineSnapshot,
    renderAudio,
    syncEngine,
    setEngineSnapshot: (engine) => {
      engineSnapshot = { ...engine };
      renderAudio(null);
    },
  };
}
