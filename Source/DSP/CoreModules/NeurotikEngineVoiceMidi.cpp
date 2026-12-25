/*
  ==============================================================================

    NeurotikEngineVoiceMidi.cpp
    Voice parameter setters, model loading, and MIDI handling for NeurotikEngine.

  ==============================================================================
*/

#include "DspCore.h"
#include "NeurotikEngine.h"
#include "../Synthesis/NeurotikVoice.h"
#include "../DspSafety.h"

namespace NEURONiK::DSP {

void NeurotikEngine::loadModel(const NEURONiK::Common::SpectralModel& model, int slot)
{
    for (auto& v : voices)
    {
        if (v->getType() == VoiceType::Neurotik)
            static_cast<Synthesis::NeurotikVoice*>(v.get())->loadModel(model, slot);
    }
}

void NeurotikEngine::setVoiceParams(const NEURONiK::DSP::Synthesis::NeurotikVoice::Params& p)
{
    pendingVoiceParams = p;
}

void NeurotikEngine::setMorph (float morphX, float morphY)
{
    pendingVoiceParams.morphX = morphX;
    pendingVoiceParams.morphY = morphY;
}

void NeurotikEngine::setMorphZ (float morphZ)
{
    pendingVoiceParams.morphZ = morphZ;
}

void NeurotikEngine::setVoiceLayerMorph (float layerGain2, float layerGain3)
{
    pendingVoiceParams.layerGain2 = layerGain2;
    pendingVoiceParams.layerGain3 = layerGain3;
}

void NeurotikEngine::setVoiceEnvelope (float attack, float decay, float sustain, float release,
                                       float fAttack, float fDecay, float fSustain, float fRelease)
{
    (void) fAttack; (void) fDecay; (void) fSustain; (void) fRelease;

    pendingVoiceParams.attack  = attack;
    pendingVoiceParams.decay   = decay;
    pendingVoiceParams.sustain = sustain;
    pendingVoiceParams.release = release;
}

void NeurotikEngine::handleMidiEvent(const dsp::MidiMessage& m)
{
    int channel = m.getChannel();

    if (m.isNoteOn())
    {
        int limit = activeVoiceLimit.load();
        for (int i = 0; i < limit; ++i)
        {
            if (!voices[i]->isActive())
            {
                voices[i]->setChannel(channel);
                voices[i]->noteOn(m.getNoteNumber(), m.getFloatVelocity());
                return;
            }
        }
        voices[0]->setChannel(channel);
        voices[0]->noteOn(m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
        {
            if (v->isActive() && v->getCurrentlyPlayingNote() == m.getNoteNumber() && v->getChannel() == channel)
            {
                v->noteOff(m.getFloatVelocity(), true);
            }
        }
    }
    else if (m.isPitchWheel())
    {
        float bendSemitones = ((float)m.getPitchWheelValue() - 8192.0f) / 8192.0f * 48.0f;
        for (auto& v : voices)
        {
            if (v->isActive() && (v->getChannel() == channel))
                v->notePitchBend(bendSemitones);
        }
    }
    else if (m.isAftertouch() || m.isChannelPressure())
    {
        float pressureVal = m.isAftertouch() ? (float)m.getAfterTouchValue() : (float)m.getChannelPressureValue();
        float pressure = pressureVal / 127.0f;

        for (auto& v : voices)
        {
            if (v->isActive() && (v->getChannel() == channel))
                v->notePressure(pressure);
        }
    }
    else if (m.isController() && m.getControllerNumber() == 74)
    {
        float timbre = (float)m.getControllerValue() / 127.0f;
        for (auto& v : voices)
        {
            if (v->isActive() && (v->getChannel() == channel))
                v->noteTimbre(timbre);
        }
    }
}

} // namespace NEURONiK::DSP
