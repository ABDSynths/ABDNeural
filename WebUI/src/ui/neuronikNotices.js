/**
 * NEURONiK — NoticeService wrapper over @abdsynths/shared/components.
 * Thin adapter: no reimplementation of createNoticeService.
 */

import { createNoticeService } from '@abdsynths/shared/components';

export function createNotices({ host = null, t = null } = {}) {
  const service = createNoticeService({ host, t, autoHideMs: 4000, maxVisible: 3 });

  return {
    service,
    push: (message, severity = 'info') => service.push({ severity, message }),
    info: (message) => service.push({ severity: 'info', message }),
    success: (message) => service.push({ severity: 'success', message }),
    warn: (message) => service.push({ severity: 'warning', message }),
    error: (message) => service.push({ severity: 'error', message: String(message ?? '') }),
    list: () => service.list(),
    destroy: () => service.destroy(),
  };
}
