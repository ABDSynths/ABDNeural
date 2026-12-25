/**
 * NEURONiK — contratos de parámetros (divergentes, resumen de contrato).
 */

import { PARAMETERS } from '../../generated/parameters.generated.js';
import { PILOT_PARAMETER_IDS } from './parameters-lookup.js';
import { describePilotControls } from './parameters-formatting.js';

export function divergentParameters() {
  return PARAMETERS.filter((descriptor) => descriptor.dspStatus !== 'implemented');
}

export function contractSummary(ids = PILOT_PARAMETER_IDS) {
  const controls = describePilotControls(ids);
  const total = controls.length;
  const implemented = controls.filter((control) => control.dspStatus === 'implemented').length;
  const uiOnly = controls.filter((control) => control.dspStatus === 'uiOnly').length;
  const notRouted = controls.filter((control) => control.dspStatus === 'notRouted').length;
  return {
    total,
    implemented,
    uiOnly,
    notRouted,
    screen: {
      total,
      implemented,
      divergent: controls.filter((control) => control.dspStatus !== 'implemented').length,
    },
  };
}
