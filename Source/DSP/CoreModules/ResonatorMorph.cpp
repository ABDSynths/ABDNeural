/*
  ==============================================================================

    ResonatorMorph.cpp
    Spectral frame sampling and bilinear XY morphing for Resonator.

  ==============================================================================
*/

#include "../DspCore.h"
#include "Resonator.h"
#include "../FrameSampler.h"
#include "../DspSafety.h"
#include <cmath>
#include <numeric>

namespace NEURONiK::DSP::Core {

template<typename T>
static T lerp(T a, T b, T t) { return a + t * (b - a); }

const SpectralModel& Resonator::frameForSlot (int slot) noexcept
{
    if (!frameCacheValid || layerZ != lastLayerZ || layerGains != lastLayerGains)
    {
        for (int s = 0; s < 4; ++s)
            sampleLayeredFrame (models[(size_t) s], layerZ, layerGains, frameCache[(size_t) s]);
        lastLayerZ = layerZ;
        lastLayerGains = layerGains;
        frameCacheValid = true;
    }
    return frameCache[(size_t) slot];
}

void Resonator::updateHarmonicsFromModels(float morphX, float morphY) noexcept
{
    morphX = dsp::jlimit(0.0f, 1.0f, morphX);
    morphY = dsp::jlimit(0.0f, 1.0f, morphY);

    bool anythingChanged = modelChanged || (layerZ != lastConsumedZ) || (layerGains != lastLayerGains) ||
                          (morphX != lastMorphX) || (morphY != lastMorphY) ||
                          (baseFrequency != lastBaseFreq) || (stretchingAmount != lastStrecth) ||
                          (parityAmount != lastParity) || (shiftAmount != lastShift) ||
                          (rollOffAmount != lastRollOff) || (unisonDetune != lastUnisonDetune);

    if (!anythingChanged) return;

    lastMorphX = morphX; lastMorphY = morphY;
    lastConsumedZ = layerZ;
    lastLayerGains = layerGains;
    lastBaseFreq = baseFrequency; lastStrecth = stretchingAmount;
    lastParity = parityAmount; lastShift = shiftAmount;
    lastRollOff = rollOffAmount; lastUnisonDetune = unisonDetune;
    modelChanged = false;

    float totalAmplitude = 0.0f;

    const SpectralModel* mA = &frameForSlot (0);
    const SpectralModel* mB = &frameForSlot (1);
    const SpectralModel* mC = &frameForSlot (2);
    const SpectralModel* mD = &frameForSlot (3);

    bool bActive = std::accumulate(models[1].amplitudes.begin(), models[1].amplitudes.end(), 0.0f) > 0.001f;
    bool cActive = std::accumulate(models[2].amplitudes.begin(), models[2].amplitudes.end(), 0.0f) > 0.001f;
    bool dActive = std::accumulate(models[3].amplitudes.begin(), models[3].amplitudes.end(), 0.0f) > 0.001f;

    if (!bActive) mB = mA;
    if (!cActive) mC = mA;
    if (!dActive) mD = (bActive ? mB : mA);

    if (bActive && !cActive && !dActive) {
        mC = mA;
        mD = mB;
    }

    const float offsetScale = mA->offsetScaleAt (baseFrequency);

    float tempAmps[64];

    for (int i = 0; i < 64; ++i)
    {
        float ampTop = lerp(mA->amplitudes[i], mB->amplitudes[i], morphX);
        float ampBottom = lerp(mC->amplitudes[i], mD->amplitudes[i], morphX);
        float baseAmp = lerp(ampTop, ampBottom, morphY);

        bool isEven = ((i + 1) % 2 == 0);
        float parityScale = isEven ? dsp::jlimit(0.0f, 1.0f, parityAmount * 2.0f)
                                   : dsp::jlimit(0.0f, 1.0f, (1.0f - parityAmount) * 2.0f);

        float rollOffScale = std::exp(-lnTable[i] * (rollOffAmount - 1.0f));

        tempAmps[i] = baseAmp * parityScale * rollOffScale;
        totalAmplitude += tempAmps[i];

        float offsetTop = lerp(mA->frequencyOffsets[i], mB->frequencyOffsets[i], morphX);
        float offsetBottom = lerp(mC->frequencyOffsets[i], mD->frequencyOffsets[i], morphX);
        float morphedOffset = lerp(offsetTop, offsetBottom, morphY);

        float stretchedHarmonic = std::exp(lnTable[i] * (1.0f + stretchingAmount * 0.5f));
        const float gridRatio = (mA->frameF0 > 0.0f && mA->f0At(0) > 0.0f)
                                    ? mA->frameF0 / mA->f0At(0)
                                    : 1.0f;
        float partialFreq = ((baseFrequency * stretchedHarmonic * shiftAmount) + morphedOffset * offsetScale) * gridRatio;

        if (partialFreq < static_cast<float>(sampleRate * kNyquistMargin) && tempAmps[i] > 0.0001f)
            phaseIncrements[i] = partialFreq / static_cast<float>(sampleRate);
        else
        {
            phaseIncrements[i] = 0.0f;
            tempAmps[i] = 0.0f;
        }
    }

    float invNorm = (totalAmplitude > 0.0001f) ? (1.0f / totalAmplitude) : 0.0f;
    float detuneRatio = 1.0f + unisonDetune;

    for (int i = 0; i < 64; ++i)
    {
        partialAmplitudes[i] = tempAmps[i] * invNorm;
        amplitudes_v[i] = partialAmplitudes[i];

        float unisonAmp = (unisonDetune > 0.0001f) ? (amplitudes_v[i] * 0.707f) : 0.0f;
        amplitudes_v[i + 64] = unisonAmp;
        phaseIncrements[i + 64] = phaseIncrements[i] * detuneRatio;
    }
}

} // namespace NEURONiK::DSP::Core
