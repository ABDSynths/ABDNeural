/**
 * NEURONiK — árbol de menú del LCD y helpers de nombres de efecto.
 */

import { describeControl } from '../contracts/parameters.js';
import { choiceIndexFromNormalized } from '../contracts/paramValue.js';
import { FX_CATALOG } from '../../generated/fx-catalog.generated.js';

export const FX1_TYPE = 'fx1Type';

export function filaDelHuecoUno(normalized) {
  const control = describeControl(FX1_TYPE);
  const index = normalized === undefined
    ? (control?.defaultValue ?? 0)
    : choiceIndexFromNormalized(control, normalized);
  return FX_CATALOG.effects[index] ?? FX_CATALOG.effects[0];
}

export const tresLetras = (nombre) =>
  String(nombre ?? '').trim().split(/\s+/)[0].slice(0, 3).toUpperCase();

export function mandosDelHueco(efecto) {
  const declarados = efecto?.params ?? [];
  return declarados.map((param, index) => ({
    label: `${tresLetras(efecto.displayName)} ${String(param.name).toUpperCase()}`,
    paramId: `fx1Param${index + 1}`,
  }));
}

export const MANDOS_FLATOS = [
  { label: 'CHORUS MIX', paramId: 'fxChorusMix' },
  { label: 'DELAY TIME', paramId: 'fxDelayTime' },
  { label: 'REVERB MIX', paramId: 'fxReverbMix' },
];

export const RESONATOR_NEURONIK = [
  { label: 'UNISON DETUNE', paramId: 'unisonDetune' },
  { label: 'MORPH X', paramId: 'morphX' },
  { label: 'MORPH Y', paramId: 'morphY' },
  { label: 'INHARMONICITY', paramId: 'oscInharmonicity' },
  { label: 'ROUGHNESS', paramId: 'oscRoughness' },
  { label: 'ODD/EVEN BAL', paramId: 'resonatorParity' },
  { label: 'SPECTRAL SHIFT', paramId: 'resonatorShift' },
  { label: 'HARM ROLLOFF', paramId: 'resonatorRolloff' },
];

export const RESONATOR_NEUROTIK = [
  { label: 'UNISON DETUNE', paramId: 'unisonDetune' },
  { label: 'EXCITE NOISE', paramId: 'oscExciteNoise' },
  { label: 'EXCITE COLOR', paramId: 'excitationColor' },
  { label: 'IMPULSE MIX', paramId: 'impulseMix' },
  { label: 'RES BANK RES', paramId: 'resonatorRes' },
];

export const MIDI_CC_NEURONIK = [
  { label: 'CC CUTOFF', paramId: 'filterCutoff', type: 'cc' },
  { label: 'CC RESON', paramId: 'filterRes', type: 'cc' },
  { label: 'CC OSC LVL', paramId: 'oscLevel', type: 'cc' },
  { label: 'CC ATTACK', paramId: 'envAttack', type: 'cc' },
  { label: 'CC MORPH X', paramId: 'morphX', type: 'cc' },
  { label: 'CC MORPH Y', paramId: 'morphY', type: 'cc' },
  { label: 'CC INHARM', paramId: 'oscInharmonicity', type: 'cc' },
  { label: 'CC ROUGH', paramId: 'oscRoughness', type: 'cc' },
  { label: 'RESET ALL', paramId: 'RESET_MIDI', type: 'action' },
];

export const MIDI_CC_BASE = [
  { label: 'CC CUTOFF', paramId: 'filterCutoff', type: 'cc' },
  { label: 'CC RESON', paramId: 'filterRes', type: 'cc' },
  { label: 'CC OSC LVL', paramId: 'oscLevel', type: 'cc' },
  { label: 'CC ATTACK', paramId: 'envAttack', type: 'cc' },
  { label: 'RESET ALL', paramId: 'RESET_MIDI', type: 'action' },
];

export function buildMenuTree(engineType = 0, efecto = filaDelHuecoUno()) {
  const isNeuronik = engineType === 0;
  return [
    { label: 'GLOBAL', sub: [
      { label: 'MASTER VOL', paramId: 'masterLevel' },
      { label: 'ENGINE SELECT', paramId: 'engineType' },
      { label: 'MASTER BPM', paramId: 'masterBPM' },
      { label: 'MIDI CH', paramId: 'midiChannel' },
      { label: 'VEL CURVE', paramId: 'velocityCurve' },
    ] },
    { label: 'RESONATOR', sub: isNeuronik ? RESONATOR_NEURONIK : RESONATOR_NEUROTIK },
    { label: 'FILTER', sub: [
      { label: 'CUTOFF', paramId: 'filterCutoff' },
      { label: 'RESONANCE', paramId: 'filterRes' },
    ] },
    { label: 'EFFECTS', sub: [...mandosDelHueco(efecto), ...MANDOS_FLATOS] },
    { label: 'MIDI CONTROL', sub: isNeuronik ? MIDI_CC_NEURONIK : MIDI_CC_BASE },
  ];
}
