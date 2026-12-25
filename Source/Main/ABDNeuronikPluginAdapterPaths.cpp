/*
  ==============================================================================

    ABDNeuronikPluginAdapterPaths.cpp
    Filesystem paths, factory asset seeding, XML/string helpers, and file
    dialog utilities for ABDNeuronikPluginAdapter.

  ==============================================================================
*/

#include "ABDNeuronikPluginAdapterImpl.h"

#include <cstdlib>
#include <fstream>
#include <iterator>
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

namespace NEURONiK::Plugin::detail
{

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

} // namespace NEURONiK::Plugin::detail
