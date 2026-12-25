/*
  ==============================================================================

    ABDNeuronikPluginAdapterStorage.cpp
    Model and preset loading/saving for ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include <fstream>

namespace NEURONiK::Plugin
{

void ABDNeuronikPluginAdapter::loadDefaultModels()
{
    const detail::fs::path modelsDir = detail::getModelsDir();
    const detail::fs::path repoDir = detail::findRepoAssetsModelsDir();
    const char* defaults[4] = {
        "CZ-BASS1.neuronikmodel",
        "CZ-HAMOG.neuronikmodel",
        "CZ-PAD1.neuronikmodel",
        "CZ-SWEP1.neuronikmodel",
    };
    for (int i = 0; i < 4; ++i)
    {
        detail::fs::path p = modelsDir / defaults[i];
        std::error_code ec;
        if (!detail::fs::exists(p, ec) && !repoDir.empty())
            p = repoDir / defaults[i];
        if (detail::fs::exists(p, ec))
            loadModelFileIntoSlot(p, i);
    }
}

bool ABDNeuronikPluginAdapter::loadModelFileIntoSlot(const std::filesystem::path& p, int slot)
{
    if (slot < 0 || slot >= 4) return false;
    NEURONiK::Common::SpectralModel model;
    if (!detail::loadModelFromJsonFile(p, model))
        return false;

    loadedModels[static_cast<std::size_t>(slot)] = model;
    modelPaths[static_cast<std::size_t>(slot)] = p.string();
    modelNames[static_cast<std::size_t>(slot)] = p.stem().string();
    neuronikEngine->loadModel(model, slot);
    neurotikEngine->loadModel(model, slot);
    return true;
}

bool ABDNeuronikPluginAdapter::loadPresetByName(const std::string& name)
{
    detail::fs::path file = detail::getPresetsDir() / (name + ".neuronikpreset");
    std::error_code ec;
    if (!detail::fs::exists(file, ec))
    {
        const auto repoDir = detail::findRepoAssetsModelsDir();
        if (!repoDir.empty())
            file = repoDir / (name + ".neuronikpreset");
    }
    const std::string text = detail::readFileText(file);
    if (text.empty()) return false;

    if (text.front() == '{')
    {
        if (!deserializeStateJson(text)) return false;
        currentPresetName = name;
        return true;
    }

    const auto rootOpen = text.find("<Parameters");
    if (rootOpen != std::string::npos)
    {
        const auto rootClose = text.find('>', rootOpen);
        if (rootClose != std::string::npos)
        {
            const std::string_view headerTag(text.data() + rootOpen, rootClose - rootOpen + 1);
            const std::string modelsDirStr = detail::getModelsDir().generic_string();
            for (int i = 0; i < 4; ++i)
            {
                std::string mp = detail::extractXmlAttr(headerTag, "modelPath" + std::to_string(i));
                if (!mp.empty())
                {
                    const std::string marker = "{{FACTORY_MODELS}}";
                    std::size_t pos = 0;
                    while ((pos = mp.find(marker, pos)) != std::string::npos)
                    {
                        mp.replace(pos, marker.size(), modelsDirStr);
                        pos += modelsDirStr.size();
                    }
                    loadModelFileIntoSlot(detail::fs::path(mp), i);
                }
            }
        }
    }

    std::size_t cursor = 0;
    while ((cursor = text.find("<PARAM", cursor)) != std::string::npos)
    {
        const auto end = text.find('>', cursor);
        if (end == std::string::npos) break;
        const std::string_view tag(text.data() + cursor, end - cursor + 1);
        const std::string id = detail::extractXmlAttr(tag, "id");
        const std::string valStr = detail::extractXmlAttr(tag, "value");
        if (!id.empty() && !valStr.empty())
        {
            try
            {
                params.setPlainByKey(id, std::stof(valStr));
            }
            catch (...) {}
        }
        cursor = end + 1;
    }

    currentPresetName = name;
    handleSpecialParamSideEffects("engineType", params.getPlain("engineType"));
    applyAllFxSlotTypes();
    paramsDirty.store(true, std::memory_order_release);
    return true;
}

bool ABDNeuronikPluginAdapter::savePresetByName(const std::string& name)
{
    const detail::fs::path file = detail::getPresetsDir() / (name + ".neuronikpreset");
    std::ofstream out(file, std::ios::binary);
    if (!out.is_open()) return false;

    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n<Parameters";
    for (int i = 0; i < 4; ++i)
    {
        if (!modelPaths[static_cast<std::size_t>(i)].empty())
            out << " modelPath" << i << "=\"" << modelPaths[static_cast<std::size_t>(i)] << '"';
    }
    out << ">\n";

    const auto descs = NEURONiK::State::getParamDescriptors();
    for (std::size_t i = 0; i < descs.size(); ++i)
        out << "  <PARAM id=\"" << descs[i].key << "\" value=\"" << params.getPlain(i) << "\"/>\n";
    out << "</Parameters>\n";

    currentPresetName = name;
    return true;
}

} // namespace NEURONiK::Plugin
