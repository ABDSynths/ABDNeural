/**
 * NEURONiK — configuracion de la ficha EFECTOS (parte de sections.js).
 */

export const SECTION_FX = {
  id: 'fx',
  title: 'EFECTOS',
  subtitle: 'Saturación · delay · chorus · reverb',
  span: 5,
  columns: 7,
  drawer: {
    badge: '4 HUECOS',
    liveBadge: { mode: 'active', label: 'FX', onCard: true },
    trigger: 'EDIT',
    visual: 'fx-modules',
    blocks: [
      ['fx1Type', 'fx1Gain', 'fx1Mix', 'fx1Param1', 'fx1Param2', 'fx1Param3', 'fx1Param4'],
    ],
    frontal: [
      'fxDelayTime',
      'fxDelayFeedback',
      'fxDelaySync',
      'fxDelayDivision',
      'fxChorusRate',
      'fxChorusDepth',
      'fxChorusMix',
      'fxReverbSize',
      'fxReverbDamping',
      'fxReverbWidth',
      'fxReverbMix',
    ],
  },
  ids: [
    'fx1Type',
    'fx1Gain',
    'fx1Mix',
    'fx1Param1',
    'fx1Param2',
    'fx1Param3',
    'fx1Param4',
    'fxDelayTime',
    'fxDelayFeedback',
    'fxDelaySync',
    'fxDelayDivision',
    'fxChorusRate',
    'fxChorusDepth',
    'fxChorusMix',
    'fxReverbSize',
    'fxReverbDamping',
    'fxReverbWidth',
    'fxReverbMix',
  ],
};
