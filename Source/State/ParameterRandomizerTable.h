/*
  ==============================================================================

    ParameterRandomizerTable.h
    LA TABLA DEL RANDOMIZE, sin JUCE: que parametro entra en el sorteo, entre
    que extremos, y que congelado lo protege.

    POR QUE ESTA SEPARADA de `ParameterRandomizer.h`. El aplicador necesita el
    APVTS (`juce::AudioProcessorValueTreeState`), pero la TABLA no: son un enum
    y un array de literales. El selftest del puente
    (`Source/WebUI/BridgeSelftest.h`) solo quiere dos cosas de aqui —
    `FreezeGroup` y `getRandomizeTargets()` — para no escribir a mano que
    parametros mueve el RANDOMIZE, y con la tabla mezclada con el aplicador el
    arnes no podia compilar sin JUCE.

    AQUI NO ENTRA JUCE. Solo `<vector>`. `ParameterRandomizer.h` incluye este
    fichero y anade lo que si necesita el APVTS: leer los congelados, la fuerza
    y aplicar el sorteo.

  ==============================================================================
*/

#pragma once

#include <vector>

#include "ParameterIds.h"

namespace NEURONiK::State
{

/**
 * @brief Que congelado (`freeze*`) protege un parametro del RANDOMIZE.
 * @details Los FX comparten el congelado de filtro a proposito (no hay boton
 *          propio): es la decision que ya tomaba el panel nativo y se conserva.
 */
enum class FreezeGroup
{
    none,        //!< nunca congelado (parametro de motor, no de timbre)
    resonator,   //!< freezeResonator: el banco espectral, el unísono y el morph
    filter,      //!< freezeFilter: filtro + los FX que entran en el sorteo
    envelopes    //!< freezeEnvelopes: la envolvente de amplitud y el nivel
};

/** @brief Un parametro del sorteo: intencion musical + quien lo congela. */
struct RandomizeTarget
{
    const char* id;         //!< id del APVTS (unico literal de id en este modulo)
    float minValue;         //!< extremo inferior de la INTENCION (unidades reales)
    float maxValue;         //!< extremo superior de la INTENCION (unidades reales)
    FreezeGroup freeze;     //!< grupo que lo protege
};

/** @brief La tabla del RANDOMIZE, en orden de declaracion.

    Header-only, como el catalogo de efectos: el arnes sin JUCE y el aplicador
    con APVTS tienen que ver LA MISMA tabla, no dos copias que hoy coinciden.
*/
inline const std::vector<RandomizeTarget>& getRandomizeTargets()
{
    // La intencion musical es la que tenia `ParameterPanel::randomizeParameters()`,
    // transcrita tal cual (mismos extremos) para que el RANDOMIZE suene igual que
    // antes de mudarse aqui. Lo que cambia es que ahora el test comprueba que cada
    // extremo cabe en el rango real del parametro y que ningun id esta de sobra.
    static const std::vector<RandomizeTarget> targets
    {
        // --- banco espectral, morph y unísono (freezeResonator) ---------------
        { IDs::morphX,            0.00f, 1.00f, FreezeGroup::resonator },
        { IDs::morphY,            0.00f, 1.00f, FreezeGroup::resonator },
        { IDs::oscInharmonicity,  0.00f, 0.40f, FreezeGroup::resonator },
        { IDs::oscRoughness,      0.00f, 0.50f, FreezeGroup::resonator },
        { IDs::resonatorParity,   0.20f, 0.80f, FreezeGroup::resonator },
        { IDs::resonatorShift,    0.80f, 1.30f, FreezeGroup::resonator },
        { IDs::resonatorRolloff,  0.50f, 2.80f, FreezeGroup::resonator },
        { IDs::oscExciteNoise,    0.00f, 0.80f, FreezeGroup::resonator },
        { IDs::excitationColor,   0.20f, 0.70f, FreezeGroup::resonator },
        { IDs::impulseMix,        0.00f, 1.00f, FreezeGroup::resonator },
        // 0.3 en la tabla original: el parametro empieza en 0.5, asi que ese
        // extremo nunca fue alcanzable (el sorteo caia fuera del rango y el
        // `setValueNotifyingHost` lo recortaba). La tabla dice ahora lo que el
        // RANDOMIZE podia hacer de verdad, que es lo que el test exige.
        { IDs::resonatorRes,      0.50f, 0.95f, FreezeGroup::resonator },
        { IDs::unisonDetune,      0.00f, 0.05f, FreezeGroup::resonator },
        { IDs::unisonSpread,      0.20f, 0.80f, FreezeGroup::resonator },

        // --- filtro (freezeFilter) -------------------------------------------
        { IDs::filterCutoff,    200.00f, 8000.0f, FreezeGroup::filter },
        { IDs::filterRes,         0.00f,    0.60f, FreezeGroup::filter },

        // --- FX: congelado de filtro a proposito (no tienen boton propio) -----
        // El drive del hueco 1. Se aleatoriza en NORMALIZADO, que es como lo
        // habla el hueco; el rango 0..0.4 es el que tenia el mando viejo.
        //
        // `fxChorusMix` y `fxReverbMix` ESTABIAN AQUI y se han quitado. Los dos
        // estan declarados `notRouted` en ParameterDescriptors.cpp (con los
        // otros nueve mandos planos de FX): al migrar los cuatro huecos al bus,
        // dejo de leerlos el motor, asi que el sorteo los movia sin que suene
        // nada. RANDOMIZE moviendo mandos muertos es peor que no moverlos: el
        // knob da la sensacion de que ha pasado algo que no ha pasado. La tabla
        // solo mete lo que el motor consume, que es lo que
        // ParameterRandomizerTest exige con "ningun parametro de la tabla es
        // notRouted".
        { IDs::fx1Param1,          0.00f, 0.40f, FreezeGroup::filter },

        // --- envolvente de amplitud y nivel (freezeEnvelopes) ---------------
        { IDs::envAttack,         0.001f, 0.50f, FreezeGroup::envelopes },
        { IDs::envDecay,          0.10f,  1.00f, FreezeGroup::envelopes },
        { IDs::envSustain,        0.20f,  0.80f, FreezeGroup::envelopes },
        { IDs::envRelease,        0.10f,  2.00f, FreezeGroup::envelopes },
        { IDs::oscLevel,          0.30f,  0.80f, FreezeGroup::envelopes },
    };

    return targets;
}


} // namespace NEURONiK::State
