/**
 * NEURONiK — ciclo de vida del motor de audio (parte de audioWorkletEngine.js).
 * startAudioEngine, noteLayoutFingerprint, noteGpLayout, waitForReady.
 */

import { GP_LAYOUT_FINGERPRINT, GP_LAYOUT_FIELD_COUNT }
  from '../../../generated/gp-layout.generated.js';

import {
  gpFieldsFromState,
  gpIdsBeyondFieldCount,
  voiceFieldsFromState,
} from '../../wasm/audioParams.js';

import {
  AUDIO_STATUS_BLOCKED,
  workletAllowed,
  workletRefusalReason,
} from '../policy.js';

import {
  audioEngineState,
  getContext,
  getNode,
  getVoicesListeners,
  getMorphZModListeners,
  getEnvelopeLevelListeners,
  notify,
  setContext,
  setNode,
} from './engineState.js';

const WORKLET_URL = 'worklet/neuronik-worklet.js';
const WASM_URL = 'worklet/neuronik_dsp.wasm';

function unsupported(reason) {
  audioEngineState.status = 'unsupported';
  audioEngineState.error = reason;
  notify();
  return audioEngineState;
}

function blocked(reason) {
  audioEngineState.status = AUDIO_STATUS_BLOCKED;
  audioEngineState.error = reason;
  notify();
  return audioEngineState;
}

/**
 * Start the engine: AudioContext + worklet node + initial parameter sync.
 * Resolves with the state; never throws (errors land in audioEngineState).
 *
 * Inside a JUCE host this is a NO-OP that reports `blocked`: the plugin already
 * owns the audio and the page is only a remote control for it.
 */
export async function startAudioEngine() {
  if (!workletAllowed())
    return blocked(workletRefusalReason());

  if (audioEngineState.status === 'ready') return audioEngineState;
  if (audioEngineState.status === 'loading') return null;
  if (typeof window === 'undefined' || !window.AudioWorkletNode)
    return unsupported('AudioWorkletNode no disponible en este runtime');

  audioEngineState.status = 'loading';
  audioEngineState.error = null;
  notify();

  try {
    const workletUrl = new URL(WORKLET_URL, document.baseURI).href;
    const wasmUrl = new URL(WASM_URL, document.baseURI).href;

    const ctx = new AudioContext({ latencyHint: 'interactive' });

    const wasmBinary = await (await fetch(wasmUrl)).arrayBuffer();

    await ctx.audioWorklet.addModule(workletUrl);
    const n = new AudioWorkletNode(ctx, 'neuronik-processor', {
      numberOfInputs: 0,
      numberOfOutputs: 1,
      outputChannelCount: [2],
      processorOptions: {
        wasmBinary,
        sampleRate: ctx.sampleRate,
      },
    });

    setContext(ctx);
    setNode(n);

    n.connect(ctx.destination);

    const ready = await waitForReady(n, 8000);
    if (!ready.ok)
      throw new Error(ready.error ?? 'el worklet no reporte ready');

    await ctx.resume();

    audioEngineState.status = 'ready';
    audioEngineState.sampleRate = ctx.sampleRate;
    notify();

    return audioEngineState;
  } catch (error) {
    audioEngineState.status = 'error';
    audioEngineState.error = String(error?.message ?? error);
    notify();
    await teardownAudioEngine();
    return audioEngineState;
  }
}

export { unsupported, blocked };

/**
 * El .wasm que se cargo, ¿es el layout de esta pagina?
 */
export function noteLayoutFingerprint(fingerprint) {
  const got = fingerprint ?? null;

  const mismatch = got === GP_LAYOUT_FINGERPRINT
    ? null
    : { got, expected: GP_LAYOUT_FINGERPRINT, expectedFieldCount: GP_LAYOUT_FIELD_COUNT };

  const before = audioEngineState.layoutMismatch;
  if ((before === null) === (mismatch === null) && (before?.got ?? null) === (mismatch?.got ?? null)) return;

  audioEngineState.layoutMismatch = mismatch;
  notify();

  if (mismatch === null) return;

  if (got === null) {
    console.warn('el .wasm no publica la firma de su layout: es anterior a la tabla unica. Recompila el .wasm (build_wasm.bat) y sincroniza WebUI/dist.');
    return;
  }

  const hex = (value) => '0x' + (value >>> 0).toString(16);
  console.warn('el .wasm que se cargo tiene el layout ' + hex(got) + ' y esta pagina espera el ' + hex(GP_LAYOUT_FINGERPRINT) + ': el binario y la pagina son de compilaciones distintas, y los mandos pueden moverse en la pagina sin llegar al sitio que les toca. Recompila el .wasm (build_wasm.bat), regenera WebUI/generated/gp-layout.generated.js con NEURONiK_LayoutExport, y sincroniza WebUI/dist.');
}

let warnedGpLayout = null;

export function noteGpLayout(paramsFieldCount) {
  if (!Number.isFinite(paramsFieldCount) || warnedGpLayout === paramsFieldCount) return;

  warnedGpLayout = paramsFieldCount;
  audioEngineState.paramsFieldCount = paramsFieldCount;
  audioEngineState.unreachableFieldIds = gpIdsBeyondFieldCount(paramsFieldCount);
  notify();

  const fuera = audioEngineState.unreachableFieldIds;
  if (fuera.length > 0)
    console.warn(`el motor publica ${paramsFieldCount} campos del espejo y la pagina` +
      ` escribe ${fuera.length} mas (${fuera.join(', ')}): en el navegador esos` +
      ' mandos mueven la pagina y no llegan al motor. Recompila el .wasm.');
}

export function waitForReady(workletNode, timeoutMs) {
  return new Promise((resolve) => {
    const timer = setTimeout(() => {
      workletNode.port.removeEventListener('message', onMessage);
      resolve({ ok: false, error: 'timeout esperando neuronik:ready' });
    }, timeoutMs);

    function onMessage(event) {
      const type = event.data?.type;

      if (type === 'neuronik:ready') {
        clearTimeout(timer);
        noteLayoutFingerprint(event.data.layoutFingerprint);
        noteGpLayout(event.data.paramsFieldCount);
        resolve({ ok: true });
      } else if (type === 'neuronik:error') {
        clearTimeout(timer);
        workletNode.port.removeEventListener('message', onMessage);
        resolve({ ok: false, error: event.data.error });
      } else if (type === 'neuronik:layout') {
        noteGpLayout(event.data.paramsFieldCount);
      } else if (type === 'neuronik:meter') {
        audioEngineState.voices = event.data.voices;
        if (typeof event.data.voices === 'number')
          for (const listener of getVoicesListeners()) listener(event.data.voices);
        if (typeof event.data.morphZMod === 'number')
          for (const listener of getMorphZModListeners()) listener(event.data.morphZMod);

        if (Array.isArray(event.data.envelopes) && event.data.envelopes.length === 2)
          for (const listener of getEnvelopeLevelListeners()) listener(event.data.envelopes);
      }
    }

    workletNode.port.start();
    workletNode.port.addEventListener('message', onMessage);
  });
}
