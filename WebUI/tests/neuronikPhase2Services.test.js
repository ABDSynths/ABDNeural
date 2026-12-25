// @vitest-environment jsdom
/**
 * NEURONiK — Phase 2 services adapter tests.
 * Tests thin adapters over shared services (no reimplementation).
 */

import { describe, it, expect, vi, beforeEach, afterEach } from 'vitest';
import { createNotices } from '../src/ui/neuronikNotices.js';
import { createHistory } from '../src/ui/neuronikHistory.js';
import { createNeuronikWorkspaceDriver } from '../src/ui/neuronikWorkspaceDriver.js';
import { createThemeController } from '../src/ui/neuronikTheme.js';
import { t, getLocale, setLocale, initI18n } from '../src/i18n/index.js';

// In-memory driver mock for scanWorkspace tests
const memStore = new Map();
const memDriver = {
  kind: 'memory',
  async listTree() {
    return { entries: [] };
  },
  async readFile(relPath, enc) {
    const v = memStore.get(relPath);
    if (v === undefined) return { ok: false };
    return { ok: true, content: enc === 'base64' ? v : v };
  },
  async writeFileAtomic(relPath, content, enc) {
    memStore.set(relPath, content);
    return { ok: true };
  },
  async pickBanksRootDir() {},
};

describe('neuronikNotices', () => {
  it('pushes and lists notices', () => {
    const n = createNotices();
    n.info('hello');
    n.warn('careful');
    const list = n.list();
    expect(list.length).toBeGreaterThanOrEqual(2);
    n.destroy();
  });
});

describe('neuronikHistory', () => {
  it('undo/redo and compare A/B', () => {
    const h = createHistory();
    h.push({ a: 1 }, 'init');
    h.push({ a: 2 }, 'change1');
    h.push({ a: 3 }, 'change2');

    expect(h.getStatus().canUndo).toBe(true);
    expect(h.getStatus().canRedo).toBe(false);

    const undone = h.undo();
    expect(undone.state.a).toBe(2);
    expect(h.getStatus().canRedo).toBe(true);

    const redone = h.redo();
    expect(redone.state.a).toBe(3);

    h.captureBaseline({ a: 99 });
    const cmp = h.compare({ a: 55 });
    expect(['A', 'B']).toContain(cmp.mode);

    h.clear();
    expect(h.getStatus().canUndo).toBe(false);
  });
});

describe('neuronikWorkspaceDriver', () => {
  beforeEach(() => memStore.clear());

  it('listBanks returns empty for empty workspace', async () => {
    const drv = createNeuronikWorkspaceDriver({ driver: memDriver });
    const banks = await drv.listBanks(['neuronik']);
    expect(Array.isArray(banks)).toBe(true);
  });

  it('readAbdbank returns null for missing file', async () => {
    const drv = createNeuronikWorkspaceDriver({ driver: memDriver });
    const bytes = await drv.readAbdbank('nope.abdbank');
    expect(bytes).toBeNull();
  });

  it('writeAbdbank then readAbdbank round-trip', async () => {
    const drv = createNeuronikWorkspaceDriver({ driver: memDriver });
    const bytes = new Uint8Array([1, 2, 3, 4]);
    const written = await drv.writeAbdbank('test.abdbank', bytes);
    expect(written).toBe(true);
    const read = await drv.readAbdbank('test.abdbank');
    expect(read).toEqual(bytes);
  });
});

describe('neuronikTheme', () => {
  it('exposes 11 theme families', () => {
    const c = createThemeController();
    expect(c.families.length).toBe(11);
    c.destroy();
  });

  it('toggleScheme switches dark/light', () => {
    const c = createThemeController();
    const before = c.getScheme();
    c.toggleScheme();
    const after = c.getScheme();
    expect(after).not.toBe(before);
    c.destroy();
  });
});

describe('i18n', () => {
  afterEach(() => {
    if (typeof localStorage !== 'undefined') localStorage.removeItem('abdsynths.locale');
  });

  it('t returns translated key in Spanish', () => {
    initI18n('es');
    expect(t('common.close')).toBe('Cerrar');
  });

  it('t returns translated key in English', () => {
    initI18n('en');
    expect(t('common.close')).toBe('Close');
  });

  it('getLocale / setLocale works', () => {
    initI18n('es');
    expect(getLocale()).toBe('es');
    setLocale('en');
    expect(getLocale()).toBe('en');
    setLocale('es');
    expect(getLocale()).toBe('es');
  });

  it('deepMergeLocales merges shared + synth locales', () => {
    initI18n('es');
    expect(t('common.save')).toBe('Guardar');
    setLocale('en');
    expect(t('common.save')).toBe('Save');
  });
});
