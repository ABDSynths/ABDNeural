/*
  ==============================================================================

    FxCatalogueDefaults.h
    Default physical FX chain values, parameter normalization helpers, and
    compile-time bus dimension checks for FxCatalogue.h.

  ==============================================================================
*/

#pragma once

namespace NEURONiK::DSP
{

inline constexpr float kFisicos[kFxBusSlots][kFxBusParams] = {
    { 2.0f },                              // saturacion: drive
    { 1.0f, 0.2f },                        // coro: 1 Hz, 0.2
    { 0.3f, 0.4f },                        // retardo: 0.3 s, 0.4
    { 0.5f, 0.5f, 1.0f, 0.0f }             // reverb: size, damping, width, levels
};

/**
    El retardo por defecto del hueco 3, en SEGUNDOS, y con el hueco al que
    pertenece.
*/
constexpr float fxDefaultSlotDelaySeconds (int slot) noexcept
{
    if (slot != 2)
        return 0.0f;

    return kFisicos[2][0];
}

/**
    El mando `param` (base 0) del hueco `slot` con su valor POR DEFECTO, ya
    NORMALIZADO 0..1. Es lo que declara el APVTS y lo que lleva un preset nuevo.
*/
inline float fxDefaultSlotParam (int slot, int param) noexcept
{
    const auto* row = fxNeuronikDefaultRow (slot);

    if (row == nullptr || row->params == nullptr)
        return 0.5f;

    if (param < 0 || param >= kFxBusParams)
        return 0.5f;

    if (param >= row->numParams)
        return 0.5f;

    return abd::dsp::fxNormalise (row->params[param], kFisicos[slot][param]);
}

/**
    La mezcla por defecto de un hueco: la del BUS del hueco, no la del motor.
*/
inline float fxDefaultSlotMix (int slot) noexcept
{
    static constexpr float kPorHueco[kFxBusSlots] = { 0.0f, 0.0f, 0.5f, 0.0f };
    return (slot >= 0 && slot < kFxBusSlots) ? kPorHueco[slot] : 0.0f;
}

/**
    El ancho del bus de la pagina, frente a lo que pide el catalogo de verdad.
*/
inline int fxWidestParamCount() noexcept
{
    int widest = 0;

    for (int i = 1; i <= fxNeuronikCatalogueSize(); ++i)
    {
        const auto entry = fxNeuronikEffectAt (i);

        if (entry.effect != nullptr && entry.effect->numParams > widest)
            widest = entry.effect->numParams;
    }

    return widest;
}

static_assert (kFxBusSlots == abd::dsp::kFxNumSlots,
               "el bus tiene un hueco mas o menos de los que tiene el motor");
static_assert (kFxBusParams <= abd::dsp::kFxMaxParams,
               "el bus es mas ancho que lo que el motor acepta");

} // namespace NEURONiK::DSP
