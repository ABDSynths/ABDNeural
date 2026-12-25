/**
 * NEURONiK — i18n setup over @abdsynths/shared/i18n.
 * Thin adapter: no reimplementation of createSynthI18n / deepMergeLocales.
 */

import { createSynthI18n, SHARED_EN, SHARED_ES, deepMergeLocales, DEFAULT_STORAGE_KEY } from '@abdsynths/shared/i18n';
import { EN } from './en.js';
import { ES } from './es.js';

const locales = {
  en: deepMergeLocales(SHARED_EN, EN),
  es: deepMergeLocales(SHARED_ES, ES),
};

const i18n = createSynthI18n({
  locales,
  storageKey: DEFAULT_STORAGE_KEY,
  defaultLocale: 'es',
});

export const t = (key, vars) => i18n.t(key, vars);
export const getLocale = () => i18n.getLocale();
export const setLocale = (loc) => {
  const next = loc === 'en' ? 'en' : 'es';
  i18n.setLocale(next);
  if (typeof document !== 'undefined' && document.documentElement) {
    document.documentElement.lang = next;
  }
  return next;
};
export const initI18n = (preferredLocale) => {
  const cur = preferredLocale || getLocale();
  return setLocale(cur === 'en' ? 'en' : 'es');
};
export const onLocaleChange = (cb) => i18n.onLocaleChange(cb);
export { EN, ES };
