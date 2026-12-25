/**
 * NEURONiK — cabecera del panel: título, fila de audio, tema, estado, contrato, ayuda.
 */

import { AUDIO_OWNER, audioOwnerLabel } from '../../audio/policy.js';
import { createGestureHelp } from '../gestureHelp.js';

export function buildHeader(ctx) {
  const header = document.createElement('header');
  header.className = 'panel-header';

  const title = document.createElement('h1');
  title.textContent = 'NEURONiK';

  const audioRow = document.createElement('div');
  audioRow.className = 'audio-mode';

  const audioLabel = document.createElement('span');
  audioLabel.className = 'audio-mode__label';

  const audioDetail = document.createElement('span');
  audioDetail.className = 'audio-mode__detail';

  const audioButton = document.createElement('button');
  audioButton.type = 'button';
  audioButton.className = 'audio-start';
  audioButton.textContent = 'SOUND ON';
  audioButton.hidden = true;
  audioButton.addEventListener('click', () => ctx.handlers.onStartSound?.());

  audioRow.append(audioLabel, audioDetail, audioButton);

  new ctx.ThemeSwitcher(audioRow, {
    themes: [
      { id: 'dark', label: 'Dark' },
      { id: 'light', label: 'Light' },
    ],
    root: document.documentElement,
  });

  const status = document.createElement('p');
  status.className = 'status';

  const contractLine = document.createElement('p');
  contractLine.className = 'contract-line';

  const gestureHelp = createGestureHelp();

  header.append(title, audioRow, status, contractLine, gestureHelp.element);

  ctx.audioRow = audioRow;
  ctx.audioLabel = audioLabel;
  ctx.audioDetail = audioDetail;
  ctx.audioButton = audioButton;
  ctx.status = status;
  ctx.contractLine = contractLine;

  return header;
}
