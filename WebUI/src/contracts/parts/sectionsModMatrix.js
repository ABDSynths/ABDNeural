/**
 * NEURONiK — configuracion de la ficha MATRIZ DE MODULACIÓN (parte de sections.js).
 */

export const SECTION_MOD_MATRIX = {
  id: 'modMatrix',
  title: 'MATRIZ DE MODULACIÓN',
  subtitle: '4 rutas: fuente → destino → cantidad',
  span: 8,
  columns: 8,
  drawer: {
    badge: '4 RUTAS',
    liveBadge: {
      ids: ['mod1Source', 'mod2Source', 'mod3Source', 'mod4Source'],
      label: 'RUTAS',
    },
    trigger: 'EDIT',
    groups: [
      ['mod1Source', 'mod1Destination', 'mod1Amount'],
      ['mod2Source', 'mod2Destination', 'mod2Amount'],
      ['mod3Source', 'mod3Destination', 'mod3Amount'],
      ['mod4Source', 'mod4Destination', 'mod4Amount'],
    ],
  },
  visual: 'mod-summary',
  localRoute: { label: 'RUTA DEL PAD' },
  ids: [
    'mod1Source',
    'mod1Destination',
    'mod1Amount',
    'mod2Source',
    'mod2Destination',
    'mod2Amount',
    'mod3Source',
    'mod3Destination',
    'mod3Amount',
    'mod4Source',
    'mod4Destination',
    'mod4Amount',
  ],
};
