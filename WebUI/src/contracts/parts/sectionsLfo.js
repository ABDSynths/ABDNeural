/**
 * NEURONiK — configuracion de la ficha LFO (parte de sections.js).
 */

export const SECTION_LFO = {
  id: 'lfo',
  title: 'LFO 1 & 2',
  subtitle: 'Forma, tempo y profundidad',
  span: 2,
  columns: 2,
  drawer: {
    badge: '4 LFO',
    liveBadge: { mode: 'active', label: 'LFO', onCard: true },
    trigger: 'EDIT',
    frontal: ['lfo1RateHz', 'lfo1Depth', 'lfo2RateHz', 'lfo2Depth'],
  },
  ids: [
    'lfo1RateHz',
    'lfo1Depth',
    'lfo2RateHz',
    'lfo2Depth',
    'lfo1Waveform',
    'lfo1SyncMode',
    'lfo1RhythmicDivision',
    'lfo2Waveform',
    'lfo2SyncMode',
    'lfo2RhythmicDivision',
  ],
};
