/*
  ==============================================================================

    NeuronikWasmBridge.cpp
    Core lifecycle, audio processing, and telemetry exports for the WASM bridge.

  ==============================================================================
*/

#include "NeuronikWasmBridgeInternal.h"

#include <cstring>

namespace NEURONiK::WasmBridge
{

EngineInstance& instance()
{
    static EngineInstance inst;
    return inst;
}

void rebuildEngine (int engineType)
{
    auto& inst = instance();
    if (engineType == 1)
        inst.engine = std::make_unique<NEURONiK::DSP::NeurotikEngine>();
    else
        inst.engine = std::make_unique<NEURONiK::DSP::NeuronikEngine>();

    inst.facade = std::make_unique<NEURONiK::DSP::Runtime::DspEngineFacade> (*inst.engine);
    inst.facade->prepare (inst.sampleRate, inst.blockSize);
}

} // namespace NEURONiK::WasmBridge

using NEURONiK::WasmBridge::instance;
using NEURONiK::WasmBridge::rebuildEngine;

extern "C" {

WASM_EXPORT void neuronikInit (double sampleRate, int blockSize)
{
    auto& inst = instance();
    inst.sampleRate = sampleRate > 1000.0 ? sampleRate : 48000.0;
    inst.blockSize  = blockSize > 0 ? blockSize : 128;

    if (inst.engine == nullptr)
        rebuildEngine (0);
    else
        inst.facade->prepare (inst.sampleRate, inst.blockSize);
}

WASM_EXPORT void neuronikSetEngine (int engineType)
{
    rebuildEngine (engineType == 1 ? 1 : 0);
}

WASM_EXPORT void neuronikProcess (float* outL, float* outR, int numSamples,
                                  const NEURONiK::DSP::Runtime::Event* events,
                                  int numEvents)
{
    auto& inst = instance();
    if (inst.facade == nullptr)
        return;

    inst.facade->process (outL, outR, numSamples, events, numEvents);
}

WASM_EXPORT void neuronikSetGlobalParams (const void* pod, int byteSize)
{
    if (pod == nullptr || byteSize != (int) sizeof (NEURONiK::DSP::GlobalParams))
        return;

    NEURONiK::DSP::GlobalParams params;
    std::memcpy (&params, pod, sizeof (params));
    instance().facade->setGlobalParams (params);
}

WASM_EXPORT int neuronikGlobalParamsSize()
{
    return (int) sizeof (NEURONiK::DSP::GlobalParams);
}

WASM_EXPORT void neuronikAllNotesOff()
{
    auto& inst = instance();
    if (inst.facade != nullptr)
        inst.facade->allNotesOff();
}

WASM_EXPORT int neuronikNumActiveVoices()
{
    auto& inst = instance();
    return inst.facade != nullptr ? inst.facade->getNumActiveVoices() : 0;
}

WASM_EXPORT float neuronikGetLfo (int index)
{
    auto& inst = instance();
    return inst.facade != nullptr ? inst.engine->getLfoValue (index) : 0.0f;
}

WASM_EXPORT float neuronikGetMod (int targetIndex)
{
    auto& inst = instance();
    if (inst.engine == nullptr) return 0.0f;

    float mods[64] {};
    inst.engine->getModulationValues (mods, 64);
    return (targetIndex >= 0 && targetIndex < 64) ? mods[targetIndex] : 0.0f;
}

WASM_EXPORT void neuronikGetEnvelopeLevels (float* outAmp, float* outFilter)
{
    auto& inst = instance();
    if (inst.engine == nullptr || outAmp == nullptr || outFilter == nullptr)
    {
        if (outAmp != nullptr) *outAmp = 0.0f;
        if (outFilter != nullptr) *outFilter = 0.0f;
        return;
    }

    inst.engine->getEnvelopeLevels (*outAmp, *outFilter);
}

} // extern "C"
