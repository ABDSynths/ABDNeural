/**
 * NEURONiK — nivel de envolvente de las filas del cajón de la MATRIZ.
 * La DECISIÓN (qué filas) corre con cada snapshot (`paint`); el NIVEL lo
 * repinta el canal de telemetría a ~15 Hz llamando a esta misma función SIN
 * parámetros — el nivel de la última decisión, fresco por frame.
 * Orden del par: envelopes=[amp, filter] → ENV 1, ENV 2 (contrato puente).
 */

import { latestTelemetry } from '../../bridge/telemetry.js';
import { choiceIndexFromNormalized } from '../../contracts/paramValue.js';

export function paintEnvLevels(ctx, parameters = null) {
  const matrixDrawer = ctx.drawers.get('modMatrix');
  const sourceIds = ['mod1Source', 'mod2Source', 'mod3Source', 'mod4Source'];
  const envByOptionIndex = new Map([[6, 0], [7, 1]]);

  for (const row of matrixDrawer?.body.querySelectorAll('.drawer-slot') ?? []) {
    const envLevel = row.querySelector('.drawer-slot__env-level');

    if (!envLevel) continue;

    if (parameters !== null) {
      const sourceControl = ctx.controlsById.get(sourceIds[Number(row.dataset.slot) - 1]);
      const value = sourceControl ? parameters[sourceControl.id] : undefined;
      const optionIndex = sourceControl && value !== undefined
        ? choiceIndexFromNormalized(sourceControl, value)
        : -1;

      envLevel.dataset.envelope = String(envByOptionIndex.get(optionIndex) ?? -1);
    }

    const envelope = Number(envLevel.dataset.envelope);
    const live = envelope >= 0;

    envLevel.dataset.live = String(live);

    if (live) {
      const frame = latestTelemetry();
      const level = frame?.envelopes?.[envelope] ?? 0;

      envLevel.style.setProperty('--env-level', String(Math.min(1, Math.max(0, level))));
    }
  }
}
