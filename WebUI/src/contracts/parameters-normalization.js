/**
 * NEURONiK — normalización de parámetros (clamp, snap, 0..1 conversión).
 */

import { SKEW_EPSILON } from './parameters-lookup.js';

const clamp = (value, low, high) => Math.min(high, Math.max(low, value));
const clamp01 = (value) => clamp(value, 0, 1);

export function clampToRange(descriptor, value) {
  const numeric = Number(value);
  if (!Number.isFinite(numeric)) return descriptor.defaultValue;
  return clamp(numeric, descriptor.minValue, descriptor.maxValue);
}

export function snapToInterval(descriptor, value) {
  const clamped = clampToRange(descriptor, value);
  if (!descriptor.interval) return clamped;
  const steps = Math.round((clamped - descriptor.minValue) / descriptor.interval);
  return clampToRange(descriptor, descriptor.minValue + steps * descriptor.interval);
}

export function toNormalized(descriptor, value) {
  const { minValue: start, maxValue: end, skew, symmetricSkew } = descriptor;
  if (end === start) return 0;
  const proportion = clamp01((clampToRange(descriptor, value) - start) / (end - start));
  if (Math.abs(skew - 1) < SKEW_EPSILON) return proportion;
  if (!symmetricSkew) return proportion ** skew;
  const distanceFromMiddle = 2 * proportion - 1;
  return (
    (1 + Math.abs(distanceFromMiddle) ** skew * Math.sign(distanceFromMiddle || 1)) / 2
  );
}

export function fromNormalized(descriptor, normalized) {
  const { minValue: start, maxValue: end, skew, symmetricSkew } = descriptor;
  let proportion = clamp01(Number.isFinite(Number(normalized)) ? Number(normalized) : 0);
  if (!symmetricSkew) {
    if (Math.abs(skew - 1) >= SKEW_EPSILON && proportion > 0) proportion = Math.exp(Math.log(proportion) / skew);
    return start + (end - start) * proportion;
  }
  let distanceFromMiddle = 2 * proportion - 1;
  if (Math.abs(skew - 1) >= SKEW_EPSILON && distanceFromMiddle !== 0) {
    distanceFromMiddle = Math.exp(Math.log(Math.abs(distanceFromMiddle)) / skew) * Math.sign(distanceFromMiddle);
  }
  return start + ((end - start) / 2) * (1 + distanceFromMiddle);
}
