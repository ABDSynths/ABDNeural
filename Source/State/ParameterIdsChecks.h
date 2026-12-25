/*
  ==============================================================================

    ParameterIdsChecks.h
    FX bus ID composition, compile-time checks against kModDestinationTable,
    and modulation source/destination lookup helpers for ParameterIds.h.

  ==============================================================================
*/

#pragma once

namespace NEURONiK::State
{

//==============================================================================
// LOS IDS DEL BUS POR HUECO, COMPUESTOS Y NO ESCRITOS.

/** Escribe en `out` el id de un hueco y devuelve cuantos caracteres escribio. */
constexpr int composeFxBusId (char* out, int slot, const char* field, int fieldLength) noexcept
{
    int n = 0;
    out[n++] = 'f';
    out[n++] = 'x';

    const int number = slot + 1;

    if (number >= 10)
        out[n++] = static_cast<char> ('0' + (number / 10));

    out[n++] = static_cast<char> ('0' + (number % 10));

    for (int i = 0; i < fieldLength; ++i)
        out[n++] = field[i];

    out[n] = '\0';
    return n + 1;
}

/** `fieldLength` a partir de un literal, sin `strlen` (que no es constexpr). */
constexpr int literalLength (const char* text) noexcept
{
    return *text == '\0' ? 0 : 1 + literalLength (text + 1);
}

static_assert ([&] { char b[32] {}; composeFxBusId (b, 0, "Type", 4);
                      return modDestinationTextIs (b, "fx1Type"); }(),
               "el compositor de ids del bus no compone `fx1Type`");

static_assert ([&] { char b[32] {}; composeFxBusId (b, 0, "Gain", 4);
                      return modDestinationTextIs (b, "fx1Gain"); }(),
               "el compositor de ids del bus no compone `fx1Gain`");

static_assert ([&] { char b[32] {}; composeFxBusId (b, 0, "Mix", 3);
                      return modDestinationTextIs (b, "fx1Mix"); }(),
               "el compositor de ids del bus no compone `fx1Mix`");

static_assert ([&] { char b[32] {};
                      int n = composeFxBusId (b, 0, "Param", 5);
                      b[n - 1] = '1';
                      b[n] = '\0';
                      return modDestinationTextIs (b, "fx1Param1"); }(),
               "el compositor de ids del bus no compone `fx1Param1`");

static_assert ([&] { char b[32] {}; composeFxBusId (b, 1, "Type", 4);
                      return modDestinationTextIs (b, "fx2Type"); }(),
               "el compositor de ids del bus no compone `fx2Type`");

static_assert ([&] { char b[32] {}; composeFxBusId (b, 9, "Type", 4);
                      return modDestinationTextIs (b, "fx10Type"); }(),
               "el compositor de ids del bus no compone `fx10Type` (la rama de dos cifras)");

static_assert ([&] { char b[32] {};
                      int n = composeFxBusId (b, 0, "Param", 5);
                      b[n - 1] = '1';
                      b[n++] = '2';
                      b[n] = '\0';
                      return modDestinationTextIs (b, "fx1Param12"); }(),
               "el compositor de ids del bus no compone `fx1Param12`");

static_assert (kModDestinationTable[0].parameterId == nullptr,
               "destino 0 (Off) no conduce parametro");
static_assert (kModDestinationTable[12].parameterId == nullptr,
               "destino 12 (Filter Env Amt): el parametro se retiro, la etiqueta sigue");

#define ABD_CHECK_MOD_DEST_ID(index, id) \
    static_assert (modDestinationTextIs (kModDestinationTable[index].parameterId, IDs::id), \
                   "destino " #index ": parameterId tiene que ser IDs::" #id)

ABD_CHECK_MOD_DEST_ID ( 1, oscLevel);
ABD_CHECK_MOD_DEST_ID ( 2, oscInharmonicity);
ABD_CHECK_MOD_DEST_ID ( 3, oscRoughness);
ABD_CHECK_MOD_DEST_ID ( 4, morphX);
ABD_CHECK_MOD_DEST_ID ( 5, morphY);
ABD_CHECK_MOD_DEST_ID ( 6, envAttack);
ABD_CHECK_MOD_DEST_ID ( 7, envDecay);
ABD_CHECK_MOD_DEST_ID ( 8, envSustain);
ABD_CHECK_MOD_DEST_ID ( 9, envRelease);
ABD_CHECK_MOD_DEST_ID (10, filterCutoff);
ABD_CHECK_MOD_DEST_ID (11, filterRes);
ABD_CHECK_MOD_DEST_ID (13, filterAttack);
ABD_CHECK_MOD_DEST_ID (14, filterDecay);
ABD_CHECK_MOD_DEST_ID (15, filterSustain);
ABD_CHECK_MOD_DEST_ID (16, filterRelease);
ABD_CHECK_MOD_DEST_ID (17, fx1Param1);
ABD_CHECK_MOD_DEST_ID (18, fxDelayTime);
ABD_CHECK_MOD_DEST_ID (19, fxDelayFeedback);
ABD_CHECK_MOD_DEST_ID (20, resonatorParity);
ABD_CHECK_MOD_DEST_ID (21, resonatorShift);
ABD_CHECK_MOD_DEST_ID (22, resonatorRolloff);
ABD_CHECK_MOD_DEST_ID (23, oscExciteNoise);
ABD_CHECK_MOD_DEST_ID (24, excitationColor);
ABD_CHECK_MOD_DEST_ID (25, impulseMix);
ABD_CHECK_MOD_DEST_ID (26, resonatorRes);
ABD_CHECK_MOD_DEST_ID (27, unisonDetune);
ABD_CHECK_MOD_DEST_ID (28, morphZ);
ABD_CHECK_MOD_DEST_ID (29, morphZ2);
ABD_CHECK_MOD_DEST_ID (30, morphZ3);

#undef ABD_CHECK_MOD_DEST_ID

/** @brief Modulation destinations in preset-index order (see ModDestination). */
inline const std::vector<ModDestination>& getModDestinationTable()
{
    static const std::vector<ModDestination> table (std::begin (kModDestinationTable),
                                                     std::end (kModDestinationTable));
    return table;
}

/** @brief Los nombres de las fuentes de modulacion, en su indice de choice. */
inline const std::vector<const char*>& getModSourceNames()
{
    static const std::vector<const char*> names {
        "Off", "LFO 1", "LFO 2", "Pitch Bend", "Mod Wheel", "Aftertouch",
        "ENV 1", "ENV 2" };   // ENV 1 y ENV 2 al FINAL: anadir en medio re-mapearia presets

    return names;
}

/** @brief El indice de una fuente por su NOMBRE, o -1 si no esta. */
inline int indexOfModSource (const char* name)
{
    const auto& names = getModSourceNames();

    for (std::size_t i = 0; i < names.size(); ++i)
    {
        const char* a = names[i];
        const char* b = name;

        while (*a != 0 && *a == *b) { ++a; ++b; }

        if (*a == 0 && *b == 0)
            return static_cast<int> (i);
    }

    return -1;
}

} // namespace NEURONiK::State
