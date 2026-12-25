/**
 * NEURONiK — derivados de SECTIONS (parte de sections.js).
 * SECTION_PARAMETER_IDS y BANDS.
 */

import { SECTIONS } from './sectionsList.js';
import { CANVAS } from './sectionsCanvas.js';

/** Todos los ids del lienzo, en orden de lectura y sin duplicados. */
export const SECTION_PARAMETER_IDS = SECTIONS.flatMap((section) => section.ids);

/**
 * Las bandas: fichas consecutivas cuyos carriles suman el ancho del lienzo.
 * Se DERIVAN de los spans para que una ficha nueva no pueda dejar un hueco.
 */
export const BANDS = (() => {
  const bands = [];
  let current = [];

  for (const section of SECTIONS) {
    current.push(section);

    const used = current.reduce((total, candidate) => total + candidate.span, 0);

    if (used === CANVAS.lanes) {
      bands.push(current);
      current = [];
    } else if (used > CANVAS.lanes) {
      throw new Error(
        `sections: la banda desborda el lienzo (${used} > ${CANVAS.lanes}) al añadir "${section.id}"`,
      );
    }
  }

  if (current.length > 0) {
    const used = current.reduce((total, candidate) => total + candidate.span, 0);
    throw new Error(`sections: la última banda queda a medias (${used} de ${CANVAS.lanes})`);
  }

  return bands;
})();
