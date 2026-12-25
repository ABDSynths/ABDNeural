/**
 * NEURONiK — createBridgeTransport: transporte puente WebView2 <-> host JUCE.
 * Coordina bridgeBackend + bridgeTransportLocal + bridgeTransportNative.
 */

import { nativeBackend } from './bridgeBackend.js';
import { createLocalTransport } from './bridgeTransportLocal.js';
import { createNativeTransport } from './bridgeTransportNative.js';

export function createBridgeTransport(handlers) {
  const carrier = nativeBackend();
  if (!carrier) return createLocalTransport();
  return createNativeTransport(carrier, handlers);
}
