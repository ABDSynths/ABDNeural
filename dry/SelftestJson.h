/*
  ==============================================================================

    SelftestJson.h
    EL LECTOR DE JSON DEL ARNES EN SECO, y por que no se usa otro.

    El arnes del puente lee JSON con `juce::JSON` porque vive dentro del plugin.
    En `dry/` no hay JUCE, asi que hace falta un lector. No se trae una libreria
    entera para leer objetos planos de tres o cuatro campos: bastan un valor, un
    array y un objeto, sin referencias, sin escapes exoticos y sin escribir.

    LO QUE SI HACE: objetos, arrays, cadenas con los escapes de siempre,
    numeros, true/false/null y espacios. LO QUE NO HACE, y es deliberado: no
    valida el documento entero (un valor suelto seguido de basura se acepta) ni
    distingue enteros de decimales. El arnes no publica JSON, solo lo consume de
    su host, y un host que manda basura falla por su campo, no por el parser.

    Un JSON mal formado devuelve `std::nullopt` y el arnes lo trata como
    "NO_RESULT": el fallo se ve como un veredicto en rojo con nombre, no como
    una excepcion dentro de un timer.

  ==============================================================================
*/

#pragma once

#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace neuronik::selftest::json
{

/** @brief Un valor JSON, sin referencias: lo que el arnes necesita leer. */
struct Value
{
    enum class Type
    {
        nullValue,
        boolean,
        number,
        string,
        array,
        object
    };

    Type type      = Type::nullValue;
    bool flag      = false;
    double numeric = 0.0;
    std::string text;
    std::vector<Value> items;
    std::vector<std::pair<std::string, Value>> members;

    /** @brief El miembro de un objeto con esa clave, o nullptr. */
    [[nodiscard]] const Value* find(std::string_view key) const
    {
        for (const auto& member : members)
            if (member.first == key)
                return &member.second;

        return nullptr;
    }

    [[nodiscard]] bool has(std::string_view key) const { return find(key) != nullptr; }

    /** @brief El numero, o `fallback` si el campo no es un numero. */
    [[nodiscard]] double number(double fallback = 0.0) const
    {
        return type == Type::number ? numeric : fallback;
    }

    [[nodiscard]] int asInt(int fallback = 0) const
    {
        return type == Type::number ? static_cast<int>(numeric) : fallback;
    }

    [[nodiscard]] std::string asString(std::string fallback = {}) const
    {
        return type == Type::string ? text : std::move(fallback);
    }

    [[nodiscard]] bool asBool(bool fallback = false) const
    {
        return type == Type::boolean ? flag : fallback;
    }
};

namespace detail
{

struct Parser
{
    const char* cursor = nullptr;
    const char* end    = nullptr;

    void skipSpace() noexcept
    {
        while (cursor != end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r'))
            ++cursor;
    }

    bool consume(std::string_view literal) noexcept
    {
        if (static_cast<std::size_t>(end - cursor) < literal.size())
            return false;

        for (std::size_t i = 0; i < literal.size(); ++i)
            if (cursor[i] != literal[i])
                return false;

        cursor += literal.size();
        return true;
    }

    bool parseString(std::string& out)
    {
        if (cursor == end || *cursor != '"')
            return false;

        ++cursor;

        while (cursor != end && *cursor != '"')
        {
            const char c = *cursor++;

            if (c != '\\')
            {
                out.push_back(c);
                continue;
            }

            if (cursor == end)
                return false;

            switch (*cursor++)
            {
                case '"':
                    out.push_back('"');
                    break;
                case '\\':
                    out.push_back('\\');
                    break;
                case '/':
                    out.push_back('/');
                    break;
                case 'b':
                    out.push_back('\b');
                    break;
                case 'f':
                    out.push_back('\f');
                    break;
                case 'n':
                    out.push_back('\n');
                    break;
                case 'r':
                    out.push_back('\r');
                    break;
                case 't':
                    out.push_back('\t');
                    break;
                default:
                    return false;
            }
        }

        if (cursor == end)
            return false;

        ++cursor; // la comilla de cierre
        return true;
    }

    bool parseValue(Value& out)
    {
        skipSpace();

        if (cursor == end)
            return false;

        if (*cursor == '{')
            return parseObject(out);

        if (*cursor == '[')
            return parseArray(out);

        if (*cursor == '"')
        {
            out.type = Value::Type::string;
            return parseString(out.text);
        }

        if (consume("true"))
        {
            out.type = Value::Type::boolean;
            out.flag = true;
            return true;
        }
        if (consume("false"))
        {
            out.type = Value::Type::boolean;
            out.flag = false;
            return true;
        }
        if (consume("null"))
        {
            out.type = Value::Type::nullValue;
            return true;
        }

        // Numero: `strtod` sobre el resto y se avanza lo consumido.
        char* after         = nullptr;
        const double parsed = std::strtod(cursor, &after);

        if (after == cursor || after > end)
            return false;

        cursor      = after;
        out.type    = Value::Type::number;
        out.numeric = parsed;
        return true;
    }

    bool parseArray(Value& out)
    {
        ++cursor; // '['
        out.type = Value::Type::array;

        skipSpace();

        if (cursor != end && *cursor == ']')
        {
            ++cursor;
            return true;
        }

        for (;;)
        {
            Value item;

            if (!parseValue(item))
                return false;

            out.items.push_back(std::move(item));
            skipSpace();

            if (cursor == end)
                return false;

            if (*cursor == ',')
            {
                ++cursor;
                continue;
            }
            if (*cursor == ']')
            {
                ++cursor;
                return true;
            }

            return false;
        }
    }

    bool parseObject(Value& out)
    {
        ++cursor; // '{'
        out.type = Value::Type::object;

        skipSpace();

        if (cursor != end && *cursor == '}')
        {
            ++cursor;
            return true;
        }

        for (;;)
        {
            skipSpace();

            std::string key;

            if (!parseString(key))
                return false;

            skipSpace();

            if (cursor == end || *cursor != ':')
                return false;

            ++cursor;

            Value item;

            if (!parseValue(item))
                return false;

            out.members.emplace_back(std::move(key), std::move(item));
            skipSpace();

            if (cursor == end)
                return false;

            if (*cursor == ',')
            {
                ++cursor;
                continue;
            }
            if (*cursor == '}')
            {
                ++cursor;
                return true;
            }

            return false;
        }
    }
};

} // namespace detail

/** @brief Parsea un documento JSON. `std::nullopt` si no es un valor valido. */
inline std::optional<Value> parse(std::string_view text)
{
    detail::Parser parser{text.data(), text.data() + text.size()};
    Value value;

    if (!parser.parseValue(value))
        return std::nullopt;

    return value;
}

} // namespace neuronik::selftest::json
