/**
 * Una celda de control de parámetro sobre `UnitKit` (`@abdsynths/shared/components/unit-kit`).
 * Tipos: float -> mountKitKnob (o mountKitNumberBox), bool -> mountKitToggle,
 * choice -> mountKitSegmented / mountKitSelect. Estado/puente normalizado 0..1.
 */

import { WAVEFORM_GLYPHS, WAVEFORM_NAMES } from '@abdsynths/shared/components';
import {
  UnitBindingScope, mountKitKnob, mountKitNumberBox,
  mountKitSegmented, mountKitSelect, mountKitToggle, registerUnitOverride,
} from '@abdsynths/shared/components/unit-kit';

import { describeControl } from '../contracts/parameters.js';
import { GEOMETRY } from '../contracts/sections.js';
import {
  choiceIndexFromNormalized, displayText,
  normalizedFromChoiceIndex, normalizedFromReal, realFromNormalized,
} from '../contracts/paramValue.js';

const UNIT_ID = 'neuronik_standalone';
registerUnitOverride(UNIT_ID, { skin: 'vector', knobSizes: { md: GEOMETRY.knob } });

export const KINDS = { knob: 'knob', toggle: 'toggle', choice: 'choice' };
const WAVEFORM_CHOICES = new Set(['lfo1Waveform', 'lfo2Waveform']);
const SEGMENTED_CHOICES = new Set(['engineType', 'lfo1SyncMode', 'lfo2SyncMode']);
const NUMBERBOX_CHOICES = new Set(['masterBPM', 'midiChannel']);

export function kindForControl(control) {
  if (control.kind === 'bool') return KINDS.toggle;
  if (control.kind === 'choice') return KINDS.choice;
  return KINDS.knob;
}

function makeBridge(handlers, mapOut = (v) => v) {
  return {
    setParam: (id, value) => handlers.onChange?.(id, mapOut(value)),
    beginGesture: (id) => handlers.onGesture?.(id, 'begin'),
    endGesture: (id) => handlers.onGesture?.(id, 'end'),
  };
}

function engineLabel(engineControl, engine) {
  const index = (engineControl?.optionEngines ?? []).indexOf(engine);
  return index >= 0 ? engineControl.options[index] : engine;
}

function makeEngineGate(control, widget) {
  const engineControl = control.engineParameter ? describeControl(control.engineParameter) : null;
  if (!engineControl) return { engineParameter: '', setEngine: null };
  const engineFor = (i) => control.optionEngines[i] ?? 'both';
  return {
    engineParameter: engineControl.id,
    setEngine: (engineNormalized) => {
      const active = engineControl.optionEngines[choiceIndexFromNormalized(engineControl, engineNormalized)];
      if (active === undefined) {
        console.warn(`"${engineControl.id}" no declara optionEngines: gating desactivado`);
        widget.setDisabled([]);
        return;
      }
      widget.setDisabled((_entry, i) => { const req = engineFor(i); return req !== 'both' && req !== active; });
    },
  };
}

function choiceItems(control, isWave) {
  const engineControl = control.engineParameter ? describeControl(control.engineParameter) : null;
  return control.options.map((label, index) => {
    if (isWave) {
      const short = WAVEFORM_NAMES[index] ?? label;
      return { value: index, label: short, glyph: WAVEFORM_GLYPHS[index] ?? '', note: label !== short ? label : '' };
    }
    const eng = control.optionEngines[index] ?? 'both';
    return { value: index, label, note: eng === 'both' ? '' : `Requiere el motor ${engineLabel(engineControl, eng)}` };
  });
}

function buildKnob(control, element, handlers) {
  const scope = new UnitBindingScope();
  const spec = {
    id: control.id, label: control.label, min: 0, max: 1, defaultValue: 0,
    format: (n) => displayText(control, realFromNormalized(control, n)),
  };
  const mounted = mountKitKnob(element, scope, makeBridge(handlers), spec, { unitId: UNIT_ID, showValue: true });
  mounted.cell.querySelector('.abd-kit-label')?.classList.add('abd-knob__label');
  mounted.valEl?.classList.add('cell__readout');
  return {
    setNormalized: (n) => scope.setParamVisual(control.id, n),
    setModulation: (modAmount) => mounted.knob.setModulation(modAmount),
    destroy: () => { scope.destroy(); mounted.cell.remove(); },
  };
}

function buildNumberbox(control, element, handlers) {
  const isChannel = control.id === 'midiChannel';
  const toReal = (n) => (isChannel ? choiceIndexFromNormalized(control, n) : realFromNormalized(control, n));
  const fromReal = (r) => (isChannel ? normalizedFromChoiceIndex(control, r) : normalizedFromReal(control, r));
  const scope = new UnitBindingScope();
  const spec = {
    id: control.id, domId: `control-${control.id}`, label: control.label,
    min: isChannel ? 0 : Math.round(control.min), max: isChannel ? 16 : Math.round(control.max),
    step: 1, intStep: true, defaultValue: toReal(0), unit: isChannel ? '' : 'bpm',
    format: isChannel ? (v) => (v === 0 ? 'Omni' : `${v}`) : null, wireToEngine: fromReal, engineToWire: toReal,
  };
  const mounted = mountKitNumberBox(element, scope, makeBridge(handlers), spec, { unitId: UNIT_ID });
  return { setNormalized: (n) => scope.setParamVisual(control.id, n), destroy: () => { scope.destroy(); mounted.cell.remove(); } };
}

function buildToggle(control, element, handlers) {
  const scope = new UnitBindingScope();
  const mounted = mountKitToggle(element, scope, makeBridge(handlers), { id: control.id, label: control.label, defaultValue: 0 }, { unitId: UNIT_ID });
  return { setNormalized: (n) => scope.setParamVisual(control.id, n), destroy: () => { scope.destroy(); mounted.cell.remove(); } };
}

function buildIndexedChoice(control, element, handlers, mode) {
  const isWave = mode === 'wave';
  const spec = {
    id: control.id, domId: `control-${control.id}`, label: control.label,
    variant: isWave ? 'led' : undefined, choices: choiceItems(control, isWave), defaultValue: 0,
  };
  const bridge = makeBridge(handlers, (idx) => normalizedFromChoiceIndex(control, idx));
  const mounted = mode === 'select'
    ? mountKitSelect(element, null, bridge, spec, { unitId: UNIT_ID })
    : mountKitSegmented(element, null, bridge, spec, { unitId: UNIT_ID });
  const gate = isWave ? { engineParameter: '', setEngine: null } : makeEngineGate(control, mounted.control);
  return {
    ...gate,
    setNormalized: (n) => mounted.control.setValue(choiceIndexFromNormalized(control, n)),
    destroy: () => { mounted.control.destroy(); mounted.cell.remove(); },
  };
}

export function createParameterControl(control, handlers = {}) {
  const kind = kindForControl(control);
  const element = document.createElement('div');
  element.className = `cell cell--${kind}`;
  element.dataset.parameterId = control.id;
  element.dataset.controlKind = kind;

  if (control.dspStatus !== 'implemented') {
    element.classList.add('cell--divergent');
    element.title = control.dspNote || 'El motor no consume este parámetro (ver contrato)';
  }

  const api = NUMBERBOX_CHOICES.has(control.id)
    ? buildNumberbox(control, element, handlers)
    : kind === KINDS.knob
      ? buildKnob(control, element, handlers)
      : kind === KINDS.toggle
        ? buildToggle(control, element, handlers)
        : WAVEFORM_CHOICES.has(control.id)
          ? buildIndexedChoice(control, element, handlers, 'wave')
          : SEGMENTED_CHOICES.has(control.id)
            ? buildIndexedChoice(control, element, handlers, 'segmented')
            : buildIndexedChoice(control, element, handlers, 'select');

  return {
    element, kind,
    setNormalized: api.setNormalized,
    ...(typeof api.setModulation === 'function' ? { setModulation: api.setModulation } : {}),
    destroy: api.destroy,
    engineParameter: api.engineParameter ?? '',
    setEngine: api.setEngine ?? null,
  };
}
