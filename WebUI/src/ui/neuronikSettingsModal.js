/**
 * NEURONiK — GlobalSettingsModal wrapper over @abdsynths/shared/components.
 * <SuiteWorkspaceRoot> without silent IndexedDB fallback.
 * Thin adapter: no reimplementation of createGlobalSettingsModal.
 */

import { createGlobalSettingsModal } from '@abdsynths/shared/components';

export function createSettingsModal({
  theme,
  getLocale,
  setLocaleAll,
  callNative,
  onWorkspaceRootChange,
} = {}) {
  const host = () => (typeof window !== 'undefined' ? window.__ABD_BRIDGE__ : null);

  const modal = createGlobalSettingsModal({
    id: 'abd-global-settings-dialog-neuronik',
    initialState: {
      locale: getLocale?.() || 'en',
      colorScheme: theme?.getScheme?.() || 'dark',
      themeFamily: theme?.getFamily?.() || 'audiolab',
      workingDirectory: '',
    },
    isNative: () => Boolean(host()),
    getAudioConfig: () => ({}),
    getMidiDevices: () => ({ inputs: [], outputs: [] }),
    onLocaleChange: (locale) => setLocaleAll?.(locale),
    onSchemeChange: (scheme) => theme?.setScheme?.(scheme),
    onThemeFamilyChange: (family) => theme?.setFamily?.(family),
    onAudioConfigChange: () => {},
    onSelectMidiInput: () => {},
    onRefreshMidi: () => {},
    chooseWorkingDir: async () => {
      const res = await callNative?.('browseWorkspaceFolder');
      if (!res || res === 'cancelado') return '';
      const data = typeof res === 'string' ? JSON.parse(res) : res;
      return data?.path || '';
    },
    onCommit: (state) => {
      onWorkspaceRootChange?.(state.workingDirectory);
    },
  });

  async function open() {
    modal.syncFromHost?.({
      locale: getLocale?.() || 'en',
      colorScheme: theme?.getScheme?.() || 'dark',
      themeFamily: theme?.getFamily?.() || 'audiolab',
    });
    modal.open();
  }

  return { open, destroy: () => modal.destroy() };
}
