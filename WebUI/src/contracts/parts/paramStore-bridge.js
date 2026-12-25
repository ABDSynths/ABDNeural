/**
 * NEURONiK — acciones de puente y preset (parte de paramStore.js).
 * listPresets, loadPreset, savePreset, randomize.
 */

export function createBridgeActionHandlers({ getState, setState, transportRef }) {
  /** Preset management over the bridge; answers update presetState/presetError. */
  function listPresets() {
    transportRef.current?.sendListPresets();
  }

  function loadPreset(name) {
    transportRef.current?.sendLoadPreset(name);
  }

  function savePreset(name) {
    transportRef.current?.sendSavePreset(name);
  }

  /**
   * RANDOM: sortea el timbre en el procesador. En modo local (sin host) no hay
   * APVTS que sortear, asi que no se inventa un estado distinto al del plugin:
   * devuelve false y la pagina no finge que ha pasado algo.
   */
  function randomize() {
    if (!getState().bridgeAvailable) return false;

    transportRef.current?.sendRandomize();
    return true;
  }

  return {
    listPresets,
    loadPreset,
    savePreset,
    randomize,
  };
}
