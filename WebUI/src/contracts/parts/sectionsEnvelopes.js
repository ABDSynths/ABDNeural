/**
 * NEURONiK — configuracion de la ficha ENVOLVENTES (parte de sections.js).
 */

export const SECTION_ENVELOPES = {
  id: 'envelopes',
  title: 'ENVOLVENTES',
  subtitle: 'ENV 1 y ENV 2 · destinos desde la matriz',
  span: 5,
  columns: 2,
  visual: 'envelope-curves',
  drawer: {
    badge: '2 ADSR',
    liveBadge: { mode: 'active', label: 'ACTIVAS', onCard: true },
    trigger: 'EDIT',
    visual: 'envelope-blocks',
    blocks: [
      ['envAttack', 'envDecay', 'envSustain', 'envRelease'],
      ['filterAttack', 'filterDecay', 'filterSustain', 'filterRelease'],
    ],
  },
  ids: [
    'envAttack',
    'envDecay',
    'envSustain',
    'envRelease',
    'filterAttack',
    'filterDecay',
    'filterSustain',
    'filterRelease',
  ],
};
