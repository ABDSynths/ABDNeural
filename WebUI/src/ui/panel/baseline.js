/**
 * NEURONiK — control base: el Knob del paquete compartido, normalizado 0..1
 * en el cable.
 *
 * 2026-09-28: era un `input[type=range]` NATIVO (fader horizontal) y pasa a
 * ser un Knob, como el resto de los controles continuos. El motivo de fondo no
 * es la estética: el fader era un ancla ACCIDENTAL del contrato del selftest —
 * el arnés lo buscaba con `document.querySelector('input[type=range]')`, o sea
 * "el primer range del documento"— y ese accidental se rompió en cuanto la
 * página montó otra cosa antes que él (una rueda del teclado). Por eso el ancla
 * pasa a ser EXPLÍCITA (`data-baseline-control`), no "el primero que aparezca".
 *
 * El knob no trae `<input>` dentro (es un `div[role=slider]`), así que el arnés
 * ya no puede leer `.value` ni escribir con el setter de
 * `HTMLInputElement`: para eso la celda expone un cable de verdad,
 * `setNormalized`, y se maneja por la API del knob, que es el camino real de
 * un gesto, no por un atajo que solo el arnés conoce.
 */

import { mountKitKnob } from '@abdsynths/shared/components/unit-kit';
import { displayText, realFromNormalized } from '../../contracts/paramValue.js';

export function buildBaselineControl(control, readouts, handlers, isBaseline = false) {
  const readout = document.createElement('span');
  readout.className = 'cell__readout';
  readout.dataset.parameterReadout = control.id;
  readouts.set(control.id, readout);

  const kind = control.kind === 'bool' ? 'toggle'
    : control.kind === 'choice' ? 'choice'
    : 'knob';

  const wrapper = document.createElement('div');
  wrapper.className = isBaseline
    ? 'cell cell--baseline'
    : `cell cell--${kind}`;
  wrapper.dataset.parameterId = control.id;

  if (isBaseline) {
    wrapper.dataset.baselineControl = control.id;
  }

  let normalized = 0;

  const mounted = mountKitKnob(
    wrapper,
    null,
    {
      setParam: (_id, value) => {
        applyValue(value);
        handlers?.onChange?.(control.id, value);
      },
      beginGesture: () => handlers?.onGesture?.(control.id, 'begin'),
      endGesture: () => handlers?.onGesture?.(control.id, 'end'),
    },
    {
      id: control.id,
      label: control.label,
      min: 0,
      max: 1,
      defaultValue: 0,
      format: (value) => displayText(control, realFromNormalized(control, value)),
    },
    { unitId: 'neuronik_standalone', showValue: false },
  );
  const knob = mounted.knob;
  mounted.cell.querySelector('.abd-kit-label')?.classList.add('abd-knob__label');

  wrapper.append(readout);

  // El PUENTE que usa el arnés del selftest (direcciones NATIVO->JS y
  // JS->NATIVO). Antes no hacía falta nada de esto: el fader era un
  // `<input>` y el arnés leía `.value` y escribía con el setter de
  // `HTMLInputElement`. Un knob del paquete compartido no expone ninguna de
  // las dos cosas, y la alternativa —buscar "el primer input[type=range]"—
  // volvía a colgar el contrato de un accidental. Este par de métodos es el
  // equivalente honesto: el arnés mueve el control por SU API, la misma que
  // usa un gesto.
  //
  // Va en la celda (el elemento con el ancla), no en el dial del knob, para
  // que el arnés no dependa de la piel que elija el paquete compartido.
  wrapper.baselineControl = {
    get value() { return normalized; },

    // `commit` separa las DOS escrituras que llegan al control base:
    //
    //   - `true`  = un gesto o el arnés MOVIENDOLO: se empuja al store, porque
    //               el estado tiene que cambiar;
    //   - `false` = el `paint` de un snapshot que YA viene del store: si
    //               empujara, cada repintado devolvería el valor como si fuera
    //               un eco del usuario y el arnés vería su propia escritura.
    //
    // El caso `false` es la trampa de este puente: sin el, NATIVO->JS followed
    // de un edit realaría un bucle.
    set value(next) { writeBaseline(next, true); },
    setFromSnapshot(next) { writeBaseline(next, false); },
  };

  /** El único sitio donde la celda pasa a creer un valor: dial, readout y memoria. */
  function applyValue(next) {
    normalized = next;
    knob.setValue(next);
    readout.textContent = displayText(control, realFromNormalized(control, next));
  }

  function writeBaseline(next, commit) {
    applyValue(next);

    if (commit) {
      // Mismo camino que un gesto real: `onChange` es lo que empuja al store, y
      // el gesto se cierra para el commit de undo/automatización. Sin esto,
      // escribir el valor solo repintaría el dial y el estado nativo se
      // quedaría viejo — el fallo silencioso más caro de esta pieza.
      handlers?.onChange?.(control.id, next);
      handlers?.onGesture?.(control.id, 'end');
    }
  }

  return {
    wrapper,
    // El arnés (NATIVO->JS y JS->NATIVO) lee y escribe por aquí. Se expone en
    // la celda y no en el dial porque es la celda la que tiene el ancla.
    cell: wrapper,

    setNormalized(value) {
      applyValue(value);
    },

    getNormalized: () => normalized,

    destroy() {
      knob.destroy();
      readout.remove();
    },
  };
}
