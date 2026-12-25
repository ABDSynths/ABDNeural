/*
  ==============================================================================

    ScriptedHost.h
    EL HOST DE PRUEBAS: una pagina y un motor que contestan al instante.

    Es el segundo host de `SelftestHost.h`. El primero es el del plugin, que
    ejecuta guiones en WebView2 y habla con el APVTS; este vive en `dry/`, no
    abre ventanas y avanza un RELOJ VIRTUAL: `afterDelay` suma al reloj y
    encola, `pump()` vacia la cola, y una corrida de diez direcciones termina en
    microsegundos.

    POR QUE UN RELOJ VIRTUAL Y NO `sleep`. ZRING mide el PERIODO del arco entre
    cristas y el arnes late a 30 ms. Con un reloj de pared, la prueba tardaria
    minutos y no seria determinista; con el virtual, cada toma cae exactamente a
    30 ms y el periodo es el que el host genera, bit a bit.

    NO ES UN MOCK DEL MOTOR. El motor de verdad ya se prueba en
    `dry/Selftest.cpp` (render, telemetria, release). Lo que este host simula es
    el CANAL: que pasa cuando la pagina pide, cuando el motor escribe y cuando
    las dos cosas no coinciden. Por eso cada fallo se inyecta con una bandera
    (`Faults`) y no con un valor suelto: lo que se prueba es el veredicto.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "SelftestHost.h"
#include "State/ParameterRandomizerTable.h"

namespace neuronik::selftest
{

// La tabla del sorteo vive en `NEURONiK::State` (sin JUCE). Este arnes
// vive en su propio espacio de nombres, asi que se trae el atajo.
namespace State = NEURONiK::State;

/** @brief Que se rompe a proposito. Todo a `false` es el host sano. */
struct Faults
{
    bool pageMasterWrong = false; // la pagina ensena 0.75 cuando el motor tiene 0.25
    bool ccLearnIgnored  = false; // el LCD dice LEARN_SENT y el motor no se entera
    bool freezeIgnored   = false; // el sorteo mueve tambien lo congelado
    bool barsDiverge     = false; // el RESUMEN pinta 0.05 menos que el cajon
    bool lcdRowClipped   = false; // la fila mide 51 de layout y un boton se sale
};

class ScriptedHost : public Host
{
public:
    explicit ScriptedHost(Faults faultsToUse = {})
        : faults(faultsToUse)
    {
        ranges = {
            {"masterLevel", {0.0, 1.0}},
            {"envAttack", {0.001, 5.0}},
            {"envRelease", {0.01, 10.0}},
            {"filterCutoff", {20.0, 20000.0}},
            {"mod1Source", {0.0, 7.0}},
            {"mod1Destination", {0.0, 30.0}},
            {"mod1Amount", {-1.0, 1.0}},
            {"lfo2RateHz", {0.01, 20.0}},
            {"lfo2Depth", {0.0, 1.0}},
            {"morphZ", {0.0, 1.0}},
            {"randomStrength", {0.0, 1.0}},
            {"freezeResonator", {0.0, 1.0}},
            {"freezeFilter", {0.0, 1.0}},
            {"freezeEnvelopes", {0.0, 1.0}},
        };

        parameters["filterCutoff"] = 1.0; // CUTOFF abierto: el CC lo puede bajar
    }

    // --- servicio ---------------------------------------------------------

    void log(const std::string& line) override { lines.push_back(line); }

    void afterDelay(int ms, std::function<void()> fn) override
    {
        clockMs += ms;
        pending.push_back(std::move(fn));
    }

    [[nodiscard]] double nowMs() const override { return clockMs; }

    [[nodiscard]] std::string env(std::string_view) const override { return {}; }

    /** @brief Ejecuta la cola hasta vaciarla. El arnes la llena con sus fases. */
    void pump(int maxSteps = 1'000'000)
    {
        for (int step = 0; step < maxSteps && !pending.empty(); ++step)
        {
            auto fn = std::move(pending.front());
            pending.erase(pending.begin());
            fn();
        }
    }

    // --- motor ------------------------------------------------------------

    [[nodiscard]] double parameterNormalized(std::string_view id) override
    {
        const auto it = parameters.find(std::string(id));
        return it == parameters.end() ? -1.0 : it->second;
    }

    void setParameterNormalized(std::string_view id, double value) override
    {
        parameters[std::string(id)] = value;
    }

    void setParameterReal(std::string_view id, double value) override
    {
        const auto range = ranges.find(std::string(id));

        if (range == ranges.end())
        {
            parameters[std::string(id)] = value;
            return;
        }

        const auto span             = range->second.second - range->second.first;
        parameters[std::string(id)] = span > 0.0 ? (value - range->second.first) / span : 0.0;
    }

    [[nodiscard]] double parameterReal(std::string_view id)
    {
        const auto range      = ranges.find(std::string(id));
        const auto normalized = parameterNormalized(id);

        if (range == ranges.end())
            return normalized;

        return range->second.first + normalized * (range->second.second - range->second.first);
    }

    bool loadModel(const std::string& name, int slot) override
    {
        if (slot < 0 || slot >= static_cast<int>(slots.size()) || name.empty())
            return false;

        slots[static_cast<std::size_t>(slot)] = name;
        return true;
    }

    void clearModelSlot(int slot) override
    {
        if (slot >= 0 && slot < static_cast<int>(slots.size()))
            slots[static_cast<std::size_t>(slot)].clear();
    }

    [[nodiscard]] std::vector<int> heldNotes() override { return held; }

    void injectController(int channel, int cc, int value) override
    {
        if (channel != 1)
            return;

        if (cc == 1)
        {
            modWheel = value;
            return;
        }

        if (learnActive)
        {
            learnedCc   = cc;
            learnActive = false;
            return;
        }

        if (learnedCc == cc && value == 0)
        {
            parameters["filterCutoff"] = 0.2;
            pageCutoff                 = 0.2;
        }
    }

    [[nodiscard]] bool isMidiLearnActive() override { return learnActive; }

    [[nodiscard]] int ccForParam(std::string_view) override { return learnedCc; }

    void resetMidiMapping() override { learnedCc = 74; }

    void envelopeLevelsForUi(float& amp, float& filter) override
    {
        const auto sounding = !held.empty();
        amp                 = sounding ? 0.70f : 0.0f;
        filter              = sounding ? 0.60f : 0.0f;
    }

    // --- pagina -----------------------------------------------------------

    void readMatrix(Result onResult) override
    {
        const auto source      = static_cast<int>(std::lround(parameterReal("mod1Source")));
        const auto destination = static_cast<int>(std::lround(parameterReal("mod1Destination")));
        const auto amount      = parameterNormalized("mod1Amount");

        onResult("{\"error\":\"\",\"opened\":\"drawer-modMatrix\",\"veil\":\"drawer-modMatrix\""
                 ",\"slots\":4,\"cells\":12,\"source\":" +
                 std::to_string(source) + ",\"destination\":" + std::to_string(destination) + ",\"amount\":" + std::to_string(amount) + "}");
    }

    void readModelSlots(Result onResult) override
    {
        std::string joined;

        for (const auto& name : slots)
        {
            if (!joined.empty())
                joined.push_back('|');

            joined += name;
        }

        onResult(joined);
    }

    void readBaseline(Result onResult) override
    {
        if (faults.pageMasterWrong)
        {
            onResult("0.75");
            return;
        }

        onResult(std::to_string(parameterNormalized("masterLevel")));
    }

    void writeBaseline(double value, Result onResult) override
    {
        parameters["masterLevel"] = value;
        onResult("DISPATCHED");
    }

    void readGeneral(Result onResult) override
    {
        onResult("{\"envAttack\":" + std::to_string(parameterNormalized("envAttack")) + ",\"missing\":[],\"bad\":[]}");
    }

    void readModWheel(Result onResult) override { onResult(std::to_string(modWheel)); }

    void readCutoff(Result onResult) override { onResult(std::to_string(pageCutoff)); }

    void readNeedles(Result onResult) override
    {
        const auto visible = !held.empty();
        const auto amp     = visible ? 0.70 : 0.0;
        const auto filter  = visible ? 0.60 : 0.0;

        // La forma es la del guion real de la pagina: cada vista con su
        // `visible` y su y (ENVELOPE_VIEWBOX 100x48, PAD 2 -> y = 46 - 44*nivel),
        // los niveles ya calculados y el medidor aparte.
        const auto needle = [visible](double level) {
            const auto y = visible ? 46.0 - 44.0 * level : 0.0;
            return std::string("{") + jsonKey("visible") + (visible ? "true" : "false") + "," + jsonKey("y") + std::to_string(y) + "}";
        };

        // Dos filas x dos envolventes x las DOS vistas (cajon y resumen): la
        // gemelidad del arnes compara parejas de la misma fila y envolvente.
        std::string bars;

        for (int slot = 1; slot <= 2; ++slot)
            for (int envelope = 0; envelope < 2; ++envelope)
                for (int viewIndex = 0; viewIndex < 2; ++viewIndex)
                {
                    if (!bars.empty())
                        bars.push_back(',');

                    const auto base  = envelope == 0 ? amp : filter;
                    const auto level = visible
                                           ? base - ((faults.barsDiverge && viewIndex == 1) ? 0.05 : 0.0)
                                           : 0.0;

                    bars += "{" + jsonKey("live") + (visible ? "true" : "false") + "," + jsonKey("drawer") + (viewIndex == 0 ? "true" : "false") + "," + jsonKey("slot") + std::to_string(slot) + "," + jsonKey("envelope") + std::to_string(envelope) + "," + jsonKey("level") + std::to_string(level) + "}";
                }

        onResult("{" + jsonKey("canvasAmp") + needle(amp) + "," + jsonKey("canvasFilter") + needle(filter) + "," + jsonKey("blocksAmp") + needle(amp) + "," + jsonKey("blocksFilter") + needle(filter) + "," + jsonKey("ampLevel") + std::to_string(amp) + "," + jsonKey("filterLevel") + std::to_string(filter) + "," + jsonKey("blocksAmpLevel") + std::to_string(amp) + "," + jsonKey("blocksFilterLevel") + std::to_string(filter) + "," + jsonKey("meter") + "{" + jsonKey("hidden") + (visible ? "false" : "true") + "," + jsonKey("active") + (visible ? "1" : "0") + "}" + "," + jsonKey("bars") + "[" + bars + "]}");
    }

    void pressNoteOn(int note, float, Result onResult) override
    {
        if (std::find(held.begin(), held.end(), note) == held.end())
            held.push_back(note);

        onResult("ON_SENT");
    }

    void pressNoteOff(int note, Result onResult) override
    {
        held.erase(std::remove(held.begin(), held.end(), note), held.end());
        onResult("OFF_SENT");
    }

    void pressPanic(Result onResult) override
    {
        held.clear();
        readNeedles(std::move(onResult));
    }

    void pressRandomize(Result onResult) override
    {
        for (const auto& target : State::getRandomizeTargets())
        {
            const auto frozen = isFrozen(target.freeze);

            if (frozen && !faults.freezeIgnored)
                continue;

            const auto id  = std::string(target.id);
            parameters[id] = std::fmod(parameters[id] + 0.1, 1.0);
        }

        onResult("{\"error\":\"\",\"label\":\"RANDOM\",\"closed\":1,\"enabled\":1}");
    }

    void readRandomizeValues(Result onResult) override
    {
        std::string values;
        int missing = 0;

        for (const auto& target : State::getRandomizeTargets())
        {
            const auto id = std::string(target.id);

            // El pie de la pagina no publica los dos objetivos del pad XY
            // (`SECTION_VISUALS`), y eso es lo que el arnes admite que falte.
            if (id == "morphX" || id == "morphY")
            {
                ++missing;
                continue;
            }

            if (!values.empty())
                values.push_back(',');

            values += "\"" + id + "\":" + std::to_string(parameters[id]);
        }

        onResult("{\"missing\":" + std::to_string(missing) + ",\"values\":{" + values + "}}");
    }

    void readZRing(Result onResult) override
    {
        if (parameterNormalized("mod1Source") * 7.0 < 1.5) // fuente Off
        {
            onResult("{\"span\":0,\"start\":100}");
            return;
        }

        const auto phase = 2.0 * 3.14159265358979323846 * clockMs / 1000.0;
        const auto sine  = std::sin(phase);
        const auto span  = std::abs(sine) * 100.0;

        // `start` es el porcentaje del arco que ya esta pintado: 50 cuando la
        // semionda es negativa (lado antihorario), 0 o 100 cuando no lo es.
        onResult("{\"span\":" + std::to_string(span) + ",\"start\":" + std::to_string(sine < 0.0 ? 50.0 : 100.0) + "}");
    }

    void armLcdLearn(Result onResult) override
    {
        if (!faults.ccLearnIgnored)
            learnActive = true;

        onResult("LEARN_SENT");
    }

    void readLcdScreen(Result onResult) override { onResult("CC " + std::to_string(learnedCc)); }

    void readLcdGeometry(Result onResult) override
    {
        // Las CAJAS, no el veredicto: el arnes decide si caben. La fila normal
        // mide 54 de layout con los seis botones dentro; el fallo la deja en 51
        // y saca un boton del chasis.
        const auto height  = faults.lcdRowClipped ? 51 : 54;
        const auto clipped = faults.lcdRowClipped ? "[" + jsonString("up") + "]" : "[]";

        onResult("{" + jsonKey("error") + jsonString("") + "," + jsonKey("dpr") + "1" + "," + jsonKey("zoom") + jsonString("1") + "," + jsonKey("win") + "[1280,800]" + "," + jsonKey("row") + "[0,0,320," + std::to_string(height) + "]" + "," + jsonKey("cssH") + std::to_string(height) + "," + jsonKey("cssW") + "320" + "," + jsonKey("btns") + "[[" + jsonString("up") + ",10,6,20,20]," + "[" + jsonString("down") + ",10,28,20,20]," + "[" + jsonString("left") + ",40,6,20,20]," + "[" + jsonString("right") + ",40,28,20,20]," + "[" + jsonString("ok") + ",70,6,20,20]," + "[" + jsonString("back") + ",70,28,20,20]]" + "," + jsonKey("clipped") + clipped + "," + jsonKey("screen") + "[120,6,120,42]" + "," + jsonKey("lines") + "[[8,14,110],[26,14,110]]}");
    }

    // --- estado observable por la prueba ----------------------------------

    std::vector<std::string> lines;

private:
    static std::string jsonString(const std::string& value)
    {
        const std::string quote(1, static_cast<char>(34));
        return quote + value + quote;
    }

    static std::string jsonKey(const char* key)
    {
        return jsonString(key) + ":";
    }

    [[nodiscard]] bool isFrozen(State::FreezeGroup group) const
    {
        switch (group)
        {
            case State::FreezeGroup::resonator:
                return parameterNormalizedConst("freezeResonator") > 0.5;
            case State::FreezeGroup::filter:
                return parameterNormalizedConst("freezeFilter") > 0.5;
            case State::FreezeGroup::envelopes:
                return parameterNormalizedConst("freezeEnvelopes") > 0.5;
            case State::FreezeGroup::none:
                break;
        }

        return false;
    }

    [[nodiscard]] double parameterNormalizedConst(std::string_view id) const
    {
        const auto it = parameters.find(std::string(id));
        return it == parameters.end() ? 0.0 : it->second;
    }

    Faults faults;
    double clockMs = 0.0;
    std::vector<std::function<void()>> pending;

    std::unordered_map<std::string, double> parameters;
    std::unordered_map<std::string, std::pair<double, double>> ranges;

    std::vector<std::string> slots{"A", "B", "C", "D"};
    std::vector<int> held;

    int modWheel      = 0;
    int learnedCc     = 74; // la tabla de fabrica: CUTOFF en 74
    bool learnActive  = false;
    double pageCutoff = 1.0;
};

} // namespace neuronik::selftest
