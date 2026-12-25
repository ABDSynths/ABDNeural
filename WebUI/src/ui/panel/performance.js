/**
 * NEURONiK — franja de interpretación: barra de teclado con PANIC, toggle y contenedor del teclado.
 */

import { KEYS_TAB } from '../../contracts/screens.js';
import { MAX_VOICES_UI } from './audio.js';

export function buildPerformance(ctx) {
  const performance = document.createElement('div');
  performance.className = 'performance';

  const keysToolbar = document.createElement('div');
  keysToolbar.className = 'keys-toolbar';

  const panicButton = document.createElement('button');
  panicButton.type = 'button';
  panicButton.className = 'keys-panic';
  panicButton.textContent = 'PANIC';
  panicButton.addEventListener('click', () => ctx.handlers.onPanic?.());

  const voiceMeter = document.createElement('button');
  voiceMeter.type = 'button';
  voiceMeter.className = 'voice-meter';
  voiceMeter.hidden = true;
  voiceMeter.addEventListener('click', () => ctx.handlers.onPanic?.());
  for (let i = 1; i <= MAX_VOICES_UI; i++) {
    const led = document.createElement('div');
    led.className = 'voice-meter__led';
    led.dataset.led = String(i);
    voiceMeter.append(led);
  }

  const keysToggle = document.createElement('button');
  keysToggle.type = 'button';
  keysToggle.className = 'keys-toggle';
  keysToggle.dataset.tab = KEYS_TAB;
  keysToggle.setAttribute('aria-expanded', 'true');
  keysToggle.textContent = 'TECLADO';
  keysToggle.addEventListener('click', () => toggleKeys(ctx));

  const keysStatus = document.createElement('span');
  keysStatus.className = 'keys-status';

  keysToolbar.append(panicButton, voiceMeter, keysToggle, keysStatus);

  const keysRoot = document.createElement('div');
  keysRoot.id = 'keys-root';

  performance.append(keysToolbar, keysRoot);

  ctx.keysToolbar = keysToolbar;
  ctx.keysToggle = keysToggle;
  ctx.keysStatus = keysStatus;
  ctx.keysRoot = keysRoot;
  ctx.voiceMeter = voiceMeter;
  ctx.performance = performance;

  return { performance, keysRoot, toggleKeys: () => toggleKeys(ctx) };
}

function toggleKeys(ctx) {
  ctx.keysCollapsed = !ctx.keysCollapsed;
  ctx.performance.classList.toggle('performance--collapsed', ctx.keysCollapsed);
  ctx.keysToggle.setAttribute('aria-expanded', String(!ctx.keysCollapsed));
}
