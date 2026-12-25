/*
  ==============================================================================

    ParameterIds.h
    LA MITAD DE `ParameterDefinitions.h` QUE NO NECESITA JUCE: los ids del
    APVTS, el compositor de ids del bus de efectos y las tablas de modulacion.

    POR QUE ESTA SEPARADA. `ParameterDefinitions.h` arrastra
    `juce_audio_processors` porque construye el layout, y el selftest del puente
    (`Source/WebUI/BridgeSelftest.h`) necesita los IDS y las TABLAS, no el
    layout. Con las dos cosas en un fichero, compilar el arnes sin JUCE era
    imposible aunque el arnes no tocara ningun `AudioProcessor`. Aqui no entra
    un include de JUCE: solo `<vector>`, el `<iterator>` de `std::begin`/`std::end`
    y `ModDestinationTable.h`, que ya era constexpr y sin includes.

    LO QUE SE QUEDA EN EL OTRO FICHERO es todo lo que habla de tipos de JUCE:
    los ids como `juce::String` (`fxBusParamId` y companeras), las listas
    (`juce::StringArray`) y el layout del APVTS. Alli se incluye este fichero,
    asi que quien incluye `ParameterDefinitions.h` sigue viendo `State::IDs`.

  ==============================================================================
*/

#pragma once

#include <iterator>
#include <vector>

#include "ModDestinationTable.h"

namespace NEURONiK::State
{

namespace IDs {
    // Oscillator / Neural Core
    static constexpr const char* engineType       = "engineType";
    static constexpr const char* oscLevel         = "oscLevel";
    // oscPitchCoarse was retired on 2026-09-19: declared here since day one but never added
    // to the layout, so no engine, panel or preset ever read it. It only existed as a
    // promise (a leftover of the old NexusParams draft, whose siblings oscPitchFine,
    // oscPitchOctave and oscHarmonicCount were never adopted either). Coarse tuning would
    // be a FEATURE, not pending wiring: the pitch path that does exist is the per-voice MPE
    // bend (IVoice::notePitchBend, in semitones), and a global transpose would belong in
    // the host next to velocityCurve/midiChannel — no engine or WASM ABI change needed.
    // See DSP_PARAMETERS.md, "Parámetros sin consumidor".
    static constexpr const char* oscInharmonicity = "oscInharmonicity";
    static constexpr const char* oscRoughness     = "oscRoughness";
    // harmMix was retired on 2026-09-16: it was never read by any engine, so it only
    // existed as a promise. Old presets that still contain it load normally, and the
    // child is dropped the next time they are saved (see PresetManager migration).
    static constexpr const char* morphX           = "morphX";
    static constexpr const char* morphZ           = "morphZ";
    // FASE 11.3: eje temporal de las capas 1 y 2 (sampler por capa). Son dos
    // parametros de verdad —no estado interno— porque la matriz tiene que
    // poder modularlos y un preset tiene que guardarlos; su default (0.0) es el
    // frame canonico, asi que con un modelo de una capa (todo el legado) son
    // inertes y el sonido no cambia.
    static constexpr const char* morphZ2          = "morphZ2";
    static constexpr const char* morphZ3          = "morphZ3";
    static constexpr const char* morphY           = "morphY";
    static constexpr const char* oscExciteNoise   = "oscExciteNoise";
    static constexpr const char* excitationColor  = "excitationColor";
    static constexpr const char* impulseMix       = "impulseMix";
    static constexpr const char* oscExciteBow     = "oscExciteBow";
    static constexpr const char* resonatorRes     = "resonatorRes";
    static constexpr const char* unisonDetune     = "unisonDetune";
    static constexpr const char* unisonSpread     = "unisonSpread";
    static constexpr const char* unisonEnabled    = "unisonEnabled";

    // Resonator Advanced (Legacy)
    static constexpr const char* resonatorRolloff = "resonatorRolloff";
    static constexpr const char* resonatorParity  = "resonatorParity";
    static constexpr const char* resonatorShift   = "resonatorShift";

    // Envelope
    static constexpr const char* envAttack  = "envAttack";
    static constexpr const char* envDecay   = "envDecay";
    static constexpr const char* envSustain = "envSustain";
    static constexpr const char* envRelease = "envRelease";

    // Filter
    static constexpr const char* filterCutoff    = "filterCutoff";
    static constexpr const char* filterRes       = "filterRes";
    // filterEnvAmount was retired on 2026-09-26: with ENV 2 travelling through
    // the mod matrix (default route ENV 2 -> Filter Cutoff), the knob was the
    // SECOND depth on the same path (matrix amount × knob). The matrix amount
    // is now THE depth (bipolar, +/-1: negative inverts the envelope); the
    // destination "Filter Env Amt" (index 12) survives and adds to the 1.0
    // routing factor, so the label keeps its meaning. Old presets that still
    // contain it load normally and the child is dropped on next save
    // (see PresetManager migration, same precedent as harmMix).
    static constexpr const char* filterAttack    = "filterAttack";
    static constexpr const char* filterDecay     = "filterDecay";
    static constexpr const char* filterSustain   = "filterSustain";
    static constexpr const char* filterRelease   = "filterRelease";

    // FX: el BUS POR HUECO. Los CUATRO huecos lo tienen (2026-09-29): el tipo
    // del hueco, su ganancia, su mezcla y sus doce mandos. Los ids del hueco 1
    // son los unicos escritos aqui, porque son los unicos que otro fichero cita
    // de texto (`ModDestinationTable.h`); los de los otros tres se COMPONEN con
    // `fxBusFieldId`/`fxBusParamId` mas abajo, que es lo que evita tener
    // sesenta literales que se pueden separar del layout sin que nada lo note.
    // Ver `Source/DSP/FxSlots.h` y `Source/DSP/FxCatalogue.h`.
    //
    // El prefijo `fx1` (y no `fxSlot1`) es el que usa el panel para encadenar:
    // `fx1Type`, `fx1Param1`..`fx1Param12`. Un hueco con id fijo y mandos
    // numerados es lo unico que el APVTS, un preset y la matriz pueden hablar
    // sin saber que efecto hay puesto.
    // Del hueco 1, y SOLO del hueco 1: el layout compone los cuatro con
    // `fxBusFieldId`/`fxBusParamId` y aqui solo hacen falta los que otro
    // fichero cita de texto, que es la tabla de destinos de modulacion
    // (`ModDestinationTable.h`, el destino 17). Los doce mandos del hueco 1 se
    // declaran igual; esta lista no es la fuente, es el sitio donde se mira el
    // destino 17, y por eso se queda con los cuatro que existen como literales.
    static constexpr const char* fx1Type    = "fx1Type";
    static constexpr const char* fx1Gain    = "fx1Gain";
    static constexpr const char* fx1Mix     = "fx1Mix";
    static constexpr const char* fx1Param1  = "fx1Param1";
    static constexpr const char* fx1Param2  = "fx1Param2";
    static constexpr const char* fx1Param3  = "fx1Param3";
    static constexpr const char* fx1Param4  = "fx1Param4";

    static constexpr const char* fxDelayTime     = "fxDelayTime";
    static constexpr const char* fxDelayFeedback = "fxDelayFeedback";
    static constexpr const char* fxDelaySync     = "fxDelaySync";
    static constexpr const char* fxDelayDivision = "fxDelayDivision";
    
    // Chorus
    static constexpr const char* fxChorusRate  = "fxChorusRate";
    static constexpr const char* fxChorusDepth = "fxChorusDepth";
    static constexpr const char* fxChorusMix   = "fxChorusMix";

    // Reverb
    static constexpr const char* fxReverbSize    = "fxReverbSize";
    static constexpr const char* fxReverbDamping = "fxReverbDamping";
    static constexpr const char* fxReverbWidth   = "fxReverbWidth";
    static constexpr const char* fxReverbMix     = "fxReverbMix";

    // Master / Global
    static constexpr const char* masterLevel    = "masterLevel";
    static constexpr const char* masterBPM      = "masterBPM";
    static constexpr const char* midiThru       = "midiThru";
    static constexpr const char* midiChannel    = "midiChannel";
    static constexpr const char* randomStrength = "randomStrength";
    static constexpr const char* freezeResonator = "freezeResonator";
    static constexpr const char* freezeFilter    = "freezeFilter";
    static constexpr const char* freezeEnvelopes = "freezeEnvelopes";
    static constexpr const char* velocityCurve    = "velocityCurve";

    // LFO 1
    static constexpr const char* lfo1Waveform = "lfo1Waveform";
    static constexpr const char* lfo1RateHz = "lfo1RateHz";
    static constexpr const char* lfo1SyncMode = "lfo1SyncMode";
    static constexpr const char* lfo1RhythmicDivision = "lfo1RhythmicDivision";
    static constexpr const char* lfo1Depth = "lfo1Depth";

    // LFO 2
    static constexpr const char* lfo2Waveform = "lfo2Waveform";
    static constexpr const char* lfo2RateHz = "lfo2RateHz";
    static constexpr const char* lfo2SyncMode = "lfo2SyncMode";
    static constexpr const char* lfo2RhythmicDivision = "lfo2RhythmicDivision";
    static constexpr const char* lfo2Depth = "lfo2Depth";

    // Modulation Matrix
    static constexpr const char* mod1Source = "mod1Source";
    static constexpr const char* mod1Destination = "mod1Destination";
    static constexpr const char* mod1Amount = "mod1Amount";
    static constexpr const char* mod2Source = "mod2Source";
    static constexpr const char* mod2Destination = "mod2Destination";
    static constexpr const char* mod2Amount = "mod2Amount";
    static constexpr const char* mod3Source = "mod3Source";
    static constexpr const char* mod3Destination = "mod3Destination";
    static constexpr const char* mod3Amount = "mod3Amount";
    static constexpr const char* mod4Source = "mod4Source";
    static constexpr const char* mod4Destination = "mod4Destination";
    static constexpr const char* mod4Amount = "mod4Amount";
}

} // namespace NEURONiK::State

#include "ParameterIdsChecks.h"
