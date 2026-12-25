/**
 * NEURONiK — transporte nativo (con host JUCE) con todos los event listeners.
 */

import { NATIVE_TO_JS_EVENT_ID, JS_TO_NATIVE_EVENT_ID, PAGE_LOADED_EVENT_ID } from './bridgeConstants.js';

export function createNativeTransport(carrier, handlers) {
  const emit = (message) => { try { carrier.emitEvent(JS_TO_NATIVE_EVENT_ID, message); } catch {} };
  const removeSnapshot = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'syncAllParams' && Array.isArray(message.parameters))
      handlers.onSnapshot(message.parameters);
  });
  const removeChange = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'parameterChanged' && typeof message.id === 'string' && typeof message.value === 'number')
      handlers.onParameterChanged(message.id, message.value);
  });
  const removePresetList = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'presetList' && Array.isArray(message.presets) && typeof message.current === 'string')
      handlers.onPresetList?.({ presets: message.presets, current: message.current });
  });
  const removePresetError = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'presetError' && typeof message.operation === 'string' && typeof message.detail === 'string')
      handlers.onPresetError?.({ operation: message.operation, detail: message.detail });
  });
  const removeMidiState = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'midiNoteState' && Array.isArray(message.held) && typeof message.pitchBend === 'number' && typeof message.modWheel === 'number')
      handlers.onMidiState?.({ held: message.held, pitchBend: message.pitchBend, modWheel: message.modWheel });
  });
  const removeTelemetry = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'telemetryFrame' && Array.isArray(message.spectral))
      handlers.onTelemetry?.(message);
  });
  const removeModelsState = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'modelsState' && Array.isArray(message.slots))
      handlers.onModels?.(message.slots);
  });
  const removeModelError = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'modelError' && typeof message.detail === 'string')
      handlers.onModelError?.({ slot: Number(message.slot ?? -1), detail: message.detail });
  });
  const removeMidiCcState = carrier.addEventListener(NATIVE_TO_JS_EVENT_ID, (message) => {
    if (message?.action === 'midiCcState' && Array.isArray(message.mappings))
      handlers.onMidiCc?.(message.mappings);
  });
  const senders = {
    sendParameterChange(id, value, gesture) { emit({ action: 'parameterChanged', id, value, gesture: gesture ?? 'change' }); },
    sendRequestState() { emit({ action: 'requestState' }); },
    announcePageLoaded() { try { carrier.emitEvent(PAGE_LOADED_EVENT_ID, { action: 'pageLoaded' }); } catch {} },
    sendListPresets() { emit({ action: 'listPresets' }); },
    sendLoadPreset(name) { emit({ action: 'loadPreset', name }); },
    sendSavePreset(name) { emit({ action: 'savePreset', name }); },
    sendMidiNoteOn(note, velocity) { emit({ action: 'midiNoteOn', note, velocity }); },
    sendMidiNoteOff(note) { emit({ action: 'midiNoteOff', note }); },
    sendMidiPitchBend(value) { emit({ action: 'midiPitchBend', value }); },
    sendMidiModWheel(value) { emit({ action: 'midiModWheel', value }); },
    sendMidiPanic() { emit({ action: 'midiPanic' }); },
    sendRandomize() { emit({ action: 'randomize' }); },
    sendLoadModel(slot) { emit({ action: 'loadModel', slot }); },
    sendMidiCcLearn(paramId) { emit({ action: 'midiCcLearn', paramId }); },
    sendMidiCcClear(paramId) { emit({ action: 'midiCcClear', paramId }); },
    sendMidiCcReset() { emit({ action: 'midiCcReset' }); },
    dispose() {
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeSnapshot]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeChange]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removePresetList]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removePresetError]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeMidiState]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeModelsState]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeTelemetry]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeModelError]);
      carrier.removeEventListener([NATIVE_TO_JS_EVENT_ID, removeMidiCcState]);
    },
  };
  return { available: true, ...senders };
}
