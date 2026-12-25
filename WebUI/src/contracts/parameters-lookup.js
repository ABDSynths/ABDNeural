/**
 * NEURONiK — lookup de parámetros desde el contrato generado.
 */

import {
  CONTRACT_SUMMARY,
  PARAMETERS,
  PARAMETERS_BY_ID,
  UNROUTED_PARAMETER_IDS,
  UNROUTED_PARAMETERS,
} from '../../generated/parameters.generated.js';

export {
  CONTRACT_SUMMARY,
  PARAMETERS,
  PARAMETERS_BY_ID,
  UNROUTED_PARAMETER_IDS,
  UNROUTED_PARAMETERS,
};

export const PILOT_PARAMETER_IDS = ['masterLevel', 'morphX', 'morphY', 'engineType'];
export const SKEW_EPSILON = 1e-6;

export function getDescriptor(id) {
  return PARAMETERS_BY_ID[id] ?? null;
}
