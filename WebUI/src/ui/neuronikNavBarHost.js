/**
 * NEURONiK — host de SynthNavBar + AboutDialog único (capa opt-in).
 * Conecta acciones del menú con los adaptadores de Fase 2 sin tocar panel.js.
 * Thin adapter: no reimplementa createSynthNavBar ni createAboutDialog.
 */

import { createSynthNavBar, AboutDialog } from '@abdsynths/shared/components';
import { createThemeController } from './neuronikTheme.js';
import { createHistory } from './neuronikHistory.js';
import { createSettingsModal } from './neuronikSettingsModal.js';
import { openNeuronikUnifiedBankModal } from './neuronikUnifiedBankModal.js';
import { buildNeuronikNavMenus } from './neuronikNavBarMenus.js';
import { initI18n, getLocale, setLocale } from '../i18n/index.js';

export function createNeuronikNavBarHost({ container, locale = 'es', callbacks = {} } = {}) {
  const theme = createThemeController();
  const history = createHistory();
  const settings = createSettingsModal({
    theme,
    getLocale,
    setLocaleAll: setLocale,
    callNative: typeof window !== 'undefined' ? window.__ABD_BRIDGE__ : null,
    onWorkspaceRootChange: () => {},
  });

  initI18n(locale);

  const aboutDialog = new AboutDialog({
    appName: 'NEURONiK',
    subtitle: 'Neural Resonator Synth',
    category: 'ABDNeural',
    description: 'Sintetizador de resonadores neuronales con morfología A/B/C/D.',
    descriptionEs: 'Sintetizador de resonadores neuronales con morfología A/B/C/D.',
    version: '1.0.0',
    locale,
    mode: theme.getScheme(),
    themeManager: theme.manager,
  });

  const actions = {
    openUnifiedBankManager: () => { openNeuronikUnifiedBankModal({ locale: getLocale() }); },
    openSettings: () => { settings.open(); },
    undo: () => { history.undo(); },
    redo: () => { history.redo(); },
    compareAB: () => { history.compare(null); },
    randomize: () => callbacks.onRandomize?.(),
    panic: () => callbacks.onPanic?.(),
    setThemeFamily: (family) => { theme.setFamily(family); },
    setScheme: (scheme) => { theme.setScheme(scheme); },
    setLocale: (loc) => { setLocale(loc); },
    toggleKeyboard: () => callbacks.onToggleKeyboard?.(),
    about: () => { aboutDialog.open(); },
    importSmart: () => callbacks.onImportSmart?.(),
    importSysex: () => callbacks.onImportSysex?.(),
    importBank: () => callbacks.onImportBank?.(),
    export: () => callbacks.onExport?.(),
    loadPreset: () => (callbacks.onLoadPreset ? callbacks.onLoadPreset() : openNeuronikUnifiedBankModal({ locale: getLocale() })),
    savePreset: () => callbacks.onSavePreset?.(),
  };

  // Inyectar los 11 items de tema en View > Theme Family con IDs únicos
  const menus = buildNeuronikNavMenus({ locale });
  const themeItem = menus.find((m) => m.id === 300) || menus.find((m) => m.name === 'View')?.items.find((i) => i.id === 300);
  if (themeItem && theme.families) {
    themeItem.submenu = theme.families.map((f, idx) => ({
      id: 301 + idx,
      label: f.label,
      action: 'setThemeFamily',
      value: f.family,
    }));
  }

  const navBar = createSynthNavBar({
    container,
    brand: { title: 'NEURONiK', subtitle: 'ABDNeural' },
    menus,
    locale,
    actions,
    aboutDialog,
  });

  return {
    navBar,
    theme,
    history,
    settings,
    actions,
    aboutDialog,
    destroy: () => {
      aboutDialog.destroy?.();
      navBar.destroy();
      theme.destroy();
      history.clear();
      settings.destroy();
    },
  };
}
