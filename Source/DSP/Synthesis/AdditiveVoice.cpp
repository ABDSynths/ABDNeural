/*
  ==============================================================================

    AdditiveVoice.cpp
    Created: 29 Jan 2026

  ==============================================================================
*/

#include "DspCore.h"
#include "../DspDebug.h"
#include "../DspMidiMessage.h"
#include "AdditiveVoice.h"
#include "../DspSafety.h"
#include <cmath>

namespace NEURONiK::DSP::Synthesis {

AdditiveVoice::AdditiveVoice()
{
    filter.setType(NEURONiK::DSP::Core::FilterBank::FilterType::LowPass);
    filter.setCutoff(2000.0f);
    filter.setResonance(0.1f);
}

void AdditiveVoice::prepare(double sampleRate, int samplesPerBlock)
{
    // Reserva el jitter de entropia AQUI (fuera del hilo de audio):
    // Resonator::prepareEntropy ya no asigna memoria en el callback.
    resonator.prepareJitterBuffers(samplesPerBlock);

    resonator.setSampleRate(sampleRate);
    ampEnvelope.setSampleRate(sampleRate);
    filterEnvelope.setSampleRate(sampleRate);
    filter.setSampleRate(sampleRate);

    cutoffSmoother.reset(sampleRate, 0.02);
    resSmoother.reset(sampleRate, 0.02);
    morphXSmoother.reset(sampleRate, 0.02);
    morphYSmoother.reset(sampleRate, 0.02);
    morphZSmoother.reset(sampleRate, 0.02);
    morphZ2Smoother.reset(sampleRate, 0.02);
    morphZ3Smoother.reset(sampleRate, 0.02);
    layerGain2Smoother.reset(sampleRate, 0.02);
    layerGain3Smoother.reset(sampleRate, 0.02);
    inharmonicitySmoother.reset(sampleRate, 0.02);
    roughnessSmoother.reset(sampleRate, 0.02);
    paritySmoother.reset(sampleRate, 0.02);
    shiftSmoother.reset(sampleRate, 0.02);
    rollOffSmoother.reset(sampleRate, 0.02);
    unisonDetuneSmoother.reset(sampleRate, 0.02);
    unisonSpreadSmoother.reset(sampleRate, 0.02);

    // Initialize to avoid zero-start
    cutoffSmoother.setCurrentAndTargetValue(pendingParams.filterCutoff);
    resSmoother.setCurrentAndTargetValue(pendingParams.filterRes);
    morphXSmoother.setCurrentAndTargetValue(pendingParams.morphX);
    morphYSmoother.setCurrentAndTargetValue(pendingParams.morphY);
    morphZSmoother.setCurrentAndTargetValue(pendingParams.morphZ);
    morphZ2Smoother.setCurrentAndTargetValue(pendingParams.morphZ2);
    morphZ3Smoother.setCurrentAndTargetValue(pendingParams.morphZ3);
    layerGain2Smoother.setCurrentAndTargetValue(pendingParams.layerGain2);
    layerGain3Smoother.setCurrentAndTargetValue(pendingParams.layerGain3);
    inharmonicitySmoother.setCurrentAndTargetValue(pendingParams.inharmonicity);
    roughnessSmoother.setCurrentAndTargetValue(pendingParams.roughness);
    paritySmoother.setCurrentAndTargetValue(pendingParams.resonatorParity);
    shiftSmoother.setCurrentAndTargetValue(pendingParams.resonatorShift);
    rollOffSmoother.setCurrentAndTargetValue(pendingParams.resonatorRollOff);
    unisonDetuneSmoother.setCurrentAndTargetValue(pendingParams.unisonDetune);
    unisonSpreadSmoother.setCurrentAndTargetValue(pendingParams.unisonSpread);
}

void AdditiveVoice::noteOn(int midiNoteNumber, float velocity)
{
    currentNote = midiNoteNumber;
    
    float curvedVelocity = velocity;
    if (pendingParams.velocityCurve == 1) // Soft
        curvedVelocity = velocity * velocity;
    else if (pendingParams.velocityCurve == 2) // Hard
        curvedVelocity = std::sqrt(velocity);

    currentVelocity = curvedVelocity;
    originalFrequency = static_cast<float>(dsp::MidiMessage::getMidiNoteInHertz(midiNoteNumber));
    
    resonator.setBaseFrequency(originalFrequency);
    
    // Immediate parameter update for start
    updateParameters(); // Sets targets

    // SNAP smoothers to targets immediately for NoteOn (prevent 0-start ramp)
    // This effectively bypasses smoothing for the initial attack of the note
    cutoffSmoother.setCurrentAndTargetValue(pendingParams.filterCutoff);
    resSmoother.setCurrentAndTargetValue(pendingParams.filterRes);
    morphXSmoother.setCurrentAndTargetValue(pendingParams.morphX);
    morphYSmoother.setCurrentAndTargetValue(pendingParams.morphY);
    morphZSmoother.setCurrentAndTargetValue(pendingParams.morphZ);
    morphZ2Smoother.setCurrentAndTargetValue(pendingParams.morphZ2);
    morphZ3Smoother.setCurrentAndTargetValue(pendingParams.morphZ3);
    layerGain2Smoother.setCurrentAndTargetValue(pendingParams.layerGain2);
    layerGain3Smoother.setCurrentAndTargetValue(pendingParams.layerGain3);
    inharmonicitySmoother.setCurrentAndTargetValue(pendingParams.inharmonicity);
    roughnessSmoother.setCurrentAndTargetValue(pendingParams.roughness);
    paritySmoother.setCurrentAndTargetValue(pendingParams.resonatorParity);
    shiftSmoother.setCurrentAndTargetValue(pendingParams.resonatorShift);
    rollOffSmoother.setCurrentAndTargetValue(pendingParams.resonatorRollOff);
    unisonDetuneSmoother.setCurrentAndTargetValue(pendingParams.unisonDetune);
    unisonSpreadSmoother.setCurrentAndTargetValue(pendingParams.unisonSpread);
    
    ampEnvelope.noteOn();
    filterEnvelope.noteOn();
}

void AdditiveVoice::noteOff(float /*velocity*/, bool allowTail)
{
    if (allowTail)
    {
        ampEnvelope.noteOff();
        filterEnvelope.noteOff();
    }
    else
    {
        reset();
    }
}

void AdditiveVoice::updateParameters()
{
    currentParams = pendingParams;

    ampEnvelope.setParameters(currentParams.attack, 
                              currentParams.decay, 
                              currentParams.sustain, 
                              currentParams.release);
                              
    // Destinos 12-16 de la ADSR del filtro: solo ENV 2 llega aqui (la engine
    // solo escribe los modEnvFlt* con source==7), en la misma mecanica que la
    // ADSR amp. El 12 es "Filter Env Amt": suma al FACTOR de routing de la
    // ruta ENV 2 -> Filter Cutoff (ver modEnvFltDepth en IVoice.h).
    filterEnvelope.setParameters(currentParams.fAttack + modEnvFltAttack,
                                 currentParams.fDecay + modEnvFltDecay,
                                 dsp::jlimit(0.0f, 1.0f, currentParams.fSustain + modEnvFltSustain),
                                 currentParams.fRelease + modEnvFltRelease);

    cutoffSmoother.setTargetValue(currentParams.filterCutoff);
    resSmoother.setTargetValue(currentParams.filterRes);
    morphXSmoother.setTargetValue(currentParams.morphX);
    morphYSmoother.setTargetValue(currentParams.morphY);
    morphZSmoother.setTargetValue(currentParams.morphZ);
    morphZ2Smoother.setTargetValue(currentParams.morphZ2);
    morphZ3Smoother.setTargetValue(currentParams.morphZ3);
    layerGain2Smoother.setTargetValue(currentParams.layerGain2);
    layerGain3Smoother.setTargetValue(currentParams.layerGain3);
    inharmonicitySmoother.setTargetValue(currentParams.inharmonicity);
    roughnessSmoother.setTargetValue(currentParams.roughness);
    paritySmoother.setTargetValue(currentParams.resonatorParity);
    shiftSmoother.setTargetValue(currentParams.resonatorShift);
    rollOffSmoother.setTargetValue(currentParams.resonatorRollOff);
    unisonDetuneSmoother.setTargetValue(currentParams.unisonDetune);
    unisonSpreadSmoother.setTargetValue(currentParams.unisonSpread);
}

void AdditiveVoice::reset()
{
    ampEnvelope.reset();
    filterEnvelope.reset();
    resonator.reset();
    filter.reset();
    currentNote = -1;
    mpePitchBend = 0.0f;
    mpePressure = 0.0f;
    mpeTimbre = 0.0f;

    // Reset smoothers to current pending values to avoid 0-start ramps
    cutoffSmoother.setCurrentAndTargetValue(pendingParams.filterCutoff);
    resSmoother.setCurrentAndTargetValue(pendingParams.filterRes);
    morphXSmoother.setCurrentAndTargetValue(pendingParams.morphX);
    morphYSmoother.setCurrentAndTargetValue(pendingParams.morphY);
    morphZSmoother.setCurrentAndTargetValue(pendingParams.morphZ);
    morphZ2Smoother.setCurrentAndTargetValue(pendingParams.morphZ2);
    morphZ3Smoother.setCurrentAndTargetValue(pendingParams.morphZ3);
    layerGain2Smoother.setCurrentAndTargetValue(pendingParams.layerGain2);
    layerGain3Smoother.setCurrentAndTargetValue(pendingParams.layerGain3);
    inharmonicitySmoother.setCurrentAndTargetValue(pendingParams.inharmonicity);
    roughnessSmoother.setCurrentAndTargetValue(pendingParams.roughness);
    paritySmoother.setCurrentAndTargetValue(pendingParams.resonatorParity);
    shiftSmoother.setCurrentAndTargetValue(pendingParams.resonatorShift);
    rollOffSmoother.setCurrentAndTargetValue(pendingParams.resonatorRollOff);
    unisonDetuneSmoother.setCurrentAndTargetValue(pendingParams.unisonDetune);
    unisonSpreadSmoother.setCurrentAndTargetValue(pendingParams.unisonSpread);
}

} // namespace NEURONiK::DSP::Synthesis
