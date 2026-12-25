/**
 * NEURONiK — formato de parámetros (display text, describeControl).
 */

import { getDescriptor, PILOT_PARAMETER_IDS } from './parameters-lookup.js';
import { clampToRange, snapToInterval } from './parameters-normalization.js';

export function formatValue(descriptor, value) {
  if (descriptor.kind === 'choice') {
    const index = Math.round(value);
    const maxIndex = Math.max(descriptor.choices.length - 1, 0);
    return descriptor.choices[index < 0 ? 0 : index > maxIndex ? maxIndex : index] ?? `#${value}`;
  }
  if (descriptor.kind === 'bool') return value >= 0.5 ? 'On' : 'Off';
  const magnitude = Math.max(Math.abs(descriptor.minValue), Math.abs(descriptor.maxValue));
  const decimals = magnitude >= 100 ? 0 : magnitude >= 10 ? 1 : 2;
  const text = snapToInterval(descriptor, value).toFixed(decimals);
  return descriptor.unit ? `${text} ${descriptor.unit}` : text;
}

export function describeControl(id) {
  const descriptor = getDescriptor(id);
  if (!descriptor) return null;
  return {
    id: descriptor.id, label: descriptor.name, group: descriptor.group,
    kind: descriptor.kind, dspStatus: descriptor.dspStatus, engines: descriptor.engines,
    dspNote: descriptor.dspNote, min: descriptor.minValue, max: descriptor.maxValue,
    step: descriptor.interval || (descriptor.maxValue - descriptor.minValue) / 1000,
    skew: descriptor.skew, symmetricSkew: descriptor.symmetricSkew, unit: descriptor.unit,
    options: descriptor.kind === 'float' ? [] : descriptor.choices,
    defaultValue: descriptor.kind === 'float' ? descriptor.defaultValue : descriptor.defaultChoiceIndex,
    optionEngines: descriptor.optionEngines ?? [], engineParameter: descriptor.engineParameter ?? '',
  };
}

export function describePilotControls(ids = PILOT_PARAMETER_IDS) {
  return ids.map(describeControl).filter(Boolean);
}
