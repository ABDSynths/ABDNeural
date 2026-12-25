/**
 * NEURONiK WebUI — arranque (fachada).
 * Orden: panel en DOM antes de store.start(), teclado despues de start().
 */
import '@abdsynths/shared/styles/tokens.css';
import '@abdsynths/shared/styles/components/widgets.css';
import '@abdsynths/shared/styles/components/unit-kit.css';
import '@abdsynths/shared/styles/components/envelope.css';
import '@abdsynths/shared/styles/components/backgrounds.css';
import '@abdsynths/shared/styles/components/fx.css';
import './styles/main.css';
import { createParameterStore } from './contracts/paramStore.js';
import { createLcdTop } from './ui/lcdTop.js';
import { pushTelemetryFrame } from './bridge/telemetry.js';
import { describeControl, getDescriptor } from './contracts/parameters.js';
import { SCREEN_PARAMETER_IDS } from './contracts/screens.js';
import { BANDS, CANVAS, SECTION_ACTIONS, SECTION_VISUALS } from './contracts/sections.js';
import { createPanel } from './ui/panel.js';
import { createModulationRings } from './ui/modulationRings.js';
import { createVisual } from './ui/visuals.js';
import { mountFitStage } from '@abdsynths/shared/components';
import { audioOwnerFor } from './audio/policy.js';
import {
  isAudioEngineReady, onAudioEngineChange, onWorkletMorphZ,
  onWorkletEnvelopeLevels, onWorkletVoices, panicWorklet,
  pushEngineToWorklet, pushMidiToWorklet, pushModelsToWorklet,
  pushMorphToWorklet, pushParamsToWorklet, pushVoiceToWorklet,
  getWorkletMorph, startAudioEngine,
} from './audio/audioWorkletEngine.js';
import { emptyLocalModels } from './audio/localModels.js';
import { engineIndexFromNormalized } from './wasm/audioParams.js';
import { mountKeyboard } from './ui/keyboard.js';

import { subscribeForPage } from './app/lifecycle.js';
import { buildBands } from './app/bands.js';
import { createAudioSync } from './app/audio-sync.js';
import { setupTelemetrySubscriptions } from './app/telemetry-subs.js';
import { mountKeyboardAndCallbacks } from './app/keyboard-mount.js';

const BASELINE_PARAMETER_ID = 'masterLevel';

const root = document.getElementById('app');
const store = createParameterStore({ ids: SCREEN_PARAMETER_IDS });

const localModelInput = document.createElement('input');
localModelInput.type = 'file';
localModelInput.accept = '.neuronikmodel,application/json';
localModelInput.hidden = true;
let localModelSlot = -1;

localModelInput.addEventListener('change', async () => {
  const file = localModelInput.files?.[0] ?? null;
  localModelInput.value = '';
  if (file && localModelSlot >= 0)
    await store.loadLocalModel(file, localModelSlot);
  localModelSlot = -1;
});
root?.append(localModelInput);

const SILENT_SPECTRAL_FRAME = new Array(64).fill(0);

const bands = buildBands({
  BANDS, SECTION_VISUALS, SECTION_ACTIONS,
  store, localModelSlot, localModelInput,
});

let paint = () => {};
let modRings = null;
let lcdMenuFirma = null;
const canvasMorphZView = bands
  .flat()
  .find((section) => section.visual?.element?.dataset.visual === 'model-xy')
  ?.visual ?? null;
const canvasEnvCurvesView = bands
  .flat()
  .find((section) => section.visual?.element?.classList?.contains('env-curves'))
  ?.visual ?? null;
const drawerEnvBlocksView = bands
  .flat()
  .find((section) => section.drawerVisual?.element?.classList?.contains('env-blocks'))
  ?.drawerVisual ?? null;
const canvasModSummaryView = bands
  .flat()
  .find((section) => section.visual?.element?.classList?.contains('mod-summary'))
  ?.visual ?? null;

if (root) {
  const lcdTop = createLcdTop({ store });
  lcdMenuFirma = lcdTop.menuSignature();

  subscribeForPage(store.onUserEdit((id, normalized) => lcdTop.showParameterPreview(id, normalized)));

  const panel = createPanel({
    bands,
    baselineId: BASELINE_PARAMETER_ID,
    onTelemetry: store.onTelemetry,
    handlers: {
      onChange: (id, normalized) => store.handleChange(id, normalized),
      onGesture: (id, phase) => store.handleGesture(id, phase),
      onAction: (id) => { if (id === 'randomize') store.randomize(); },
      onLocalRoute: (change) => store.setLocalMorphRoute(change),
      onPanic: () => { store.sendMidiPanic(); panicWorklet(); },
      onStartSound: () => { startAudioEngine(); },
    },
    lcdSlot: lcdTop.element,
  });

  let owner = audioOwnerFor(false);

  canvasEnvCurvesView?.setRouteOpener((slot) => panel.openDrawerRoute('modMatrix', slot));
  drawerEnvBlocksView?.setRouteOpener((slot) =>
    panel.openDrawerRoute('modMatrix', slot, { returnTo: 'envelopes' }));
  canvasModSummaryView?.setRouteOpener((slot) => panel.openDrawerRoute('modMatrix', slot));
  canvasMorphZView?.setCornerOpener?.((slot) =>
    panel.openDrawerRoute('models', slot));

  modRings = createModulationRings(panel.knobsById);

  setupTelemetrySubscriptions({
    subscribeForPage,
    onWorkletMorphZ, onWorkletEnvelopeLevels, onWorkletVoices,
    pushTelemetryFrame, SILENT_SPECTRAL_FRAME,
    canvasMorphZView, canvasEnvCurvesView, drawerEnvBlocksView, panel,
  });

  const audioSync = createAudioSync({
    panel, store, getDescriptor,
    pushEngineToWorklet, pushModelsToWorklet, pushMorphToWorklet,
    getWorkletMorph, pushParamsToWorklet, pushVoiceToWorklet,
    isAudioEngineReady,
  });

  root.append(panel.element);

  mountFitStage(root, { width: CANVAS.width, height: CANVAS.height });

  store.start();

  if (!store.getState().bridgeAvailable) {
    store.seedLocalModels(emptyLocalModels());
    store.restoreLocalModels();
    store.setLocalModelReady(true);
    store.seedLocalMorphZRoute();
  }

  const keyboard = mountKeyboardAndCallbacks({
    mountKeyboard, panel, store,
    pushMidiToWorklet, panicWorklet,
  });

  subscribeForPage(onAudioEngineChange((engine) => {
    const wasReady = audioSync.engineSnapshot.status === 'ready';
    audioSync.setEngineSnapshot(engine);

    if (engine.status === 'ready' && !wasReady) paint(store.getState());
  }));

  paint = (state) => {
    owner = audioOwnerFor(state.bridgeAvailable);
    panel.paint(state);

    const lcdFirma = lcdTop.menuSignature();
    if (lcdFirma !== lcdMenuFirma) {
      lcdMenuFirma = lcdFirma;
      lcdTop.rebuild();
    }
    lcdTop.paint();
    keyboard.setMidiState(state.midiState);
    audioSync.renderAudio(owner);
    audioSync.syncEngine(state);
  };
}

subscribeForPage(store.subscribe(paint));

// Telemetria (nativa -> web): los frames NO son estado (a ~15 Hz no pasan por
// setState); alimentan directamente la pintura en tiempo real.
subscribeForPage(store.onTelemetry((frame) => modRings.handleFrame(frame)));
