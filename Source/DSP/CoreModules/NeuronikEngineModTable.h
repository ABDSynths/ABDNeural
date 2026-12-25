/*
  ==============================================================================

    NeuronikEngineModTable.h
    Modulation destination descriptor table and structural compile-time checks
    for NeuronikEngineMod.cpp.

  ==============================================================================
*/

#pragma once

#include "State/ModDestinationTable.h"
#include "SynthCore/ModMatrix.h"

namespace NEURONiK::DSP::detail {

using NEURONiK::State::kModDestinationCount;
using NEURONiK::State::kModDestinationTable;

struct ModRule
{
    enum class Kind
    {
        none,        ///< ranura vacia
        voiceAdd,    ///< suma al miembro de una voz
        globalAdd,   ///< suma a un parametro global (FX)
        globalFxAdd, ///< suma al mando del bus que dice `ModDestinationDescriptor::busParam`
        envAssign,   ///< ASIGNA el amount a un factor de routing, si la fuente es la envolvente
        envAdd       ///< SUMA el amount a un factor de routing, si la fuente es la envolvente
    };

    Kind kind = Kind::none;
    int envSource = -1;                            ///< envAssign/envAdd: 6 = ENV 1, 7 = ENV 2
    float IVoice::* voice = nullptr;               ///< voiceAdd / envAssign / envAdd
    float GlobalParams::* global = nullptr;        ///< globalAdd
};

struct ModDestinationDescriptor
{
    ModRule env;   ///< la rama que PREGUNTA por la fuente (se consulta antes)
    ModRule add;   ///< la rama aditiva, para cualquier otra fuente
    int busParam = -1;
};

using Kind = ModRule::Kind;

inline constexpr int kNumModDestinations = 31;   // = getModDestinationTable().size()

inline constexpr ModDestinationDescriptor kModDestinations[kNumModDestinations] =
{
    { {}, {} },   //  0  Off
    { Kind::envAssign, 6, &IVoice::modEnvLevel, nullptr, Kind::voiceAdd, -1, &IVoice::modLevel, nullptr },   //  1  Osc Level
    { {}, Kind::voiceAdd, -1, &IVoice::modInharmonicity, nullptr },   //  2  Inharmonicity
    { {}, Kind::voiceAdd, -1, &IVoice::modRoughness, nullptr },   //  3  Roughness
    { {}, Kind::voiceAdd, -1, &IVoice::modMorphX, nullptr },   //  4  Morph X
    { {}, Kind::voiceAdd, -1, &IVoice::modMorphY, nullptr },   //  5  Morph Y
    { {}, Kind::voiceAdd, -1, &IVoice::modAmpAttack, nullptr },   //  6  Amp Attack
    { {}, Kind::voiceAdd, -1, &IVoice::modAmpDecay, nullptr },   //  7  Amp Decay
    { {}, Kind::voiceAdd, -1, &IVoice::modAmpSustain, nullptr },   //  8  Amp Sustain
    { {}, Kind::voiceAdd, -1, &IVoice::modAmpRelease, nullptr },   //  9  Amp Release
    { Kind::envAssign, 7, &IVoice::modEnvCutoff, nullptr, Kind::voiceAdd, -1, &IVoice::modCutoff, nullptr },   // 10  Filter Cutoff
    { {}, Kind::voiceAdd, -1, &IVoice::modFilterRes, nullptr },   // 11  Filter Res
    { Kind::envAdd, 7, &IVoice::modEnvFltDepth, nullptr, {} },   // 12  Filter Env Amt
    { Kind::envAdd, 7, &IVoice::modEnvFltAttack, nullptr, {} },   // 13  Flt Attack
    { Kind::envAdd, 7, &IVoice::modEnvFltDecay, nullptr, {} },   // 14  Flt Decay
    { Kind::envAdd, 7, &IVoice::modEnvFltSustain, nullptr, {} },   // 15  Flt Sustain
    { Kind::envAdd, 7, &IVoice::modEnvFltRelease, nullptr, {} },   // 16  Flt Release
    { {}, Kind::globalFxAdd, -1, nullptr, nullptr, 0 * kFxBusParams + 0 },   // 17  Saturation
    { {}, Kind::globalFxAdd, -1, nullptr, nullptr, 2 * kFxBusParams + 0 },   // 18  Delay Time
    { {}, Kind::globalFxAdd, -1, nullptr, nullptr, 2 * kFxBusParams + 1 },   // 19  Delay FB
    { {}, Kind::voiceAdd, -1, &IVoice::modParity, nullptr },   // 20  Odd/Even Bal
    { {}, Kind::voiceAdd, -1, &IVoice::modShift, nullptr },   // 21  Spectral Shift
    { {}, Kind::voiceAdd, -1, &IVoice::modRolloff, nullptr },   // 22  Harm Roll-off
    { {}, Kind::voiceAdd, -1, &IVoice::modExciteNoise, nullptr },   // 23  Excite Noise
    { {}, Kind::voiceAdd, -1, &IVoice::modExciteColor, nullptr },   // 24  Excite Color
    { {}, Kind::voiceAdd, -1, &IVoice::modImpulseMix, nullptr },   // 25  Impulse Mix
    { {}, Kind::voiceAdd, -1, &IVoice::modResonance, nullptr },   // 26  Res Bank Res
    { {}, Kind::voiceAdd, -1, &IVoice::modUnison, nullptr },   // 27  Unison Detune
    { {}, Kind::voiceAdd, -1, &IVoice::modMorphZ, nullptr },   // 28  Morph Z
    { {}, Kind::voiceAdd, -1, &IVoice::modMorphZ2, nullptr },   // 29  Morph Z 2
    { {}, Kind::voiceAdd, -1, &IVoice::modMorphZ3, nullptr },   // 30  Morph Z 3
};

static_assert (kNumModDestinations == static_cast<int> (kModDestinationCount),
               "la tabla de destinos debe seguir la longitud de getModDestinationTable()");

constexpr bool everyDestinationDeclaresSomething (int index = 1)
{
    return index >= kNumModDestinations
        ? true
        : (kModDestinations[index].add.kind != Kind::none
           || kModDestinations[index].env.kind != Kind::none)
          && everyDestinationDeclaresSomething (index + 1);
}

static_assert (everyDestinationDeclaresSomething(),
               "toda fila salvo el Off declara una regla: la tabla no esta a cero");

constexpr bool perNoteMatchesTheEngine (int index = 0)
{
    return index >= kNumModDestinations
        ? true
        : (kModDestinationTable[index].perNote
            == (kModDestinations[index].env.kind != Kind::none))
          && perNoteMatchesTheEngine (index + 1);
}

static_assert (perNoteMatchesTheEngine(),
               "perNote dice lo mismo que la rama env de cada fila");

constexpr bool replacesMatchesTheEngine (int index = 0)
{
    return index >= kNumModDestinations
        ? true
        : (kModDestinationTable[index].replaces
            == (kModDestinations[index].env.kind == Kind::envAssign))
          && replacesMatchesTheEngine (index + 1);
}

static_assert (replacesMatchesTheEngine(),
               "`replaces` dice lo que hace la fila: REEMPLAZA si y solo si es envAssign");

static_assert (kModDestinationTable[ 1].replaces && kModDestinations[ 1].env.kind == Kind::envAssign,
               "destino 1 (Osc Level): ENV 1 REEMPLAZA el factor de routing");
static_assert (kModDestinationTable[10].replaces && kModDestinations[10].env.kind == Kind::envAssign,
               "destino 10 (Filter Cutoff): ENV 2 REEMPLAZA el factor de routing");

static_assert (kModDestinationTable[12].perNote && !kModDestinationTable[12].replaces
               && kModDestinations[12].env.kind == Kind::envAdd
               && kModDestinationTable[16].perNote && !kModDestinationTable[16].replaces
               && kModDestinations[16].env.kind == Kind::envAdd,
               "destinos 12..16: por voz y SUMADOS, no reemplazo (decidido el 2026-09-29)");

static_assert (kModDestinations[0].add.kind == Kind::none
               && kModDestinations[0].env.kind == Kind::none,
               "el destino 0 (Off) es inerte A PROPOSITO: no es un destino que aplica un 0");

} // namespace NEURONiK::DSP::detail
