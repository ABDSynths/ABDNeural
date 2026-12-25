/**
 * NEURONiK — detección del backend JUCE inyectado (una única fuente de verdad).
 */

export function backend() {
  return typeof window !== 'undefined' && window.__JUCE__?.backend ? window.__JUCE__.backend : null;
}

export function nativeBackend() {
  return backend();
}
