/**
 * NEURONiK — hooks y líneas de reposo del LCD.
 * Recibe todas las dependencias como parámetros.
 */

import { choiceIndexFromNormalized, displayText, realFromNormalized } from '../contracts/paramValue.js';

export function stepOf(control) {
  if (control.kind === 'choice' || control.kind === 'bool') {
    return 1 / Math.max(control.options.length - 1, 1);
  }
  return 0.01;
}

export function createLcdHooks({ store, parameters, controlOf, panel }) {
  const hooksRef = {};
  const idleRef = {};
  const editValueRef = {};

  hooksRef.onEdit = (paramId, dir, state) => {
    if (state?.editing?.type === 'cc') {
      const item = state.editing;
      if (dir > 0) store.sendMidiCcLearn?.(item.paramId);
      else if (dir < 0) store.sendMidiCcClear?.(item.paramId);
      return;
    }
    const control = controlOf(paramId);
    if (!control) return;
    const current = parameters()[paramId] ?? 0;
    const next = Math.min(1, Math.max(0, current + stepOf(control) * dir));
    if (next !== current) store.pushParameter(paramId, next, 'end');
  };

  hooksRef.onAction = (item) => {
    if (item?.paramId === 'RESET_MIDI') store.sendMidiCcReset?.();
  };

  hooksRef.onPreview = (item) => {
    const control = controlOf(item?.paramId);
    if (!control) return;
    const value = parameters()[item.paramId] ?? 0;
    panel.screen.preview(0, item.label.toUpperCase(), {});
    panel.screen.preview(1, `> ${displayText(control, realFromNormalized(control, value))}`, {});
  };

  idleRef.idle = () => {
    const preset = store.getState().presetState?.current ?? '';
    const isNeuronik = (parameters().engineType ?? 0) === 0;
    return [
      preset ? `PATCH: ${preset.toUpperCase()}` : 'NEURONiK',
      isNeuronik ? 'NEURONIK READY' : 'NEUROTIK READY',
    ];
  };

  editValueRef.editValue = (item) => {
    if (item?.type === 'cc' && item.paramId !== 'RESET_MIDI') {
      const entry = Array.isArray(store.getState().midiCcMappings)
        ? store.getState().midiCcMappings.find((m) => m?.paramId === item.paramId)
        : null;
      return entry && entry.cc >= 0 ? `CC ${entry.cc}` : 'CC --';
    }
    const control = controlOf(item?.paramId);
    if (!control) return '';
    return displayText(control, realFromNormalized(control, parameters()[control.id] ?? 0));
  };

  return { hooksRef, idleRef, editValueRef };
}
