/*
  ==============================================================================

    NeuronikWasmLayout.cpp
    GlobalParams layout, field-kind, fingerprint, and voice envelope ABI
    exports for the WASM bridge.

  ==============================================================================
*/

#include "NeuronikWasmBridgeInternal.h"

#include <cmath>
#include <cstddef>
#include <cstring>

using NEURONiK::WasmBridge::VoiceEnvelopeWire;
using NEURONiK::WasmBridge::instance;

extern "C" {

WASM_EXPORT int neuronikGlobalParamsLayout (int* outOffsets, int maxFields)
{
    const auto layout = globalParamsLayout();

    const auto count = static_cast<int> (layout.size());

    if (outOffsets != nullptr)
    {
        const int n = count < maxFields ? count : maxFields;
        for (int i = 0; i < n; ++i)
            outOffsets[i] = static_cast<int> (
                layout[static_cast<std::size_t> (i)].offset);
        return n;
    }

    return count;
}

WASM_EXPORT int neuronikVoiceEnvelopeSize()
{
    return (int) sizeof (VoiceEnvelopeWire);
}

WASM_EXPORT int neuronikVoiceEnvelopeLayout (int* outOffsets, int maxFields)
{
    const std::size_t offsets[] = {
        offsetof (VoiceEnvelopeWire, ampAttackMs),
        offsetof (VoiceEnvelopeWire, ampDecayMs),
        offsetof (VoiceEnvelopeWire, ampSustain),
        offsetof (VoiceEnvelopeWire, ampReleaseMs),
        offsetof (VoiceEnvelopeWire, filterAttackMs),
        offsetof (VoiceEnvelopeWire, filterDecayMs),
        offsetof (VoiceEnvelopeWire, filterSustain),
        offsetof (VoiceEnvelopeWire, filterReleaseMs),
    };

    const int count = (int) (sizeof (offsets) / sizeof (offsets[0]));
    if (outOffsets != nullptr)
    {
        const int n = count < maxFields ? count : maxFields;
        for (int i = 0; i < n; ++i)
            outOffsets[i] = (int) offsets[i];
        return n;
    }
    return count;
}

WASM_EXPORT void neuronikSetVoiceEnvelope (const void* pod, int byteSize)
{
    if (pod == nullptr || byteSize != (int) sizeof (VoiceEnvelopeWire))
        return;

    VoiceEnvelopeWire wire;
    std::memcpy (&wire, pod, sizeof (wire));

    const float fields[] = {
        wire.ampAttackMs, wire.ampDecayMs, wire.ampSustain, wire.ampReleaseMs,
        wire.filterAttackMs, wire.filterDecayMs, wire.filterSustain, wire.filterReleaseMs,
    };
    for (float value : fields)
        if (!std::isfinite (value))
            return;

    auto& inst = instance();
    if (inst.engine == nullptr)
        return;

    if (inst.engine->getType() == NEURONiK::DSP::ISynthesisEngine::Type::Neurotik)
        static_cast<NEURONiK::DSP::NeurotikEngine*> (inst.engine.get())->setVoiceEnvelope (
            wire.ampAttackMs, wire.ampDecayMs, wire.ampSustain, wire.ampReleaseMs,
            wire.filterAttackMs, wire.filterDecayMs, wire.filterSustain, wire.filterReleaseMs);
    else
        static_cast<NEURONiK::DSP::NeuronikEngine*> (inst.engine.get())->setVoiceEnvelope (
            wire.ampAttackMs, wire.ampDecayMs, wire.ampSustain, wire.ampReleaseMs,
            wire.filterAttackMs, wire.filterDecayMs, wire.filterSustain, wire.filterReleaseMs);
}

WASM_EXPORT int neuronikModMatrixLayout (int* outOffsets, int maxFields)
{
    const std::size_t first = scalarFieldCount();
    const auto& layout = globalParamsLayout();
    const auto total = static_cast<int> (layout.size() - first);

    if (outOffsets != nullptr)
    {
        const int n = total < maxFields ? total : maxFields;
        for (int i = 0; i < n; ++i)
            outOffsets[i] = static_cast<int> (
                layout[first + static_cast<std::size_t> (i)].offset);
        return n;
    }

    return total;
}

WASM_EXPORT int neuronikGlobalParamsFieldKinds (int* outKinds, int maxFields)
{
    const auto layout = globalParamsLayout();
    const auto count = static_cast<int> (layout.size());

    if (outKinds != nullptr)
    {
        const int n = count < maxFields ? count : maxFields;
        for (int i = 0; i < n; ++i)
            outKinds[i] = static_cast<int> (
                layout[static_cast<std::size_t> (i)].kind);
        return n;
    }

    return count;
}

WASM_EXPORT unsigned int neuronikGlobalParamsLayoutFingerprint ()
{
    return globalParamsLayoutFingerprint();
}

} // extern "C"
