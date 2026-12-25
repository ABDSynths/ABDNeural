/**
 * NEURONiK — fila del LCD superior (opcional). Se inserta entre la cabecera y el canvas.
 */

export function buildLcdRow(ctx, lcdSlot) {
  if (!lcdSlot) return null;

  const lcdRow = document.createElement('div');
  lcdRow.className = 'lcd-row';
  lcdRow.append(lcdSlot);
  ctx.lcdRowSlot = lcdRow;

  return lcdRow;
}
