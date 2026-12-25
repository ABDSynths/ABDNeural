/**
 * NEURONiK — control del motor de audio (parte de audioWorkletEngine.js).
 * isAudioEngineReady, teardownAudioEngine.
 */

import {
  audioEngineState,
  getContext,
  getNode,
  notify,
  setContext,
  setNode,
} from './engineState.js';

export function isAudioEngineReady() {
  return audioEngineState.status === 'ready';
}

/** Teardown (error recovery, page unload). */
export async function teardownAudioEngine() {
  try {
    const node = getNode();
    node?.disconnect();
    setNode(null);
    const ctx = getContext();
    await ctx?.close();
    setContext(null);
  } catch {
    // teardown is best-effort
  }
  audioEngineState.status = 'idle';
  audioEngineState.voices = 0;
  notify();
}
