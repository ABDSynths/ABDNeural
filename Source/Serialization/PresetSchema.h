/*
  ==============================================================================

    PresetSchema.h
    Created: 10 Dec 2026
    Description: Version del formato .neuronikpreset y su tabla de migraciones.

                 El formato nacio sin version. Cada cambio (bus de efectos,
                 parametros retirados, rutas ENV) se aplicaba en el codigo de
                 carga, en un orden que habia que recordar. Un fichero no decia
                 por que frontera habia pasado, asi que una migracion nueva
                 corria tambien sobre presets que ya la llevaban.

                 Aqui cada frontera es una FILA de una tabla (version de origen
                 -> funcion). El cargador lee `schemaVersion` de la raiz del
                 fichero y aplica solo las filas que le faltan, en orden. Un
                 fichero sin el atributo es la version 1 (la de siempre) y
                 recorre la tabla entera.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace NEURONiK::Serialization
{

/** Primera version conocida: los ficheros escritos antes de existir el atributo. */
inline constexpr int kLegacyPresetSchemaVersion = 1;

/** Version que escribe esta build; un fichero guardado aqui no necesita migrarse. */
inline constexpr int kCurrentPresetSchemaVersion = 4;

/** Nombre del atributo en la raiz del preset ("schemaVersion"). */
const juce::Identifier& presetSchemaVersionProperty();

/**
 * @brief Version del fichero.
 * @details Sin atributo (v1) o con un valor menor que la legacy, devuelve
 *          `kLegacyPresetSchemaVersion`. Un valor posterior a la version actual
 *          se devuelve tal cual: el preset viene de una build mas nueva.
 */
int readPresetSchemaVersion (const juce::XmlElement& root);

/** Escribe en la raiz XML del preset la version actual. */
void stampPresetSchemaVersion (juce::XmlElement& root);

/** Una frontera del formato: sube un preset de `fromVersion` a `fromVersion + 1`. */
struct PresetSchemaStep
{
    int fromVersion;
    const char* id;                       // nombre estable, para el log y los tests
    int (*apply) (juce::ValueTree&, const juce::AudioProcessor&);
};

int presetSchemaStepCount();
const PresetSchemaStep& presetSchemaStep (int index);

/**
 * @brief Aplica al estado todas las fronteras que le faltan, en orden de tabla.
 * @details Una version posterior a la actual no se toca: leer un preset de una
 *          build mas nueva con lo que esta build sabe es mejor que degradarlo a
 *          ciegas (las claves que no conoce se conservan y el limpiado de
 *          parametros retirados no las toca por no ser del layout).
 * @returns el numero de fronteras aplicadas.
 */
int migratePresetToCurrentSchema (juce::ValueTree& state,
                                  const juce::AudioProcessor& processor,
                                  int fromVersion);

} // namespace NEURONiK::Serialization
