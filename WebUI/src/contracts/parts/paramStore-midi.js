/**
 * NEURONiK — mensajes MIDI al bridge/worklet (parte de paramStore.js).
 * sendMidiNoteOn, sendMidiNoteOff, sendMidiPitchBend, sendMidiModWheel,
 * sendMidiPanic, sendMidiCcLearn, sendMidiCcClear, sendMidiCcReset,
 * sendMidiMessage.
 */

export function createMidiHandlers({ transportRef }) {
  function sendMidiNoteOn(note, velocity) {
    transportRef.current?.sendMidiNoteOn(note, velocity);
  }

  function sendMidiNoteOff(note) {
    transportRef.current?.sendMidiNoteOff(note);
  }

  function sendMidiPitchBend(value) {
    transportRef.current?.sendMidiPitchBend(value);
  }

  function sendMidiModWheel(value) {
    transportRef.current?.sendMidiModWheel(value);
  }

  function sendMidiPanic() {
    transportRef.current?.sendMidiPanic();
  }

  function sendMidiCcLearn(paramId) {
    transportRef.current?.sendMidiCcLearn(paramId);
  }

  function sendMidiCcClear(paramId) {
    transportRef.current?.sendMidiCcClear(paramId);
  }

  function sendMidiCcReset() {
    transportRef.current?.sendMidiCcReset();
  }

  /** Route one selftest message to the store's OWN MIDI path. */
  function sendMidiMessage(message) {
    if (!message || typeof message.action !== 'string') return;

    switch (message.action) {
      case 'midiNoteOn': sendMidiNoteOn(message.note, message.velocity); break;
      case 'midiNoteOff': sendMidiNoteOff(message.note); break;
      case 'midiPitchBend': sendMidiPitchBend(message.value); break;
      case 'midiModWheel': sendMidiModWheel(message.value); break;
      case 'midiPanic': sendMidiPanic(); break;
      default: break;
    }
  }

  return {
    sendMidiNoteOn,
    sendMidiNoteOff,
    sendMidiPitchBend,
    sendMidiModWheel,
    sendMidiPanic,
    sendMidiCcLearn,
    sendMidiCcClear,
    sendMidiCcReset,
    sendMidiMessage,
  };
}
