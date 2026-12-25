/**
 * NEURONiK — vistas de ficha (parte de sections.js).
 * Dibujos que no son controles: no ocupan celda de control ni cuentan en el encaje.
 */

export const SECTION_VISUALS = {
  'envelope-curves': {
    id: 'envelope-curves',
    parameterIds: [
      'envAttack', 'envDecay', 'envSustain', 'envRelease',
      'filterAttack', 'filterDecay', 'filterSustain', 'filterRelease',
      'mod1Source', 'mod1Destination', 'mod1Amount',
      'mod2Source', 'mod2Destination', 'mod2Amount',
      'mod3Source', 'mod3Destination', 'mod3Amount',
      'mod4Source', 'mod4Destination', 'mod4Amount',
    ],
    minBodyHeight: 164,
  },
  'envelope-blocks': {
    id: 'envelope-blocks',
    parameterIds: ['envAttack', 'envDecay', 'envSustain', 'envRelease', 'filterAttack', 'filterDecay', 'filterSustain', 'filterRelease'],
  },
  'fx-modules': {
    id: 'fx-modules',
    parameterIds: [],
  },
  'model-xy': {
    id: 'model-xy',
    parameterIds: ['morphX', 'morphY'],
    minBodyHeight: 164,
  },
  'model-slots': {
    id: 'model-slots',
    parameterIds: ['morphX', 'morphY'],
  },
  'mod-summary': {
    id: 'mod-summary',
    parameterIds: [
      'mod1Source', 'mod1Destination', 'mod1Amount',
      'mod2Source', 'mod2Destination', 'mod2Amount',
      'mod3Source', 'mod3Destination', 'mod3Amount',
      'mod4Source', 'mod4Destination', 'mod4Amount',
    ],
    minBodyHeight: 164,
  },
};
