/*
  ==============================================================================

    NeuronikWasmModels.cpp
    Spectral model slot loading and voice morphing exports for the WASM bridge.

  ==============================================================================
*/

#include "NeuronikWasmBridgeInternal.h"

#include <cstring>

using NEURONiK::WasmBridge::instance;

extern "C" {

WASM_EXPORT void neuronikLoadModel (int slot, int engineType, const float* data, int isValid)
{
    if (data == nullptr || slot < 0 || slot >= 4)
        return;

    NEURONiK::Common::SpectralModel model;
    std::memcpy (model.amplitudes.data(), data, 64 * sizeof (float));
    std::memcpy (model.frequencyOffsets.data(), data + 64, 64 * sizeof (float));

    model.layerCount = 1;
    model.isValid = isValid != 0;

    auto& inst = instance();
    if (inst.engine == nullptr)
        return;

    if (engineType == 1)
        static_cast<NEURONiK::DSP::NeurotikEngine*> (inst.engine.get())->loadModel (model, slot);
    else
        static_cast<NEURONiK::DSP::NeuronikEngine*> (inst.engine.get())->loadModel (model, slot);
}

WASM_EXPORT void neuronikLoadModelLayers (int slot, int engineType,
                                          const float* data, int isValid,
                                          const float* extraData, int layerFrames,
                                          float layerWeight, const float* frameWeights)
{
    if (data == nullptr || slot < 0 || slot >= 4)
        return;

    NEURONiK::Common::SpectralModel model;
    std::memcpy (model.amplitudes.data(), data, 64 * sizeof (float));
    std::memcpy (model.frequencyOffsets.data(), data + 64, 64 * sizeof (float));
    model.isValid = isValid != 0;

    using Model = NEURONiK::Common::SpectralModel;

    if (extraData != nullptr && layerFrames > 0)
    {
        const int count = layerFrames > Model::kMaxFrames ? Model::kMaxFrames : layerFrames;
        constexpr int floatsPerFrame = 3 * 64 + 1;

        model.setLayerCount (2);
        model.setLayerWeightAt (1, layerWeight);
        model.setNumFramesOf (1, count);

        for (int f = 0; f < count; ++f)
        {
            const float* src = extraData + (size_t) f * (size_t) floatsPerFrame;
            float* amps = model.ampsOf (1, f);
            float* offs = model.offsetsOf (1, f);

            for (int i = 0; i < 64; ++i)
            {
                amps[(size_t) i] = src[(size_t) i];
                offs[(size_t) i] = src[64 + (size_t) i];
            }

            model.setF0At (1, f, src[128]);

            const float w = (frameWeights != nullptr) ? frameWeights[(size_t) f] : 1.0f;
            model.setFrameWeightAt (1, f, w);
        }
    }

    auto& inst = instance();
    if (inst.engine == nullptr)
        return;

    if (engineType == 1)
        static_cast<NEURONiK::DSP::NeurotikEngine*> (inst.engine.get())->loadModel (model, slot);
    else
        static_cast<NEURONiK::DSP::NeuronikEngine*> (inst.engine.get())->loadModel (model, slot);
}

WASM_EXPORT void neuronikSetVoiceMorph (float morphX, float morphY, float morphZ)
{
    auto& inst = instance();
    if (inst.engine == nullptr)
        return;

    const float x = morphX < 0.0f ? 0.0f : (morphX > 1.0f ? 1.0f : morphX);
    const float y = morphY < 0.0f ? 0.0f : (morphY > 1.0f ? 1.0f : morphY);
    const float z = morphZ < 0.0f ? 0.0f : (morphZ > 1.0f ? 1.0f : morphZ);

    if (inst.engine->getType() == NEURONiK::DSP::ISynthesisEngine::Type::Neurotik)
    {
        auto* neurotik = static_cast<NEURONiK::DSP::NeurotikEngine*> (inst.engine.get());
        neurotik->setMorph (x, y);
        neurotik->setMorphZ (z);
    }
    else
    {
        auto* neuronik = static_cast<NEURONiK::DSP::NeuronikEngine*> (inst.engine.get());
        neuronik->setMorph (x, y);
        neuronik->setMorphZ (z);
    }
}

WASM_EXPORT void neuronikSetVoiceLayerMorph (float layerGain2, float layerGain3)
{
    auto& inst = instance();
    if (inst.engine == nullptr)
        return;

    const float g2 = layerGain2 < 0.0f ? 0.0f : (layerGain2 > 1.0f ? 1.0f : layerGain2);
    const float g3 = layerGain3 < 0.0f ? 0.0f : (layerGain3 > 1.0f ? 1.0f : layerGain3);

    if (inst.engine->getType() == NEURONiK::DSP::ISynthesisEngine::Type::Neurotik)
        static_cast<NEURONiK::DSP::NeurotikEngine*> (inst.engine.get())->setVoiceLayerMorph (g2, g3);
    else
        static_cast<NEURONiK::DSP::NeuronikEngine*> (inst.engine.get())->setVoiceLayerMorph (g2, g3);
}

} // extern "C"
