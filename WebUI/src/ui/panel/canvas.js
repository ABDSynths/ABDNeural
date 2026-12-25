import { buildCard } from './card.js';

export function buildCanvas(ctx, bands, createDrawer, createKitCard, mountKitKnob) {
  const canvas = document.createElement('div');
  canvas.className = 'canvas';

  bands.forEach((band, bandIndex) => {
    const bandElement = document.createElement('div');
    bandElement.className = 'band';
    bandElement.dataset.bandIndex = String(bandIndex);

    for (const section of band) {
      bandElement.append(buildCard(section, ctx, createDrawer, createKitCard, mountKitKnob));
    }

    canvas.appendChild(bandElement);
  });

  return canvas;
}
