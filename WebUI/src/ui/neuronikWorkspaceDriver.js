/**
 * NEURONiK — Workspace driver over createWorkspaceStorageDriver + scanWorkspace.
 * decodeFile SÍNCRONO. scopeModels: ['neuronik'].
 * Thin adapter: no reimplementation of storage driver or scanner.
 */

import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { scanWorkspace, bytesToBase64, base64ToBytes } from '@abdsynths/bank-manager-workspace';

const NEURONIK_MODEL_LIST = ['neuronik'];
const NEURONIK_MODEL_NAMES = ['NEURONiK (ABDNeural)'];

export function createNeuronikWorkspaceDriver(options = {}) {
  const driver = options.driver || createWorkspaceStorageDriver({});

  const neuronikRegistry = {
    decodeFile(_bytes, hints) {
      return {
        modelId: hints?.folderModelId || 'neuronik',
        confidence: hints?.folderModelId ? 'high' : 'none',
        bankName: String(hints?.relPath || '').split('/').pop() || '',
        formatId: 'neuronik',
      };
    },
  };

  const modelCatalog = NEURONIK_MODEL_LIST.map((modelId, i) => ({
    modelId,
    modelName: NEURONIK_MODEL_NAMES[i],
    brand: 'ABD Synths',
  }));

  async function listBanks(scopeModels = NEURONIK_MODEL_LIST) {
    const result = await scanWorkspace({
      driver,
      registry: neuronikRegistry,
      scopeModels,
      modelCatalog,
    });
    return result.banks.map((b) => ({
      relPath: b.relPath,
      name: b.name,
      modelId: b.modelId || '',
      brand: b.brand || '',
      modelName: b.modelName || '',
      kind: b.kind || 'Banks',
      origin: b.origin || 'user',
      coverHash: b.coverHash,
      coverDataUrl: b.coverDataUrl ?? null,
      revision: b.revision || 1,
      contentHash: b.contentHash,
      outOfPlace: b.outOfPlace,
    }));
  }

  async function readAbdbank(relPath) {
    const res = await driver.readFile?.(relPath, 'base64').catch(() => null);
    if (!res?.ok || !res.content) return null;
    return base64ToBytes(res.content);
  }

  async function writeAbdbank(relPath, bytes) {
    const res = await driver.writeFileAtomic?.(relPath, bytesToBase64(bytes), 'base64').catch(() => null);
    return Boolean(res?.ok);
  }

  async function pickBanksRootDir() {
    await driver.pickBanksRootDir?.().catch(() => null);
  }

  return {
    kind: driver.kind || 'unknown',
    listBanks,
    readAbdbank,
    writeAbdbank,
    pickBanksRootDir,
    modelIds: NEURONIK_MODEL_LIST,
  };
}
