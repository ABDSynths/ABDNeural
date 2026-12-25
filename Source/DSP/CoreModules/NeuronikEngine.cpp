/*
  ==============================================================================

    NeuronikEngine.cpp
    Created: 30 Jan 2026
    Description: Implementation of the central synthesis engine.

  ==============================================================================
*/

#include "DspCore.h"
#include "NeuronikEngine.h"
#include "../Synthesis/AdditiveVoice.h"
#include "../DspSafety.h"

namespace NEURONiK::DSP {

NeuronikEngine::NeuronikEngine()
{
    // Reserva PEREZOSA: nace con las voces de su limite (16 por defecto), no 32.
    // `ensureVoices` crece cuando `setPolyphony` sube el techo.
    ensureVoices (activeVoiceLimit.load());
}

std::unique_ptr<IVoice> NeuronikEngine::createVoice(int)
{
    return std::make_unique<Synthesis::AdditiveVoice>();
}

void NeuronikEngine::prepare(double sampleRate, int samplesPerBlock)
{
    BaseEngine::prepare(sampleRate, samplesPerBlock);
}

void NeuronikEngine::renderNextBlock(dsp::AudioBuffer<float>& buffer, dsp::MidiBuffer& midiMessages)
{
    // 1. Parametros del bloque (config de LFO, FX y params de voz)
    updateParameters();

    // 2. Process MIDI events
    processMidiBuffer(midiMessages);

    // 3. Voces + modulacion, en tramos de tasa de control fija: el LFO se lee y la
    //    matriz se aplica cada kControlBlockSize muestras, no cada bloque del host.
    renderVoicesWithControlRate(buffer);

    // 4. Global FX
    applyGlobalFX(buffer);
}

void NeuronikEngine::updateParameters()
{
    // Propagate parameters to all voices
    for (auto& v : voices)
    {
        if (v->getType() == VoiceType::Additive)
            static_cast<Synthesis::AdditiveVoice*>(v.get())->setParams(pendingVoiceParams);
    }

    BaseEngine::updateParameters();
    // La modulacion NO se aplica aqui: la aplica renderVoicesWithControlRate() en la
    // rejilla de control, con el valor de LFO de cada tramo (antes se aplicaba una vez
    // por bloque del host y con el valor del bloque anterior).
}


void NeuronikEngine::getSpectralData(float* destination64) const
{
    bool found = false;
    for (const auto& v : voices)
    {
        if (v->isActive() && v->getType() == VoiceType::Additive)
        {
            auto* av = static_cast<Synthesis::AdditiveVoice*>(v.get());
            auto& partials = av->getResonator().getPartialAmplitudes();
            for (int i = 0; i < 64; ++i) destination64[i] = partials[i];
            found = true;
            break;
        }
    }
    
    if (!found)
    {
        for (int i = 0; i < 64; ++i) destination64[i] = 0.0f;
    }
}

void NeuronikEngine::getEnvelopeLevels(float& amp, float& filter) const
{
    for (const auto& v : voices)
    {
        if (v->isActive() && v->getType() == VoiceType::Additive)
        {
            auto* av = static_cast<Synthesis::AdditiveVoice*>(v.get());
            amp = av->getAmpEnvelopeLevel();
            filter = av->getFilterEnvelopeLevel();
            return;
        }
    }
    amp = 0.0f;
    filter = 0.0f;
}

void NeuronikEngine::getModulationValues(float* destination, int count) const
{
    if (destination == nullptr || count <= 0) return;
    
    int numToCopy = dsp::jmin(count, (int)lastModulations.size());
    for (int i = 0; i < numToCopy; ++i)
        destination[i] = lastModulations[i];
        
    // Fill remaining with 0
    for (int i = numToCopy; i < count; ++i)
        destination[i] = 0.0f;
}

void NeuronikEngine::loadModel(const Common::SpectralModel& model, int slot)
{
    for (auto& v : voices)
    {
        if (v->getType() == VoiceType::Additive)
            static_cast<Synthesis::AdditiveVoice*>(v.get())->loadModel(model, slot);
    }
}

void NeuronikEngine::setVoiceParams(const NEURONiK::DSP::Synthesis::AdditiveVoice::Params& p)
{
    pendingVoiceParams = p;
}

// MORPH del pad XY: read-modify-write de pendingVoiceParams. No toca morphZ
// (el eje temporal es parametro propio, morphZ/morphZ2/morphZ3) ni el resto
// de la ficha: solo los dos ejes del pad. Viaja por el mismo canal que
// setVoiceParams, asi que el handoff a las voces es el de siempre.
void NeuronikEngine::setMorph (float morphX, float morphY)
{
    pendingVoiceParams.morphX = morphX;
    pendingVoiceParams.morphY = morphY;
}

// Eje temporal del morph (FASE 10): frame canonico de la capa 0.
void NeuronikEngine::setMorphZ (float morphZ)
{
    pendingVoiceParams.morphZ = morphZ;
}

// FASE 11.4: el VOLUMEN de las capas 1 y 2 (la capa 0 es el fondo, siempre
// al maximo). Mismo canal RT-safe que setMorphZ; el clampeo lo hace el
// resonador al consumirlo.
void NeuronikEngine::setVoiceLayerMorph (float layerGain2, float layerGain3)
{
    pendingVoiceParams.layerGain2 = layerGain2;
    pendingVoiceParams.layerGain3 = layerGain3;
}

// ADSR de las DOS envolventes (canal del worklet, sin APVTS): mismo
// read-modify-write de los tres de arriba, limitado a los ocho tramos. Las
// voces los reciben en el updateParameters() del proximo bloque
// (Envelope::setParameters ya clampea tiempos a >= 0.1 ms y el sustain a 0..1).
void NeuronikEngine::setVoiceEnvelope (float attack, float decay, float sustain, float release,
                                       float fAttack, float fDecay, float fSustain, float fRelease)
{
    pendingVoiceParams.attack  = attack;
    pendingVoiceParams.decay   = decay;
    pendingVoiceParams.sustain = sustain;
    pendingVoiceParams.release = release;
    pendingVoiceParams.fAttack  = fAttack;
    pendingVoiceParams.fDecay   = fDecay;
    pendingVoiceParams.fSustain = fSustain;
    pendingVoiceParams.fRelease = fRelease;
}

void NeuronikEngine::handleMidiEvent(const dsp::MidiMessage& m)
{
    int channel = m.getChannel();

    if (m.isNoteOn())
    {
        const int limit = activeVoiceLimit.load();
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
                v->noteOff(m.getFloatVelocity(), true);
        }
    }
    else if (m.isPitchWheel())
    {
        float bendSemitones = ((float)m.getPitchWheelValue() - 8192.0f) / 8192.0f * 48.0f; // Scale to 48 semitones
        // La misma deflection, normalizada, para la matriz: una sola verdad
        // para la voz y para la ruta de modulación.
        pitchBendSource_ = (float)m.getPitchWheelValue() / 8192.0f - 1.0f;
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
        // Igual que el pitch bend: la presión es tambien fuente de la matriz.
        aftertouchSource_ = pressure;
        
        for (auto& v : voices)
        {
            if (v->isActive() && (v->getChannel() == channel))
                v->notePressure(pressure);
        }
    }
    else if (m.isController() && m.getControllerNumber() == 1)
    {
        // CC 1 es la rueda de modulacion del MIDI estandar, y la tabla la
        // ofrece como fuente: sin esto seguia sin modular nada.
        modWheelSource_ = (float)m.getControllerValue() / 127.0f;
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
