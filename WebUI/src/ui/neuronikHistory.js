/**
 * NEURONiK — HistoryManager wrapper over @abdsynths/shared/utils.
 * Undo/Redo + Compare A/B over parameter snapshots.
 * Thin adapter: no reimplementation of createHistoryManager.
 */

import { createHistoryManager } from '@abdsynths/shared/utils';

export function createHistory({ maxSteps = 50, coalesceMs = 350, serialize, deserialize } = {}) {
  const history = createHistoryManager({ maxSteps, coalesceMs, serialize, deserialize });

  return {
    history,
    push: (state, label = 'change', meta = {}) => history.push(state, label, meta),
    undo: () => history.undo(),
    redo: () => history.redo(),
    compare: (currentState) => history.toggleCompare(currentState),
    captureBaseline: (state) => history.captureCompareBaseline(state),
    clear: () => history.clear(),
    getStatus: () => history.getStatus(),
    onChange: (cb) => history.onChange(cb),
  };
}
