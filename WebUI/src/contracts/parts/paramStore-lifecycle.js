/**
 * NEURONiK — ciclo de vida del store (parte de paramStore.js).
 * start(), dispose(), bridge transport handlers.
 */

import { createBridgeTransport } from '../../bridge/bridgeCore.js';
import {
  latestTelemetry, onTelemetry, pushTelemetryFrame,
} from '../../bridge/telemetry.js';
import { validateNormalizedState } from '../parameters.js';

export function createLifecycleHandlers({
  getState, setState, scope, transportRef, ids, sendMidiMessage,
}) {
  let started = false;

  /**
   * Connect to the host (or fall into local mode) and announce the page.
   */
  function start() {
    if (started) return;
    started = true;

    // Marker the WebView2 host times the real panel startup against.
    if (scope) scope.__pilotReady = true;

    transportRef.current = createBridgeTransport({
      onSnapshot(entries) {
        const current = getState();
        const parameters = { ...current.parameters };

        for (const entry of entries)
          if (entry.id in parameters) parameters[entry.id] = entry.value;

        setState({
          parameters,
          contractErrors: validateNormalizedState(ids, parameters),
          snapshotVersion: current.snapshotVersion + 1,
        });
      },

      onParameterChanged(id, value) {
        const current = getState();
        if (!(id in current.parameters)) return;

        const parameters = { ...current.parameters, [id]: value };

        setState({ parameters, contractErrors: validateNormalizedState(ids, parameters) });
      },

      onPresetList(presetState) {
        setState({ presetState, presetError: null });
      },

      onPresetError(presetError) {
        setState({ presetError });
      },

      onMidiState(midiState) {
        setState({ midiState });
      },

      onModels(slots) {
        setState({
          models: Array.isArray(slots) ? slots : null,
          modelError: null,
          modelNotice: null,
        });
      },

      onModelError(modelError) {
        setState({ modelError });
      },

      onMidiCc(mappings) {
        setState({ midiCcMappings: Array.isArray(mappings) ? mappings : null });
      },

      onTelemetry(frame) {
        // Los frames NO son estado de la app (llegan a ~15 Hz): van al bufer de
        // src/bridge/telemetry.js, que reparte solo a los suscriptores visuales.
        pushTelemetryFrame(frame);
      },
    });

    setState({ bridgeAvailable: transportRef.current.available });

    if (transportRef.current.available) {
      transportRef.current.announcePageLoaded();
      transportRef.current.sendRequestState();
      transportRef.current.sendListPresets();
    }

    // Selftest handle: lets the WebView2 host drive the page's OWN MIDI path.
    if (scope) scope.__pilotSendMidi = sendMidiMessage;
  }

  /** Disconnect: no listeners left behind, no stale selftest handles. */
  function dispose() {
    transportRef.current?.dispose();
    transportRef.current = null;
    started = false;

    if (scope) {
      scope.__pilotReady = false;
      delete scope.__pilotSendMidi;
    }

    setState({ bridgeAvailable: false });
  }

  return { start, dispose };
}
