/**
 * NEURONiK — mapeo de campos GlobalParams (wasm audio path).
 */

import { fromNormalized, getDescriptor } from '../contracts/parameters.js';

export const CONTRACT_TO_GP_FIELD = {
  masterLevel: 0, fxDelayTime: 3, fxDelayFeedback: 4, fxChorusRate: 5,
  fxChorusDepth: 6, fxChorusMix: 7, fxReverbSize: 8, fxReverbDamping: 9,
  fxReverbWidth: 10, fxReverbMix: 11, lfo1Waveform: 12, lfo1RateHz: 13,
  lfo1SyncMode: 14, lfo1RhythmicDivision: 15, lfo1Depth: 16, lfo2Waveform: 17,
  lfo2RateHz: 18, lfo2SyncMode: 19, lfo2RhythmicDivision: 20, lfo2Depth: 21,
  mod1Source: 22, mod1Destination: 23, mod1Amount: 24, mod2Source: 25,
  mod2Destination: 26, mod2Amount: 27, mod3Source: 28, mod3Destination: 29,
  mod3Amount: 30, mod4Source: 31, mod4Destination: 32, mod4Amount: 33,
  fx1Param1: 34, fx1Param2: 35, fx1Param3: 36, fx1Param4: 37, fx1Param5: 38,
  fx1Param6: 39, fx1Param7: 40, fx1Param8: 41, fx1Param9: 42, fx1Param10: 43,
  fx1Param11: 44, fx1Param12: 45, fx1Gain: 46, fx1Mix: 47,
};

export function highestGpField() {
  return Math.max(...Object.values(CONTRACT_TO_GP_FIELD));
}

export function gpIdsBeyondFieldCount(fieldCount) {
  if (!Number.isFinite(fieldCount)) return [];
  return Object.entries(CONTRACT_TO_GP_FIELD)
    .filter(([, fieldIndex]) => fieldIndex >= fieldCount)
    .map(([contractId]) => contractId)
    .sort();
}
