/*
  ==============================================================================

    NeuronikWasmBridgeInternal.h
    Shared internal state and ABI POD declarations for the WASM bridge.

  ==============================================================================
*/

#pragma once

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define WASM_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define WASM_EXPORT
#endif

#include "../DSP/Runtime/DspEngineFacade.h"
#include "../DSP/Runtime/DspEvent.h"
#include "../DSP/DspTypes.h"
#include "../DSP/CoreModules/NeuronikEngine.h"
#include "../DSP/CoreModules/NeurotikEngine.h"
#include "GlobalParamsLayout.h"

#include <memory>
#include <type_traits>

namespace NEURONiK::WasmBridge
{

static_assert(std::is_standard_layout<NEURONiK::DSP::Runtime::Event>::value,
              "Runtime::Event must cross the WASM boundary as raw bytes");
static_assert(sizeof(NEURONiK::DSP::Runtime::Event) == 24,
              "Unexpected Runtime::Event layout (JS ABI is 24 bytes)");

struct EngineInstance
{
    std::unique_ptr<NEURONiK::DSP::ISynthesisEngine> engine;
    std::unique_ptr<NEURONiK::DSP::Runtime::DspEngineFacade> facade;
    double sampleRate = 48000.0;
    int blockSize = 128;
};

struct VoiceEnvelopeWire
{
    float ampAttackMs;
    float ampDecayMs;
    float ampSustain;
    float ampReleaseMs;
    float filterAttackMs;
    float filterDecayMs;
    float filterSustain;
    float filterReleaseMs;
};

static_assert(std::is_standard_layout<VoiceEnvelopeWire>::value,
              "The ADSR POD must cross the WASM boundary as raw bytes");
static_assert(sizeof(VoiceEnvelopeWire) == 32,
              "Eight floats: the JS mirror allocates exactly this");

EngineInstance& instance();
void rebuildEngine (int engineType);

} // namespace NEURONiK::WasmBridge
