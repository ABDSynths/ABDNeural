/**
 * NEURONiK — UnifiedBankModal + openWorkspaceBackupModal acotado.
 * Pasa models (modelCatalog), no modelCatalog. Carga asíncrona inicial.
 * onClose sin recursión.
 * Thin adapter: no reimplementation of UnifiedBankModal / openWorkspaceBackupModal.
 */

import { openWorkspaceBackupModal, UnifiedBankModal } from '@abdsynths/shared/components/BankManager/index.js';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { createWorkspaceBackup, inspectBackupRestorePlan, applyWorkspaceBackup } from '@abdsynths/bank-manager-workspace';
import { createNeuronikWorkspaceDriver } from './neuronikWorkspaceDriver.js';

const NEURONIK_MODEL_LIST = ['neuronik'];
const NEURONIK_MODEL_NAMES = ['NEURONiK (ABDNeural)'];

export function openNeuronikUnifiedBankModal({ modelId = 'neuronik', locale = 'es', onClose } = {}) {
  const storageDriver = createWorkspaceStorageDriver({});
  const wsDriver = createNeuronikWorkspaceDriver({ driver: storageDriver });
  const modelCatalog = NEURONIK_MODEL_LIST.map((mid, i) => ({
    modelId: mid,
    modelName: NEURONIK_MODEL_NAMES[i],
    brand: 'ABD Synths',
  }));

  const modal = new UnifiedBankModal({
    modelId,
    locale,
    badge: 'NEURONiK',
    title: 'NEURONiK — BANK MANAGER',
    size: 'xl',
    mode: 'modal',
    closedby: 'any',
    closeLabel: locale === 'es' ? 'Cerrar' : 'Close',
    scopeModels: NEURONIK_MODEL_LIST,
    models: modelCatalog,
    banks: [],
    onLoadSlot: () => false,
    onLoadBank: () => false,
    onOpenBackup: () => openWorkspaceBackupModal({
      banks: [],
      scopeModels: NEURONIK_MODEL_LIST,
      models: modelCatalog,
      locale,
      onCreateBackup: ({ selectedModels }) => createWorkspaceBackup({ driver: storageDriver, scopeModels: NEURONIK_MODEL_LIST, selectedModels }),
      onInspectBackupPlan: (backupBytes) => inspectBackupRestorePlan({ driver: storageDriver, backupBytes, scopeModels: NEURONIK_MODEL_LIST }),
      onApplyBackup: ({ backupBytes, selectedRelPaths, conflictStrategy }) => applyWorkspaceBackup({ driver: storageDriver, backupBytes, selectedRelPaths, conflictStrategy, scopeModels: NEURONIK_MODEL_LIST }),
      onRestored: async () => {
        const b = await wsDriver.listBanks(NEURONIK_MODEL_LIST);
        modal.setWorkspaceData({ banks: b });
      },
    }),
    onClose: () => { onClose?.(); },
  });

  wsDriver.listBanks(NEURONIK_MODEL_LIST)
    .then((b) => modal.setWorkspaceData({ banks: b }))
    .catch(() => modal.setWorkspaceData({ banks: [] }));

  modal.open();

  return {
    modal,
    close: () => modal.close(),
  };
}
