/*
  ==============================================================================

    PresetSchemaVersionTest.cpp
    Created: 10 Dec 2026
    Description: Version del .neuronikpreset y tabla de migraciones.

                 Comprueba lo que la version tiene que garantizar:

                 - un preset guardado declara la version actual;
                 - ida y vuelta: guardar, cargar y volver a guardar devuelve el
                   mismo estado y la misma version (no hay pasos de mas);
                 - un preset legacy (sin atributo) sube todas las fronteras de la
                   tabla, una sola vez y en orden, y al re-guardar queda sellado;
                 - un preset de una version futura no se degrada.

                 Solo usa ficheros temporales. Construir un PresetManager crea
                 Documents/NEURONiK/Presets si falta, como ya documenta
                 PresetRoundTripTest.

  ==============================================================================
*/

#include "../Source/Serialization/PresetManager.h"
#include "../Source/Serialization/PresetSchema.h"
#include "../Source/Serialization/PresetMigration.h"
#include "../Source/State/ParameterDefinitions.h"
#include "../Source/State/ParameterDescriptors.h"

#include <iostream>

namespace
{
    using namespace NEURONiK;
    using namespace NEURONiK::State;

    int failures = 0;

    void check (bool condition, const juce::String& description)
    {
        if (condition)
        {
            std::cout << "  [ok]   " << description << '\n';
            return;
        }

        std::cout << "  [FAIL] " << description << '\n';
        ++failures;
    }

    void checkClose (float actual, float expected, const juce::String& description)
    {
        check (std::abs (actual - expected) < 1.0e-4 * juce::jmax (1.0f, std::abs (expected)),
               description + " (got " + juce::String (actual, 5) + ")");
    }

    void setReal (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
    {
        if (auto* parameter = apvts.getParameter (id))
            parameter->setValueNotifyingHost (parameter->getNormalisableRange().convertTo0to1 (value));
    }

    float readReal (juce::AudioProcessorValueTreeState& apvts, const juce::String& id)
    {
        const auto* value = apvts.getRawParameterValue (id);
        return value != nullptr ? value->load() : -1.0f;
    }

    int fileSchemaVersion (const juce::File& file)
    {
        auto xml = juce::parseXML (file);
        return xml != nullptr ? Serialization::readPresetSchemaVersion (*xml) : -1;
    }

    int countChildrenWithId (const juce::File& file, const juce::String& id)
    {
        auto xml = juce::parseXML (file);
        if (xml == nullptr)
            return -1;

        int count = 0;
        for (int i = 0; i < xml->getNumChildElements(); ++i)
            if (xml->getChildElement (i)->getStringAttribute ("id") == id)
                ++count;

        return count;
    }

    /** Canonical text of the parameter values, so two states compare exactly. */
    juce::String canonicalParameterState (juce::AudioProcessorValueTreeState& apvts)
    {
        const auto tree = apvts.copyState();
        juce::StringArray entries;

        for (int i = 0; i < tree.getNumChildren(); ++i)
        {
            const auto child = tree.getChild (i);
            if (! child.hasType ("PARAM"))
                continue;

            entries.add (child.getProperty ("id").toString()
                             + "=" + child.getProperty ("value").toString());
        }

        entries.sort (true);
        return entries.joinIntoString ("|");
    }
}

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceInitialiser;

    auto layout = createLayoutApvts();
    auto& apvts = *layout.apvts;
    Serialization::PresetManager presetManager (apvts);

    auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("NEURONiK_PresetSchemaVersion");
    directory.createDirectory();

    std::cout << "NEURONiK preset schema version\n";

    // --- 1. La tabla cubre cada version, sin huecos ni filas de mas ----------
    std::cout << "\nMigration table\n";

    {
        check (Serialization::kCurrentPresetSchemaVersion > Serialization::kLegacyPresetSchemaVersion,
               "the current version is newer than the legacy one");
        check (Serialization::presetSchemaStepCount()
                   == Serialization::kCurrentPresetSchemaVersion - Serialization::kLegacyPresetSchemaVersion,
               "there is exactly one step per version boundary");

        bool contiguous = true;
        bool ordered = true;
        for (int i = 0; i < Serialization::presetSchemaStepCount(); ++i)
        {
            const auto& step = Serialization::presetSchemaStep (i);
            contiguous = contiguous
                         && step.fromVersion == Serialization::kLegacyPresetSchemaVersion + i;
            ordered = ordered
                      && (i == 0 || step.fromVersion > Serialization::presetSchemaStep (i - 1).fromVersion);
        }

        check (contiguous, "every step upgrades from the version before it");
        check (ordered, "the table is ordered by version");

        const auto& first = Serialization::presetSchemaStep (0);
        check (juce::String (first.id) == "fx-bus",
               "the first boundary is the fx bus, so it reads the flat ids before they are dropped");
    }

    // --- 2. El fichero guardado declara la version actual ---------------------
    std::cout << "\nSave stamps the version\n";

    auto file = directory.getChildFile ("Stamped" + Serialization::PresetManager::presetExtension);

    setReal (apvts, IDs::masterLevel, 0.4f);
    setReal (apvts, IDs::filterCutoff, 800.0f);
    presetManager.savePresetToFile (file);

    check (fileSchemaVersion (file) == Serialization::kCurrentPresetSchemaVersion,
           "a saved preset carries schemaVersion = current");

    // --- 3. Ida y vuelta -------------------------------------------------------
    std::cout << "\nRound trip\n";

    const auto savedState = canonicalParameterState (apvts);

    setReal (apvts, IDs::masterLevel, 0.1f);
    setReal (apvts, IDs::filterCutoff, 120.0f);
    presetManager.loadPresetFromFile (file);

    check (canonicalParameterState (apvts) == savedState,
           "loading a current preset restores exactly the saved parameter state");
    checkClose (readReal (apvts, IDs::masterLevel), 0.4f, "masterLevel came back");
    checkClose (readReal (apvts, IDs::filterCutoff), 800.0f, "filterCutoff came back");

    // Re-guardar el preset recien cargado no puede moverlo: si la tabla se
    // aplicara a un fichero ya al dia, la segunda vuelta cambiaria el estado.
    presetManager.savePresetToFile (file);
    check (fileSchemaVersion (file) == Serialization::kCurrentPresetSchemaVersion,
           "re-saving a current preset keeps the current version");
    check (canonicalParameterState (apvts) == savedState,
           "saving after loading leaves the in-memory state untouched");

    setReal (apvts, IDs::masterLevel, 0.05f);
    presetManager.loadPresetFromFile (file);
    check (canonicalParameterState (apvts) == savedState,
           "the file written by the second save loads back to the same state");
    check (countChildrenWithId (file, "harmMix") == 0,
           "the round trip does not resurrect retired ids");

    // --- 4. La migracion es un no-op en la version actual ---------------------
    std::cout << "\nCurrent version needs no step\n";

    {
        auto current = apvts.copyState();
        const auto before = current.createCopy();

        const int applied = Serialization::migratePresetToCurrentSchema (
            current, *layout.processor, Serialization::kCurrentPresetSchemaVersion);

        check (applied == 0, "a current state applies no migration step");
        check (current.isEquivalentTo (before),
               "and the state comes out identical");
    }

    // --- 5. Un preset legacy sube todas las fronteras -------------------------
    std::cout << "\nLegacy preset migrates to current\n";

    auto legacyFile = directory.getChildFile ("Legacy" + Serialization::PresetManager::presetExtension);

    {
        setReal (apvts, IDs::masterLevel, 0.65f);
        setReal (apvts, IDs::filterRes, 0.3f);

        auto xml = apvts.copyState().createXml();
        xml->removeAttribute (Serialization::presetSchemaVersionProperty().toString());

        auto* retired = xml->createNewChildElement ("PARAM");
        retired->setAttribute ("id", "harmMix");
        retired->setAttribute ("value", "0.5");

        check (xml->writeTo (legacyFile), "the legacy preset (no schemaVersion) was written");
    }

    check (fileSchemaVersion (legacyFile) == Serialization::kLegacyPresetSchemaVersion,
           "a file without the attribute reads as version 1");

    {
        auto legacyXml = juce::parseXML (legacyFile);
        auto legacy = juce::ValueTree::fromXml (*legacyXml);
        const int applied = Serialization::migratePresetToCurrentSchema (
            legacy, *layout.processor, Serialization::readPresetSchemaVersion (*legacyXml));

        check (applied == Serialization::presetSchemaStepCount(),
               "a legacy state walks the whole table");
        check (legacy.getChildWithProperty ("id", "harmMix").getProperty ("value").isVoid(),
               "and the retired id is gone after the migration");
    }

    setReal (apvts, IDs::masterLevel, 0.2f);
    presetManager.loadPresetFromFile (legacyFile);

    checkClose (readReal (apvts, IDs::masterLevel), 0.65f, "known values of a legacy preset apply");
    check (apvts.getParameter ("harmMix") == nullptr,
           "the removed harmMix is not resurrected");
    check (canonicalParameterState (apvts).isNotEmpty(),
           "the migrated state has parameters");

    presetManager.savePresetToFile (legacyFile);
    check (fileSchemaVersion (legacyFile) == Serialization::kCurrentPresetSchemaVersion,
           "re-saving a migrated preset stamps the current version");
    check (countChildrenWithId (legacyFile, "harmMix") == 0,
           "and does not write the dead id back");

    // --- 6. Un preset de una build futura no se degrada ----------------------
    std::cout << "\nFuture version is left alone\n";

    {
        auto future = apvts.copyState();

        juce::ValueTree marker ("PARAM");
        marker.setProperty ("id", "parameterFromTheFuture", nullptr);
        marker.setProperty ("value", 0.5, nullptr);
        future.appendChild (marker, nullptr);

        const auto before = future.createCopy();
        const int applied = Serialization::migratePresetToCurrentSchema (
            future, *layout.processor, Serialization::kCurrentPresetSchemaVersion + 1);

        check (applied == 0, "a newer schema applies no migration step");
        check (future.isEquivalentTo (before),
               "and its unknown parameter survives untouched");
    }

    directory.deleteRecursively();

    std::cout << '\n' << (failures == 0 ? "All checks passed." : "Checks failed.") << '\n';
    return failures == 0 ? 0 : 1;
}
