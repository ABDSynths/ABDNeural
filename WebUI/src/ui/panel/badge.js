/**
 * NEURONiK — distintivo vivo de cajón y chip de lienzo.
 *
 * El MODO lo declara la ficha (`liveBadge.mode`) y el dato lo trae el snapshot:
 *
 *   - `assigned` (la MATRIZ): `ids` lista los ids de FUENTE que cuentan — una
 *     ruta está cuando su fuente no es la primera opción de la lista ("Off",
 *     índice 0, la convención del contrato generado). Una fuente que el
 *     snapshot no traiga cuenta como Off: no se inventa una asignación que el
 *     cable no lleva. (Es el modo por defecto: las fichas que solo traen
 *     `ids` + `label` siguen funcionando igual.)
 *   - `loaded` (MODELOS): cuántas ranuras del MOTOR traen modelo. El dato no
 *     es un parámetro: vive en `state.models` y la verdad es la MISMA que
 *     pinta la vista model-slots (entry con nombre != 'EMPTY', via
 *     displayableName — un nombre con `isValid: false` cuenta como cargada:
 *     el fichero se cargó, lo que falla es el fichero).
 *   - `touched` (GLOBAL): cuántas CELDAS del cajón se han apartado del default
 *     del contrato generado (defaultNormalized). Un id que el snapshot no
 *     traiga cuenta como en default: no se inventa un gesto que no hubo.
 *   - `active` (las fichas CON MOTOR): cuántas celdas consume el motor que está
 *     sonando, con la cobertura que el propio gating usa (ver
 *     `activeCellsBadge`). Si el CONTRATO no declara el selector de motor no
 *     hay distintivo: no se inventa un gating que el contrato no dice.
 */

import { defaultNormalizedState, describeControl, toNormalized } from '../../contracts/parameters.js';
import { choiceIndexFromNormalized, realFromNormalized } from '../../contracts/paramValue.js';
import { MODEL_SLOT_LABELS, displayableName as displayableModelName } from '../modelSlots.js';

const MODEL_SLOT_COUNT = MODEL_SLOT_LABELS.length;

/** Texto VISIBLE del chip del lienzo: la FRACCION del distintivo vivo ('0/4'),
 * no su rotulo entero ('0/4 RANURAS'). La cabecera de una ficha es una fila
 * FIJA y la de MODELOS ya va justa: con el rotulo completo el chip empujaba
 * el EDIT fuera de la ficha. La palabra se queda en el `title` y en la
 * etiqueta accesible, donde si cabe.
 */
export function shortLiveBadge(badge) {
  return String(badge).split(' ')[0];
}

/** Las CELDAS que cuenta un distintivo vivo: las que la ficha declara en
 * `liveBadge.ids` o, si no, las suyas (drawerFor anexa los ids de la ficha
 * a la spec). masterLevel queda fuera en ambos casos por contrato 8.1 2c:
 * no es celda del cajón, vive en la ficha, y contar en los dos sitios sería
 * contar dos veces lo mismo.
 */
export function drawerCellIds(live, spec) {
  if (Array.isArray(live.ids) && live.ids.length > 0) return live.ids;

  return (spec.ids ?? []).filter((id) => id !== 'masterLevel');
}

/** Distintivo VIVO de CELDAS ACTIVAS: cuántas de las celdas de la ficha consume
 * el motor que está sonando. No duplica cobertura: lee la MISMA que usa el
 * gating de la UI, y solo cambia el punto de vista (de celda a ficha).
 */
export function activeCellsBadge(live, spec, controlsById, parameters) {
  const ids = drawerCellIds(live, spec);

  if (ids.length === 0) return null;

  // Motor activo por parámetro, en memo: varias celdas pueden gatear por el
  // mismo choice y leerlo dos veces sería leer el contrato dos veces.
  const activeEngine = new Map();
  const engineFor = (gateId) => {
    if (!activeEngine.has(gateId)) {
      const control = controlsById.get(gateId) ?? describeControl(gateId);
      const index = control
        ? choiceIndexFromNormalized(control, parameters[gateId] ?? 0)
        : -1;
      const name = index >= 0 ? (control.optionEngines ?? [])[index] : undefined;

      // 'both'/'host'/'none' no son motores: un selector de motor que no nombra
      // uno deja el gating sin verdad, y sin verdad no hay distintivo.
      activeEngine.set(gateId, ['neuronik', 'neurotik'].includes(name) ? name : null);
    }

    return activeEngine.get(gateId);
  };

  const gateId = live.engine ?? 'engineType';

  // Sin selector en el contrato no hay distintivo: un 0/N sin motor que lo
  // sostenga significaría "no lo se", que no es lo que dice un distintivo.
  if (engineFor(gateId) === null) return null;

  const active = ids.filter((id) => {
    const control = controlsById.get(id);

    if (!control) return false;

    if (control.engineParameter && (control.optionEngines ?? []).length > 0) {
      const chosen = choiceIndexFromNormalized(control, parameters[id] ?? 0);
      const optionEngine = (control.optionEngines ?? [])[chosen] ?? 'both';
      const running = engineFor(control.engineParameter);

      if (running === null) return false;

      return optionEngine === 'both' || optionEngine === running;
    }

    // `host` la consume el procesador (no es cosa de un motor): sigue viva con
    // los dos motores. `none` no la consume nadie: nunca cuenta.
    return control.engines === 'both'
      || control.engines === 'host'
      || control.engines === engineFor(gateId);
  }).length;

  return `${active}/${ids.length} ${live.label ?? 'ACTIVAS'}`;
}

/** El distintivo VIVO de un cajón, o `null` si su ficha no declara ninguno. */
export function liveDrawerBadge(spec, controlsById, state) {
  const live = spec.liveBadge;

  if (!live) return null;

  const parameters = state.parameters;

  if (live.mode === 'loaded') {
    const models = Array.isArray(state.models) ? state.models : [];
    const loaded = models.filter((entry) => displayableModelName(entry) !== null).length;

    return `${loaded}/${MODEL_SLOT_COUNT} ${live.label ?? 'RANURAS'}`;
  }

  if (live.mode === 'active') return activeCellsBadge(live, spec, controlsById, parameters);

  if (live.mode === 'touched') {
    const ids = drawerCellIds(live, spec);
    // Los defaults se resuelven UNA vez para toda la fila, no celda a celda: el
    // distintivo se repinta en cada paint y `defaultNormalizedState` es una
    // llamada por id (mapa + conversiones) que aquí solo depende del contrato.
    const contractDefaults = defaultNormalizedState(ids);

    const touched = ids.filter((id) => {
      const value = parameters[id];

      if (value === undefined) return false;

      const control = controlsById.get(id);
      // El default del contrato puede venir del descriptor (con el skew del
      // mapeo) o del propio generated (defaultNormalized); si no trae ninguno,
      // un parámetro se nace a "0 en real" y ese es su default. Nunca
      // undefined: un default ausente contaría TODAS las celdas como tocadas.
      const fallbackDefault = control ? realFromNormalized(control, 0) : 0;
      const def = contractDefaults[id]
        ?? (control ? toNormalized(control, fallbackDefault) : fallbackDefault);

      return Math.abs(value - def) > TOUCH_EPSILON;
    }).length;

    return `${touched}/${ids.length} ${live.label ?? 'GLOBAL'}`;
  }

  const assigned = live.ids.filter((id) => {
    const control = controlsById.get(id);

    return control ? choiceIndexFromNormalized(control, parameters[id] ?? 0) > 0 : false;
  }).length;

  return `${assigned}/${live.ids.length} ${live.label}`;
}

/** Margen del modo `touched`: un valor a menos de medio paso mínimo del default
 * es "en default" (los floats pasan por el mapeo de la NormalisableRange, y el
 * redondeo del cable puede devolver 0.7000001). Medio paso de la rejilla de
 * 1/4096 del wire es generoso con el redondeo y estricto con el gesto.
 */
export const TOUCH_EPSILON = 1 / 8192;
