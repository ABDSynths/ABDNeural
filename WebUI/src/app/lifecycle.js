/**
 * NEURONiK — ciclo de vida de suscripciones de pagina (parte de app.js).
 * pageSubscriptions, subscribeForPage, teardownPage, pagehide listener.
 */

const pageSubscriptions = [];

/**
 * Anota el remover de una suscripcion para el apagado de pagina.
 * `undefined` se acepta para no mentir con un `if` en cada punto.
 */
export function subscribeForPage(unsubscribe) {
  if (typeof unsubscribe === 'function') pageSubscriptions.push(unsubscribe);
}

/**
 * APAGAR la pagina: devuelve los canales que tomo. Idempotente.
 */
export function teardownPage() {
  for (const unsubscribe of pageSubscriptions.splice(0)) {
    try {
      unsubscribe();
    } catch (error) {
      console.warn('suscripcion que no se pudo cerrar', error);
    }
  }
}

// `pagehide`, no `beforeunload`: el primero SIEMPRE llega.
// `persisted` = la pagina se va a la CACHE y puede volver.
window.addEventListener('pagehide', (event) => {
  if (event.persisted) return;
  teardownPage();
});

export { pageSubscriptions };
