/**
 * NEURONiK — cajones laterales y sus filas de ranuras.
 * Un cajón por ficha que declara `drawer`. Se crea una vez y se reutiliza.
 */

export function drawerFor(section, ctx, createDrawer) {
  const existing = ctx.drawers.get(section.id);
  if (existing) return existing;

  // La spec viaja con los ids de SU ficha: el distintivo vivo 'touched' los
  // deriva (celdas del cajón, sin el control base) sin duplicarlos en el
  // contrato.
  ctx.drawerSpecs.set(section.id, { ...section.drawer, ids: section.ids });

  const drawer = createDrawer({
    id: `drawer-${section.id}`,
    title: section.title,
    badge: section.drawer.badge,
    // El resalte de ruta (ENVOLVENTES -> matriz) es un GESTO, no estado: con
    // el cajón cerrado muere, para que al reabrir por su EDIT no herede un
    // borde viejo. onClose del mueble compartido dispara UNA vez por cierre real.
    onClose: () => ctx.onDrawerClosed?.(section.id),
  });

  ctx.drawers.set(section.id, drawer);

  return drawer;
}

/**
 * Columna del cajón sin rutas (patrón GLOBAL & MASTER): una fila por control,
 * con su distintivo numérico. Devuelve el mismo mapa id -> fila que
 * buildSlotRows, para que el bucle de controles no sepa en qué variante está.
 */
export function buildSlotColumn(ids, host) {
  const slots = new Map();

  for (const [index, id] of ids.entries()) {
    const row = document.createElement('div');
    row.className = 'drawer-slot drawer-slot--column';
    row.dataset.slot = String(index + 1);

    const badge = document.createElement('span');
    badge.className = 'drawer-slot__badge';
    badge.textContent = `n${index + 1}`;

    row.append(badge);
    host.append(row);

    slots.set(id, row);
  }

  return slots;
}

/**
 * Una fila por ruta del cajón de la MATRIZ, con su distintivo.
 * Devuelve el mapa id -> fila, que es lo que permite que las celdas caigan
 * en su ruta sin que el bucle de controles sepa nada de la matriz.
 */
export function buildSlotRows(section, host) {
  const rows = new Map();

  for (const [index, ids] of section.drawer.groups.entries()) {
    const row = document.createElement('div');
    row.className = 'drawer-slot';
    row.dataset.slot = String(index + 1);

    const badge = document.createElement('span');
    badge.className = 'drawer-slot__badge';
    badge.textContent = `RUTA ${index + 1}`;

    // Nivel de envolvente en vivo: SI la fila acabó con fuente ENV 1/ENV 2,
    // aquí pende su barra (se activa en paint). Montarla siempre evita pedirle
    // a paint decidir DOM por frame: paint solo reevalua data-live.
    const envLevel = document.createElement('span');
    envLevel.className = 'drawer-slot__env-level';
    envLevel.dataset.live = 'false';
    row.append(envLevel);

    row.append(badge);
    host.append(row);

    for (const id of ids) rows.set(id, row);
  }

  return rows;
}
