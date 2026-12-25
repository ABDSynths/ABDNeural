/**
 * NEURONiK — createLcdTop: LCD superior (primera fila del lienzo).
 * Coordina lcdMenuTree + lcdHooks.
 */

import { createLcdPanel } from '@abdsynths/shared/components';
import { describeControl } from '../contracts/parameters.js';
import { choiceIndexFromNormalized, displayText, realFromNormalized } from '../contracts/paramValue.js';
import { buildMenuTree, FX1_TYPE, filaDelHuecoUno } from './lcdMenuTree.js';
import { createLcdHooks } from './lcdHooks.js';

export function createLcdTop({ store }) {
  const element = document.createElement('div');
  element.className = 'lcd-top';
  const parameters = () => store.getState().parameters;
  const controlOf = (paramId) => describeControl(paramId);
  const engineNow = () => Math.round(parameters().engineType ?? 0);
  const efectoNow = () => filaDelHuecoUno(parameters()[FX1_TYPE]);
  let panel;
  const { hooksRef, idleRef, editValueRef } = createLcdHooks({ store, parameters, controlOf, panel });
  panel = createLcdPanel(element, {
    menu: buildMenuTree(engineNow(), efectoNow()),
    hooks: hooksRef, lines: 2, widthChars: 16,
    idle: () => idleRef.idle(),
    editValue: (item) => editValueRef.editValue(item),
  });
  return {
    element, panel,
    showParameterPreview(paramId, normalized) {
      const control = controlOf(paramId);
      if (!control) return;
      const value = normalized ?? parameters()[paramId] ?? 0;
      if (panel.machine.state === 'edit') return;
      panel.screen.preview(0, control.label.toUpperCase(), {});
      panel.screen.preview(1, `> ${displayText(control, realFromNormalized(control, value))}`, {});
    },
    menuSignature() {
      return `${engineNow()}#${efectoNow().id}`;
    },
    rebuild() {
      panel.destroy();
      element.textContent = '';
      panel = createLcdPanel(element, {
        menu: buildMenuTree(engineNow(), efectoNow()),
        hooks: hooksRef, lines: 2, widthChars: 16,
        idle: () => idleRef.idle(),
        editValue: (item) => editValueRef.editValue(item),
      });
      this.panel = panel;
    },
    paint() { panel.repaint(); },
    destroy() { panel.destroy(); element.textContent = ''; },
  };
}
