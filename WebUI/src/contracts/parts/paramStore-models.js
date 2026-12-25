/**
 * NEURONiK — carga y memoria de modelos locales (parte de paramStore.js).
 * loadModel, loadLocalModel, forgetLocalModel, seedLocalModels,
 * restoreLocalModels, setLocalModelReady.
 */

import {
  MODEL_SLOT_COUNT, displayableModelName, emptyLocalModelSlot, emptyLocalModels,
  parseModelText, readModelText,
} from '../../audio/localModels.js';
import {
  forgetCachedModelText, readCachedModelTexts, saveCachedModelText,
} from '../../audio/localModelCache.js';

export function createModelHandlers({ getState, setState, transportRef, ids }) {
  /**
   * Carga un modelo en la ranura `slot` (0..3 = A..D). El dialogo lo abre el HOST
   * (la pagina no tiene sistema de ficheros), asi que esto solo PIDE: la respuesta
   * llega por el cable como `models` nuevo o como `modelError`. En modo local no hay
   * a quien pedirselo, asi que no se finge una carga: devuelve false.
   */
  function loadModel(slot, { requestLocalFile = null } = {}) {
    if (!getState().bridgeAvailable) {
      if (typeof requestLocalFile === 'function' && slot >= 0 && slot <= 3) {
        requestLocalFile(slot);
        return true;
      }
      return false;
    }

    setState({ modelError: null, modelNotice: null });
    transportRef.current?.sendLoadModel(slot);
    return true;
  }

  /**
   * MODO LOCAL: el usuario ya eligio el fichero — parsearlo, meterlo en el
   * estado `models`, dejar que el paint del motor lo lleve al worklet por
   * `neuronik:models` y RECORDARLO para la proxima recarga.
   */
  async function loadLocalModel(file, slot) {
    try {
      const text = await readModelText(file);
      const parsed = parseModelText(text);
      const models = Array.isArray(getState().models) ? [...getState().models] : null;

      if (!models) return false;

      models[slot] = { ...parsed, slot };
      setState({ models, modelError: null, modelNotice: null });
      rememberLocalModel(slot, text);
      return true;
    } catch (error) {
      setState({ modelError: { slot, detail: String(error?.message ?? error) }, modelNotice: null });
      return false;
    }
  }

  function rememberLocalModel(slot, text) {
    if (saveCachedModelText(slot, text)) return true;

    console.warn(`modelo del slot ${slot}: no se pudo recordar (sin localStorage o sin cupo); `
      + 'la ranura volvera vacia al recargar');

    return false;
  }

  /**
   * MODO LOCAL: OLVIDAR una ranura — la deja EMPTY y saca su texto de la memoria
   * del navegador, para que un F5 no la devuelva.
   */
  function forgetLocalModel(slot) {
    if (getState().bridgeAvailable) return false;
    if (!Number.isInteger(slot) || slot < 0 || slot >= MODEL_SLOT_COUNT) return false;

    const models = Array.isArray(getState().models) && getState().models.length === MODEL_SLOT_COUNT
      ? [...getState().models]
      : null;

    if (!models) return false;
    if (displayableModelName(models[slot]) === null) return false;

    models[slot] = emptyLocalModelSlot(slot);

    const { forgotten } = forgetCachedModelText(slot);

    setState({
      models,
      modelError: null,
      modelNotice: {
        slot,
        tone: forgotten ? 'ok' : 'warn',
        detail: forgotten
          ? 'olvidada: la ranura vuelve a EMPTY y no sobrevive al F5'
          : 'vaciada en esta sesion, pero el navegador no la deja olvidar: al recargar volvera',
      },
    });

    return true;
  }

  /**
   * MODO LOCAL: declara que el camino de carga local esta montado.
   */
  function setLocalModelReady(ready) {
    if (getState().bridgeAvailable || getState().localModelReady === ready) return;
    setState({ localModelReady: ready === true });
  }

  /**
   * MODO LOCAL: siembra las ranuras que el host llenaria (solo si no hay bridge).
   */
  function seedLocalModels(slots) {
    if (getState().bridgeAvailable || !Array.isArray(slots)) return false;
    setState({ models: slots });
    return true;
  }

  /**
   * MODO LOCAL: repuebla las ranuras con los modelos que la pagina RECUERDA.
   * @returns {number} cuantas ranuras se recuperaron.
   */
  function restoreLocalModels() {
    if (getState().bridgeAvailable) return 0;

    const remembered = readCachedModelTexts();
    const slots = Object.keys(remembered).map(Number).sort((a, b) => a - b);

    if (slots.length === 0) return 0;

    const base = Array.isArray(getState().models) && getState().models.length === MODEL_SLOT_COUNT
      ? [...getState().models]
      : emptyLocalModels();

    let restored = 0;
    let failure = null;

    for (const slot of slots) {
      try {
        base[slot] = { ...parseModelText(remembered[slot]), slot };
        restored += 1;
      } catch (error) {
        failure ??= {
          slot,
          detail: `el modelo recordado no se pudo releer (${String(error?.message ?? error)})`,
        };
      }
    }

    setState({ models: base, modelError: failure, modelNotice: null });
    return restored;
  }

  return {
    loadModel,
    loadLocalModel,
    forgetLocalModel,
    setLocalModelReady,
    seedLocalModels,
    restoreLocalModels,
  };
}
