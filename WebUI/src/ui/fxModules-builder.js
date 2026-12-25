/**
 * NEURONiK — construcción de un módulo de efecto individual (buildModule).
 */

import { FX_CATALOG } from '../../generated/fx-catalog.generated.js';
import { busId, rowForIndex, readoutFor } from './fxModules-helpers.js';
import { choiceIndexFromNormalized, realFromNormalized } from '../contracts/paramValue.js';

export function buildModule(slot, controlsById) {
  const typeId = busId(slot, 'Type');
  const typeControl = controlsById.get(typeId);
  const hasBus = typeControl !== undefined;
  const root = document.createElement('section');
  root.className = 'fx-module';
  root.dataset.fxSlot = String(slot);
  root.dataset.fxTheme = 'bypass';
  root.dataset.fxBus = String(hasBus);
  root.dataset.active = 'false';
  root.setAttribute('aria-label', `Hueco ${slot} de efectos`);
  const header = document.createElement('header');
  header.className = 'fx-module__header';
  const led = document.createElement('span');
  led.className = 'fx-module__led';
  const title = document.createElement('span');
  title.className = 'fx-module__title';
  const typeHost = document.createElement('span');
  typeHost.className = 'fx-module__type';
  header.append(led, title, typeHost);
  const body = document.createElement('div');
  body.className = 'fx-module__body';
  const params = document.createElement('div');
  params.className = 'fx-module__params';
  const empty = document.createElement('p');
  empty.className = 'fx-module__empty';
  empty.textContent = 'Sin bus: el hueco todavía no publica sus mandos.';
  params.hidden = !hasBus;
  empty.hidden = hasBus;
  body.append(params, empty);
  root.append(header, body);
  const hosts = new Map();
  if (hasBus) {
    hosts.set(typeId, typeHost);
    hosts.set(busId(slot, 'Gain'), params);
    hosts.set(busId(slot, 'Mix'), params);
    for (let index = 0; index < FX_CATALOG.maxParams; index += 1) {
      const id = busId(slot, `Param${index + 1}`);
      if (controlsById.has(id)) hosts.set(id, params);
    }
  }
  return {
    element: root,
    hosts,
    paint(parameters) {
      if (!hasBus) {
        title.textContent = `HUECO ${slot} · SIN BUS`;
        return;
      }
      const normalized = parameters[typeId];
      const index = normalized === undefined
        ? (typeControl.defaultValue ?? 0)
        : choiceIndexFromNormalized(typeControl, normalized);
      const row = rowForIndex(index);
      const mixId = busId(slot, 'Mix');
      const mixControl = controlsById.get(mixId);
      const wet = mixControl ? realFromNormalized(mixControl, parameters[mixId] ?? 0) : 0;
      root.dataset.fxTheme = row.family;
      root.dataset.active = String(row.id !== 0 && wet > 0);
      title.textContent = `HUECO ${slot} · ${row.displayName}`;
      for (let index = 0; index < FX_CATALOG.maxParams; index += 1) {
        const id = busId(slot, `Param${index + 1}`);
        const cell = root.querySelector(`[data-parameter-id="${id}"]`);
        if (!cell) continue;
        const spec = row.params[index];
        const used = spec !== undefined;
        cell.hidden = !used;
        const label = used ? root.querySelector(`[data-parameter-id="${id}"] .abd-knob__label`) : null;
        if (label) label.textContent = spec.name;
        const readout = used ? root.querySelector(`[data-parameter-id="${id}"] .cell__readout`) : null;
        if (readout) readout.textContent = readoutFor(spec, parameters[id] ?? 0);
      }
    },
  };
}
