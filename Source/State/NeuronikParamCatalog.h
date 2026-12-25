#pragma once

#include "PluginWrapper/IPluginEngine.h"
#include "ModDestinationTable.h"
#include "../DSP/FxCatalogue.h"
#include "../DSP/FxSlots.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace NEURONiK::State
{

struct ParamMeta
{
    abd::plugin::ParamDescriptor desc;
    float skew { 1.0f };
    bool isChoice { false };
    bool isBool { false };
};

inline const std::vector<ParamMeta>& getParamCatalog()
{
    static const std::vector<ParamMeta> catalog = []()
    {
        std::vector<ParamMeta> list;
        list.reserve(140);
        std::uint32_t nextId = 0;

        auto addFloat = [&](const char* key, const char* name, const char* mod,
                            float minV, float maxV, float defV, float skew = 1.0f)
        {
            ParamMeta m;
            m.desc = { nextId++, key, name, mod, minV, maxV, defV, abd::plugin::kParamAutomatable };
            m.skew = skew;
            list.push_back(m);
        };

        auto addBool = [&](const char* key, const char* name, const char* mod, bool defV)
        {
            ParamMeta m;
            m.desc = { nextId++, key, name, mod, 0.0f, 1.0f, defV ? 1.0f : 0.0f,
                       abd::plugin::kParamAutomatable | abd::plugin::kParamStepped | abd::plugin::kParamBoolean };
            m.isBool = true;
            list.push_back(m);
        };

        auto addChoice = [&](const char* key, const char* name, const char* mod, int count, int defIdx)
        {
            ParamMeta m;
            m.desc = { nextId++, key, name, mod, 0.0f, static_cast<float>(std::max(1, count - 1)),
                       static_cast<float>(defIdx),
                       abd::plugin::kParamAutomatable | abd::plugin::kParamStepped };
            m.isChoice = true;
            list.push_back(m);
        };

        // Core & Oscillator
        addFloat("masterLevel", "Master Level", "Master", 0.0f, 1.0f, 0.8f);
        addFloat("masterBPM", "Master BPM", "Master", 20.0f, 400.0f, 120.0f);
        addChoice("engineType", "Engine Type", "Engine", 2, 0);

        addFloat("oscLevel", "Osc Level", "Osc", 0.0f, 1.0f, 1.0f);
        addFloat("oscInharmonicity", "Inharmonicity", "Osc", 0.0f, 1.0f, 0.0f);
        addFloat("oscRoughness", "Roughness", "Osc", 0.0f, 0.5f, 0.0f);
        addFloat("morphX", "Morph X", "Morph", 0.0f, 1.0f, 0.0f);
        addFloat("morphY", "Morph Y", "Morph", 0.0f, 1.0f, 0.0f);
        addFloat("morphZ", "Morph Z", "Morph", 0.0f, 1.0f, 0.0f);
        addFloat("morphZ2", "Morph Z 2", "Morph", 0.0f, 1.0f, 0.0f);
        addFloat("morphZ3", "Morph Z 3", "Morph", 0.0f, 1.0f, 0.0f);
        addFloat("oscExciteNoise", "Excite Noise", "Neurotik", 0.0f, 1.0f, 0.1f);
        addFloat("excitationColor", "Excite Color", "Neurotik", 0.0f, 1.0f, 0.5f);
        addFloat("impulseMix", "Impulse Mix", "Neurotik", 0.0f, 1.0f, 0.8f);
        addFloat("oscExciteBow", "Bow Excite", "Neurotik", 0.0f, 1.0f, 0.0f);
        addFloat("resonatorRes", "Res Bank Resonance", "Neurotik", 0.5f, 1.0f, 0.99f, 0.4f);
        addFloat("unisonDetune", "Spectral Detune", "Unison", 0.0f, 0.1f, 0.01f, 0.5f);
        addFloat("unisonSpread", "Spectral Spread", "Unison", 0.0f, 1.0f, 0.5f);
        addBool("unisonEnabled", "Spectral Unison", "Unison", false);

        // Amp Envelope
        addFloat("envAttack", "Attack", "Env", 0.001f, 5.0f, 0.01f, 0.5f);
        addFloat("envDecay", "Decay", "Env", 0.001f, 5.0f, 0.1f, 0.5f);
        addFloat("envSustain", "Sustain", "Env", 0.0f, 1.0f, 0.7f);
        addFloat("envRelease", "Release", "Env", 0.01f, 5.0f, 0.5f, 0.5f);

        // Filter & Filter Env
        addFloat("filterCutoff", "Cutoff", "Filter", 20.0f, 20000.0f, 20000.0f, 0.3f);
        addFloat("filterRes", "Resonance", "Filter", 0.0f, 1.0f, 0.1f);
        addFloat("filterAttack", "Filter Attack", "Filter", 0.001f, 5.0f, 0.01f, 0.5f);
        addFloat("filterDecay", "Filter Decay", "Filter", 0.001f, 5.0f, 0.1f, 0.5f);
        addFloat("filterSustain", "Filter Sustain", "Filter", 0.0f, 1.0f, 0.7f);
        addFloat("filterRelease", "Filter Release", "Filter", 0.01f, 5.0f, 0.5f, 0.5f);

        // Resonator
        addFloat("resonatorRolloff", "Harmonic Roll-off", "Resonator", 0.1f, 4.0f, 1.0f, 0.5f);
        addFloat("resonatorParity", "Odd/Even Balance", "Resonator", 0.0f, 1.0f, 0.5f);
        addFloat("resonatorShift", "Spectral Shift", "Resonator", 0.5f, 2.0f, 1.0f, 0.5f);

        // FX Bus (4 slots x 15 params) - store stable strings in static deque/vector
        static std::vector<std::string> stableStrings;
        stableStrings.reserve(200);
        auto keepStr = [](std::string s) -> const char*
        {
            stableStrings.push_back(std::move(s));
            return stableStrings.back().c_str();
        };

        const int fxTypeCount = 1 + NEURONiK::DSP::fxNeuronikCatalogueSize();
        for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
        {
            const std::string prefix = "fx" + std::to_string(slot + 1);
            const std::string labelPrefix = "FX " + std::to_string(slot + 1);
            const char* modName = keepStr(labelPrefix);

            addChoice(keepStr(prefix + "Type"), keepStr(labelPrefix + " Type"), modName,
                      fxTypeCount, NEURONiK::DSP::fxDefaultTypeForSlot(slot));
            addFloat(keepStr(prefix + "Gain"), keepStr(labelPrefix + " Gain"), modName, 0.0f, 2.0f, 1.0f);
            addFloat(keepStr(prefix + "Mix"), keepStr(labelPrefix + " Mix"), modName,
                     0.0f, 1.0f, NEURONiK::DSP::fxDefaultSlotMix(slot));

            for (int p = 0; p < NEURONiK::DSP::kFxBusParams; ++p)
            {
                addFloat(keepStr(prefix + "Param" + std::to_string(p + 1)),
                         keepStr(labelPrefix + " Param " + std::to_string(p + 1)),
                         modName, 0.0f, 1.0f, NEURONiK::DSP::fxDefaultSlotParam(slot, p));
            }
        }

        // Legacy Flat FX Params
        addFloat("fxDelayTime", "Delay Time", "FX Legacy", 0.01f, 2.0f, 0.3f, 0.5f);
        addFloat("fxDelayFeedback", "Delay FB", "FX Legacy", 0.0f, 0.95f, 0.4f);
        addChoice("fxDelaySync", "Delay Sync", "FX Legacy", 2, 0);
        addChoice("fxDelayDivision", "Delay Division", "FX Legacy", 9, 2);

        addFloat("fxChorusRate", "Chorus Rate", "FX Legacy", 0.1f, 8.0f, 1.0f, 0.5f);
        addFloat("fxChorusDepth", "Chorus Depth", "FX Legacy", 0.0f, 1.0f, 0.2f);
        addFloat("fxChorusMix", "Chorus Mix", "FX Legacy", 0.0f, 1.0f, 0.0f);

        addFloat("fxReverbSize", "Reverb Size", "FX Legacy", 0.0f, 1.0f, 0.5f);
        addFloat("fxReverbDamping", "Reverb Damping", "FX Legacy", 0.0f, 1.0f, 0.5f);
        addFloat("fxReverbWidth", "Reverb Width", "FX Legacy", 0.0f, 1.0f, 1.0f);
        addFloat("fxReverbMix", "Reverb Mix", "FX Legacy", 0.0f, 1.0f, 0.0f);

        // Global / MIDI / Freeze
        addBool("midiThru", "MIDI Thru", "MIDI", false);
        addFloat("randomStrength", "Random Strength", "Global", 0.0f, 1.0f, 0.7f);
        addBool("freezeResonator", "Freeze Resonator", "Freeze", false);
        addBool("freezeFilter", "Freeze Filter", "Freeze", false);
        addBool("freezeEnvelopes", "Freeze Envelopes", "Freeze", false);
        addChoice("velocityCurve", "Velocity Curve", "MIDI", 3, 0);
        addChoice("midiChannel", "MIDI Channel", "MIDI", 17, 0);

        // LFO 1 & 2
        addChoice("lfo1Waveform", "LFO 1 Wave", "LFO 1", 6, 0);
        addFloat("lfo1RateHz", "LFO 1 Rate", "LFO 1", 0.01f, 20.0f, 1.0f, 0.5f);
        addChoice("lfo1SyncMode", "LFO 1 Sync", "LFO 1", 2, 0);
        addChoice("lfo1RhythmicDivision", "LFO 1 Div", "LFO 1", 9, 2);
        addFloat("lfo1Depth", "LFO 1 Depth", "LFO 1", 0.0f, 1.0f, 1.0f);

        addChoice("lfo2Waveform", "LFO 2 Wave", "LFO 2", 6, 0);
        addFloat("lfo2RateHz", "LFO 2 Rate", "LFO 2", 0.01f, 20.0f, 1.0f, 0.5f);
        addChoice("lfo2SyncMode", "LFO 2 Sync", "LFO 2", 2, 0);
        addChoice("lfo2RhythmicDivision", "LFO 2 Div", "LFO 2", 9, 2);
        addFloat("lfo2Depth", "LFO 2 Depth", "LFO 2", 0.0f, 1.0f, 1.0f);

        // Mod Matrix (4 slots)
        constexpr int kSrcCount = 8;
        constexpr int kDstCount = static_cast<int>(kModDestinationCount);
        const int defSrc[4] = { 6, 7, 0, 0 };
        const int defDst[4] = { 1, 10, 0, 0 };
        const float defAmt[4] = { 1.0f, 1.0f, 0.0f, 0.0f };

        for (int s = 0; s < 4; ++s)
        {
            const std::string pfx = "mod" + std::to_string(s + 1);
            const std::string lfx = "Mod " + std::to_string(s + 1);
            const char* modName = keepStr(lfx);
            addChoice(keepStr(pfx + "Source"), keepStr(lfx + " Source"), modName, kSrcCount, defSrc[s]);
            addChoice(keepStr(pfx + "Destination"), keepStr(lfx + " Dest"), modName, kDstCount, defDst[s]);
            addFloat(keepStr(pfx + "Amount"), keepStr(lfx + " Amount"), modName, -1.0f, 1.0f, defAmt[s]);
        }

        return list;
    }();
    return catalog;
}

inline std::span<const abd::plugin::ParamDescriptor> getParamDescriptors()
{
    static const std::vector<abd::plugin::ParamDescriptor> descs = []()
    {
        std::vector<abd::plugin::ParamDescriptor> v;
        const auto& cat = getParamCatalog();
        v.reserve(cat.size());
        for (const auto& m : cat)
            v.push_back(m.desc);
        return v;
    }();
    return descs;
}

class FlatParamStore
{
public:
    FlatParamStore()
    {
        const auto& cat = getParamCatalog();
        values.reserve(cat.size());
        for (std::size_t i = 0; i < cat.size(); ++i)
        {
            values.push_back(std::make_unique<std::atomic<float>>(cat[i].desc.defaultValue));
            indexByKey.emplace(cat[i].desc.key, i);
        }
    }

    std::size_t count() const noexcept { return values.size(); }

    int findIndex(std::string_view key) const noexcept
    {
        auto it = indexByKey.find(key);
        return it == indexByKey.end() ? -1 : static_cast<int>(it->second);
    }

    float getPlain(std::size_t idx) const noexcept
    {
        return idx < values.size() ? values[idx]->load(std::memory_order_relaxed) : 0.0f;
    }

    float getPlain(std::string_view key) const noexcept
    {
        const int idx = findIndex(key);
        return idx >= 0 ? getPlain(static_cast<std::size_t>(idx)) : 0.0f;
    }

    void setPlain(std::size_t idx, float plain) noexcept
    {
        if (idx >= values.size()) return;
        const auto& m = getParamCatalog()[idx];
        const float clamped = std::clamp(plain, m.desc.minValue, m.desc.maxValue);
        values[idx]->store(clamped, std::memory_order_relaxed);
    }

    bool setPlainByKey(std::string_view key, float plain) noexcept
    {
        const int idx = findIndex(key);
        if (idx < 0) return false;
        setPlain(static_cast<std::size_t>(idx), plain);
        return true;
    }

    float getNormalized(std::size_t idx) const noexcept
    {
        if (idx >= values.size()) return 0.0f;
        const auto& m = getParamCatalog()[idx];
        const float span = m.desc.maxValue - m.desc.minValue;
        if (span <= 0.0f) return 0.0f;
        const float prop = std::clamp((getPlain(idx) - m.desc.minValue) / span, 0.0f, 1.0f);
        if (m.isChoice || m.isBool) return prop;
        return (m.skew != 1.0f && prop > 0.0f) ? std::pow(prop, m.skew) : prop;
    }

    float denormalize(std::size_t idx, float norm) const noexcept
    {
        if (idx >= values.size()) return 0.0f;
        const auto& m = getParamCatalog()[idx];
        const float n = std::clamp(norm, 0.0f, 1.0f);
        const float span = m.desc.maxValue - m.desc.minValue;
        if (m.isChoice || m.isBool)
            return std::round(m.desc.minValue + n * span);
        const float prop = (m.skew != 1.0f && n > 0.0f) ? std::pow(n, 1.0f / m.skew) : n;
        return m.desc.minValue + prop * span;
    }

    void resetToDefaults() noexcept
    {
        const auto& cat = getParamCatalog();
        for (std::size_t i = 0; i < cat.size(); ++i)
            values[i]->store(cat[i].desc.defaultValue, std::memory_order_relaxed);
    }

private:
    std::vector<std::unique_ptr<std::atomic<float>>> values;
    std::unordered_map<std::string_view, std::size_t> indexByKey;
};

} // namespace NEURONiK::State
