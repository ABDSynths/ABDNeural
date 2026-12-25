/**
 * NEURONiK — estado de parámetros (defaultState, defaultNormalizedState, validación).
 */

import { getDescriptor, PILOT_PARAMETER_IDS } from './parameters-lookup.js';
import { toNormalized } from './parameters-normalization.js';

export function defaultState(ids = PILOT_PARAMETER_IDS) {
  const state = {};
  for (const id of ids) {
    const descriptor = getDescriptor(id);
    if (!descriptor) continue;
    state[id] = descriptor.kind === 'float' ? descriptor.defaultValue : descriptor.defaultChoiceIndex;
  }
  return state;
}

export function defaultNormalizedState(ids = PILOT_PARAMETER_IDS) {
  const state = {};
  for (const id of ids) {
    const descriptor = getDescriptor(id);
    if (!descriptor) continue;
    if (descriptor.kind === 'float') {
      state[id] = toNormalized(descriptor, descriptor.defaultValue);
    } else {
      const count = Math.max(descriptor.choices.length, 1);
      state[id] = count > 1 ? descriptor.defaultChoiceIndex / (count - 1) : 0;
    }
  }
  return state;
}

export function validateNormalizedState(ids, state) {
  const errors = [];
  for (const id of ids) {
    if (!getDescriptor(id)) { errors.push(`unknown parameter "${id}"`); continue; }
    const value = state[id];
    if (value === undefined) { errors.push(`missing value for "${id}"`); continue; }
    if (typeof value !== 'number' || !Number.isFinite(value) || value < 0 || value > 1)
      errors.push(`"${id}" out of normalised range: ${value}`);
  }
  return errors;
}

export function validateState(ids, state) {
  const errors = [];
  for (const id of ids) {
    const descriptor = getDescriptor(id);
    if (!descriptor) { errors.push(`unknown parameter "${id}"`); continue; }
    const value = state[id];
    if (value === undefined) { errors.push(`missing value for "${id}"`); continue; }
    if (descriptor.kind === 'float') {
      if (value < descriptor.minValue || value > descriptor.maxValue)
        errors.push(`"${id}" out of range: ${value}`);
    } else if (!Number.isInteger(value) || value < 0 || value >= descriptor.choices.length) {
      errors.push(`"${id}" invalid choice index: ${value}`);
    }
  }
  return errors;
}
