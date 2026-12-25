/*
  ==============================================================================

    ABDNeuronikPluginAdapterModelJson.cpp
    JSON deserialization for .neuronikmodel files.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace NEURONiK::Plugin::detail
{

bool loadModelFromJsonFile(const fs::path& p, NEURONiK::Common::SpectralModel& out)
{
    const std::string text = readFileText(p);
    if (text.empty()) return false;

    try
    {
        const auto root = choc::json::parse(text);
        if (!root.isObject()) return false;

        out = NEURONiK::Common::SpectralModel{};

        auto readArray64 = [](const choc::value::ValueView& arr, std::array<float, 64>& dst)
        {
            if (!arr.isArray()) return;
            const auto n = std::min<std::uint32_t>(64u, arr.size());
            for (std::uint32_t i = 0; i < n; ++i)
                dst[i] = static_cast<float>(arr[i].getWithDefault<double>(0.0));
        };

        if (root.hasObjectMember("amplitudes"))
            readArray64(root["amplitudes"], out.amplitudes);
        if (root.hasObjectMember("frequencyOffsets"))
            readArray64(root["frequencyOffsets"], out.frequencyOffsets);

        out.frameCount = std::clamp(root["frameCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxFrames);
        out.frameSpanHz = static_cast<float>(root["frameSpanHz"].getWithDefault<double>(0.0));
        if (root["gridFixed"].isBool())
            out.gridFixed = root["gridFixed"].getWithDefault<bool>(false);
        else
            out.gridFixed = root["gridFixed"].getWithDefault<double>(0.0) > 0.5;
        if (root["offsetsTranspose"].isBool())
            out.offsetsTranspose = root["offsetsTranspose"].getWithDefault<bool>(false);
        else
            out.offsetsTranspose = root["offsetsTranspose"].getWithDefault<double>(0.0) > 0.5;
        out.offsetRootHz = static_cast<float>(root["offsetRootHz"].getWithDefault<double>(0.0));

        if (root.hasObjectMember("extraAmps") && root["extraAmps"].isArray())
        {
            const auto frames = root["extraAmps"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), frames.size());
            for (std::uint32_t f = 0; f < n; ++f)
                readArray64(frames[f], out.extraAmps[f]);
        }
        if (root.hasObjectMember("extraOffsets") && root["extraOffsets"].isArray())
        {
            const auto frames = root["extraOffsets"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), frames.size());
            for (std::uint32_t f = 0; f < n; ++f)
                readArray64(frames[f], out.extraOffsets[f]);
        }
        if (root.hasObjectMember("extraF0") && root["extraF0"].isArray())
        {
            const auto arr = root["extraF0"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), arr.size());
            for (std::uint32_t f = 0; f < n; ++f)
                out.extraF0[f] = static_cast<float>(arr[f].getWithDefault<double>(0.0));
        }

        out.layerCount = std::clamp(root["layerCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxLayers);
        if (root.hasObjectMember("layerWeights") && root["layerWeights"].isArray())
        {
            const auto arr = root["layerWeights"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
                out.layerWeights[l] = static_cast<float>(arr[l].getWithDefault<double>(1.0));
        }
        if (root.hasObjectMember("layerNames") && root["layerNames"].isArray())
        {
            const auto arr = root["layerNames"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
                out.setLayerNameAt(static_cast<int>(l), std::string(arr[l].getWithDefault<std::string_view>("")));
        }
        if (root.hasObjectMember("extraLayers") && root["extraLayers"].isArray())
        {
            const auto arr = root["extraLayers"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers - 1), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
            {
                const auto layerObj = arr[l];
                if (!layerObj.isObject()) continue;
                auto& dst = out.extraLayers[l];
                dst.frameCount = std::clamp(layerObj["frameCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxFrames);
                if (layerObj.hasObjectMember("amplitudes") && layerObj["amplitudes"].isArray())
                {
                    const auto frames = layerObj["amplitudes"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), frames.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        readArray64(frames[f], dst.amplitudes[f]);
                }
                if (layerObj.hasObjectMember("frequencyOffsets") && layerObj["frequencyOffsets"].isArray())
                {
                    const auto frames = layerObj["frequencyOffsets"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), frames.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        readArray64(frames[f], dst.frequencyOffsets[f]);
                }
                if (layerObj.hasObjectMember("f0") && layerObj["f0"].isArray())
                {
                    const auto f0s = layerObj["f0"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), f0s.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        dst.f0[f] = static_cast<float>(f0s[f].getWithDefault<double>(0.0));
                }
            }
        }

        out.isValid = true;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

} // namespace NEURONiK::Plugin::detail
