/*
  ==============================================================================

    ABDNeuronikPluginAdapterMidiAudio.cpp
    MIDI event handling, audio rendering, and parameter synchronization for
    ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include "../DSP/CoreModules/RhythmicDivision.h"
#include "../DSP/Synthesis/AdditiveVoice.h"
#include "../DSP/Synthesis/NeurotikVoice.h"

#include <algorithm>
#include <cmath>

namespace NEURONiK::Plugin
{

void ABDNeuronikPluginAdapter::noteOn(int midiNote, float velocity01, float /*accent01*/) noexcept
{
    const int ch = getConfiguredMidiChannel();
    const float vel = applyVelocityCurve(std::clamp(velocity01, 0.0f, 1.0f));
    if (midiNote >= 0 && midiNote < 128)
        heldNotes[static_cast<std::size_t>(midiNote)] = true;
    midiQueue.push(dsp::MidiMessage::noteOn(ch, std::clamp(midiNote, 0, 127), vel));
}

void ABDNeuronikPluginAdapter::noteOff(int midiNote) noexcept
{
    const int ch = getConfiguredMidiChannel();
    if (midiNote >= 0 && midiNote < 128)
        heldNotes[static_cast<std::size_t>(midiNote)] = false;
    midiQueue.push(dsp::MidiMessage::noteOff(ch, std::clamp(midiNote, 0, 127), 0.0f));
}

void ABDNeuronikPluginAdapter::allNotesOff() noexcept
{
    heldNotes.fill(false);
    midiQueue.push(dsp::MidiMessage::controllerEvent(getConfiguredMidiChannel(), 123, 0));
}

void ABDNeuronikPluginAdapter::setSustainPedal(bool down) noexcept
{
    const int ch = getConfiguredMidiChannel();
    midiQueue.push(dsp::MidiMessage::controllerEvent(ch, 64, down ? 127 : 0));
}

void ABDNeuronikPluginAdapter::handleRawMidi(const std::uint8_t* data, std::size_t size) noexcept
{
    if (data == nullptr || size == 0) return;

    const std::uint8_t status = data[0];
    const std::uint8_t type = status & 0xF0u;
    const int msgCh = (status & 0x0Fu) + 1;
    const int filterCh = static_cast<int>(std::lround(params.getPlain("midiChannel")));
    if (filterCh > 0 && msgCh != filterCh)
        return;

    if (type == 0x90u && size >= 3)
    {
        const int note = data[1] & 0x7Fu;
        const int vel = data[2] & 0x7Fu;
        if (vel == 0)
        {
            heldNotes[static_cast<std::size_t>(note)] = false;
            midiQueue.push(dsp::MidiMessage::noteOff(msgCh, note, 0.0f));
        }
        else
        {
            heldNotes[static_cast<std::size_t>(note)] = true;
            const float curved = applyVelocityCurve(static_cast<float>(vel) / 127.0f);
            midiQueue.push(dsp::MidiMessage::noteOn(msgCh, note, curved));
        }
    }
    else if (type == 0x80u && size >= 3)
    {
        const int note = data[1] & 0x7Fu;
        heldNotes[static_cast<std::size_t>(note)] = false;
        midiQueue.push(dsp::MidiMessage::noteOff(msgCh, note, 0.0f));
    }
    else if (type == 0xE0u && size >= 3)
    {
        const int val14 = (data[1] & 0x7Fu) | ((data[2] & 0x7Fu) << 7);
        lastPitchBend = (static_cast<float>(val14) - 8192.0f) / 8192.0f;
        midiQueue.push(dsp::MidiMessage::pitchWheel(msgCh, val14));
    }
    else if (type == 0xB0u && size >= 3)
    {
        const int cc = data[1] & 0x7Fu;
        const int val = data[2] & 0x7Fu;
        if (cc == 1)
            lastModWheel = static_cast<float>(val) / 127.0f;
        midiQueue.push(dsp::MidiMessage::controllerEvent(msgCh, cc, val));
    }
    else if (type == 0xD0u && size >= 2)
    {
        midiQueue.push(dsp::MidiMessage::channelPressureChange(msgCh, data[1] & 0x7Fu));
    }
}

bool ABDNeuronikPluginAdapter::renderBlock(float* outL, float* outR, int numSamples) noexcept
{
    if (outL == nullptr || outR == nullptr || numSamples <= 0)
        return false;

    if (paramsDirty.exchange(false, std::memory_order_acq_rel))
        syncEngineParamsInternal();

    auto* eng = activeEnginePtr.load(std::memory_order_acquire);
    if (eng == nullptr)
    {
        std::fill_n(outL, numSamples, 0.0f);
        std::fill_n(outR, numSamples, 0.0f);
        return false;
    }

    midiBuf.clear();
    dsp::MidiMessage msg;
    while (midiQueue.pop(msg))
        midiBuf.addEvent(msg, 0);

    float* channels[2] = { outL, outR };
    dsp::AudioBuffer<float> audioBuf;
    audioBuf.setDataToReferTo(channels, 2, numSamples);
    audioBuf.clear();

    eng->renderNextBlock(audioBuf, midiBuf);
    return true;
}

void ABDNeuronikPluginAdapter::fillGlobalParams(NEURONiK::DSP::GlobalParams& gParams) const noexcept
{
    gParams.masterLevel = params.getPlain("masterLevel");
    gParams.bpm = params.getPlain("masterBPM");

    static constexpr const char* kFxMixKeys[4]  = { "fx1Mix",  "fx2Mix",  "fx3Mix",  "fx4Mix" };
    static constexpr const char* kFxGainKeys[4] = { "fx1Gain", "fx2Gain", "fx3Gain", "fx4Gain" };
    static constexpr const char* kFxParamKeys[4][12] = {
        { "fx1Param1", "fx1Param2", "fx1Param3", "fx1Param4", "fx1Param5", "fx1Param6", "fx1Param7", "fx1Param8", "fx1Param9", "fx1Param10", "fx1Param11", "fx1Param12" },
        { "fx2Param1", "fx2Param2", "fx2Param3", "fx2Param4", "fx2Param5", "fx2Param6", "fx2Param7", "fx2Param8", "fx2Param9", "fx2Param10", "fx2Param11", "fx2Param12" },
        { "fx3Param1", "fx3Param2", "fx3Param3", "fx3Param4", "fx3Param5", "fx3Param6", "fx3Param7", "fx3Param8", "fx3Param9", "fx3Param10", "fx3Param11", "fx3Param12" },
        { "fx4Param1", "fx4Param2", "fx4Param3", "fx4Param4", "fx4Param5", "fx4Param6", "fx4Param7", "fx4Param8", "fx4Param9", "fx4Param10", "fx4Param11", "fx4Param12" },
    };
    for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
    {
        auto& bus = gParams.fx[slot];
        bus.mix = params.getPlain(kFxMixKeys[slot]);
        bus.gain = params.getPlain(kFxGainKeys[slot]);
        for (int i = 0; i < NEURONiK::DSP::kFxBusParams; ++i)
            bus.params[i] = params.getPlain(kFxParamKeys[slot][i]);
    }

    gParams.chorusRate = params.getPlain("fxChorusRate");
    gParams.chorusDepth = params.getPlain("fxChorusDepth");
    gParams.chorusMix = params.getPlain("fxChorusMix");

    gParams.reverbSize = params.getPlain("fxReverbSize");
    gParams.reverbDamping = params.getPlain("fxReverbDamping");
    gParams.reverbWidth = params.getPlain("fxReverbWidth");
    gParams.reverbMix = params.getPlain("fxReverbMix");

    const int delayDivision = static_cast<int>(std::lround(params.getPlain("fxDelayDivision")));
    const bool delaySynced = static_cast<int>(std::lround(params.getPlain("fxDelaySync"))) == 1;
    gParams.delayTime = delaySynced
        ? static_cast<float>(NEURONiK::DSP::Core::secondsForDivision(delayDivision, gParams.bpm))
        : params.getPlain("fxDelayTime");
    gParams.delayFB = params.getPlain("fxDelayFeedback");

    gParams.lfo1.waveform = static_cast<int>(std::lround(params.getPlain("lfo1Waveform")));
    gParams.lfo1.rateHz = params.getPlain("lfo1RateHz");
    gParams.lfo1.depth = params.getPlain("lfo1Depth");
    gParams.lfo1.syncMode = static_cast<int>(std::lround(params.getPlain("lfo1SyncMode")));
    gParams.lfo1.rhythmicDivision = static_cast<int>(std::lround(params.getPlain("lfo1RhythmicDivision")));

    gParams.lfo2.waveform = static_cast<int>(std::lround(params.getPlain("lfo2Waveform")));
    gParams.lfo2.rateHz = params.getPlain("lfo2RateHz");
    gParams.lfo2.depth = params.getPlain("lfo2Depth");
    gParams.lfo2.syncMode = static_cast<int>(std::lround(params.getPlain("lfo2SyncMode")));
    gParams.lfo2.rhythmicDivision = static_cast<int>(std::lround(params.getPlain("lfo2RhythmicDivision")));

    static constexpr const char* kModSrcKeys[4] = { "mod1Source",      "mod2Source",      "mod3Source",      "mod4Source" };
    static constexpr const char* kModDstKeys[4] = { "mod1Destination", "mod2Destination", "mod3Destination", "mod4Destination" };
    static constexpr const char* kModAmtKeys[4] = { "mod1Amount",      "mod2Amount",      "mod3Amount",      "mod4Amount" };
    for (int i = 0; i < 4; ++i)
    {
        gParams.modMatrix[i].source = static_cast<int>(std::lround(params.getPlain(kModSrcKeys[i])));
        gParams.modMatrix[i].destination = static_cast<int>(std::lround(params.getPlain(kModDstKeys[i])));
        gParams.modMatrix[i].amount = params.getPlain(kModAmtKeys[i]);
    }
}

void ABDNeuronikPluginAdapter::syncEngineParamsInternal() noexcept
{
    NEURONiK::DSP::GlobalParams gParams;
    fillGlobalParams(gParams);

    auto* eng = activeEnginePtr.load(std::memory_order_acquire);
    if (eng == neuronikEngine.get())
    {
        NEURONiK::DSP::Synthesis::AdditiveVoice::Params vParams;
        vParams.oscLevel = params.getPlain("oscLevel");
        vParams.attack = params.getPlain("envAttack") * 1000.0f;
        vParams.decay = params.getPlain("envDecay") * 1000.0f;
        vParams.sustain = params.getPlain("envSustain");
        vParams.release = params.getPlain("envRelease") * 1000.0f;
        vParams.filterCutoff = params.getPlain("filterCutoff");
        vParams.filterRes = params.getPlain("filterRes");
        vParams.fAttack = params.getPlain("filterAttack") * 1000.0f;
        vParams.fDecay = params.getPlain("filterDecay") * 1000.0f;
        vParams.fSustain = params.getPlain("filterSustain");
        vParams.fRelease = params.getPlain("filterRelease") * 1000.0f;
        vParams.morphX = params.getPlain("morphX");
        vParams.morphY = params.getPlain("morphY");
        vParams.morphZ = params.getPlain("morphZ");
        vParams.morphZ2 = params.getPlain("morphZ2");
        vParams.morphZ3 = params.getPlain("morphZ3");
        vParams.inharmonicity = params.getPlain("oscInharmonicity");
        vParams.roughness = params.getPlain("oscRoughness");
        vParams.resonatorParity = params.getPlain("resonatorParity");
        vParams.resonatorShift = params.getPlain("resonatorShift");
        vParams.resonatorRollOff = params.getPlain("resonatorRolloff");
        vParams.unisonDetune = params.getPlain("unisonDetune");
        vParams.unisonSpread = params.getPlain("unisonSpread");
        neuronikEngine->setVoiceParams(vParams);
        neuronikEngine->setGlobalParams(gParams);
    }
    else if (eng == neurotikEngine.get())
    {
        NEURONiK::DSP::Synthesis::NeurotikVoice::Params ntParams;
        ntParams.level = params.getPlain("oscLevel");
        ntParams.attack = params.getPlain("envAttack") * 1000.0f;
        ntParams.decay = params.getPlain("envDecay") * 1000.0f;
        ntParams.sustain = params.getPlain("envSustain");
        ntParams.release = params.getPlain("envRelease") * 1000.0f;
        ntParams.morphX = params.getPlain("morphX");
        ntParams.morphY = params.getPlain("morphY");
        ntParams.morphZ = params.getPlain("morphZ");
        ntParams.morphZ2 = params.getPlain("morphZ2");
        ntParams.morphZ3 = params.getPlain("morphZ3");
        ntParams.excitationNoise = params.getPlain("oscExciteNoise");
        ntParams.excitationColor = params.getPlain("excitationColor");
        ntParams.impulseMix = params.getPlain("impulseMix");
        ntParams.bowExcite = params.getPlain("oscExciteBow");
        ntParams.resonatorResonance = params.getPlain("resonatorRes");
        ntParams.unisonDetune = params.getPlain("unisonDetune");
        ntParams.unisonSpread = params.getPlain("unisonSpread");
        neurotikEngine->setVoiceParams(ntParams);
        neurotikEngine->setGlobalParams(gParams);
    }
}

} // namespace NEURONiK::Plugin
