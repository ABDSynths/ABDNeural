/**
 * NEURONiK — transporte entre la página y el host JUCE sobre el canal WebView2 (fachada).
 * Re-exporta todo desde bridge/bridge-*.js.
 * Mantiene la API pública exacta.
 */

export {
  NATIVE_TO_JS_EVENT_ID, JS_TO_NATIVE_EVENT_ID, PAGE_LOADED_EVENT_ID,
} from './bridgeConstants.js';
export { backend, nativeBackend } from './bridgeBackend.js';
export { createBridgeTransport } from './bridgeTransportFacade.js';
