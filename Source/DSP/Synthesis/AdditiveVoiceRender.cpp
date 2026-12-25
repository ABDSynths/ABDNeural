/*
  ==============================================================================

    AdditiveVoiceRender.cpp
    Audio rendering and MPE modulation handlers for AdditiveVoice.

  ==============================================================================
*/

#include "DspCore.h"
#include "../DspDebug.h"
#include "../DspMidiMessage.h"
#include "AdditiveVoice.h"
#include "../DspSafety.h"
#include <cmath>

namespace NEURONiK::DSP::Synthesis {

bool AdditiveVoice::renderNextBlock(dsp::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (ampEnvelope.getCurrentState() == NEURONiK::DSP::Core::Envelope::State::Idle)
    {
        currentNote = -1;
        return false;
    }

    float startMorphX = dsp::jlimit(0.0f, 1.0f, morphXSmoother.getNextValue() + modMorphX);
    float startMorphY = dsp::jlimit(0.0f, 1.0f, morphYSmoother.getNextValue() + modMorphY);
    float startMorphZ = dsp::jlimit(0.0f, 1.0f, morphZSmoother.getNextValue() + modMorphZ);
    float startMorphZ2 = dsp::jlimit(0.0f, 1.0f, morphZ2Smoother.getNextValue() + modMorphZ2);
    float startMorphZ3 = dsp::jlimit(0.0f, 1.0f, morphZ3Smoother.getNextValue() + modMorphZ3);
    float startLayerGain2 = dsp::jlimit(0.0f, 1.0f, layerGain2Smoother.getNextValue());
    float startLayerGain3 = dsp::jlimit(0.0f, 1.0f, layerGain3Smoother.getNextValue());
    float startInharmonicity = dsp::jlimit(0.0f, 1.0f, inharmonicitySmoother.getNextValue() + modInharmonicity);
    float startRoughness = dsp::jlimit(0.0f, 1.0f, roughnessSmoother.getNextValue() + modRoughness);
    float startParity = dsp::jlimit(0.0f, 1.0f, paritySmoother.getNextValue() + modParity);
    float startShift = dsp::jlimit(0.0f, 2.0f, shiftSmoother.getNextValue() + modShift);
    float startRollOff = dsp::jlimit(0.0f, 1.0f, rollOffSmoother.getNextValue());
    float startDetune = dsp::jlimit(0.0f, 0.1f, unisonDetuneSmoother.getNextValue() + modUnison);
    float startSpread = dsp::jlimit(0.0f, 1.0f, unisonSpreadSmoother.getNextValue());

    resonator.setStretching(startInharmonicity);
    resonator.setEntropy(startRoughness * 0.5f);
    resonator.setParity(startParity);
    resonator.setShift(startShift);
    resonator.setRollOff(startRollOff);
    resonator.setUnison(startDetune, startSpread);
    resonator.setMorphZ(startMorphZ);
    resonator.setLayerMorphZ(1, startMorphZ2);
    resonator.setLayerMorphZ(2, startMorphZ3);
    resonator.setLayerGain(1, startLayerGain2);
    resonator.setLayerGain(2, startLayerGain3);
    resonator.updateHarmonicsFromModels(startMorphX, startMorphY);
    resonator.prepareEntropy(numSamples);

    dsp::ScopedNoDenormals noDenormals;

    static constexpr int kSubBlockSize = 32;

    for (int start = 0; start < numSamples; start += kSubBlockSize)
    {
        int thisBlockSamples = std::min(kSubBlockSize, numSamples - start);
        float tempBuffer[kSubBlockSize];

        morphXSmoother.skip(thisBlockSamples - 1);
        morphYSmoother.skip(thisBlockSamples - 1);
        morphZSmoother.skip(thisBlockSamples - 1);
        morphZ2Smoother.skip(thisBlockSamples - 1);
        morphZ3Smoother.skip(thisBlockSamples - 1);
        layerGain2Smoother.skip(thisBlockSamples - 1);
        layerGain3Smoother.skip(thisBlockSamples - 1);
        inharmonicitySmoother.skip(thisBlockSamples - 1);
        roughnessSmoother.skip(thisBlockSamples - 1);
        paritySmoother.skip(thisBlockSamples - 1);
        shiftSmoother.skip(thisBlockSamples - 1);
        rollOffSmoother.skip(thisBlockSamples - 1);
        unisonDetuneSmoother.skip(thisBlockSamples - 1);
        unisonSpreadSmoother.skip(thisBlockSamples - 1);

        for (int i = 0; i < thisBlockSamples; ++i)
        {
            float currentCutoff = cutoffSmoother.getNextValue();
            float currentRes = resSmoother.getNextValue();

            float rawSample = resonator.processSample(i + start);
            float fEnv = filterEnvelope.processSample();

            const float env2Depth = modEnvCutoff + modEnvFltDepth;
            float targetCutoff = currentCutoff + modCutoff + (fEnv * env2Depth * 18000.0f);
            filter.setCutoff(dsp::jlimit(20.0f, 20000.0f, targetCutoff));
            filter.setResonance(currentRes);

            float filteredSample = filter.processSample(rawSample);
            float envValue = ampEnvelope.processSample();
            float levelMod = dsp::jlimit(0.0f, 2.0f, currentParams.oscLevel + modLevel);

            tempBuffer[i] = filteredSample * envValue * modEnvLevel * currentVelocity * levelMod;
        }

        bool badBlock = false;
        for (int i = 0; i < thisBlockSamples; ++i)
        {
            if (!std::isfinite(tempBuffer[i]))
            {
                badBlock = true;
                break;
            }
        }

        if (badBlock)
        {
            dspDbg ("WARNING: NaN/Inf detected in AdditiveVoice output - voice reset");
            reset();
            return false;
        }

        for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
        {
            outputBuffer.addFrom(channel, startSample + start, tempBuffer, thisBlockSamples);
        }
    }

    return ampEnvelope.getCurrentState() != NEURONiK::DSP::Core::Envelope::State::Idle;
}

bool AdditiveVoice::isActive() const
{
    return ampEnvelope.getCurrentState() != NEURONiK::DSP::Core::Envelope::State::Idle;
}

void AdditiveVoice::notePitchBend(float bendSemitones)
{
    mpePitchBend = bendSemitones;
    float bentFreq = originalFrequency * std::pow(2.0f, mpePitchBend / 12.0f);
    resonator.setBaseFrequency(bentFreq);
}

void AdditiveVoice::notePressure(float pressure)
{
    mpePressure = pressure;
}

void AdditiveVoice::noteTimbre(float timbre)
{
    mpeTimbre = timbre;
}

} // namespace NEURONiK::DSP::Synthesis
