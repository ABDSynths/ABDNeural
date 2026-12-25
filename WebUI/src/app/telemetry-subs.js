/**
 * NEURONiK — suscripciones de telemetria (parte de app.js).
 * Conecta los canales de meter/worklet con las vistas del lienzo.
 */

export function setupTelemetrySubscriptions({
  subscribeForPage,
  onWorkletMorphZ, onWorkletEnvelopeLevels, onWorkletVoices,
  pushTelemetryFrame, SILENT_SPECTRAL_FRAME,
  canvasMorphZView, canvasEnvCurvesView, drawerEnvBlocksView, panel,
}) {
  // Anillo morphZ del pad en standalone: el meter del worklet trae la
  // contribucion del destino 28 (en plugin la trae el frame de telemetria
  // nativo, que visuals.js consume del canal bridge).
  subscribeForPage(onWorkletMorphZ((mod) => canvasMorphZView?.setZMod(mod)));

  // AGUJA de las curvas ADSR en standalone: el meter del worklet trae los dos
  // niveles (envelopes=[amp, filter], el mismo par que el frame nativo).
  subscribeForPage(onWorkletEnvelopeLevels(([amp, filter]) => {
    canvasEnvCurvesView?.needleFor?.('env')?.setLevel(amp);
    canvasEnvCurvesView?.needleFor?.('filter')?.setLevel(filter);
    drawerEnvBlocksView?.needleFor?.('env')?.setLevel(amp);
    drawerEnvBlocksView?.needleFor?.('filter')?.setLevel(filter);
    pushTelemetryFrame({ spectral: SILENT_SPECTRAL_FRAME, envelopes: [amp, filter] });
  }));

  // ACTIVIDAD POR VOZ junto a la fila de audio (standalone).
  subscribeForPage(onWorkletVoices((count) => panel.setVoiceMeter(count)));
}
