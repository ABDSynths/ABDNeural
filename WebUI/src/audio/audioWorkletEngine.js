/**
 * NEURONiK — page-side controller for the NEURONiK AudioWorklet (fachada).
 * Re-exporta todo desde audio/parts/engine-*.js.
 * Mantiene la API pública exacta.
 */

export {
  audioEngineState,
  onAudioEngineChange,
  onWorkletMorphZ,
  onWorkletVoices,
  onWorkletEnvelopeLevels,
} from './parts/engineState.js';

export {
  startAudioEngine,
  noteLayoutFingerprint,
  noteGpLayout,
  waitForReady,
  unsupported,
  blocked,
} from './parts/engineLifecycle.js';

export {
  pushMorphToWorklet,
  getWorkletMorph,
  pushParamsToWorklet,
  pushVoiceToWorklet,
  pushEngineToWorklet,
  pushModelsToWorklet,
  pushMidiToWorklet,
  panicWorklet,
} from './parts/enginePush.js';

export {
  isAudioEngineReady,
  teardownAudioEngine,
} from './parts/engineControl.js';
