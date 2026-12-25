/**
 * NEURONiK — reparto del lienzo (fachada).
 * Re-exporta todo desde contracts/parts/sections-*.js.
 * Mantiene la API pública exacta.
 */

export { CANVAS } from './parts/sectionsCanvas.js';
export { GEOMETRY } from './parts/sectionsGeometry.js';
export { SECTION_VISUALS } from './parts/sectionsVisuals.js';
export { SECTION_ACTIONS } from './parts/sectionsActions.js';
export { SECTIONS } from './parts/sectionsList.js';
export { SECTION_PARAMETER_IDS, BANDS } from './parts/sectionsDerived.js';
export { rowsOf, cardHeight, canvasHeight } from './parts/sectionsFunctions.js';
