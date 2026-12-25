/**
 * NEURONiK — configuracion de la ficha GLOBAL & MASTER (parte de sections.js).
 */

export const SECTION_GLOBAL_FULL = {
  id: 'globalFull',
  title: 'GLOBAL & MASTER',
  subtitle: 'Tempo, MIDI, congelados y aleatorio',
  span: 4,
  columns: 4,
  action: 'randomize',
  drawer: {
    badge: '8 GLOBAL',
    liveBadge: { mode: 'touched', onCard: true },
    trigger: 'EDIT',
  },
  ids: [
    'masterLevel',
    'masterBPM',
    'velocityCurve',
    'midiChannel',
    'midiThru',
    'randomStrength',
    'freezeResonator',
    'freezeFilter',
    'freezeEnvelopes',
  ],
};
