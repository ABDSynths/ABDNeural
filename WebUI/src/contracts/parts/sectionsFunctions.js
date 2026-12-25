/**
 * NEURONiK — funciones de encaje y altura (parte de sections.js).
 * rowsOf, cardHeight, canvasHeight.
 */

import { SECTIONS } from './sectionsList.js';
import { SECTION_VISUALS } from './sectionsVisuals.js';
import { GEOMETRY } from './sectionsGeometry.js';
import { BANDS } from './sectionsDerived.js';

/**
 * Filas de celdas que una ficha ocupa en el LIENZO.
 */
export function rowsOf(section) {
  if (section.drawer) {
    return section.drawer.frontal
      ? Math.ceil(section.drawer.frontal.length / section.columns)
      : 0;
  }
  return Math.ceil(section.ids.length / section.columns);
}

/**
 * Alto de una ficha: relleno + cabecera + hueco + filas de celdas + borde.
 */
export function cardHeight(section) {
  const rows = rowsOf(section);
  const rowsStack = rows * GEOMETRY.cell + Math.max(rows - 1, 0) * GEOMETRY.cardRowGap;

  const visualBody = SECTION_VISUALS[section.visual]?.minBodyHeight ?? 0;

  return GEOMETRY.cardPadding
    + GEOMETRY.cardHeader
    + GEOMETRY.cardRowGap
    + Math.max(rowsStack, visualBody)
    + GEOMETRY.cardBorder;
}

/**
 * Alto total del lienzo si se apilan las bandas con su separacion.
 */
export function canvasHeight() {
  return GEOMETRY.panelPadding
    + GEOMETRY.top
    + GEOMETRY.lcd
    + BANDS.reduce(
      (total, band) => total + Math.max(...band.map(cardHeight)),
      0,
    )
    + GEOMETRY.keys
    + GEOMETRY.footer
    + (BANDS.length + 2) * GEOMETRY.bandGap;
}
