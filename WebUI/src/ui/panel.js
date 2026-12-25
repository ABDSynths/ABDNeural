/**
 * NEURONiK — panel: cabecera, tres bandas de fichas, franja de interpretación y pie.
 * Fachada que ensambla los submódulos de src/ui/panel/.
 *
 * Es UN SOLO LIENZO, sin pestañas de parámetros (ticket 8.2): los 70 controles
 * están repartidos en siete fichas que siguen la agrupación del panel nativo, y
 * todas caben a la vez en la superficie de diseño (1440x900; el encaje se mide en
 * tests/sections.test.js). DOM vainilla, sin framework: el panel pinta el estado
 * que recibe y posee su propio estado de vista (si la franja de teclado está
 * plegada). Nunca lee el store, así que se puede probar solo (tests/panel.test.js).
 *
 * Tres contratos con el host viven aquí y NO se pueden "simplificar":
 *
 *   1. el PRIMER `input[type=range]` del documento es el fader de masterLevel: lo
 *      conduce el `--selftest` del host en las dos direcciones, así que se
 *      construye como range nativo y va en la primera ficha (GLOBAL & MASTER),
 *      por delante de las ruedas de la franja de teclado;
 *   2. `footer.panel-footer code` lleva el estado NORMALIZADO como JSON: el host
 *      lo parsea para comprobar que los ids de una ficha están en la página;
 *   3. la franja de teclado publica `data-tab="keys"` (ver contracts/screens.js).
 *
 * @param {object} options
 * @param {object[][]} options.bands       bandas -> fichas -> controles (view-models)
 * @param {string} options.baselineId      id del control base del host (masterLevel)
 * @param {object} [options.handlers]
 * @param {() => void} [options.handlers.onPanic]       PANIC de la franja
 * @param {() => void} [options.handlers.onStartSound]  SOUND ON (solo modo local)
 * @param {Function} [options.handlers.onChange]    un edit de cualquier celda
 * @param {Function} [options.handlers.onGesture]   abre/cierra el drag window
 * @param {Function} [options.handlers.onAction]    acciones de ficha (RANDOM)
 * @param {Function} [options.onTelemetry]          canal de frames en vivo
 * @param {HTMLElement} [options.lcdSlot]           fila del LCD superior
 * @returns {{ element: HTMLElement, keysRoot: HTMLElement, drawers: Map,
 *   knobsById: Map, paint: Function, paintAudio: Function, toggleKeys: Function,
 *   openDrawerRoute: Function, routeBack: Object, setVoiceMeter: Function,
 *   destroy: Function, isKeysCollapsed: Function }}
 */

import { buildHeader } from './panel/header.js';
import { buildLcdRow } from './panel/lcd.js';
import { buildCanvas } from './panel/canvas.js';
import { buildPerformance } from './panel/performance.js';
import { buildFooter } from './panel/footer.js';
import { paint } from './panel/paint.js';
import { paintEnvLevels } from './panel/paint-env.js';
import { paintAudio, setVoiceMeter } from './panel/audio.js';
import { openDrawerRoute as openDrawerRouteFn } from './panel/route.js';
import { destroy as destroyPanel } from './panel/destroy.js';
import { cancelRouteReturn } from './panel/route.js';
import { handleEscapeRouteReturn as handleEscapeRouteReturnFn, clearRouteHighlight as clearRouteHighlightFn } from './panel/route.js';
import { createDrawer, ThemeSwitcher } from '@abdsynths/shared/components';
import { createKitCard, mountKitKnob } from '@abdsynths/shared/components/unit-kit';
import { createRouteBack } from './routeBack.js';

export function createPanel({ bands, baselineId, handlers = {}, onTelemetry = null, lcdSlot = null }) {
  const ctx = {
    controls: [],
    knobsById: new Map(),
    visuals: [],
    actionButtons: [],
    gatedControls: [],
    drawers: new Map(),
    drawerSpecs: new Map(),
    liveBadgeChips: new Map(),
    localRoutes: new Map(),
    controlsById: new Map(),
    baselineCell: null,
    baselineControl: null,
    lastParameters: {},
    globalStripItems: [],
    baselineReadouts: new Map(),
    highlightedSlot: null,
    routeReturn: null,
    keysCollapsed: false,
    handlers,
    baselineId,
    createKitCard,
    mountKitKnob,
    ThemeSwitcher,
    onGlobalStrip: (items) => { ctx.globalStripItems = items; },
    onDrawerOpenedByUser: () => { cancelRouteReturn(ctx); },
    onDrawerClosed: (sectionId) => {
      if (ctx.routeReturn === sectionId) {
        // El cajón de origen se cierra por el usuario: cancela el retorno.
        ctx.routeReturn = null;
        ctx.routeBack.clear();
        clearRouteHighlightFn(ctx);
      } else if (ctx.routeReturn && sectionId !== ctx.routeReturn) {
        // El cajón de destino se cerró (no el origen): reabre el origen pero
        // el retorno SIGUE ACTIVO (el botón VOLVER permanece).
        const origin = ctx.drawers.get(ctx.routeReturn);
        if (origin) origin.open();
      } else if (!ctx.routeReturn && ctx.highlightedSlot?.sectionId === sectionId) {
        ctx.highlightedSlot = null;
        clearRouteHighlightFn(ctx);
      }
    },
    onBaseline: (built) => {
      ctx.baselineCell = built.cell;
      ctx.baselineControl = built.control;
    },
  };

  const routeBack = createRouteBack();
  ctx.routeBack = routeBack;

  const handleEscapeRouteReturn = (event) => {
    handleEscapeRouteReturnFn(ctx, event);
  };
  document.addEventListener('keydown', handleEscapeRouteReturn, true);

  const header = buildHeader(ctx);
  const lcdRow = buildLcdRow(ctx, lcdSlot);
  const canvas = buildCanvas(ctx, bands, createDrawer, createKitCard, mountKitKnob);
  const { performance, keysRoot, toggleKeys: toggleFn } = buildPerformance(ctx);
  const footer = buildFooter(ctx);

  const element = document.createElement('section');
  element.className = 'panel';
  if (lcdRow) element.classList.add('panel--has-lcd');
  element.append(
    header,
    ...(lcdRow ? [lcdRow] : []),
    canvas,
    performance,
    footer,
  );

  ctx.stopEnvLevels = typeof onTelemetry === 'function'
    ? onTelemetry((frame) => {
      paintEnvLevels(ctx, ctx.lastParameters);
      if (frame?.voices !== undefined) setVoiceMeter(ctx, frame.voices);
    })
    : null;

  const paintFn = (state) => paint(ctx, state);
  const paintAudioFn = (audio) => paintAudio(ctx, audio);
  const destroyFn = () => destroyPanel(ctx);

  return {
    element,
    keysRoot,
    drawers: ctx.drawers,
    knobsById: ctx.knobsById,
    paint: paintFn,
    paintAudio: paintAudioFn,
    toggleKeys: toggleFn,
    openDrawerRoute: (sectionId, slot, options) => openDrawerRouteFn(ctx, sectionId, slot, options),
    routeBack,
    setVoiceMeter: (count) => setVoiceMeter(ctx, count),
    destroy: destroyFn,
    isKeysCollapsed: () => !!ctx.keysCollapsed,
  };
}
