/**
 * NEURONiK — botón VOLVER de ruta. Cuando un salto IR A LA RUTA deja un
 * retorno pendiente (returnTo), se monta este botón en el cajón de origen.
 * Pulsarlo ejecuta el callback de `onBack` con la ranura anclada.
 */

export function createRouteBack() {
  let target = null;
  let onBackCallback = null;

  const element = document.createElement('button');
  element.type = 'button';
  element.className = 'env-block__back route-back';
  element.hidden = true;
  element.textContent = 'VOLVER';
  element.addEventListener('click', () => {
    if (onBackCallback && target != null) onBackCallback(target);
  });

  return {
    element,
    onBack(callback) {
      onBackCallback = callback;
    },
    anchor(slot) {
      target = slot;
      element.hidden = false;
      return target;
    },
    clear() {
      target = null;
      element.hidden = true;
    },
    target() {
      return target;
    },
  };
}
