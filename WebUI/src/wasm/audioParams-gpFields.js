/**
 * NEURONiK — construcción de payloads de campos GlobalParams.
 */

import { CONTRACT_TO_GP_FIELD } from './audioParams-gpFieldMap.js';
import { fromNormalized, getDescriptor } from '../contracts/parameters.js';

const DISCRETE_FIELD_IDS = new Set([
  'lfo1Waveform', 'lfo1SyncMode', 'lfo1RhythmicDivision',
  'lfo2Waveform', 'lfo2SyncMode', 'lfo2RhythmicDivision',
  'mod1Source', 'mod1Destination', 'mod2Source', 'mod2Destination',
  'mod3Source', 'mod3Destination', 'mod4Source', 'mod4Destination',
]);

function clampInt(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function fieldToReal(contractId, descriptor, normalized) {
  if (DISCRETE_FIELD_IDS.has(contractId)) {
    const count = Math.max(descriptor?.choices?.length ?? 1, 1);
    return clampInt(Math.round(normalized * (count - 1)), 0, count - 1);
  }
  return fromNormalized(descriptor, normalized);
}

export function defaultGpFields() {
  const fields = [];
  for (const [contractId, fieldIndex] of Object.entries(CONTRACT_TO_GP_FIELD)) {
    const descriptor = getDescriptor(contractId);
    const normalized = descriptor ? descriptor.defaultNormalized : 0;
    fields.push([fieldIndex, fieldToReal(contractId, descriptor, normalized)]);
  }
  return fields;
}

export function gpFieldsFromState(parameters) {
  const fields = [];
  for (const [contractId, fieldIndex] of Object.entries(CONTRACT_TO_GP_FIELD)) {
    if (!(contractId in parameters)) continue;
    const descriptor = getDescriptor(contractId);
    fields.push([fieldIndex, fieldToReal(contractId, descriptor, parameters[contractId])]);
  }
  return fields;
}
