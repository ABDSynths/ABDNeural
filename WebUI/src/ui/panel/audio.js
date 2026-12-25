/**
 * NEURONiK — línea de audio: quién posee el motor y (solo en modo local)
 * cómo arrancarlo. La alimenta app.js desde la política + el estado del
 * propio motor.
 *
 * `unreachableFieldIds` son los ids que esta página escribe en el espejo
 * de GlobalParams y que el motor de este `.wasm` NO publica: los mandos
 * se mueven en la página y no suenan.
 */

import { AUDIO_OWNER, audioOwnerLabel } from '../../audio/policy.js';

export function paintAudio(ctx, {
  owner,
  status: audioState = 'idle',
  sampleRate = 0,
  error = null,
  unreachableFieldIds = [],
  layoutMismatch = null,
}) {
  ctx.audioLabel.textContent = audioOwnerLabel(owner);

  const fuera = Array.isArray(unreachableFieldIds) ? unreachableFieldIds : [];
  // El `.wasm` que se cargó NO es el layout de esta página. Va antes que
  // `fuera` porque es el problema DE FONDO: `fuera` son los mandos que este
  // motor no publica, que se arregla recompilando; este es que el motor
  // entero no es el de esta página, y recompilando puede no bastar si la
  // página cambió sin regenerar su firma.
  const binarioAjeno = layoutMismatch != null;

  // El detalle se pinta por aquí para que el aviso viaje pegado al estado
  // del motor en los cinco casos, y para que se limpie SOLO cuando la
  // lista vuelve a estar vacía (un `.wasm` al día la deja vacía).
  const detalle = (texto) => {
    // Los dos avisos se acumulan: un binario ajeno puede además no publicar
    // algún campo, y callarse uno sería dejar un síntoma a medias.
    const partes = [texto];
    if (binarioAjeno) partes.push('binario ajeno');
    if (fuera.length > 0) partes.push(`${fuera.length} sin motor`);

    ctx.audioDetail.textContent = partes.join(' · ');

    // El atributo es el enganche al color (main.css) y el `title` es donde va
    // el detalle largo: la línea es de 8 px y el remedio no cabe ahí. El del
    // binario ajeno va PRIMERO, porque explica el otro.
    ctx.audioDetail.dataset.issue = (binarioAjeno || fuera.length > 0)
      ? 'unreachable'
      : '';

    const detalles = [];

    if (binarioAjeno) {
      const hex = (value) => '0x' + (value >>> 0).toString(16);
      detalles.push(layoutMismatch.got === null
        ? 'El .wasm no publica la firma de su layout, así que no se puede ni comprobar que sea de esta página: es anterior a la tabla unica del layout. Recompila el .wasm (build_wasm.bat) y sincroniza WebUI/dist.'
        : 'El .wasm que se cargó tiene el layout ' + hex(layoutMismatch.got) + ' y esta página espera el ' + hex(layoutMismatch.expected) + ': el binario y la página son de compilaciones distintas. Los mandos pueden moverse en la página sin llegar al sitio que les toca. Recompila el .wasm (build_wasm.bat), regenera WebUI/generated/gp-layout.generated.js con NEURONiK_LayoutExport, y sincroniza WebUI/dist.');
    }

    if (fuera.length > 0)
      detalles.push('El espejo pide ' + fuera.length + ' campo(s) que este motor no publica: ' + fuera.join(', ') + '. Esos mandos mueven la página y no llegan al motor: recompila el .wasm (build_wasm.bat) y sincroniza WebUI/dist.');
    ctx.audioDetail.title = detalles.join(' ');
  };

  const localMode = owner === AUDIO_OWNER.WORKLET;

  if (!localMode) {
    detalle('· sin control en la página');
    ctx.audioButton.hidden = true;
    return;
  }

  switch (audioState) {
    case 'ready':
      detalle(`· ON · ${(sampleRate / 1000).toFixed(1)} kHz`);
      ctx.audioButton.hidden = true;
      break;
    case 'loading':
      detalle('· arrancando…');
      ctx.audioButton.hidden = true;
      break;
    case 'error':
      detalle(`· ERROR${error ? `: ${error}` : ''}`);
      ctx.audioButton.textContent = 'REINTENTAR';
      ctx.audioButton.hidden = false;
      break;
    case 'unsupported':
    case 'blocked':
      detalle(`· ${error ?? audioState}`);
      ctx.audioButton.hidden = true;
      break;
    default:
      detalle('· sin arrancar');
      ctx.audioButton.textContent = 'SOUND ON';
      ctx.audioButton.hidden = false;
      break;
  }
}

/**
 * El host (Standalone) declara 8 voces; el meter puede cantar más.
 */
export const MAX_VOICES_UI = 8;

/**
 * Pinta el número de voces activas (0..N). Un número mayor que los leds se
 * muestra en el aria-label (la polifonía real del motor) sin inventar leds.
 */
export function setVoiceMeter(ctx, count) {
  const voices = Math.max(0, Number.isFinite(count) ? Math.floor(count) : 0);

  ctx.voiceMeter.hidden = voices === 0;
  // El nombre accesible y el tooltip describen la ACCIÓN del botón, con el
  // conteo vivo de las voces que va a parar.
  const label = `PANIC: parar ${voices} ${voices === 1 ? 'voz activa' : 'voces activas'}`;

  ctx.voiceMeter.setAttribute('aria-label', label);
  ctx.voiceMeter.title = label;

  for (const led of ctx.voiceMeter.children) {
    const index = Number(led.dataset.led);
    led.dataset.active = index <= voices ? 'true' : 'false';
  }
}
