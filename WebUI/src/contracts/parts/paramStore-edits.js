/**
 * NEURONiK — gestos y ediciones de usuario (parte de paramStore.js).
 * pushParameter, handleChange, handleGesture, onUserEdit.
 */

import { validateNormalizedState } from '../parameters.js';

export function createEditHandlers({ getState, setState, ids, transportRef }) {
  const userEditListeners = new Set();
  let draggingId = null;

  /**
   * Push one normalised edit to state + bridge. `phase` follows the bridge
   * protocol: 'begin' on drag start, 'change' while dragging, 'end' when a
   * value lands without a drag (click, select, keyboard step).
   */
  function pushParameter(id, normalized, phase = 'change') {
    const current = getState();
    const parameters = { ...current.parameters, [id]: normalized };

    setState({
      parameters,
      changeCount: current.changeCount + 1,
      contractErrors: validateNormalizedState(ids, parameters),
    });

    transportRef.current?.sendParameterChange(id, normalized, phase);

    for (const listener of userEditListeners) listener(id, normalized, phase);
  }

  /** onChange handler for a parameter-bound control (receives normalised). */
  function handleChange(id, normalized) {
    const phase = draggingId === id ? 'change' : 'end';
    pushParameter(id, normalized, phase);
  }

  /** onGesture handler: opens/closes the drag window for the change phase. */
  function handleGesture(id, phase) {
    if (phase === 'begin') {
      draggingId = id;
      transportRef.current?.sendParameterChange(id, getState().parameters[id] ?? 0, 'begin');
    } else {
      draggingId = null;
    }
  }

  /**
   * Subscribe to USER edits: (id, normalized, phase) por cada pushParameter.
   * @returns {() => void} unsubscribe.
   */
  function onUserEdit(listener) {
    userEditListeners.add(listener);
    return () => userEditListeners.delete(listener);
  }

  return {
    userEditListeners,
    pushParameter,
    handleChange,
    handleGesture,
    onUserEdit,
    setDraggingId: (id) => { draggingId = id; },
    getDraggingId: () => draggingId,
  };
}
