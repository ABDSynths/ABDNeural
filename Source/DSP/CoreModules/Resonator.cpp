/*
  ==============================================================================

    Resonator.cpp
    Created: 21 Jan 2026
    Description: Implementation of the additive synthesis core.

  ==============================================================================
*/

#include "../DspCore.h"
#include "Resonator.h"
#include "../FrameSampler.h"
#include "../DspSafety.h"
#include "../Utils/SIMDWrapper.h"
#include <cmath>
#include <numeric>

namespace NEURONiK::DSP::Core {

using namespace NEURONiK::DSP::Utils;

// Fast Xorshift32 implementation for entropy
inline float fastFloatRand(uint32_t& state)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return ((state & 0xFFFF) / 32768.0f) - 1.0f; 
}

Resonator::Resonator() noexcept
{
    partialAmplitudes.fill(0.0f);
    for (auto& model : models)
    {
        model.amplitudes.fill(0.0f);
        model.frequencyOffsets.fill(0.0f);
    }

    // --- Define 4 distinct spectral models for testing the XY Pad ---

    // Model A (Top-Left): Sawtooth-like (1/n falloff)
    for (int i = 0; i < 64; ++i) models[0].amplitudes[i] = 1.0f / (i + 1.0f);

    // Model B (Top-Right): Square-like (1/n falloff, odd harmonics)
    for (int i = 0; i < 64; i += 2) models[1].amplitudes[i] = 1.0f / (i + 1.0f);

    // Model C (Bottom-Left): Triangle-like (1/n^2 falloff, odd harmonics)
    for (int i = 0; i < 64; i += 2) models[2].amplitudes[i] = 1.0f / ((i + 1.0f) * (i + 1.0f));

    // Model D (Bottom-Right): Sine wave (fundamental only)
    models[3].amplitudes[0] = 1.0f;

    // --- Normalize all models to have a total amplitude of 1.0 ---
    for (auto& model : models) {
        float sum = std::accumulate(model.amplitudes.begin(), model.amplitudes.end(), 0.0f);
        if (sum > 0.0f) {
            for (float& amp : model.amplitudes) {
                amp /= sum;
            }
        }
    }

    // Set initial state from model A
    partialAmplitudes = models[0].amplitudes;

    for (int i = 0; i < 64; ++i)
    {
        partials[i].setWaveform(Oscillator::Waveform::Sine);
    }

    // Seed the fast random generator
    // Sin entropia de reloj (WASM-safe y reproducible entre sesiones): la
    // semilla por defecto del header (1234567) es la fuente; el jitter solo
    // es audible con entropy > 0 (no-default), y la via nativa puede
    // re-sembrar desde el host si algun dia hace falta.
    // ANTES: randomSeed = (uint32_t)juce::Time::getMillisecondCounter();

    for (int i = 0; i < 64; ++i)
        lnTable[i] = std::log(static_cast<float>(i + 1));
}

void Resonator::setSampleRate(double sr) noexcept
{
    sampleRate = sr;
    for (auto& p : partials)
    {
        p.setSampleRate(sr);
    }
}

void Resonator::setBaseFrequency(float hz) noexcept
{
    baseFrequency = validateAudioParam(hz, 10.0f, 20000.0f, 440.0f, "Resonator baseFrequency");
}

void Resonator::loadModel(const SpectralModel& model, int slot) noexcept
{
    if (slot >= 0 && slot < 4)
    {
        models[slot] = model;
        modelChanged = true;
    }
}

void Resonator::setStretching(float amount) noexcept
{
    stretchingAmount = validateAudioParam(amount, 0.0f, 1.0f, 0.0f, "Resonator stretchingAmount");
}

void Resonator::setEntropy(float amount) noexcept
{
    entropyAmount = validateAudioParam(amount, 0.0f, 1.0f, 0.0f, "Resonator entropyAmount");
}

void Resonator::setParity(float amount) noexcept
{
    parityAmount = dsp::jlimit(0.0f, 1.0f, amount);
}

void Resonator::setShift(float amount) noexcept
{
    shiftAmount = dsp::jlimit(0.1f, 4.0f, amount);
}

void Resonator::setRollOff(float amount) noexcept
{
    rollOffAmount = dsp::jlimit(0.1f, 5.0f, amount);
}

void Resonator::setUnison(float detune, float spread) noexcept
{
    unisonDetune = dsp::jlimit(0.0f, 0.1f, detune);
    unisonSpread = dsp::jlimit(0.0f, 1.0f, spread);
}

void Resonator::prepareJitterBuffers(int maxBlockSize)
{
    // Unica asignacion: desde prepare(), fuera del hilo de audio. Los valores no
    // se conservan entre bloques (prepareEntropy los regenera), asi que basta con
    // asignar el tamano.
    const auto size = (size_t) dsp::jmax(1, maxBlockSize);
    ampJitterBuffer.assign(size, 0.0f);
    phaseJitterBuffer.assign(size, 0.0f);
    jitterLength = 0;
}

void Resonator::prepareEntropy(int numSamples) noexcept
{
    if (entropyAmount < 0.001f) return;

    // Sin asignaciones en el hilo de audio: el tamano lo fija prepareJitterBuffers().
    // Un bloque mayor que lo reservado se recicla por modulo en processSample().
    const int capacity = (int) ampJitterBuffer.size();
    jitterLength = dsp::jmin(numSamples, capacity);

    for (int s = 0; s < jitterLength; ++s)
    {
        ampJitterBuffer[(size_t)s] = 1.0f + fastFloatRand(randomSeed) * entropyAmount * 0.5f;
        phaseJitterBuffer[(size_t)s] = fastFloatRand(randomSeed) * entropyAmount * 0.2f;
    }
}

float Resonator::processSample(int sampleIdx) noexcept
{
    // Entropy path (rarely used, kept separate to keep SIMD hot). Exige el jitter
    // preparado en este bloque: si no lo esta (nadie llamo a prepareJitterBuffers),
    // la entropia queda inerte en vez de leer fuera de rango. Con el bloque dentro
    // de lo reservado, sampleIdx % jitterLength == sampleIdx.
    if (entropyAmount > 0.001f && jitterLength > 0)
    {
        const int jitterIndex = sampleIdx % jitterLength;
        float out = 0.0f;
        float ampJitter = ampJitterBuffer[(size_t)jitterIndex];
        float phaseJitter = phaseJitterBuffer[(size_t)jitterIndex];
        
        for (int i = 0; i < 128; ++i)
        {
            if (amplitudes_v[i] > 0.0001f)
            {
                currentPhases[i] += phaseIncrements[i] + phaseJitter;
                if (currentPhases[i] >= 1.0f) currentPhases[i] -= 1.0f;
                else if (currentPhases[i] < 0.0f) currentPhases[i] += 1.0f;
                
                float x = currentPhases[i] * 2.0f - 1.0f;
                float s = 4.0f * x * (1.0f - std::abs(x));
                out += s * (amplitudes_v[i] * ampJitter);
            }
        }
        return out;
    }

    // SIMD Optimized Path (Standard)
    SIMDFloat totalSumV = setZero();

    for (int i = 0; i < 128; i += 4)
    {
        SIMDFloat phaseV = loadUnaligned(&currentPhases[i]);
        SIMDFloat incV = loadUnaligned(&phaseIncrements[i]);
        SIMDFloat ampV = loadUnaligned(&amplitudes_v[i]);

        // Phase accumulation
        phaseV += incV;
        
        // Wrap phase [0, 1]
        auto wrapMask = simdGreaterThanOrEqual (phaseV, setAll (1.0f));
        phaseV -= simdSelect(wrapMask, setAll(1.0f), setAll(0.0f));
        storeUnaligned(&currentPhases[i], phaseV);

        // Parabolic Sine: 4 * x * (1 - abs(x))
        SIMDFloat xV = (phaseV * setAll(2.0f)) - setAll(1.0f);
        SIMDFloat absXV = absRegister(xV);
        SIMDFloat sV = setAll(4.0f) * xV * (setAll(1.0f) - absXV);

        totalSumV += (sV * ampV);
    }

    return sumRegister(totalSumV);
}

void Resonator::reset() noexcept
{
    for (int i = 0; i < 128; ++i)
    {
        currentPhases[i] = 0.0f;
    }
}

} // namespace NEURONiK::DSP::Core
