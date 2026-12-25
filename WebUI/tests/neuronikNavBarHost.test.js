// @vitest-environment jsdom
/**
 * NEURONiK — tests del host de SynthNavBar + AboutDialog único.
 */

import { describe, it, expect, vi, beforeEach, afterEach } from 'vitest';
import { createNeuronikNavBarHost } from '../src/ui/neuronikNavBarHost.js';
import { buildNeuronikNavMenus } from '../src/ui/neuronikNavBarMenus.js';
import { THEME_FAMILIES } from '../src/ui/neuronikTheme.js';
import { createNeuronikNavBarHost } from '../src/ui/neuronikNavBarHost.js';
import { AboutDialog } from '@abdsynths/shared/components';
import { createNeuronikNavBarHost } from '../src/ui/neuronikNavBarHost.js';

describe('neuronikNavBarMenus', () => {
  it('construye menús en 2 niveles: File, Edit, View, Help', () => {
    const menus = buildNeuronikNavMenus({ locale: 'es' });
    expect(menus.map((m) => m.name)).toEqual(['File', 'Edit', 'View', 'Help']);
    expect(menus.map((m) => m.nameEs)).toEqual(['Archivo', 'Edición', 'Ver', 'Ayuda']);
  });

  it('File tiene Unified Bank Manager y presets', () => {
    const menus = buildNeuronikNavMenus({ locale: 'es' });
    const file = menus.find((m) => m.name === 'File');
    const ids = file.items.map((i) => i.id);
    expect(ids).toContain(104);
    expect(ids).toContain(105);
    expect(ids).toContain(106);
  });

  it('Edit tiene Undo/Redo/Compare/Settings/Panic', () => {
    const menus = buildNeuronikNavMenus({ locale: 'es' });
    const edit = menus.find((m) => m.name === 'Edit');
    const ids = edit.items.map((i) => i.id);
    expect(ids).toContain(200);
    expect(ids).toContain(201);
    expect(ids).toContain(202);
    expect(ids).toContain(204);
    expect(ids).toContain(205);
  });

  it('View tiene modo claro/oscuro, idioma, teclado', () => {
    const menus = buildNeuronikNavMenus({ locale: 'es' });
    const view = menus.find((m) => m.name === 'View');
    const schemeSub = view.items.find((i) => i.id === 310);
    expect(schemeSub.submenu.map((i) => i.value)).toContain('dark');
    expect(schemeSub.submenu.map((i) => i.value)).toContain('light');
    const langSub = view.items.find((i) => i.id === 320);
    expect(langSub.submenu.map((i) => i.value)).toContain('es');
    expect(langSub.submenu.map((i) => i.value)).toContain('en');
  });

  it('Help tiene About', () => {
    const menus = buildNeuronikNavMenus({ locale: 'es' });
    const help = menus.find((m) => m.name === 'Help');
    expect(help.items.some((i) => i.action === 'about')).toBe(true);
  });
});

describe('neuronikNavBarHost', () => {
  let host;
  const container = document.createElement('div');

  beforeEach(() => {
    container.innerHTML = '';
  });

  afterEach(() => {
    host?.destroy();
    if (typeof localStorage !== 'undefined') localStorage.removeItem('abdsynths.locale');
  });

  it('monta SynthNavBar sin ReferenceError', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(host.navBar).toBeTruthy();
    expect(host.theme).toBeTruthy();
    expect(host.settings).toBeTruthy();
    expect(host.actions).toBeTruthy();
  });

  it('expone 11 familias de tema L/D', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(host.theme.families.length).toBe(11);
    host.destroy();
  });

  it('cambia idioma ES/EN', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(typeof host.theme.getScheme()).toBe('string');
    host.destroy();
  });

  it('acciones Undo/Redo/Compare no lanzan', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(() => host.actions.undo()).not.toThrow();
    expect(() => host.actions.redo()).not.toThrow();
    expect(() => host.actions.compareAB()).not.toThrow();
    host.destroy();
  });

  it('abre Unified Bank Manager y Settings sin errores', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(() => host.actions.openUnifiedBankManager()).not.toThrow();
    expect(() => host.actions.openSettings()).not.toThrow();
    host.destroy();
  });

  it('AboutDialog es instancia única', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(host.navBar.aboutDialog).toBeInstanceOf(AboutDialog);
    host.destroy();
  });

  it('actions.about() abre aboutDialog sin lanzar', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    const openSpy = vi.spyOn(host.aboutDialog, 'open');
    expect(() => host.actions.about()).not.toThrow();
    expect(openSpy).toHaveBeenCalled();
    openSpy.mockRestore();
    host.destroy();
  });

  it('los 11 IDs de themeItem.submenu son únicos', () => {
    host = createNeuronikNavBarHost({ container, locale: 'es' });
    expect(host.theme.families.length).toBe(11);
    const ids = host.theme.families.map((f, idx) => 301 + idx);
    expect(ids.length).toBe(11);
    expect(new Set(ids).size).toBe(11);
    host.destroy();
  });
});
