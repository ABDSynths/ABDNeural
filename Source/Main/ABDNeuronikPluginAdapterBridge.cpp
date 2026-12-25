/*
  ==============================================================================

    ABDNeuronikPluginAdapterBridge.cpp
    State serialization, WebUI bridge dispatch, and telemetry JSON builders
    for ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace NEURONiK::Plugin
{

std::string ABDNeuronikPluginAdapter::serializeStateJson() const
{
    std::ostringstream os;
    os << "{\"params\":{";
    const auto descs = NEURONiK::State::getParamDescriptors();
    for (std::size_t i = 0; i < descs.size(); ++i)
    {
        if (i > 0) os << ',';
        os << '"' << detail::jsonEscape(descs[i].key) << "\":" << params.getPlain(i);
    }
    os << "},\"modelPaths\":[";
    for (int i = 0; i < 4; ++i)
    {
        if (i > 0) os << ',';
        os << '"' << detail::jsonEscape(modelPaths[static_cast<std::size_t>(i)]) << '"';
    }
    os << "],\"preset\":\"" << detail::jsonEscape(currentPresetName) << "\"}";
    return os.str();
}

bool ABDNeuronikPluginAdapter::deserializeStateJson(std::string_view jsonText)
{
    try
    {
        const auto root = choc::json::parse(jsonText);
        if (!root.isObject()) return false;

        if (root.hasObjectMember("params") && root["params"].isObject())
        {
            const auto pObj = root["params"];
            const auto descs = NEURONiK::State::getParamDescriptors();
            for (std::size_t i = 0; i < descs.size(); ++i)
            {
                if (pObj.hasObjectMember(descs[i].key))
                {
                    const float v = static_cast<float>(pObj[descs[i].key].getWithDefault<double>(descs[i].defaultValue));
                    params.setPlain(i, v);
                }
            }
        }

        if (root.hasObjectMember("modelPaths") && root["modelPaths"].isArray())
        {
            const auto arr = root["modelPaths"];
            for (std::uint32_t i = 0; i < std::min<std::uint32_t>(4u, arr.size()); ++i)
            {
                const auto pathStr = std::string(arr[i].getWithDefault<std::string_view>(""));
                if (!pathStr.empty())
                    loadModelFileIntoSlot(detail::fs::path(pathStr), static_cast<int>(i));
            }
        }

        if (root.hasObjectMember("preset"))
            currentPresetName = std::string(root["preset"].getWithDefault<std::string_view>("Init"));

        handleSpecialParamSideEffects("engineType", params.getPlain("engineType"));
        applyAllFxSlotTypes();
        paramsDirty.store(true, std::memory_order_release);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::string ABDNeuronikPluginAdapter::handleCustomBridgeCall(std::string_view method, std::string_view argsJson)
{
    if (method != "nativeEvent")
        return "{}";

    detail::writeDryDiagLog("nativeEvent", std::string(argsJson));

    try
    {
        const auto msg = choc::json::parse(argsJson);
        if (!msg.isObject()) return "{}";

        const auto action = std::string(msg["action"].getWithDefault<std::string_view>(""));

        if (action == "requestState")
        {
            return "{\"events\":["
                + buildSyncAllParamsJson() + ","
                + buildModelsStateJson() + ","
                + buildPresetListJson() + ","
                + buildMidiNoteStateJson()
                + "]}";
        }

        if (action == "parameterChanged")
        {
            const auto id = std::string(msg["id"].getWithDefault<std::string_view>(""));
            const int idx = params.findIndex(id);
            if (idx >= 0)
            {
                const float norm = static_cast<float>(msg["value"].getWithDefault<double>(0.0));
                const float plain = params.denormalize(static_cast<std::size_t>(idx), norm);
                params.setPlain(static_cast<std::size_t>(idx), plain);
                handleSpecialParamSideEffects(id, plain);
                paramsDirty.store(true, std::memory_order_release);
            }
            return "{}";
        }

        if (action == "listPresets")
            return buildPresetListJson();

        if (action == "loadPreset")
        {
            const auto name = std::string(msg["name"].getWithDefault<std::string_view>(""));
            std::string safeName;
            if (!detail::sanitizePresetName(name, safeName))
                return buildPresetErrorJson("loadPreset", "rejected preset name: " + name);
            if (!loadPresetByName(safeName))
                return buildPresetErrorJson("loadPreset", "preset not found: " + safeName);

            return "{\"events\":["
                + buildSyncAllParamsJson() + ","
                + buildModelsStateJson() + ","
                + buildPresetListJson()
                + "]}";
        }

        if (action == "savePreset")
        {
            const auto name = std::string(msg["name"].getWithDefault<std::string_view>(""));
            std::string safeName;
            if (!detail::sanitizePresetName(name, safeName))
                return buildPresetErrorJson("savePreset", "rejected preset name: " + name);
            if (!savePresetByName(safeName))
                return buildPresetErrorJson("savePreset", "failed to save preset: " + safeName);
            return buildPresetListJson();
        }

        if (action == "loadModel")
        {
            const int slot = msg["slot"].getWithDefault<int>(-1);
            if (slot < 0 || slot >= 4)
                return buildModelErrorJson(slot, "invalid model slot");
            const detail::fs::path chosen = detail::openModelFileDialog(detail::getModelsDir());
            if (chosen.empty())
                return "{}";
            if (!loadModelFileIntoSlot(chosen, slot))
                return buildModelErrorJson(slot, "failed to load model: " + chosen.filename().string());
            return buildModelsStateJson();
        }

        if (action == "midiNoteOn")
        {
            const int note = msg["note"].getWithDefault<int>(60);
            const float vel = static_cast<float>(msg["velocity"].getWithDefault<double>(0.8));
            noteOn(note, vel, 0.0f);
            return buildMidiNoteStateJson();
        }
        if (action == "midiNoteOff")
        {
            const int note = msg["note"].getWithDefault<int>(60);
            noteOff(note);
            return buildMidiNoteStateJson();
        }
        if (action == "midiPitchBend")
        {
            const float val = std::clamp(static_cast<float>(msg["value"].getWithDefault<double>(0.0)), -1.0f, 1.0f);
            lastPitchBend = val;
            const int val14 = std::clamp(static_cast<int>(std::lround((val + 1.0f) * 8191.5f)), 0, 16383);
            midiQueue.push(dsp::MidiMessage::pitchWheel(getConfiguredMidiChannel(), val14));
            return "{}";
        }
        if (action == "midiModWheel")
        {
            const float val = std::clamp(static_cast<float>(msg["value"].getWithDefault<double>(0.0)), 0.0f, 1.0f);
            lastModWheel = val;
            midiQueue.push(dsp::MidiMessage::controllerEvent(getConfiguredMidiChannel(), 1, static_cast<int>(std::lround(val * 127.0f))));
            return "{}";
        }
        if (action == "midiPanic")
        {
            allNotesOff();
            reset();
            return buildMidiNoteStateJson();
        }
    }
    catch (...)
    {
    }
    return "{}";
}

std::string ABDNeuronikPluginAdapter::getTelemetryJson() const
{
    auto* eng = activeEnginePtr.load(std::memory_order_acquire);
    if (eng == nullptr) return "{}";

    float spectral[64] {};
    eng->getSpectralData(spectral);

    float envAmp = 0.0f, envFlt = 0.0f;
    eng->getEnvelopeLevels(envAmp, envFlt);

    const float lfo1 = eng->getLfoValue(0);
    const float lfo2 = eng->getLfoValue(1);

    constexpr int kModTargets = static_cast<int>(NEURONiK::State::kModDestinationCount);
    float modVals[kModTargets] {};
    eng->getModulationValues(modVals, kModTargets);

    const std::uint64_t seq = ++telemetrySeq;

    std::ostringstream os;
    os << "{\"action\":\"telemetryFrame\",\"seq\":" << seq << ",\"spectral\":[";
    for (int i = 0; i < 64; ++i)
    {
        if (i > 0) os << ',';
        os << spectral[i];
    }
    os << "],\"envelopes\":[" << envAmp << ',' << envFlt << "]";
    os << ",\"lfos\":[" << lfo1 << ',' << lfo2 << "]";
    os << ",\"modulation\":[";
    for (int i = 0; i < kModTargets; ++i)
    {
        if (i > 0) os << ',';
        os << modVals[i];
    }
    os << "],\"morph\":[" << params.getPlain("morphX") << ',' << params.getPlain("morphY") << "]}";
    return os.str();
}

} // namespace NEURONiK::Plugin
