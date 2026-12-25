/**
 * NEURONiK — transporte en modo local (sin host JUCE). Todo es no-op.
 */

export function createLocalTransport() {
  return {
    available: false,
    sendParameterChange: () => {}, sendRequestState: () => {},
    announcePageLoaded: () => {}, sendListPresets: () => {},
    sendLoadPreset: () => {}, sendSavePreset: () => {},
    sendRandomize: () => {}, sendLoadModel: () => {},
    sendMidiNoteOn: () => {}, sendMidiNoteOff: () => {},
    sendMidiPitchBend: () => {}, sendMidiModWheel: () => {},
    sendMidiPanic: () => {}, sendMidiCcLearn: () => {},
    sendMidiCcClear: () => {}, sendMidiCcReset: () => {},
    dispose: () => {},
  };
}
