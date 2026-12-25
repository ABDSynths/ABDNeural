/**
 * NEURONiK — mapeo de contrato a campos GlobalParams y VoiceParams (fachada wasm).
 * Re-exporta todo desde wasm/audioParams-*.js.
 * Mantiene la API pública exacta.
 */

export {
  CONTRACT_TO_GP_FIELD, highestGpField, gpIdsBeyondFieldCount,
} from './audioParams-gpFieldMap.js';
export {
  CONTRACT_TO_VOICE_FIELD, VOICE_TIME_FIELDS, GP_FIELD_DEFAULTS,
  engineIndexFromNormalized,
} from './audioParams-voiceFieldMap.js';
export { defaultGpFields, gpFieldsFromState } from './audioParams-gpFields.js';
export { voiceFieldsFromState, defaultVoiceFields } from './audioParams-voiceFields.js';
