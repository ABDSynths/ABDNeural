/**
 * NEURONiK — helpers de módulos de efecto: busId, rowForIndex, readoutFor.
 */

import { FX_CATALOG } from '../../generated/fx-catalog.generated.js';
import { choiceIndexFromNormalized, realFromNormalized } from '../contracts/paramValue.js';
import { formatValue, fromNormalized } from '../contracts/parameters.js';

export const busId = (slot, field) => `fx${slot}${field}`;

export function rowForIndex(index) {
  const row = FX_CATALOG.effects[index];
  return row ?? FX_CATALOG.effects[0];
}

export function readoutFor(param, normalized) {
  const descriptor = {
    kind: 'float', minValue: param.min, maxValue: param.max,
    interval: param.steps > 1 ? (param.max - param.min) / (param.steps - 1) : 0,
    skew: param.skew, symmetricSkew: false, unit: '',
  };
  return formatValue(descriptor, fromNormalized(descriptor, normalized));
}
