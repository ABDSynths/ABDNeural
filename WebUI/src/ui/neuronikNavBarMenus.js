/**
 * NEURONiK — menús de 2 niveles para SynthNavBar (File, Edit, View, Help).
 * Thin adapter: declara la estructura; SynthNavBar la renderiza usando
 * options.actions[id] para cada acción.
 */

export function buildNeuronikNavMenus({ locale = 'es' } = {}) {
  const Es = (en, es) => locale === 'es' ? es : en;

  return [
    {
      name: 'File',
      nameEs: 'Archivo',
      items: [
        { id: 100, label: Es('Import Smart...', 'Importar inteligente...'), action: 'importSmart', shortcut: 'Ctrl+I' },
        { id: 101, label: Es('Import SysEx...', 'Importar SysEx...'), action: 'importSysex' },
        { id: 102, label: Es('Import Bank...', 'Importar banco...'), action: 'importBank' },
        { separator: true },
        { id: 103, label: Es('Export...', 'Exportar...'), action: 'export', shortcut: 'Ctrl+E' },
        { separator: true },
        { id: 104, label: Es('Unified Bank Manager...', 'Gestor de bancos unificado...'), action: 'openUnifiedBankManager', shortcut: 'Ctrl+B' },
        { separator: true },
        { id: 105, label: Es('Load Preset', 'Cargar preset'), action: 'loadPreset', shortcut: 'Ctrl+O' },
        { id: 106, label: Es('Save Preset', 'Guardar preset'), action: 'savePreset', shortcut: 'Ctrl+S' },
      ],
    },
    {
      name: 'Edit',
      nameEs: 'Edición',
      items: [
        { id: 200, label: Es('Undo', 'Deshacer'), action: 'undo', shortcut: 'Ctrl+Z' },
        { id: 201, label: Es('Redo', 'Rehacer'), action: 'redo', shortcut: 'Ctrl+Y' },
        { separator: true },
        { id: 202, label: Es('Compare A/B', 'Comparar A/B'), action: 'compareAB' },
        { separator: true },
        { id: 203, label: Es('Randomize', 'Aleatorizar'), action: 'randomize' },
        { separator: true },
        { id: 204, label: Es('Global Settings...', 'Ajustes globales...'), action: 'openSettings' },
        { separator: true },
        { id: 205, label: Es('Panic (All Notes Off)', 'Pánico (todas las notas)'), action: 'panic' },
      ],
    },
    {
      name: 'View',
      nameEs: 'Ver',
      items: [
        {
          id: 300,
          label: Es('Theme Family', 'Familia de tema'),
          submenu: [],
        },
        {
          id: 310,
          label: Es('Color Mode', 'Modo de color'),
          submenu: [
            { id: 311, label: Es('Dark', 'Oscuro'), action: 'setScheme', value: 'dark' },
            { id: 312, label: Es('Light', 'Claro'), action: 'setScheme', value: 'light' },
          ],
        },
        { separator: true },
        { id: 320, label: Es('Language', 'Idioma'), submenu: [
          { id: 321, label: Es('Español', 'Español'), action: 'setLocale', value: 'es' },
          { id: 322, label: Es('English', 'English'), action: 'setLocale', value: 'en' },
        ] },
        { separator: true },
        { id: 330, label: Es('Toggle Keyboard', 'Alternar teclado'), action: 'toggleKeyboard' },
      ],
    },
    {
      name: 'Help',
      nameEs: 'Ayuda',
      items: [
        { id: 400, label: Es('About', 'Acerca de'), action: 'about' },
      ],
    },
  ];
}
