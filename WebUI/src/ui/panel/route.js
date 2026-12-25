/**
 * NEURONiK — rutas de cajón y retorno VOLVER.
 * Abre el cajón de UNA sección en un SLOT concreto y lo resalta. Es la mitad
 * receptora del gesto "pulsa una ruta de ENVOLVENTES y vete a la matriz": la
 * vista pide (setRouteOpener), el panel ejecuta — es el dueño de los cajones
 * y de las filas RUTA n.
 */

export function openDrawerRoute(ctx, sectionId, slot, { returnTo = null } = {}) {
  const drawer = ctx.drawers.get(sectionId);

  if (!drawer) return false;

  // Un salto nuevo SUSTITUYE al anterior (resalte y retorno): primero se
  // limpia TODO. El retorno viejo muere ANTES de cerrar el cajón de origen:
  // el mueble compartido no tiene cierre silencioso (close() SIEMPRE avisa
  // por onClose), así que ese cierre consumiría un retorno vivo y reabriría
  // lo que estamos cerrando. Con null en el camino, su onClose es un no-op.
  clearRouteHighlight(ctx);
  ctx.routeReturn = null;

  // El cajón de origen ABIERTO (IR A LA RUTA vive en el cajón de ENVOLVENTES)
  // lo cierro AQUÍ: no es un cierre de usuario y no tiene nada que limpiar.
  // Al volver, lo reabre el handler de cierre de la matriz.
  for (const [otherId, other] of ctx.drawers)
    if (otherId !== sectionId && other.isOpen()) other.close();

  // El retorno se guarda FUERA del bucle, en su propia línea. Pegado a la
  // anterior era lo MISMO en ejecución (un `if` sin llaves solo aloja la
  // sentencia que le sigue, no las demás), pero dos sentencias en una línea
  // se leen como si la segunda dependiera de la primera, y aquí la pregunta
  // "¿se guarda el retorno aunque no hubiera cajones abiertos que cerrar?"
  // solo tiene respuesta visible si están en líneas separadas.
  ctx.routeReturn = returnTo;

  if (returnTo) {
    mountRouteBack(ctx, returnTo);
    ctx.routeBack.anchor(slot);
  } else {
    // Salto SIN retorno (rutas del lienzo, EDIT): el gesto VOLVER que pudiera
    // quedar de un salto anterior ya no está pendiente. Sin botón colgado,
    // es un no-op.
    ctx.routeBack.clear();
  }

  ctx.highlightedSlot = { sectionId, slot: Number(slot) || 0 };

  for (const row of drawer.body.querySelectorAll('.drawer-slot'))
    row.dataset.slotHighlight = String(Number(row.dataset.slot) === ctx.highlightedSlot.slot);

  // Resalte por CLASE de vista (no solo por filas de celdas): el cajón de
  // MODELOS no tiene celdas del APVTS — sus cuatro filas son la vista
  // model-slots, en la numeración 0-based del motor (data-slot 0..3). Así el
  // mismo gesto (esquina A-D del pad -> ranura) resalta en ambos mundos.
  for (const row of drawer.body.querySelectorAll('[data-slot-visual]'))
    row.dataset.slotHighlight = String(Number(row.dataset.slotVisual) === ctx.highlightedSlot.slot);

  drawer.open();

  return true;
}

export function clearRouteHighlight(ctx, sectionId) {
  if (ctx.highlightedSlot && sectionId && ctx.highlightedSlot.sectionId !== sectionId) return;

  ctx.highlightedSlot = null;

  for (const drawer of ctx.drawers.values()) {
    for (const row of drawer.body.querySelectorAll('.drawer-slot'))
      row.dataset.slotHighlight = 'false';

    // La mitad de vistas (model-slots) pinta sus propias filas: mismas dos
    // familias que openDrawerRoute resalta.
    for (const row of drawer.body.querySelectorAll('[data-slot-visual]'))
      row.dataset.slotHighlight = 'false';
  }
}

export function mountRouteBack(ctx, sectionId) {
  const origin = ctx.drawers.get(sectionId);

  if (!origin || origin.body.contains(ctx.routeBack.element)) return;

  ctx.routeBack.onBack((slot) => openDrawerRoute(ctx, 'modMatrix', slot, { returnTo: sectionId }));
  origin.body.append(ctx.routeBack.element);
}

export function cancelRouteReturn(ctx) {
  ctx.routeReturn = null;
  ctx.routeBack.clear();
}

export function handleEscapeRouteReturn(ctx, event) {
  if (event.key !== 'Escape') return;

  // Sin retorno: el cajón abierto se cierra y su resalte de gesto muere.
  if (!ctx.routeReturn) {
    if (!ctx.highlightedSlot) return;
    ctx.highlightedSlot = null;
    clearRouteHighlight(ctx);
    return;
  }

  // Con retorno vivo: el destino está abierto. Cerrarlo reabre el origen
  // PERO el retorno sigue activo (el botón VOLVER queda). Si el origen es el
  // único abierto, se cierra y se cancela el retorno.
  let destination = null;
  for (const [id, drawer] of ctx.drawers)
    if (id !== ctx.routeReturn && drawer.isOpen()) { destination = drawer; break; }

  if (destination) {
    event.stopImmediatePropagation();
    destination.close();
    clearRouteHighlight(ctx);
    const origin = ctx.drawers.get(ctx.routeReturn);
    if (origin) origin.open();
    return;
  }

  // Solo el origen está abierto: Escape lo cierra y cancela el retorno.
  const origin = ctx.drawers.get(ctx.routeReturn);
  if (origin && origin.isOpen()) {
    origin.close();
  }
  ctx.routeReturn = null;
  ctx.routeBack.clear();
  clearRouteHighlight(ctx);
}
