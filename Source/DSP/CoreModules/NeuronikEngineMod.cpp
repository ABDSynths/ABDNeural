/*
  ==============================================================================

    NeuronikEngineMod.cpp
    Modulation matrix application and per-row label/pointer verification for
    NeuronikEngine.

  ==============================================================================
*/

#include "DspCore.h"
#include "NeuronikEngine.h"
#include "NeuronikEngineModTable.h"

namespace NEURONiK::DSP {

using NEURONiK::State::kModDestinationTable;
using NEURONiK::State::modDestinationLabelIs;
using abd::synth::kNoModDestination;
using abd::synth::kNoModSource;
using detail::Kind;
using detail::ModRule;
using detail::kModDestinations;
using detail::kNumModDestinations;

static_assert (modDestinationLabelIs ( 0, "Off"),          "fila 0 de la tabla: Off");
static_assert (modDestinationLabelIs ( 1, "Osc Level")     && kModDestinations[ 1].env.kind == Kind::envAssign
                                                          && kModDestinations[ 1].env.voice == &IVoice::modEnvLevel
                                                          && kModDestinations[ 1].add.voice == &IVoice::modLevel,
               "destino 1: Osc Level -- ENV 1 asigna modEnvLevel, otra fuente suma a modLevel");
static_assert (modDestinationLabelIs ( 2, "Inharmonicity") && kModDestinations[ 2].add.voice == &IVoice::modInharmonicity,
               "destino 2: Inharmonicity");
static_assert (modDestinationLabelIs ( 3, "Roughness")     && kModDestinations[ 3].add.voice == &IVoice::modRoughness,
               "destino 3: Roughness");
static_assert (modDestinationLabelIs ( 4, "Morph X")       && kModDestinations[ 4].add.voice == &IVoice::modMorphX,
               "destino 4: Morph X");
static_assert (modDestinationLabelIs ( 5, "Morph Y")       && kModDestinations[ 5].add.voice == &IVoice::modMorphY,
               "destino 5: Morph Y");
static_assert (modDestinationLabelIs ( 6, "Amp Attack")    && kModDestinations[ 6].add.voice == &IVoice::modAmpAttack,
               "destino 6: Amp Attack");
static_assert (modDestinationLabelIs ( 7, "Amp Decay")     && kModDestinations[ 7].add.voice == &IVoice::modAmpDecay,
               "destino 7: Amp Decay");
static_assert (modDestinationLabelIs ( 8, "Amp Sustain")   && kModDestinations[ 8].add.voice == &IVoice::modAmpSustain,
               "destino 8: Amp Sustain");
static_assert (modDestinationLabelIs ( 9, "Amp Release")   && kModDestinations[ 9].add.voice == &IVoice::modAmpRelease,
               "destino 9: Amp Release");
static_assert (modDestinationLabelIs (10, "Filter Cutoff") && kModDestinations[10].env.kind == Kind::envAssign
                                                          && kModDestinations[10].env.voice == &IVoice::modEnvCutoff
                                                          && kModDestinations[10].add.voice == &IVoice::modCutoff
                                                          && kModDestinationTable[10].scale == 18000.0f,
               "destino 10: Filter Cutoff -- ENV 2 asigna modEnvCutoff, otra fuente suma 18000 Hz");
static_assert (modDestinationLabelIs (11, "Filter Res")    && kModDestinations[11].add.voice == &IVoice::modFilterRes,
               "destino 11: Filter Res");
static_assert (modDestinationLabelIs (12, "Filter Env Amt")&& kModDestinations[12].env.kind == Kind::envAdd
                                                          && kModDestinations[12].env.voice == &IVoice::modEnvFltDepth,
               "destino 12: Filter Env Amt -- ENV 2 SUMA la profundidad (no asigna)");
static_assert (modDestinationLabelIs (13, "Flt Attack")    && kModDestinations[13].env.voice == &IVoice::modEnvFltAttack,
               "destino 13: Flt Attack");
static_assert (modDestinationLabelIs (14, "Flt Decay")     && kModDestinations[14].env.voice == &IVoice::modEnvFltDecay,
               "destino 14: Flt Decay");
static_assert (modDestinationLabelIs (15, "Flt Sustain")   && kModDestinations[15].env.voice == &IVoice::modEnvFltSustain,
               "destino 15: Flt Sustain");
static_assert (modDestinationLabelIs (16, "Flt Release")   && kModDestinations[16].env.voice == &IVoice::modEnvFltRelease,
               "destino 16: Flt Release");
static_assert (modDestinationLabelIs (17, "Saturation")    && kModDestinations[17].add.kind == Kind::globalFxAdd
                                                          && kModDestinations[17].busParam == 0 * kFxBusParams + 0
                                                          && kModDestinations[17].add.global == nullptr,
               "destino 17: Saturacion es el drive del hueco 1, no de voz");
static_assert (modDestinationLabelIs (18, "Delay Time")    && kModDestinations[18].add.kind == Kind::globalFxAdd
                                                          && kModDestinations[18].busParam == 2 * kFxBusParams + 0
                                                          && kModDestinations[18].add.global == nullptr,
               "destino 18: Delay Time es el time del hueco 3, no de voz");
static_assert (modDestinationLabelIs (19, "Delay FB")      && kModDestinations[19].add.kind == Kind::globalFxAdd
                                                          && kModDestinations[19].busParam == 2 * kFxBusParams + 1
                                                          && kModDestinations[19].add.global == nullptr,
               "destino 19: Delay FB es la realimentacion del hueco 3, no de voz");
static_assert (modDestinationLabelIs (20, "Odd/Even Bal")  && kModDestinations[20].add.voice == &IVoice::modParity,
               "destino 20: Odd/Even Bal");
static_assert (modDestinationLabelIs (21, "Spectral Shift")&& kModDestinations[21].add.voice == &IVoice::modShift,
               "destino 21: Spectral Shift");
static_assert (modDestinationLabelIs (22, "Harm Roll-off") && kModDestinations[22].add.voice == &IVoice::modRolloff,
               "destino 22: Harm Roll-off");
static_assert (modDestinationLabelIs (23, "Excite Noise")  && kModDestinations[23].add.voice == &IVoice::modExciteNoise,
               "destino 23: Excite Noise");
static_assert (modDestinationLabelIs (24, "Excite Color")  && kModDestinations[24].add.voice == &IVoice::modExciteColor,
               "destino 24: Excite Color");
static_assert (modDestinationLabelIs (25, "Impulse Mix")   && kModDestinations[25].add.voice == &IVoice::modImpulseMix,
               "destino 25: Impulse Mix");
static_assert (modDestinationLabelIs (26, "Res Bank Res")  && kModDestinations[26].add.voice == &IVoice::modResonance,
               "destino 26: Res Bank Res");
static_assert (modDestinationLabelIs (27, "Unison Detune") && kModDestinations[27].add.voice == &IVoice::modUnison,
               "destino 27: Unison Detune");
static_assert (modDestinationLabelIs (28, "Morph Z")       && kModDestinations[28].add.voice == &IVoice::modMorphZ,
               "destino 28: Morph Z");
static_assert (modDestinationLabelIs (29, "Morph Z 2")     && kModDestinations[29].add.voice == &IVoice::modMorphZ2,
               "destino 29: Morph Z 2");
static_assert (modDestinationLabelIs (30, "Morph Z 3")     && kModDestinations[30].add.voice == &IVoice::modMorphZ3,
               "destino 30: Morph Z 3");

void NeuronikEngine::applyModulation()
{
    float sources[8] = {
        0.0f,                   // Off
        lfo1Value.load(),       // LFO 1
        lfo2Value.load(),       // LFO 2
        pitchBendSource_,       // Pitch Bend   (-1..+1)
        modWheelSource_,        // Mod Wheel    (0..1)
        aftertouchSource_,      // Aftertouch   (0..1)
        0.0f,                   // ENV 1: per-voz (VCA)
        0.0f                    // ENV 2: per-voz (ADSR del filtro)
    };

    for (auto& v : voices) v->resetModulations();

    lastModulations.fill(0.0f);

    for (int i = 0; i < 4; ++i)
    {
        const auto& route = currentGlobalParams.modMatrix[i];
        if (route.source == kNoModSource || route.destination == kNoModDestination) continue;

        float rawMod = sources[dsp::jlimit(0, 5, route.source)] * route.amount;

        if (route.destination >= 0 && route.destination < 64)
            lastModulations[route.destination] += rawMod;

        if (route.destination < 0 || route.destination >= kNumModDestinations)
            continue;

        const auto& descriptor = kModDestinations[route.destination];
        const auto& units = kModDestinationTable[route.destination];

        if (descriptor.env.kind != ModRule::Kind::none
            && route.source == descriptor.env.envSource)
        {
            for (auto& v : voices)
            {
                if (descriptor.env.kind == ModRule::Kind::envAssign)
                    v.get()->* (descriptor.env.voice) = route.amount;
                else
                    v.get()->* (descriptor.env.voice) += route.amount;
            }
        }
        else if (descriptor.add.kind == ModRule::Kind::voiceAdd)
        {
            const float amount = rawMod * units.scale;
            for (auto& v : voices)
                v.get()->* (descriptor.add.voice) += amount;
        }
        else if (descriptor.add.kind == ModRule::Kind::globalAdd)
        {
            currentGlobalParams.* (descriptor.add.global) += rawMod * units.scale;
        }
        else if (descriptor.add.kind == ModRule::Kind::globalFxAdd)
        {
            if (descriptor.busParam >= 0 && descriptor.busParam < kFxBusSlots * kFxBusParams)
                currentGlobalParams.fx[descriptor.busParam / kFxBusParams]
                                 .params[descriptor.busParam % kFxBusParams]
                    += rawMod * units.scale;
        }
    }

    fx.updateFromGlobalParams (currentGlobalParams);
}

} // namespace NEURONiK::DSP
