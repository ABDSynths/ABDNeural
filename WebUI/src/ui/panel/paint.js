/**
 * NEURONiK — repintado del panel desde un snapshot del store.
 * Barato: solo escribe valores. Incluye paint, paintReadout y contractLineFor.
 */

import { displayText, choiceIndexFromNormalized, realFromNormalized } from '../../contracts/paramValue.js';
import { liveDrawerBadge, shortLiveBadge } from './badge.js';
import { paintEnvLevels } from './paint-env.js';

export function paint(ctx, state) {
  const { parameters, snapshotVersion, bridgeAvailable } = state;

  ctx.lastParameters = parameters;

  ctx.status.textContent = bridgeAvailable
    ? `bridge: conectado al host (WebView2) · snapshot #${snapshotVersion}`
    : 'bridge: modo local (sin host)';

  ctx.contractLine.textContent = contractLineFor(state);

  for (const control of ctx.controls) control.setNormalized(parameters[control.id] ?? 0);

  // Gating por motor: la lista se reevalúa con ESTE snapshot. Si el snapshot no
  // trae el motor, no se toca: no se inventa cual está activo.
  for (const control of ctx.gatedControls) {
    const engine = parameters[control.engineParameter];

    if (engine !== undefined) control.setEngine(engine);
  }

  // El distintivo VIVO de los cajones que lo declaran se reescribe con el
  // MISMO snapshot que pinta las celdas, y con `setHeader` del mueble
  // compartido — que no reconstruye nada, solo el dato. La MATRIZ cuenta
  // rutas ASIGNADAS, MODELOS ranuras cargadas (fuera del APVTS:
  // state.models) y GLOBAL celdas tocadas (defaults del contrato); el modo
  // lo declara cada ficha (ver liveDrawerBadge). Un cajón sin `liveBadge`
  // (2 ADSR, 4 LFO) conserva el literal de su ficha: no cambia con el uso.
  for (const [sectionId, spec] of ctx.drawerSpecs) {
    const badge = liveDrawerBadge(spec, ctx.controlsById, state);

    if (badge === null) continue;

    ctx.drawers.get(sectionId)?.setHeader({ badge });

    // El chip del lienzo (si la ficha lo pide) muestra ESE MISMO dato: no
    // hay segundo cálculo que pueda discrepar del distintivo del cajón. La
    // etiqueta accesible se rehace con el dato para que el nombre accesible
    // contenga el texto visible (WCAG 2.5.3), y el title añade el destino.
    const chip = ctx.liveBadgeChips.get(sectionId);

    if (chip) {
      chip.textContent = shortLiveBadge(badge);
      chip.setAttribute('aria-label', `${badge}: abrir el cajón de ${chip.dataset.cardTitle}`);
      chip.title = `${chip.dataset.cardTitle}: ${badge} — se edita en el cajón lateral`;
    }
  }

  // EL CONMUTADOR de la ruta local del pad: mismo snapshot, misma verdad. Con
  // host se pinta deshabilitado (la matriz es del APVTS y la siembra local no
  // existe) y en OFF su selector de LFO también: se guarda el LFO elegido
  // para cuando se vuelva a encender.
  for (const [sectionId, parts] of ctx.localRoutes) {
    const route = state.localMorphRoute;

    if (!route) continue;   // un snapshot sin el campo: no se inventa

    parts.state = route;

    const withHost = state.bridgeAvailable === true;
    const title = withHost
      ? `${sectionId}: solo en MODO LOCAL (sin host) — con plugin manda la matriz del APVTS`
      : `${route.enabled ? 'Quitar' : 'Sembrar'} la ruta del pad (${route.source} → Morph Z) en la fila 3 de la matriz`;

    parts.toggle.setAttribute('aria-pressed', String(route.enabled));
    parts.toggle.classList.toggle('is-on', route.enabled);
    parts.toggle.title = title;
    parts.toggle.disabled = withHost;
    parts.select.disabled = withHost || !route.enabled;
    parts.select.title = title;

    // Las OPCIONES son las que publique el store (la tabla de fuentes del
    // contrato). Se rellenan la primera vez y solo se refrescan si la lista
    // cambia, que sería un contrato nuevo: repintar opciones en cada paint
    // robaría el foco del desplegable.
    const sources = Array.isArray(route.sources) ? route.sources : [];
    const sourceKey = sources.join('|');

    if (parts.sourceKey !== sourceKey) {
      parts.sourceKey = sourceKey;
      parts.select.replaceChildren(...sources.map((label) => new Option(label, label)));
    }

    if (sources.includes(route.source)) parts.select.value = route.source;
  }

  // ¿Qué filas del cajón de la MATRIZ vienen de una ENVOLVENTE? La verdad la
  // dice el snapshot (los índices de opción del Select de fuente, 0 = Off),
  // leído del MISMO snapshot que pinta las celdas — sin duplicar el cruce.
  paintEnvLevels(ctx, parameters);

  // Franja de estado de GLOBAL & MASTER: mismo displayText que las celdas, el
  // MISMO snapshot (cada chip lleva el item que buildCard le asignó).
  for (const { item, value } of ctx.globalStripItems) {
    const control = item.control;
    const normalized = parameters[control.id] ?? 0;
    let text = displayText(control, realFromNormalized(control, normalized));

    // MIDI suma su toggle: "Omni" + Thru = "Omni · THRU" (la verdad del canal
    // de entrada y del eco al host en un solo chip).
    if (item.extra) {
      const thruOn = choiceIndexFromNormalized(item.extra, parameters[item.extra.id] ?? 0) > 0;

      if (thruOn) text += ' · THRU';
    }

    value.textContent = text;
  }

  // Las vistas se repintan con el MISMO snapshot: los parámetros (curva ADSR,
  // resumen de la matriz) y el estado entero, porque las ranuras de modelo viven
  // fuera del APVTS (`state.models`) y se habilitan según haya host.
  for (const visual of ctx.visuals) visual.paint(parameters, state);

  if (ctx.baselineCell && ctx.baselineControl) {
    const normalized = parameters[ctx.baselineControl.id] ?? 0;

    // Nunca se pelea con el dedo del usuario: mientras el knob tiene el foco,
    // el valor es suyo. El foco se mira en el DIAL, no en la celda: la celda es
    // la que lleva el ancla del contrato y nunca recibe el foco, así que
    // mirarla hará que esta guarda no proteja nada.
    const dial = ctx.baselineCell.querySelector('[role="slider"]');
    const focused = dial != null ? dial === document.activeElement
                                 : document.activeElement === ctx.baselineCell;

    // Se escribe por el PUENTE, no por `.value`: el knob no es un `<input>`.
    if (!focused) ctx.baselineCell.baselineControl.setFromSnapshot(normalized);

    paintReadout(ctx.baselineReadouts.get(ctx.baselineControl.id), ctx.baselineControl, normalized);
  }

  ctx.keysStatus.textContent = bridgeAvailable ? 'MIDI → PLUGIN LIVE' : 'LOCAL MODE';
  ctx.keysStatus.classList.toggle('keys-status--local', !bridgeAvailable);

  for (const button of ctx.actionButtons)
    button.disabled = !bridgeAvailable;

  ctx.footerText.textContent = `Parameter updates: ${state.changeCount}`
    + (state.contractErrors.length > 0
        ? ` · contract errors: ${state.contractErrors.join(', ')}`
        : '');

  // EL contrato del host: estado normalizado como JSON (ver la cabecera).
  ctx.footerState.textContent = JSON.stringify(parameters);
}

/**
 * Lectura de un parámetro individual para el readout.
 */
export function paintReadout(readout, control, normalized) {
  if (!readout) return;

  readout.textContent = displayText(control, realFromNormalized(control, normalized));
}

/**
 * Línea del contrato: resumen del estado del contrato.
 */
export function contractLineFor(state) {
  const { summary } = state;

  return `${summary.total} parameters · ${summary.implemented} wired to the DSP · `
    + `${summary.uiOnly} UI only · ${summary.notRouted} not routed`;
}
