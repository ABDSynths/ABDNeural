/**
 * NEURONiK — construcción de payloads de campos VoiceParams (ADSR).
 */

import { CONTRACT_TO_VOICE_FIELD, VOICE_TIME_FIELDS } from './audioParams-voiceFieldMap.js';
import { fromNormalized, getDescriptor } from '../contracts/parameters.js';

function voiceFieldToReal(contractId, descriptor, normalized) {
  const real = fromNormalized(descriptor, normalized);
  return VOICE_TIME_FIELDS.has(contractId) ? real * 1000.0 : real;
}

export function voiceFieldsFromState(parameters) {
  const fields = [];
  for (const [contractId, fieldIndex] of Object.entries(CONTRACT_TO_VOICE_FIELD)) {
    const descriptor = getDescriptor(contractId);
    if (!descriptor) continue;
    const normalized = contractId in parameters ? parameters[contractId] : descriptor.defaultNormalized;
    fields.push([fieldIndex, voiceFieldToReal(contractId, descriptor, normalized)]);
  }
  return fields;
}

export function defaultVoiceFields() {
  return voiceFieldsFromState({});
}
