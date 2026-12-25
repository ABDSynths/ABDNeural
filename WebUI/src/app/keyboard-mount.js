/**
 * NEURONiK — montaje del teclado y callbacks MIDI (parte de app.js).
 * El teclado se monta DESPUES de store.start(), cuando ya se sabe si hay host.
 */

export function mountKeyboardAndCallbacks({
  mountKeyboard, panel, store,
  pushMidiToWorklet, panicWorklet,
}) {
  return mountKeyboard({
    root: panel.keysRoot,
    bridgeAvailable: store.getState().bridgeAvailable,
    callbacks: {
      onNoteOn: (note, velocity) => {
        store.sendMidiNoteOn(note, velocity);
        pushMidiToWorklet({ kind: 'noteOn', note, velocity });
      },
      onNoteOff: (note) => {
        store.sendMidiNoteOff(note);
        pushMidiToWorklet({ kind: 'noteOff', note });
      },
      onPitchBend: (value) => {
        store.sendMidiPitchBend(value);
        pushMidiToWorklet({ kind: 'pitchBend', value });
      },
      onModWheel: store.sendMidiModWheel,
      onPanic: () => {
        store.sendMidiPanic();
        panicWorklet();
      },
    },
  });
}
