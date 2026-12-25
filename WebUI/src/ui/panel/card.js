/**
 * NEURONiK — una ficha del lienzo: cabecera con título/subtítulo y rejilla de celdas.
 * Una ficha de CAJÓN se pinta en dos sitios: cabecera en el lienzo, celdas dentro del cajón lateral.
 */

import { PENCIL_ICON_SVG } from './icons.js';
import { buildBaselineControl } from './baseline.js';
import { createParameterControl } from '../controls.js';

import { buildSlotColumn, buildSlotRows } from './drawer.js';
import { buildGlobalStrip } from './global-strip.js';
import { drawerFor } from './drawer.js';
import { shortLiveBadge } from './badge.js';

export function buildCard(section, ctx, createDrawer, createKitCard, mountKitKnob) {
  const drawer = section.drawer ? drawerFor(section, ctx, createDrawer) : null;

  const kitCard = createKitCard(null, { id: section.id, className: 'card', bodyClassName: 'card__body' });
  const card = kitCard.cardEl;
  card.dataset.sectionId = section.id;
  card.style.gridColumn = `span ${section.span}`;

  if (drawer) card.classList.add('card--drawer');

  const heading = document.createElement('div');
  heading.className = 'card__heading';

  const cardTitle = document.createElement('h2');
  cardTitle.textContent = section.title;

  const cardSubtitle = document.createElement('span');
  cardSubtitle.className = 'card__subtitle';
  cardSubtitle.textContent = section.subtitle ?? '';

  heading.append(cardTitle, cardSubtitle);

  // Acción de ficha (RANDOM): no ocupa celda, así que no entra en el encaje.
  if (section.action) {
    const actionButton = document.createElement('button');
    actionButton.type = 'button';
    actionButton.className = 'card__action';
    actionButton.dataset.action = section.action.id;
    actionButton.textContent = section.action.label;
    actionButton.title = section.action.title ?? '';
    actionButton.disabled = true; // hasta que la pintura diga si hay host
    actionButton.addEventListener('click', () => ctx.handlers.onAction?.(section.action.id));

    ctx.actionButtons.push(actionButton);
    heading.append(actionButton);
  }

  // Distintivo VIVO en el lienzo (0/4 RANURAS, 0/8 GLOBAL): el mismo dato que la
  // cabecera del cajón — aquí a la vista, y con el mismo gesto que la franja
  // de GLOBAL & MASTER: pulsarlo ABRE el cajón.
  if (drawer && section.drawer.liveBadge?.onCard) {
    const chip = document.createElement('button');
    chip.type = 'button';
    chip.className = 'card__badge';
    chip.dataset.liveBadge = section.id;
    chip.dataset.cardTitle = section.title;
    chip.textContent = shortLiveBadge(section.drawer.badge);
    chip.setAttribute('aria-label', `${section.drawer.badge}: abrir el cajón de ${section.title}`);
    chip.title = `${section.title}: ${section.drawer.badge} — se edita en el cajón lateral`;
    chip.addEventListener('click', () => {
      ctx.onDrawerOpenedByUser?.();
      drawer.open();
    });

    ctx.liveBadgeChips.set(section.id, chip);
    heading.append(chip);
  }

  // El CONMUTADOR de la ruta local del pad: la fila del pad se enciende y
  // apaga, y se elige que LFO la mueve. Vive en la CABECERA y no en el cuerpo.
  if (section.localRoute) {
    const tools = document.createElement('div');
    tools.className = 'mod-route';
    tools.dataset.localRoute = section.id;

    const toggle = document.createElement('button');
    toggle.type = 'button';
    toggle.className = 'mod-route__toggle';
    toggle.dataset.localRouteToggle = section.id;
    toggle.textContent = section.localRoute.label;
    toggle.setAttribute('aria-pressed', 'false');
    toggle.disabled = true; // hasta el primer paint

    const parts = { toggle, select: null, state: null, sourceKey: null };

    toggle.addEventListener('click', () => {
      ctx.handlers.onLocalRoute?.({ enabled: !(parts.state?.enabled ?? false) });
    });

    const select = document.createElement('select');
    select.className = 'mod-route__source synth-select';
    select.dataset.localRouteSource = section.id;
    select.setAttribute('aria-label', 'LFO de la ruta del pad');
    select.addEventListener('change', () =>
      ctx.handlers.onLocalRoute?.({ source: select.value }));

    parts.select = select;
    tools.append(toggle, select);
    ctx.localRoutes.set(section.id, parts);
    heading.append(tools);
  }

  // Abridor del cajón: es una acción de VISTA (como plegar el teclado), no del host.
  if (drawer) {
    const trigger = document.createElement('button');
    trigger.type = 'button';
    trigger.className = 'card__action';
    trigger.dataset.drawerTrigger = section.id;
    trigger.textContent = section.drawer.trigger;
    trigger.insertAdjacentHTML('beforeend', PENCIL_ICON_SVG);
    trigger.setAttribute('aria-label', `${section.drawer.trigger} ${section.title}`);
    trigger.title = `${section.title}: se edita en el cajón lateral`;
    trigger.addEventListener('click', () => {
      ctx.onDrawerOpenedByUser?.();
      drawer.open();
    });

    heading.append(trigger);
  }

  const body = kitCard.bodyEl;

  // La rejilla de columnas la impone el reparto SOLO en el lienzo: una ficha de
  // cajón deja que su vista resumen llene el cuerpo... salvo que tenga FRONTAL
  // (caja LFO): sus controles viven en el lienzo y necesitan su rejilla.
  if (!drawer || section.drawer.frontal) {
    body.style.gridTemplateColumns = `repeat(${section.columns}, minmax(0, 1fr))`;
    if (drawer) body.classList.add('card__body--frontal');
  }

  // Vista de DETALLE del cajón (MODELOS A–D): no son celdas del APVTS.
  if (drawer?.body && section.drawerVisual) {
    drawer.body.append(section.drawerVisual.element);
    ctx.visuals.push(section.drawerVisual);
  }

  // Destino de cada celda: el cuerpo de la ficha, o su hueco en el cajón.
  const slotOf = drawer
    ? (section.drawer.groups
        ? buildSlotRows(section, drawer.body)
        : section.drawer.blocks
          ? section.drawerVisual?.claimBlocks?.() ?? new Map()
          : buildSlotColumn(
              section.ids.filter(
                (id) => !section.drawer.frontal?.includes(id) && id !== ctx.baselineId,
              ),
              drawer.body,
            ))
    : null;

  for (const control of section.controls) {
    // El control BASE del host (masterLevel) es el único que se salía de la
    // familia compartida. Su ancla es `data-baseline-control`, no su posición.
    if (control.id === ctx.baselineId) {
      const built = buildBaselineControl(control, ctx.baselineReadouts, ctx.handlers, true);

      body.append(built.wrapper);
      ctx.onBaseline({ cell: built.cell, control });
      continue;
    }

    const cell = createParameterControl(control, ctx.handlers);

    ctx.controls.push({ id: control.id, setNormalized: cell.setNormalized, destroy: cell.destroy });
    ctx.controlsById.set(control.id, control);

    // Solo los knobs traen anillo: un choice/toggle no suma telemetría pintable.
    if (typeof cell.setModulation === 'function')
      ctx.knobsById.set(control.id, cell);

    if (cell.engineParameter && cell.setEngine)
      ctx.gatedControls.push({ engineParameter: cell.engineParameter, setEngine: cell.setEngine });

    (slotOf?.get(control.id) ?? body).append(cell.element);
  }

  // Vista de la ficha (curva ADSR): ocupa la celda que sobra y se repinta con el
  // mismo snapshot.
  if (section.visual?.element && typeof section.visual.paint === 'function') {
    ctx.visuals.push(section.visual);
    body.append(section.visual.element);
  }

  // FRANJA de estado de GLOBAL & MASTER: tempo / MIDI / aleatorio SIN abrir el
  // cajón.
  if (section.id === 'globalFull') {
    buildGlobalStrip(section, ctx, body);
  }

  card.append(heading, body);

  return card;
}
