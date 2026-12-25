/**
 * NEURONiK — franja de estado de GLOBAL & MASTER en la ficha.
 * Tempo / MIDI / aleatorio SIN abrir el cajón (los tres controles viven dentro).
 * Es PINTURA del snapshot — lectura de los view-models que la ficha ya tiene,
 * con el mismo displayText que las celdas: cero fuentes nuevas, cero parámetros
 * extra en el recuento.
 */

export function buildGlobalStrip(section, ctx, body) {
  const strip = document.createElement('div');
  strip.className = 'global-strip';

  const byId = Object.fromEntries(section.controls.map((control) => [control.id, control]));
  const items = [
    { key: 'tempo', label: 'TEMPO', control: byId.masterBPM },
    { key: 'midi', label: 'MIDI', control: byId.midiChannel, extra: byId.midiThru },
    { key: 'random', label: 'RANDOM', control: byId.randomStrength },
  ].filter((item) => item.control);

  const stripItems = items.map((item) => {
    const chip = document.createElement('span');
    chip.className = 'global-strip__chip';
    chip.dataset.key = item.key;

    const label = document.createElement('span');
    label.className = 'global-strip__label';
    label.textContent = item.label;

    const value = document.createElement('span');
    value.className = 'global-strip__value';

    chip.append(label, value);
    strip.append(chip);

    return { item, value };
  });

  ctx.onGlobalStrip(stripItems);

  // Franja clicable: lleva al cajón donde viven los controles reales.
  strip.role = 'button';
  strip.tabIndex = 0;
  strip.setAttribute('aria-label', 'GLOBAL & MASTER: abrir el cajón');
  strip.title = 'Tempo, MIDI y aleatorio se editan en el cajón';
  strip.addEventListener('click', () => {
    ctx.onDrawerOpenedByUser?.();
    ctx.drawers.get(section.id)?.open();
  });
  strip.addEventListener('keydown', (event) => {
    if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      ctx.onDrawerOpenedByUser?.();
      ctx.drawers.get(section.id)?.open();
    }
  });

  body.append(strip);
}
