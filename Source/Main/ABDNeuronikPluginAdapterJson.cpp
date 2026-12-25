/*
  ==============================================================================

    ABDNeuronikPluginAdapterJson.cpp
    JSON event payload builders for ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include <algorithm>
#include <sstream>
#include <vector>

namespace NEURONiK::Plugin
{

std::string ABDNeuronikPluginAdapter::buildSyncAllParamsJson() const
{
    std::ostringstream os;
    const auto descs = NEURONiK::State::getParamDescriptors();
    os << "{\"action\":\"syncAllParams\",\"version\":1,\"parameterCount\":" << descs.size() << ",\"parameters\":[";
    for (std::size_t i = 0; i < descs.size(); ++i)
    {
        if (i > 0) os << ',';
        const float norm = params.getNormalized(i);
        const float real = params.getPlain(i);
        os << "{\"id\":\"" << detail::jsonEscape(descs[i].key)
           << "\",\"value\":" << norm
           << ",\"real\":" << real
           << ",\"text\":\"" << real << "\"}";
    }
    os << "]}";
    return os.str();
}

std::string ABDNeuronikPluginAdapter::buildModelsStateJson() const
{
    std::ostringstream os;
    os << "{\"action\":\"modelsState\",\"slots\":[";
    for (int s = 0; s < 4; ++s)
    {
        if (s > 0) os << ',';
        const auto& m = loadedModels[static_cast<std::size_t>(s)];
        os << "{\"slot\":" << s
           << ",\"name\":\"" << detail::jsonEscape(modelNames[static_cast<std::size_t>(s)])
           << "\",\"isValid\":" << (m.isValid ? "true" : "false")
           << ",\"amplitudes\":[";
        for (int p = 0; p < 64; ++p)
        {
            if (p > 0) os << ',';
            os << m.amplitudes[static_cast<std::size_t>(p)];
        }
        os << "],\"frequencyOffsets\":[";
        for (int p = 0; p < 64; ++p)
        {
            if (p > 0) os << ',';
            os << m.frequencyOffsets[static_cast<std::size_t>(p)];
        }
        os << "]}";
    }
    os << "]}";
    return os.str();
}

std::string ABDNeuronikPluginAdapter::buildPresetListJson() const
{
    std::vector<std::string> names;
    std::error_code ec;
    for (const auto& entry : detail::fs::directory_iterator(detail::getPresetsDir(), ec))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".neuronikpreset")
            names.push_back(entry.path().stem().string());
    }
    std::sort(names.begin(), names.end());

    std::ostringstream os;
    os << "{\"action\":\"presetList\",\"presets\":[";
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        if (i > 0) os << ',';
        os << '"' << detail::jsonEscape(names[i]) << '"';
    }
    os << "],\"current\":\"" << detail::jsonEscape(currentPresetName) << "\"}";
    return os.str();
}

std::string ABDNeuronikPluginAdapter::buildMidiNoteStateJson() const
{
    std::ostringstream os;
    os << "{\"action\":\"midiNoteState\",\"held\":[";
    bool first = true;
    for (int n = 0; n < 128; ++n)
    {
        if (heldNotes[static_cast<std::size_t>(n)])
        {
            if (!first) os << ',';
            first = false;
            os << n;
        }
    }
    os << "],\"pitchBend\":" << lastPitchBend << ",\"modWheel\":" << lastModWheel << "}";
    return os.str();
}

std::string ABDNeuronikPluginAdapter::buildPresetErrorJson(std::string_view op, std::string_view detailMsg)
{
    return "{\"action\":\"presetError\",\"operation\":\"" + detail::jsonEscape(op) + "\",\"detail\":\"" + detail::jsonEscape(detailMsg) + "\"}";
}

std::string ABDNeuronikPluginAdapter::buildModelErrorJson(int slot, std::string_view detailMsg)
{
    return "{\"action\":\"modelError\",\"slot\":" + std::to_string(slot) + ",\"detail\":\"" + detail::jsonEscape(detailMsg) + "\"}";
}

} // namespace NEURONiK::Plugin
