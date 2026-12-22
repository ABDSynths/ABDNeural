/*
  ==============================================================================

    PresetSchema.cpp

  ==============================================================================
*/

#include "PresetSchema.h"
#include "PresetMigration.h"
#include "PresetMigrationFx.h"

namespace NEURONiK::Serialization
{
namespace
{
    // Adaptadores: la tabla guarda una sola firma, y estas migraciones no la
    // comparten porque nacieron antes que ella.

    int applyFlatFxToSlotBus (juce::ValueTree& state, const juce::AudioProcessor& processor)
    {
        return migrateFlatFxToSlotBus (state, processor);
    }

    int applyRetireUnknownParameters (juce::ValueTree& state, const juce::AudioProcessor& processor)
    {
        return migratePresetState (state, processor);
    }

    /** insertEnvModRoutes no mira el layout: todo lo que necesita esta en el arbol. */
    int applyEnvModRoutes (juce::ValueTree& state, const juce::AudioProcessor&)
    {
        return insertEnvModRoutes (state);
    }

    // EL ORDEN ES EL CONTRATO, no una cuestion de estilo. El bus de efectos lee
    // los ids planos (`fxSaturation`...) que el limpiado de parametros borraria
    // por no estar en el layout: por eso va PRIMERO. Las rutas ENV van al final
    // porque su comprobacion de idempotencia mira valores ya migrados.
    //
    // Cada fila sube UNA version. Anadir una frontera es anadir una fila y
    // subir `kCurrentPresetSchemaVersion`; el cargador no se toca.
    const PresetSchemaStep kSteps[] = {
        { 1, "fx-bus", &applyFlatFxToSlotBus },
        { 2, "retire-unknown-params", &applyRetireUnknownParameters },
        { 3, "env-routes", &applyEnvModRoutes },
    };

    static_assert ((int) (sizeof (kSteps) / sizeof (kSteps[0]))
                       == kCurrentPresetSchemaVersion - kLegacyPresetSchemaVersion,
                   "cada version del esquema necesita su fila en kSteps");
} // namespace

const juce::Identifier& presetSchemaVersionProperty()
{
    static const juce::Identifier property { "schemaVersion" };
    return property;
}

int readPresetSchemaVersion (const juce::XmlElement& root)
{
    const auto attribute = presetSchemaVersionProperty().toString();
    if (! root.hasAttribute (attribute))
        return kLegacyPresetSchemaVersion;

    const int version = root.getIntAttribute (attribute, 0);
    return version >= kLegacyPresetSchemaVersion ? version : kLegacyPresetSchemaVersion;
}

void stampPresetSchemaVersion (juce::XmlElement& root)
{
    root.setAttribute (presetSchemaVersionProperty().toString(), kCurrentPresetSchemaVersion);
}

int presetSchemaStepCount()
{
    return (int) (sizeof (kSteps) / sizeof (kSteps[0]));
}

const PresetSchemaStep& presetSchemaStep (int index)
{
    jassert (index >= 0 && index < presetSchemaStepCount());
    return kSteps[juce::jlimit (0, presetSchemaStepCount() - 1, index)];
}

int migratePresetToCurrentSchema (juce::ValueTree& state,
                                  const juce::AudioProcessor& processor,
                                  int fromVersion)
{
    if (! state.isValid())
        return 0;

    int applied = 0;

    // Una fila se aplica si su origen es la version del fichero o posterior: un
    // preset v2 ya paso la frontera v1 y solo recorre de la 2 en adelante.
    for (int i = 0; i < presetSchemaStepCount(); ++i)
    {
        const auto& step = presetSchemaStep (i);
        if (step.fromVersion < fromVersion)
            continue;

        step.apply (state, processor);
        ++applied;
    }

    return applied;
}

} // namespace NEURONiK::Serialization
