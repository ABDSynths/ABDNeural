/*
  ==============================================================================

    ABDNeuronikPluginAdapter.cpp
    Lifecycle, parameter access, side effects, and plugin factory exports for
    ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#ifndef NEURONIK_VENDOR
 #define NEURONIK_VENDOR "ABD Neural Audio"
#endif

#include <algorithm>
#include <cmath>

namespace NEURONiK::Plugin
{

ABDNeuronikPluginAdapter::ABDNeuronikPluginAdapter()
{
    detail::copyFactoryAssetsIfMissing();

    neuronikEngine = std::make_unique<NEURONiK::DSP::NeuronikEngine>();
    neurotikEngine = std::make_unique<NEURONiK::DSP::NeurotikEngine>();
    activeEnginePtr.store(neuronikEngine.get(), std::memory_order_release);

    for (int i = 0; i < 4; ++i)
        modelNames[static_cast<std::size_t>(i)] = "EMPTY";

    loadDefaultModels();
    syncEngineParamsInternal();

    detail::writeDryDiagLog("init", "NEURONiKPluginAdapter creado, 37 parámetros, 8 grupos");
}

void ABDNeuronikPluginAdapter::prepare(double sr, int maxBlockSize) noexcept
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    blockSize = maxBlockSize > 0 ? maxBlockSize : 512;

    neuronikEngine->prepare(sampleRate, blockSize);
    neurotikEngine->prepare(sampleRate, blockSize);

    for (int i = 0; i < 4; ++i)
    {
        if (loadedModels[static_cast<std::size_t>(i)].isValid)
        {
            neuronikEngine->loadModel(loadedModels[static_cast<std::size_t>(i)], i);
            neurotikEngine->loadModel(loadedModels[static_cast<std::size_t>(i)], i);
        }
    }
    applyAllFxSlotTypes();
    midiBuf.clear();
    for (int i = 0; i < 64; ++i) midiBuf.addEvent(dsp::MidiMessage::noteOff(1, 0, 0.0f), 0);
    midiBuf.clear();
    paramsDirty.store(true, std::memory_order_release);
}

void ABDNeuronikPluginAdapter::reset() noexcept
{
    neuronikEngine->reset();
    neurotikEngine->reset();
    heldNotes.fill(false);
}

const abd::engines::EngineControlInputDescriptor*
ABDNeuronikPluginAdapter::getControlInputDescriptors(std::size_t& outCount) const noexcept
{
    outCount = 0;
    return nullptr;
}

void ABDNeuronikPluginAdapter::setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept
{
    if (ctx.bpm > 10.0)
    {
        const int bpmIdx = params.findIndex("masterBPM");
        if (bpmIdx >= 0 && std::abs(params.getPlain(static_cast<std::size_t>(bpmIdx)) - static_cast<float>(ctx.bpm)) > 0.05f)
        {
            params.setPlain(static_cast<std::size_t>(bpmIdx), static_cast<float>(ctx.bpm));
            paramsDirty.store(true, std::memory_order_release);
        }
    }
}

const abd::plugin::ParamDescriptor* ABDNeuronikPluginAdapter::getParamDescriptors() const noexcept
{
    return NEURONiK::State::getParamDescriptors().data();
}

float ABDNeuronikPluginAdapter::getParamByIndex(std::uint32_t index) const noexcept
{
    return params.getPlain(index);
}

void ABDNeuronikPluginAdapter::setParamByIndex(std::uint32_t index, float plainValue) noexcept
{
    if (index >= params.count()) return;
    params.setPlain(index, plainValue);
    const auto* key = NEURONiK::State::getParamDescriptors()[index].key;
    handleSpecialParamSideEffects(key, plainValue);
    paramsDirty.store(true, std::memory_order_release);
}

bool ABDNeuronikPluginAdapter::setParamByKey(std::string_view key, float plainValue) noexcept
{
    if (!params.setPlainByKey(key, plainValue)) return false;
    handleSpecialParamSideEffects(key, plainValue);
    paramsDirty.store(true, std::memory_order_release);
    return true;
}

bool ABDNeuronikPluginAdapter::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    const int idx = params.findIndex(key);
    if (idx < 0) return false;
    outValue = params.getPlain(static_cast<std::size_t>(idx));
    return true;
}

int ABDNeuronikPluginAdapter::getConfiguredMidiChannel() const noexcept
{
    const int ch = static_cast<int>(std::lround(params.getPlain("midiChannel")));
    return ch > 0 ? std::clamp(ch, 1, 16) : 1;
}

float ABDNeuronikPluginAdapter::applyVelocityCurve(float vel01) const noexcept
{
    const int curve = static_cast<int>(std::lround(params.getPlain("velocityCurve")));
    if (curve == 1) return std::sqrt(vel01);
    if (curve == 2) return vel01 * vel01;
    return vel01;
}

void ABDNeuronikPluginAdapter::handleSpecialParamSideEffects(std::string_view key, float plainValue) noexcept
{
    if (key == "engineType")
    {
        const int engIdx = static_cast<int>(std::lround(plainValue));
        auto* target = (engIdx == 1) ? static_cast<NEURONiK::DSP::ISynthesisEngine*>(neurotikEngine.get())
                                     : static_cast<NEURONiK::DSP::ISynthesisEngine*>(neuronikEngine.get());
        activeEnginePtr.store(target, std::memory_order_release);
        paramsDirty.store(true, std::memory_order_release);
        return;
    }

    static constexpr const char* kFxTypeKeys[4] = { "fx1Type", "fx2Type", "fx3Type", "fx4Type" };
    if (key.size() >= 6 && key.substr(0, 2) == "fx" && key.find("Type") != std::string_view::npos)
    {
        for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
        {
            if (key == kFxTypeKeys[slot])
            {
                NEURONiK::DSP::GlobalParams g;
                fillGlobalParams(g);
                const int typeIdx = static_cast<int>(std::lround(plainValue));
                neuronikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
                neurotikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
                break;
            }
        }
    }
}

void ABDNeuronikPluginAdapter::applyAllFxSlotTypes() noexcept
{
    static constexpr const char* kFxTypeKeys[4] = { "fx1Type", "fx2Type", "fx3Type", "fx4Type" };
    NEURONiK::DSP::GlobalParams g;
    fillGlobalParams(g);
    for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
    {
        const int typeIdx = static_cast<int>(std::lround(params.getPlain(kFxTypeKeys[slot])));
        neuronikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
        neurotikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
    }
}

} // namespace NEURONiK::Plugin

namespace abd::plugin
{

const PluginDescriptor& getPluginDescriptor()
{
    static const PluginDescriptor desc {
        "com.abdsynths.abdneuronik",
        "NEURONiK",
        NEURONIK_VENDOR,
        "https://abdsynths.com",
        "1.0.0",
        "NEURONiK Neural Spectral & Physical Modeling Synthesizer",
        'NRNK',
        1280,
        820,
        true,
        true
    };
    return desc;
}

std::unique_ptr<IPluginEngine> createPluginEngine()
{
    return std::make_unique<NEURONiK::Plugin::ABDNeuronikPluginAdapter>();
}

} // namespace abd::plugin
