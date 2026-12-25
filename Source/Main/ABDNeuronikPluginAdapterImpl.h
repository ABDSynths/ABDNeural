/*
  ==============================================================================

    ABDNeuronikPluginAdapterImpl.h
    Internal class and helper declarations for ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#pragma once

#include "PluginWrapper/IPluginEngine.h"
#include "PluginWrapper/SpscQueue.h"

#include "../State/NeuronikParamCatalog.h"
#include "../Common/SpectralModel.h"
#include "../DSP/CoreModules/NeuronikEngine.h"
#include "../DSP/CoreModules/NeurotikEngine.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace NEURONiK::Plugin::detail
{
namespace fs = std::filesystem;

std::string jsonEscape(std::string_view s);
fs::path getUserDocumentsDir();
fs::path getModelsDir();
fs::path getPresetsDir();
void writeDryDiagLog(std::string_view tag, std::string_view message);
fs::path findRepoAssetsModelsDir();
void copyFactoryAssetsIfMissing();
std::string readFileText(const fs::path& p);
bool loadModelFromJsonFile(const fs::path& p, NEURONiK::Common::SpectralModel& out);
std::string extractXmlAttr(std::string_view tag, std::string_view attrName);
bool sanitizePresetName(std::string_view name, std::string& out);
fs::path openModelFileDialog(const fs::path& initialDir);

} // namespace NEURONiK::Plugin::detail

namespace NEURONiK::Plugin
{

class ABDNeuronikPluginAdapter final : public abd::plugin::IPluginEngine
{
public:
    ABDNeuronikPluginAdapter();
    ~ABDNeuronikPluginAdapter() override = default;

    // --- ISoundEngine ---
    void prepare(double sr, int maxBlockSize) noexcept override;
    void reset() noexcept override;

    const char* getEngineTypeId() const noexcept override { return "neuronik"; }
    const char* getEngineDisplayName() const noexcept override { return "NEURONiK"; }
    bool supportsDrumMode() const noexcept override { return false; }

    const abd::engines::EngineControlInputDescriptor* getControlInputDescriptors(std::size_t& outCount) const noexcept override;
    void setControlInputs(const float*, std::size_t) noexcept override {}
    void clearControlInputs() noexcept override {}

    void setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept override;
    void noteOn(int midiNote, float velocity01, float accent01) noexcept override;
    void noteOff(int midiNote) noexcept override;
    void allNotesOff() noexcept override;
    void setSustainPedal(bool down) noexcept override;
    void handleRawMidi(const std::uint8_t* data, std::size_t size) noexcept override;
    bool renderBlock(float* outL, float* outR, int numSamples) noexcept override;

    // --- IPluginEngine ---
    std::size_t getParamCount() const noexcept override { return params.count(); }
    const abd::plugin::ParamDescriptor* getParamDescriptors() const noexcept override;
    float getParamByIndex(std::uint32_t index) const noexcept override;
    void setParamByIndex(std::uint32_t index, float plainValue) noexcept override;
    bool setParamByKey(std::string_view key, float plainValue) noexcept override;
    bool getParamByKey(std::string_view key, float& outValue) const noexcept override;

    std::string serializeStateJson() const override;
    bool deserializeStateJson(std::string_view jsonText) override;
    std::string handleCustomBridgeCall(std::string_view method, std::string_view argsJson) override;
    std::string getTelemetryJson() const override;

private:
    int getConfiguredMidiChannel() const noexcept;
    float applyVelocityCurve(float vel01) const noexcept;
    void handleSpecialParamSideEffects(std::string_view key, float plainValue) noexcept;
    void applyAllFxSlotTypes() noexcept;
    void fillGlobalParams(NEURONiK::DSP::GlobalParams& gParams) const noexcept;
    void syncEngineParamsInternal() noexcept;

    void loadDefaultModels();
    bool loadModelFileIntoSlot(const std::filesystem::path& p, int slot);
    bool loadPresetByName(const std::string& name);
    bool savePresetByName(const std::string& name);

    std::string buildSyncAllParamsJson() const;
    std::string buildModelsStateJson() const;
    std::string buildPresetListJson() const;
    std::string buildMidiNoteStateJson() const;
    static std::string buildPresetErrorJson(std::string_view op, std::string_view detail);
    static std::string buildModelErrorJson(int slot, std::string_view detail);

    NEURONiK::State::FlatParamStore params;
    std::unique_ptr<NEURONiK::DSP::NeuronikEngine> neuronikEngine;
    std::unique_ptr<NEURONiK::DSP::NeurotikEngine> neurotikEngine;
    std::atomic<NEURONiK::DSP::ISynthesisEngine*> activeEnginePtr { nullptr };
    std::atomic<bool> paramsDirty { true };

    abd::plugin::SpscQueue<dsp::MidiMessage, 1024> midiQueue;
    dsp::MidiBuffer midiBuf;

    std::array<NEURONiK::Common::SpectralModel, 4> loadedModels {};
    std::array<std::string, 4> modelPaths {};
    std::array<std::string, 4> modelNames {};
    std::array<bool, 128> heldNotes {};
    float lastPitchBend { 0.0f };
    float lastModWheel { 0.0f };
    std::string currentPresetName { "Init" };

    double sampleRate { 44100.0 };
    int blockSize { 512 };
    mutable std::atomic<std::uint64_t> telemetrySeq { 0 };
};

} // namespace NEURONiK::Plugin
