/**
 * NEURONiK — constantes y estado del pad XY (parte de xyPad.js).
 */

export const MORPH_IDS = { x: 'morphX', y: 'morphY', z: 'morphZ' };
export const LAYER_IDS = ['morphZ2', 'morphZ3'];
export const Z_STEP = 0.01;
export const Z_PAGE = 0.1;
export const CORNER_KEYBOARD_HINT = 'Enter/Space';
export const CORNER_SLOTS = { tl: 0, tr: 1, bl: 2, br: 3 };
export const DIVERGENCE_EPSILON = 0.02;
export const FINE_SCALE = 0.1;

export function createXyPadState({ onEdit = null, onTelemetry = null, onCornerClick = null } = {}) {
  return {
    onEdit, onTelemetry, onCornerClick,
    element: null,
    pad: null,
    dragging: false,
    last: null,
    readoutRow: null,
    readoutMirror: null,
    zEffective: null,
    nativeMorph: null,
    stopTelemetry: null,
    fineActive: false,
    fineAnchor: null,
    openRoute: null,
    cornerKey: null,
    zValue: 0,
    zMod: 0,
    zDragging: false,
    ring: null,
    svg: null,
    zFill: null,
    zModFill: null,
    lastZ: 0,
  };
}
