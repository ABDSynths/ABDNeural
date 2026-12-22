#include "PluginWrapper/IPluginEngine.h"

// El fabricante que el bundle declara. CMake lo pasa desde la MISMA variable
// que el nombre de fabricante del proyecto (NEURONIK_MANUFACTURER_NAME), para
// que el descriptor y el test de carga no puedan decir cosas distintas.
#ifndef NEURONIK_VENDOR
 #define NEURONIK_VENDOR "ABD Neural Audio"
#endif
#include "PluginWrapper/SpscQueue.h"
#include <choc/text/choc_JSON.h>

#include "../State/NeuronikParamCatalog.h"
#include "../Common/SpectralModel.h"
#include "../DSP/CoreModules/NeuronikEngine.h"
#include "../DSP/CoreModules/NeurotikEngine.h"
#include "../DSP/CoreModules/RhythmicDivision.h"
#include "../DSP/Synthesis/AdditiveVoice.h"
#include "../DSP/Synthesis/NeurotikVoice.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#endif

namespace
{
namespace fs = std::filesystem;

std::string jsonEscape(std::string_view s)
{
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;      break;
        }
    }
    return out;
}

fs::path getUserDocumentsDir()
{
#if defined(_WIN32)
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &path)) && path != nullptr)
    {
        fs::path p(path);
        CoTaskMemFree(path);
        return p;
    }
    if (const char* up = std::getenv("USERPROFILE"))
        return fs::path(up) / "Documents";
#else
    if (const char* home = std::getenv("HOME"))
        return fs::path(home) / "Documents";
#endif
    return fs::current_path();
}

fs::path getModelsDir()
{
    auto docs = getUserDocumentsDir() / "NEURONiK" / "Models";
    std::error_code ec;
    fs::create_directories(docs, ec);
    return docs;
}

fs::path getPresetsDir()
{
    auto docs = getUserDocumentsDir() / "NEURONiK" / "Presets";
    std::error_code ec;
    fs::create_directories(docs, ec);
    return docs;
}

void writeDryDiagLog(std::string_view tag, std::string_view message)
{
#if defined(_WIN32)
    if (const char* tmp = std::getenv("TEMP"))
    {
        fs::path p(tmp);
        p /= "NEURONiK_dry.log";
        std::ofstream ofs(p, std::ios::app);
        if (ofs)
            ofs << "[" << tag << "] " << message << "\n";
    }
#else
    if (const char* tmp = std::getenv("TMPDIR"))
    {
        fs::path p(tmp);
        p /= "NEURONiK_dry.log";
        std::ofstream ofs(p, std::ios::app);
        if (ofs)
            ofs << "[" << tag << "] " << message << "\n";
    }
#endif
}

fs::path findRepoAssetsModelsDir()
{
    std::vector<fs::path> candidates = {
        fs::current_path() / "Assets" / "Models",
        fs::current_path().parent_path() / "Assets" / "Models",
        fs::current_path().parent_path().parent_path() / "Assets" / "Models",
        fs::path("D:/desarrollos/ABDSynths/ABDNeural/Assets/Models"),
    };
    for (const auto& c : candidates)
    {
        std::error_code ec;
        if (fs::exists(c, ec) && fs::is_directory(c, ec))
            return c;
    }
    return {};
}

void copyFactoryAssetsIfMissing()
{
    const auto srcDir = findRepoAssetsModelsDir();
    if (srcDir.empty()) return;

    const auto dstModels = getModelsDir();
    const auto dstPresets = getPresetsDir();
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(srcDir, ec))
    {
        if (!entry.is_regular_file()) continue;
        const auto ext = entry.path().extension().string();
        if (ext == ".neuronikmodel")
        {
            const auto dst = dstModels / entry.path().filename();
            if (!fs::exists(dst, ec))
                fs::copy_file(entry.path(), dst, ec);
        }
        else if (ext == ".neuronikpreset")
        {
            const auto dst = dstPresets / entry.path().filename();
            if (!fs::exists(dst, ec))
            {
                std::ifstream in(entry.path(), std::ios::binary);
                std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                const std::string marker = "{{FACTORY_MODELS}}";
                const std::string rep = dstModels.generic_string();
                std::size_t pos = 0;
                while ((pos = content.find(marker, pos)) != std::string::npos)
                {
                    content.replace(pos, marker.size(), rep);
                    pos += rep.size();
                }
                std::ofstream out(dst, std::ios::binary);
                out.write(content.data(), static_cast<std::streamsize>(content.size()));
            }
        }
    }
}

std::string readFileText(const fs::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

bool loadModelFromJsonFile(const fs::path& p, NEURONiK::Common::SpectralModel& out)
{
    const std::string text = readFileText(p);
    if (text.empty()) return false;

    try
    {
        const auto root = choc::json::parse(text);
        if (!root.isObject()) return false;

        out = NEURONiK::Common::SpectralModel{};

        auto readArray64 = [](const choc::value::ValueView& arr, std::array<float, 64>& dst)
        {
            if (!arr.isArray()) return;
            const auto n = std::min<std::uint32_t>(64u, arr.size());
            for (std::uint32_t i = 0; i < n; ++i)
                dst[i] = static_cast<float>(arr[i].getWithDefault<double>(0.0));
        };

        if (root.hasObjectMember("amplitudes"))
            readArray64(root["amplitudes"], out.amplitudes);
        if (root.hasObjectMember("frequencyOffsets"))
            readArray64(root["frequencyOffsets"], out.frequencyOffsets);

        out.frameCount = std::clamp(root["frameCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxFrames);
        out.frameSpanHz = static_cast<float>(root["frameSpanHz"].getWithDefault<double>(0.0));
        if (root["gridFixed"].isBool())
            out.gridFixed = root["gridFixed"].getWithDefault<bool>(false);
        else
            out.gridFixed = root["gridFixed"].getWithDefault<double>(0.0) > 0.5;
        if (root["offsetsTranspose"].isBool())
            out.offsetsTranspose = root["offsetsTranspose"].getWithDefault<bool>(false);
        else
            out.offsetsTranspose = root["offsetsTranspose"].getWithDefault<double>(0.0) > 0.5;
        out.offsetRootHz = static_cast<float>(root["offsetRootHz"].getWithDefault<double>(0.0));

        if (root.hasObjectMember("extraAmps") && root["extraAmps"].isArray())
        {
            const auto frames = root["extraAmps"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), frames.size());
            for (std::uint32_t f = 0; f < n; ++f)
                readArray64(frames[f], out.extraAmps[f]);
        }
        if (root.hasObjectMember("extraOffsets") && root["extraOffsets"].isArray())
        {
            const auto frames = root["extraOffsets"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), frames.size());
            for (std::uint32_t f = 0; f < n; ++f)
                readArray64(frames[f], out.extraOffsets[f]);
        }
        if (root.hasObjectMember("extraF0") && root["extraF0"].isArray())
        {
            const auto arr = root["extraF0"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames - 1), arr.size());
            for (std::uint32_t f = 0; f < n; ++f)
                out.extraF0[f] = static_cast<float>(arr[f].getWithDefault<double>(0.0));
        }

        out.layerCount = std::clamp(root["layerCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxLayers);
        if (root.hasObjectMember("layerWeights") && root["layerWeights"].isArray())
        {
            const auto arr = root["layerWeights"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
                out.layerWeights[l] = static_cast<float>(arr[l].getWithDefault<double>(1.0));
        }
        if (root.hasObjectMember("layerNames") && root["layerNames"].isArray())
        {
            const auto arr = root["layerNames"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
                out.setLayerNameAt(static_cast<int>(l), std::string(arr[l].getWithDefault<std::string_view>("")));
        }
        if (root.hasObjectMember("extraLayers") && root["extraLayers"].isArray())
        {
            const auto arr = root["extraLayers"];
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxLayers - 1), arr.size());
            for (std::uint32_t l = 0; l < n; ++l)
            {
                const auto layerObj = arr[l];
                if (!layerObj.isObject()) continue;
                auto& dst = out.extraLayers[l];
                dst.frameCount = std::clamp(layerObj["frameCount"].getWithDefault<int>(1), 1, NEURONiK::Common::SpectralModel::kMaxFrames);
                if (layerObj.hasObjectMember("amplitudes") && layerObj["amplitudes"].isArray())
                {
                    const auto frames = layerObj["amplitudes"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), frames.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        readArray64(frames[f], dst.amplitudes[f]);
                }
                if (layerObj.hasObjectMember("frequencyOffsets") && layerObj["frequencyOffsets"].isArray())
                {
                    const auto frames = layerObj["frequencyOffsets"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), frames.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        readArray64(frames[f], dst.frequencyOffsets[f]);
                }
                if (layerObj.hasObjectMember("f0") && layerObj["f0"].isArray())
                {
                    const auto f0s = layerObj["f0"];
                    const auto nf = std::min<std::uint32_t>(static_cast<std::uint32_t>(NEURONiK::Common::SpectralModel::kMaxFrames), f0s.size());
                    for (std::uint32_t f = 0; f < nf; ++f)
                        dst.f0[f] = static_cast<float>(f0s[f].getWithDefault<double>(0.0));
                }
            }
        }

        out.isValid = true;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::string extractXmlAttr(std::string_view tag, std::string_view attrName)
{
    const std::string needle = std::string(attrName) + "=\"";
    const auto pos = tag.find(needle);
    if (pos == std::string_view::npos) return {};
    const auto start = pos + needle.size();
    const auto end = tag.find('"', start);
    if (end == std::string_view::npos) return {};
    return std::string(tag.substr(start, end - start));
}

bool sanitizePresetName(std::string_view name, std::string& out)
{
    out.clear();
    for (char c : name)
    {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
            return false;
    }
    if (name.empty() || name.find("..") != std::string_view::npos)
        return false;
    out = std::string(name);
    return true;
}

fs::path openModelFileDialog(const fs::path& initialDir)
{
#if defined(_WIN32)
    wchar_t fileBuf[MAX_PATH] {};
    std::wstring initDirW = initialDir.wstring();
    OPENFILENAMEW ofn {};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"NEURONiK Spectral Model (*.neuronikmodel)\0*.neuronikmodel\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = initDirW.c_str();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn))
        return fs::path(fileBuf);
#else
    (void)initialDir;
#endif
    return {};
}
} // namespace

namespace NEURONiK::Plugin
{

class ABDNeuronikPluginAdapter final : public abd::plugin::IPluginEngine
{
public:
    ABDNeuronikPluginAdapter()
    {
        copyFactoryAssetsIfMissing();

        neuronikEngine = std::make_unique<NEURONiK::DSP::NeuronikEngine>();
        neurotikEngine = std::make_unique<NEURONiK::DSP::NeurotikEngine>();
        activeEnginePtr.store(neuronikEngine.get(), std::memory_order_release);

        for (int i = 0; i < 4; ++i)
            modelNames[static_cast<std::size_t>(i)] = "EMPTY";

        loadDefaultModels();
        syncEngineParamsInternal();

        writeDryDiagLog("init", "NEURONiKPluginAdapter creado, 37 parámetros, 8 grupos");
    }

    ~ABDNeuronikPluginAdapter() override = default;

    // --- ISoundEngine ---
    void prepare(double sr, int maxBlockSize) noexcept override
    {
        sampleRate = sr > 0.0 ? sr : 44100.0;
        blockSize = maxBlockSize > 0 ? maxBlockSize : 512;

        neuronikEngine->prepare(sampleRate, blockSize);
        neurotikEngine->prepare(sampleRate, blockSize);

        for (int i = 0; i < 4; ++i)
        {
            if (loadedModels[static_cast<std::size_t>(i)].isValid)
            {
                neuronikEngine->loadModel(loadedModels[static_cast<std::size_t>(i)], i);
                neurotikEngine->loadModel(loadedModels[static_cast<std::size_t>(i)], i);
            }
        }
        applyAllFxSlotTypes();
        paramsDirty.store(true, std::memory_order_release);
    }

    void reset() noexcept override
    {
        neuronikEngine->reset();
        neurotikEngine->reset();
        heldNotes.fill(false);
    }

    const char* getEngineTypeId() const noexcept override { return "neuronik"; }
    const char* getEngineDisplayName() const noexcept override { return "NEURONiK"; }
    bool supportsDrumMode() const noexcept override { return false; }

    const abd::engines::EngineControlInputDescriptor* getControlInputDescriptors(std::size_t& outCount) const noexcept override
    {
        outCount = 0;
        return nullptr;
    }

    void setControlInputs(const float*, std::size_t) noexcept override {}
    void clearControlInputs() noexcept override {}

    void setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept override
    {
        if (ctx.bpm > 10.0)
        {
            const int bpmIdx = params.findIndex("masterBPM");
            if (bpmIdx >= 0 && std::abs(params.getPlain(static_cast<std::size_t>(bpmIdx)) - static_cast<float>(ctx.bpm)) > 0.05f)
            {
                params.setPlain(static_cast<std::size_t>(bpmIdx), static_cast<float>(ctx.bpm));
                paramsDirty.store(true, std::memory_order_release);
            }
        }
    }

    void noteOn(int midiNote, float velocity01, float /*accent01*/) noexcept override
    {
        const int ch = getConfiguredMidiChannel();
        const float vel = applyVelocityCurve(std::clamp(velocity01, 0.0f, 1.0f));
        if (midiNote >= 0 && midiNote < 128)
            heldNotes[static_cast<std::size_t>(midiNote)] = true;
        midiQueue.push(dsp::MidiMessage::noteOn(ch, std::clamp(midiNote, 0, 127), vel));
    }

    void noteOff(int midiNote) noexcept override
    {
        const int ch = getConfiguredMidiChannel();
        if (midiNote >= 0 && midiNote < 128)
            heldNotes[static_cast<std::size_t>(midiNote)] = false;
        midiQueue.push(dsp::MidiMessage::noteOff(ch, std::clamp(midiNote, 0, 127), 0.0f));
    }

    void allNotesOff() noexcept override
    {
        heldNotes.fill(false);
        midiQueue.push(dsp::MidiMessage::controllerEvent(getConfiguredMidiChannel(), 123, 0));
    }

    void setSustainPedal(bool down) noexcept override
    {
        const int ch = getConfiguredMidiChannel();
        midiQueue.push(dsp::MidiMessage::controllerEvent(ch, 64, down ? 127 : 0));
    }

    void handleRawMidi(const std::uint8_t* data, std::size_t size) noexcept override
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

    bool renderBlock(float* outL, float* outR, int numSamples) noexcept override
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

    // --- IPluginEngine ---
    std::size_t getParamCount() const noexcept override { return params.count(); }
    const abd::plugin::ParamDescriptor* getParamDescriptors() const noexcept override
    {
        return NEURONiK::State::getParamDescriptors().data();
    }

    float getParamByIndex(std::uint32_t index) const noexcept override
    {
        return params.getPlain(index);
    }

    void setParamByIndex(std::uint32_t index, float plainValue) noexcept override
    {
        if (index >= params.count()) return;
        params.setPlain(index, plainValue);
        const auto* key = NEURONiK::State::getParamDescriptors()[index].key;
        handleSpecialParamSideEffects(key, plainValue);
        paramsDirty.store(true, std::memory_order_release);
    }

    bool setParamByKey(std::string_view key, float plainValue) noexcept override
    {
        if (!params.setPlainByKey(key, plainValue)) return false;
        handleSpecialParamSideEffects(key, plainValue);
        paramsDirty.store(true, std::memory_order_release);
        return true;
    }

    bool getParamByKey(std::string_view key, float& outValue) const noexcept override
    {
        const int idx = params.findIndex(key);
        if (idx < 0) return false;
        outValue = params.getPlain(static_cast<std::size_t>(idx));
        return true;
    }

    std::string serializeStateJson() const override
    {
        std::ostringstream os;
        os << "{\"params\":{";
        const auto descs = NEURONiK::State::getParamDescriptors();
        for (std::size_t i = 0; i < descs.size(); ++i)
        {
            if (i > 0) os << ',';
            os << '"' << jsonEscape(descs[i].key) << "\":" << params.getPlain(i);
        }
        os << "},\"modelPaths\":[";
        for (int i = 0; i < 4; ++i)
        {
            if (i > 0) os << ',';
            os << '"' << jsonEscape(modelPaths[static_cast<std::size_t>(i)]) << '"';
        }
        os << "],\"preset\":\"" << jsonEscape(currentPresetName) << "\"}";
        return os.str();
    }

    bool deserializeStateJson(std::string_view jsonText) override
    {
        try
        {
            const auto root = choc::json::parse(jsonText);
            if (!root.isObject()) return false;

            if (root.hasObjectMember("params") && root["params"].isObject())
            {
                const auto pObj = root["params"];
                const auto descs = NEURONiK::State::getParamDescriptors();
                for (std::size_t i = 0; i < descs.size(); ++i)
                {
                    if (pObj.hasObjectMember(descs[i].key))
                    {
                        const float v = static_cast<float>(pObj[descs[i].key].getWithDefault<double>(descs[i].defaultValue));
                        params.setPlain(i, v);
                    }
                }
            }

            if (root.hasObjectMember("modelPaths") && root["modelPaths"].isArray())
            {
                const auto arr = root["modelPaths"];
                for (std::uint32_t i = 0; i < std::min<std::uint32_t>(4u, arr.size()); ++i)
                {
                    const auto pathStr = std::string(arr[i].getWithDefault<std::string_view>(""));
                    if (!pathStr.empty())
                        loadModelFileIntoSlot(fs::path(pathStr), static_cast<int>(i));
                }
            }

            if (root.hasObjectMember("preset"))
                currentPresetName = std::string(root["preset"].getWithDefault<std::string_view>("Init"));

            handleSpecialParamSideEffects("engineType", params.getPlain("engineType"));
            applyAllFxSlotTypes();
            paramsDirty.store(true, std::memory_order_release);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    std::string handleCustomBridgeCall(std::string_view method, std::string_view argsJson) override
    {
        if (method != "nativeEvent")
            return "{}";

        writeDryDiagLog("nativeEvent", std::string(argsJson));

        try
        {
            const auto msg = choc::json::parse(argsJson);
            if (!msg.isObject()) return "{}";

            const auto action = std::string(msg["action"].getWithDefault<std::string_view>(""));

            if (action == "requestState")
            {
                return "{\"events\":["
                    + buildSyncAllParamsJson() + ","
                    + buildModelsStateJson() + ","
                    + buildPresetListJson() + ","
                    + buildMidiNoteStateJson()
                    + "]}";
            }

            if (action == "parameterChanged")
            {
                const auto id = std::string(msg["id"].getWithDefault<std::string_view>(""));
                const int idx = params.findIndex(id);
                if (idx >= 0)
                {
                    const float norm = static_cast<float>(msg["value"].getWithDefault<double>(0.0));
                    const float plain = params.denormalize(static_cast<std::size_t>(idx), norm);
                    params.setPlain(static_cast<std::size_t>(idx), plain);
                    handleSpecialParamSideEffects(id, plain);
                    paramsDirty.store(true, std::memory_order_release);
                }
                return "{}";
            }

            if (action == "listPresets")
                return buildPresetListJson();

            if (action == "loadPreset")
            {
                const auto name = std::string(msg["name"].getWithDefault<std::string_view>(""));
                std::string safeName;
                if (!sanitizePresetName(name, safeName))
                    return buildPresetErrorJson("loadPreset", "rejected preset name: " + name);
                if (!loadPresetByName(safeName))
                    return buildPresetErrorJson("loadPreset", "preset not found: " + safeName);

                return "{\"events\":["
                    + buildSyncAllParamsJson() + ","
                    + buildModelsStateJson() + ","
                    + buildPresetListJson()
                    + "]}";
            }

            if (action == "savePreset")
            {
                const auto name = std::string(msg["name"].getWithDefault<std::string_view>(""));
                std::string safeName;
                if (!sanitizePresetName(name, safeName))
                    return buildPresetErrorJson("savePreset", "rejected preset name: " + name);
                if (!savePresetByName(safeName))
                    return buildPresetErrorJson("savePreset", "failed to save preset: " + safeName);
                return buildPresetListJson();
            }

            if (action == "loadModel")
            {
                const int slot = msg["slot"].getWithDefault<int>(-1);
                if (slot < 0 || slot >= 4)
                    return buildModelErrorJson(slot, "invalid model slot");
                const fs::path chosen = openModelFileDialog(getModelsDir());
                if (chosen.empty())
                    return "{}";
                if (!loadModelFileIntoSlot(chosen, slot))
                    return buildModelErrorJson(slot, "failed to load model: " + chosen.filename().string());
                return buildModelsStateJson();
            }

            if (action == "midiNoteOn")
            {
                const int note = msg["note"].getWithDefault<int>(60);
                const float vel = static_cast<float>(msg["velocity"].getWithDefault<double>(0.8));
                noteOn(note, vel, 0.0f);
                return buildMidiNoteStateJson();
            }
            if (action == "midiNoteOff")
            {
                const int note = msg["note"].getWithDefault<int>(60);
                noteOff(note);
                return buildMidiNoteStateJson();
            }
            if (action == "midiPitchBend")
            {
                const float val = std::clamp(static_cast<float>(msg["value"].getWithDefault<double>(0.0)), -1.0f, 1.0f);
                lastPitchBend = val;
                const int val14 = std::clamp(static_cast<int>(std::lround((val + 1.0f) * 8191.5f)), 0, 16383);
                midiQueue.push(dsp::MidiMessage::pitchWheel(getConfiguredMidiChannel(), val14));
                return "{}";
            }
            if (action == "midiModWheel")
            {
                const float val = std::clamp(static_cast<float>(msg["value"].getWithDefault<double>(0.0)), 0.0f, 1.0f);
                lastModWheel = val;
                midiQueue.push(dsp::MidiMessage::controllerEvent(getConfiguredMidiChannel(), 1, static_cast<int>(std::lround(val * 127.0f))));
                return "{}";
            }
            if (action == "midiPanic")
            {
                allNotesOff();
                reset();
                return buildMidiNoteStateJson();
            }
        }
        catch (...)
        {
        }
        return "{}";
    }

    std::string getTelemetryJson() const override
    {
        auto* eng = activeEnginePtr.load(std::memory_order_acquire);
        if (eng == nullptr) return "{}";

        float spectral[64] {};
        eng->getSpectralData(spectral);

        float envAmp = 0.0f, envFlt = 0.0f;
        eng->getEnvelopeLevels(envAmp, envFlt);

        const float lfo1 = eng->getLfoValue(0);
        const float lfo2 = eng->getLfoValue(1);

        constexpr int kModTargets = static_cast<int>(NEURONiK::State::kModDestinationCount);
        float modVals[kModTargets] {};
        eng->getModulationValues(modVals, kModTargets);

        const std::uint64_t seq = ++telemetrySeq;

        std::ostringstream os;
        os << "{\"action\":\"telemetryFrame\",\"seq\":" << seq << ",\"spectral\":[";
        for (int i = 0; i < 64; ++i)
        {
            if (i > 0) os << ',';
            os << spectral[i];
        }
        os << "],\"envelopes\":[" << envAmp << ',' << envFlt << "]";
        os << ",\"lfos\":[" << lfo1 << ',' << lfo2 << "]";
        os << ",\"modulation\":[";
        for (int i = 0; i < kModTargets; ++i)
        {
            if (i > 0) os << ',';
            os << modVals[i];
        }
        os << "],\"morph\":[" << params.getPlain("morphX") << ',' << params.getPlain("morphY") << "]}";
        return os.str();
    }

private:
    int getConfiguredMidiChannel() const noexcept
    {
        const int ch = static_cast<int>(std::lround(params.getPlain("midiChannel")));
        return ch > 0 ? std::clamp(ch, 1, 16) : 1;
    }

    float applyVelocityCurve(float vel01) const noexcept
    {
        const int curve = static_cast<int>(std::lround(params.getPlain("velocityCurve")));
        if (curve == 1) return std::sqrt(vel01);        // Soft
        if (curve == 2) return vel01 * vel01;           // Hard
        return vel01;                                   // Linear
    }

    void handleSpecialParamSideEffects(std::string_view key, float plainValue) noexcept
    {
        if (key == "engineType")
        {
            const int engIdx = static_cast<int>(std::lround(plainValue));
            auto* target = (engIdx == 1) ? static_cast<NEURONiK::DSP::ISynthesisEngine*>(neurotikEngine.get())
                                         : static_cast<NEURONiK::DSP::ISynthesisEngine*>(neuronikEngine.get());
            activeEnginePtr.store(target, std::memory_order_release);
            paramsDirty.store(true, std::memory_order_release);
            return;
        }

        if (key.size() >= 6 && key.substr(0, 2) == "fx" && key.find("Type") != std::string_view::npos)
        {
            for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
            {
                const std::string expected = "fx" + std::to_string(slot + 1) + "Type";
                if (key == expected)
                {
                    NEURONiK::DSP::GlobalParams g;
                    fillGlobalParams(g);
                    const int typeIdx = static_cast<int>(std::lround(plainValue));
                    neuronikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
                    neurotikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
                    break;
                }
            }
        }
    }

    void applyAllFxSlotTypes() noexcept
    {
        NEURONiK::DSP::GlobalParams g;
        fillGlobalParams(g);
        for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
        {
            const int typeIdx = static_cast<int>(std::lround(params.getPlain("fx" + std::to_string(slot + 1) + "Type")));
            neuronikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
            neurotikEngine->setFxSlotType(slot, typeIdx, g.fx[slot]);
        }
    }

    void fillGlobalParams(NEURONiK::DSP::GlobalParams& gParams) const noexcept
    {
        gParams.masterLevel = params.getPlain("masterLevel");
        gParams.bpm = params.getPlain("masterBPM");

        for (int slot = 0; slot < NEURONiK::DSP::kFxBusSlots; ++slot)
        {
            auto& bus = gParams.fx[slot];
            const std::string pfx = "fx" + std::to_string(slot + 1);
            bus.mix = params.getPlain(pfx + "Mix");
            bus.gain = params.getPlain(pfx + "Gain");
            for (int i = 0; i < NEURONiK::DSP::kFxBusParams; ++i)
                bus.params[i] = params.getPlain(pfx + "Param" + std::to_string(i + 1));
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

        for (int i = 0; i < 4; ++i)
        {
            const std::string pfx = "mod" + std::to_string(i + 1);
            gParams.modMatrix[i].source = static_cast<int>(std::lround(params.getPlain(pfx + "Source")));
            gParams.modMatrix[i].destination = static_cast<int>(std::lround(params.getPlain(pfx + "Destination")));
            gParams.modMatrix[i].amount = params.getPlain(pfx + "Amount");
        }
    }

    void syncEngineParamsInternal() noexcept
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

    void loadDefaultModels()
    {
        const fs::path modelsDir = getModelsDir();
        const fs::path repoDir = findRepoAssetsModelsDir();
        const char* defaults[4] = {
            "CZ-BASS1.neuronikmodel",
            "CZ-HAMOG.neuronikmodel",
            "CZ-PAD1.neuronikmodel",
            "CZ-SWEP1.neuronikmodel",
        };
        for (int i = 0; i < 4; ++i)
        {
            fs::path p = modelsDir / defaults[i];
            std::error_code ec;
            if (!fs::exists(p, ec) && !repoDir.empty())
                p = repoDir / defaults[i];
            if (fs::exists(p, ec))
                loadModelFileIntoSlot(p, i);
        }
    }

    bool loadModelFileIntoSlot(const fs::path& p, int slot)
    {
        if (slot < 0 || slot >= 4) return false;
        NEURONiK::Common::SpectralModel model;
        if (!loadModelFromJsonFile(p, model))
            return false;

        loadedModels[static_cast<std::size_t>(slot)] = model;
        modelPaths[static_cast<std::size_t>(slot)] = p.string();
        modelNames[static_cast<std::size_t>(slot)] = p.stem().string();
        neuronikEngine->loadModel(model, slot);
        neurotikEngine->loadModel(model, slot);
        return true;
    }

    bool loadPresetByName(const std::string& name)
    {
        fs::path file = getPresetsDir() / (name + ".neuronikpreset");
        std::error_code ec;
        if (!fs::exists(file, ec))
        {
            const auto repoDir = findRepoAssetsModelsDir();
            if (!repoDir.empty())
                file = repoDir / (name + ".neuronikpreset");
        }
        const std::string text = readFileText(file);
        if (text.empty()) return false;

        if (text.front() == '{')
        {
            if (!deserializeStateJson(text)) return false;
            currentPresetName = name;
            return true;
        }

        // Parse JUCE ValueTree XML <Parameters modelPath0="..."><PARAM id="..." value="..."/></Parameters>
        const auto rootOpen = text.find("<Parameters");
        if (rootOpen != std::string::npos)
        {
            const auto rootClose = text.find('>', rootOpen);
            if (rootClose != std::string::npos)
            {
                const std::string_view headerTag(text.data() + rootOpen, rootClose - rootOpen + 1);
                const std::string modelsDirStr = getModelsDir().generic_string();
                for (int i = 0; i < 4; ++i)
                {
                    std::string mp = extractXmlAttr(headerTag, "modelPath" + std::to_string(i));
                    if (!mp.empty())
                    {
                        const std::string marker = "{{FACTORY_MODELS}}";
                        std::size_t pos = 0;
                        while ((pos = mp.find(marker, pos)) != std::string::npos)
                        {
                            mp.replace(pos, marker.size(), modelsDirStr);
                            pos += modelsDirStr.size();
                        }
                        loadModelFileIntoSlot(fs::path(mp), i);
                    }
                }
            }
        }

        std::size_t cursor = 0;
        while ((cursor = text.find("<PARAM", cursor)) != std::string::npos)
        {
            const auto end = text.find('>', cursor);
            if (end == std::string::npos) break;
            const std::string_view tag(text.data() + cursor, end - cursor + 1);
            const std::string id = extractXmlAttr(tag, "id");
            const std::string valStr = extractXmlAttr(tag, "value");
            if (!id.empty() && !valStr.empty())
            {
                try
                {
                    params.setPlainByKey(id, std::stof(valStr));
                }
                catch (...) {}
            }
            cursor = end + 1;
        }

        currentPresetName = name;
        handleSpecialParamSideEffects("engineType", params.getPlain("engineType"));
        applyAllFxSlotTypes();
        paramsDirty.store(true, std::memory_order_release);
        return true;
    }

    bool savePresetByName(const std::string& name)
    {
        const fs::path file = getPresetsDir() / (name + ".neuronikpreset");
        std::ofstream out(file, std::ios::binary);
        if (!out.is_open()) return false;

        out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n<Parameters";
        for (int i = 0; i < 4; ++i)
        {
            if (!modelPaths[static_cast<std::size_t>(i)].empty())
                out << " modelPath" << i << "=\"" << modelPaths[static_cast<std::size_t>(i)] << '"';
        }
        out << ">\n";

        const auto descs = NEURONiK::State::getParamDescriptors();
        for (std::size_t i = 0; i < descs.size(); ++i)
            out << "  <PARAM id=\"" << descs[i].key << "\" value=\"" << params.getPlain(i) << "\"/>\n";
        out << "</Parameters>\n";

        currentPresetName = name;
        return true;
    }

    std::string buildSyncAllParamsJson() const
    {
        std::ostringstream os;
        const auto descs = NEURONiK::State::getParamDescriptors();
        os << "{\"action\":\"syncAllParams\",\"version\":1,\"parameterCount\":" << descs.size() << ",\"parameters\":[";
        for (std::size_t i = 0; i < descs.size(); ++i)
        {
            if (i > 0) os << ',';
            const float norm = params.getNormalized(i);
            const float real = params.getPlain(i);
            os << "{\"id\":\"" << jsonEscape(descs[i].key)
               << "\",\"value\":" << norm
               << ",\"real\":" << real
               << ",\"text\":\"" << real << "\"}";
        }
        os << "]}";
        return os.str();
    }

    std::string buildModelsStateJson() const
    {
        std::ostringstream os;
        os << "{\"action\":\"modelsState\",\"slots\":[";
        for (int s = 0; s < 4; ++s)
        {
            if (s > 0) os << ',';
            const auto& m = loadedModels[static_cast<std::size_t>(s)];
            os << "{\"slot\":" << s
               << ",\"name\":\"" << jsonEscape(modelNames[static_cast<std::size_t>(s)])
               << "\",\"isValid\":" << (m.isValid ? "true" : "false")
               << ",\"amplitudes\":[";
            for (int p = 0; p < 64; ++p)
            {
                if (p > 0) os << ',';
                os << m.amplitudes[static_cast<std::size_t>(p)];
            }
            os << "],\"frequencyOffsets\":[";
            for (int p = 0; p < 64; ++p)
            {
                if (p > 0) os << ',';
                os << m.frequencyOffsets[static_cast<std::size_t>(p)];
            }
            os << "]}";
        }
        os << "]}";
        return os.str();
    }

    std::string buildPresetListJson() const
    {
        std::vector<std::string> names;
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(getPresetsDir(), ec))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".neuronikpreset")
                names.push_back(entry.path().stem().string());
        }
        std::sort(names.begin(), names.end());

        std::ostringstream os;
        os << "{\"action\":\"presetList\",\"presets\":[";
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            if (i > 0) os << ',';
            os << '"' << jsonEscape(names[i]) << '"';
        }
        os << "],\"current\":\"" << jsonEscape(currentPresetName) << "\"}";
        return os.str();
    }

    std::string buildMidiNoteStateJson() const
    {
        std::ostringstream os;
        os << "{\"action\":\"midiNoteState\",\"held\":[";
        bool first = true;
        for (int n = 0; n < 128; ++n)
        {
            if (heldNotes[static_cast<std::size_t>(n)])
            {
                if (!first) os << ',';
                first = false;
                os << n;
            }
        }
        os << "],\"pitchBend\":" << lastPitchBend << ",\"modWheel\":" << lastModWheel << "}";
        return os.str();
    }

    static std::string buildPresetErrorJson(std::string_view op, std::string_view detail)
    {
        return "{\"action\":\"presetError\",\"operation\":\"" + jsonEscape(op) + "\",\"detail\":\"" + jsonEscape(detail) + "\"}";
    }

    static std::string buildModelErrorJson(int slot, std::string_view detail)
    {
        return "{\"action\":\"modelError\",\"slot\":" + std::to_string(slot) + ",\"detail\":\"" + jsonEscape(detail) + "\"}";
    }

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

namespace abd::plugin
{

const PluginDescriptor& getPluginDescriptor()
{
    static const PluginDescriptor desc {
        "com.abdsynths.abdneuronik",
        "NEURONiK",
        NEURONIK_VENDOR,
        "https://abdsynths.com",
        "1.0.0",
        "NEURONiK Neural Spectral & Physical Modeling Synthesizer",
        'NRNK',
        1280,
        820,
        true,
        true
    };
    return desc;
}

std::unique_ptr<IPluginEngine> createPluginEngine()
{
    return std::make_unique<NEURONiK::Plugin::ABDNeuronikPluginAdapter>();
}

} // namespace abd::plugin
