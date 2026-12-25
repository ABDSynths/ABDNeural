/**
 * NEURONiK — teardown del panel: elimina listeners, destruye controles,
 * vacía el DOM. Idempotente.
 */

export function destroy(ctx) {
  document.removeEventListener('keydown', ctx.handleEscapeRouteReturn, true);

  for (const control of ctx.controls) control.destroy();
  ctx.knobsById.clear();
  for (const visual of ctx.visuals) visual.destroy?.();
  for (const drawer of ctx.drawers.values()) drawer.destroy();
  ctx.stopEnvLevels?.();

  ctx.controls.length = 0;
  ctx.visuals.length = 0;
  ctx.gatedControls.length = 0;
  ctx.drawerSpecs.clear();
  ctx.liveBadgeChips.clear();
  ctx.controlsById.clear();
  ctx.drawers.clear();
  ctx.highlightedSlot = null;
  ctx.routeReturn = null;
  ctx.routeBack.clear();
  ctx.globalStripItems = [];
  ctx.element.textContent = '';
}
