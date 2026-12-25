/**
 * NEURONiK — configuracion de la ficha MODELOS (parte de sections.js).
 */

export const SECTION_MODELS = {
  id: 'models',
  title: 'MODELOS A–D',
  subtitle: 'Parciales del motor',
  span: 2,
  columns: 1,
  visual: 'model-xy',
  drawer: {
    badge: '4 RANURAS',
    liveBadge: { mode: 'loaded', onCard: true },
    trigger: 'EDIT',
    visual: 'model-slots',
  },
  ids: ['morphZ', 'morphZ2', 'morphZ3'],
};
