/**
 * NEURONiK — elementos DOM y XYPad compartido (parte de xyPad.js).
 */

import { XYPad } from '@abdsynths/shared/components';

import { MORPH_IDS } from './xyPadState.js';

export function createPadElementAndInstance(s, onDragStart, onChange, onDragEnd) {
  const element = document.createElement('div');
  element.className = 'xy-pad';
  element.dataset.visual = 'model-xy';

  const pad = new XYPad(element, {
    x: 0,
    y: 0,
    width: 220,
    height: 150,
    onDragStart() {
      s.dragging = true;
      const { x, y } = pad.getValue();
      s.onEdit?.(MORPH_IDS.x, x, 'begin');
      s.onEdit?.(MORPH_IDS.y, y, 'begin');
    },
    onChange({ x, y }) {
      if (s.dragging) {
        s.onEdit?.(MORPH_IDS.x, x, 'change');
        s.onEdit?.(MORPH_IDS.y, y, 'change');
      } else {
        if (x !== s.last.x) s.onEdit?.(MORPH_IDS.x, x, 'end');
        if (y !== s.last.y) s.onEdit?.(MORPH_IDS.y, y, 'end');
      }
      s.last = { x, y };
    },
    onDragEnd() {
      s.dragging = false;
      const { x, y } = pad.getValue();
      s.onEdit?.(MORPH_IDS.x, x, 'end');
      s.onEdit?.(MORPH_IDS.y, y, 'end');
      s.last = { x, y };
    },
  });

  s.element = element;
  s.pad = pad;
  s.last = pad.getValue();

  return { element, pad };
}

export function setupReadoutRow(s) {
  const readoutRow = document.createElement('div');
  readoutRow.className = 'xy-pad__readout-row';
  readoutRow.setAttribute('aria-hidden', 'true');
  const readoutMirror = document.createElement('span');
  readoutMirror.textContent = s.pad.readout?.textContent ?? '';
  readoutRow.append(readoutMirror);
  s.element.append(readoutRow);

  const zEffective = document.createElement('span');
  zEffective.className = 'xy-pad__readout-z';
  readoutRow.append(zEffective);

  s.readoutRow = readoutRow;
  s.readoutMirror = readoutMirror;
  s.zEffective = zEffective;

  const sharedRender = s.pad.render.bind(s.pad);
  s.pad.render = () => {
    sharedRender();
    s.readoutMirror.textContent = s.pad.readout?.textContent ?? '';
  };

  s.readoutMirror.textContent = s.pad.readout?.textContent ?? '';
}
