/*
  ==============================================================================

    FxCatalogExportDetail.h
    JSON serialization and atomic file-writing helpers for FxCatalogExport.cpp.

  ==============================================================================
*/

#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <locale>
#include <sstream>
#include <string>

namespace NEURONiK::DSP::detail
{

inline std::string escape (const char* text)
{
    std::string out;
    if (text == nullptr)
        return out;

    for (const char* c = text; *c != 0; ++c)
    {
        switch (*c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += *c;     break;
        }
    }

    return out;
}

inline std::string number (float value)
{
    std::ostringstream out;
    out.imbue (std::locale::classic());
    out << value;
    return out.str();
}

inline int maxParamsInCatalogue()
{
    int widest = 0;

    for (int i = 1; i <= fxNeuronikCatalogueSize(); ++i)
    {
        const auto entry = fxNeuronikEffectAt (i);

        if (entry.effect != nullptr && entry.effect->numParams > widest)
            widest = entry.effect->numParams;
    }

    return widest;
}

inline std::string paramsAsJson (const abd::dsp::FxEffectInfo* effect)
{
    std::string out = "[]";

    if (effect == nullptr || effect->params == nullptr)
        return out;

    out = "[";

    for (int p = 0; p < effect->numParams; ++p)
    {
        const auto& spec = effect->params[p];

        if (p > 0)
            out += ",";

        out += "\n        { \"index\": " + std::to_string (p)
             + ", \"name\": \"" + escape (spec.name)
             + "\", \"min\": " + number (spec.minValue)
             + ", \"max\": " + number (spec.maxValue)
             + ", \"default\": " + number (spec.defaultValue)
             + ", \"skew\": " + number (spec.skew)
             + ", \"steps\": " + std::to_string (spec.steps) + " }";
    }

    out += effect->numParams > 0 ? "\n      ]" : "]";
    return out;
}

inline std::string effectsAsJson()
{
    std::string out;

    out = "{\n    \"id\": 0, \"sharedId\": 0, \"name\": \"Bypass\", \"displayName\": \"Bypass\","
          " \"family\": \"bypass\", \"aligned\": true, \"technicalName\": null, \"params\": [] }";

    for (int i = 1; i <= fxNeuronikCatalogueSize(); ++i)
    {
        const auto entry = fxNeuronikEffectAt (i);

        if (entry.effect == nullptr || entry.identity == nullptr)
            continue;

        out += ",\n    { \"id\": " + std::to_string (i)
             + ", \"sharedId\": " + std::to_string (entry.identity->id)
             + ", \"name\": \"" + escape (entry.identity->name)
             + "\", \"displayName\": \"" + escape (entry.effect->displayName)
             + "\", \"family\": \"" + escape (entry.identity->family)
             + "\", \"aligned\": " + (entry.identity->aligned ? "true" : "false")
             + ", \"technicalName\": \"" + escape (entry.effect->name)
             + "\", \"params\": " + paramsAsJson (entry.effect) + " }";
    }

    return out;
}

inline bool writeAtomically (const std::string& path, const std::string& contents,
                             std::string& error)
{
    namespace fs = std::filesystem;

    const std::string temporary = path + ".tmp";

    {
        std::ofstream out (temporary, std::ios::binary | std::ios::trunc);

        if (! out)
        {
            error = "no se pudo abrir el temporal para escribir: " + temporary;
            return false;
        }

        out << contents;

        if (! out)
        {
            error = "fallo al escribir el temporal: " + temporary;
            std::error_code ignored;
            fs::remove (temporary, ignored);
            return false;
        }
    }

    {
        std::ifstream back (temporary, std::ios::binary);

        if (! back)
        {
            error = "no se pudo releer el temporal: " + temporary;
            std::error_code ignored;
            fs::remove (temporary, ignored);
            return false;
        }

        const std::string readBack ((std::istreambuf_iterator<char> (back)),
                                    std::istreambuf_iterator<char>());

        if (readBack != contents)
        {
            error = "el temporal releido no coincide con lo escrito ("
                  + std::to_string (readBack.size()) + " bytes leidos, "
                  + std::to_string (contents.size()) + " escritos): " + temporary;
            std::error_code ignored;
            fs::remove (temporary, ignored);
            return false;
        }
    }

    std::error_code renameError;
    fs::rename (temporary, path, renameError);

    if (renameError)
    {
        std::error_code removeError;
        fs::remove (path, removeError);

        if (removeError)
        {
            error = "no se pudo apartar el destino " + path + ": " + removeError.message();
            std::error_code ignored;
            fs::remove (temporary, ignored);
            return false;
        }

        fs::rename (temporary, path, renameError);

        if (renameError)
        {
            error = "no se pudo renombrar " + temporary + " a " + path
                  + ": " + renameError.message();
            std::error_code ignored;
            fs::remove (temporary, ignored);
            return false;
        }
    }

    return true;
}

} // namespace NEURONiK::DSP::detail
