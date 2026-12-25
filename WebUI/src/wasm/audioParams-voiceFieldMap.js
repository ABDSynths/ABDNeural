/**
 * NEURONiK — mapeo de campos VoiceParams (ADSR, canal neuronik:voice).
 */

export const CONTRACT_TO_VOICE_FIELD = {
  envAttack: 0, envDecay: 1, envSustain: 2, envRelease: 3,
  filterAttack: 4, filterDecay: 5, filterSustain: 6, filterRelease: 7,
};

export const VOICE_TIME_FIELDS = new Set([
  'envAttack', 'envDecay', 'envRelease',
  'filterAttack', 'filterDecay', 'filterRelease',
]);

export const GP_FIELD_DEFAULTS = {
  0: 0.8, 1: 0.0, 3: 0.3, 4: 0.4, 5: 1.0, 6: 0.2, 7: 0.0,
  8: 0.5, 9: 0.5, 10: 1.0, 11: 0.0,
  12: 0, 13: 1.0, 14: 0, 15: 0, 16: 1.0,
  17: 0, 18: 1.0, 19: 0, 20: 0, 21: 1.0,
};

export function engineIndexFromNormalized(normalized, control) {
  const count = Math.max(control?.choices?.length ?? 2, 2);
  return clampInt(Math.round(normalized * (count - 1)), 0, count - 1);
}

function clampInt(value, min, max) {
  return Math.min(max, Math.max(min, value));
}
