/**
 * NEURONiK — Theme controller over @abdsynths/shared createThemeManager + THEME_FAMILIES.
 * Thin adapter: no reimplementation of theme engine.
 */

import { createThemeManager, THEME_FAMILIES, getThemeFamily } from '@abdsynths/shared/components';

export function createThemeController(options = {}) {
  const manager = createThemeManager({
    defaultFamily: options.defaultFamily || 'audiolab',
    familyStorageKey: 'abdsynths.themeFamily',
    schemeStorageKey: 'abdsynths.colorMode',
  });

  let family = manager.getFamily();
  let scheme = manager.getRenderedScheme();

  const apply = (nextFamily = family, nextScheme = scheme) => {
    if (nextFamily) manager.setFamily(nextFamily);
    if (nextScheme === 'light' || nextScheme === 'dark') {
      manager.setScheme(nextScheme);
      scheme = nextScheme;
    }
    family = manager.getFamily();
    const themeId = manager.apply(scheme);
    options.onChange?.({ family, scheme, themeId });
    return themeId;
  };

  return {
    manager,
    families: THEME_FAMILIES,
    apply,
    getFamily: () => family,
    getScheme: () => scheme,
    getFamilyMeta: () => getThemeFamily(family) || THEME_FAMILIES[0],
    setFamily: (next) => apply(next, scheme),
    setScheme: (next) => apply(family, next),
    toggleScheme: () => apply(family, scheme === 'dark' ? 'light' : 'dark'),
    destroy: () => manager.destroy(),
  };
}

export { THEME_FAMILIES };
