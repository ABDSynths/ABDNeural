/**
 * NEURONiK — adaptador entre el contrato de parámetros y la WebUI (fachada).
 * Re-exporta todo desde contracts/parameters-*.js.
 * Mantiene la API pública exacta.
 */

export {
  CONTRACT_SUMMARY, PARAMETERS, PARAMETERS_BY_ID,
  UNROUTED_PARAMETER_IDS, UNROUTED_PARAMETERS,
  PILOT_PARAMETER_IDS, SKEW_EPSILON,
  getDescriptor,
} from './parameters-lookup.js';
export { clampToRange, snapToInterval, toNormalized, fromNormalized } from './parameters-normalization.js';
export { formatValue, describeControl, describePilotControls } from './parameters-formatting.js';
export { defaultState, defaultNormalizedState, validateNormalizedState, validateState } from './parameters-state.js';
export { divergentParameters, contractSummary } from './parameters-contracts.js';
