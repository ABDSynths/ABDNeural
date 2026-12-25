/*
  ==============================================================================

    BridgeSelftest.h  (el arnes en seco)
    LAS DIEZ DIRECCIONES QUE NO NECESITAN JUCE, PORTADAS A `dry/`.

    QUE ES ESTO. Es el arnes del puente con los tipos de JUCE fuera y el mundo
    detras de `SelftestHost`. La maquina de estados, el orden de las fases, las
    esperas con sondeo y los veredictos son los mismos; lo que cambia es de donde
    salen las lecturas. ES LA UNICA COPIA: el plugin incluye este fichero y
    `Source/WebUI/BridgeSelftest.h` solo implementa `Host` (WebView2 + APVTS) y
    anade las cinco direcciones que necesitan el DOM vivo.

    LAS DIEZ DIRECCIONES QUE CORREN AQUI, en el orden de la corrida:

      0. MATRIZ        la ruta del APVTS se ve en el cajon de la pagina
      1. MODELOS       los cuatro nombres cargados A-D se leen en la ficha
      2. AGUJA         las cuatro agujas siguen al motor y mueren con la nota
      3. NATIVO -> JS  masterLevel nativo = 0.25, knob de la pagina = 0.25
      4. JS -> NATIVO  el control de la pagina a 0.75, masterLevel nativo = 0.75
      5. GENERAL       los 11 ids de la pestana llegan con valor numerico
      6. MIDI          una nota de la pagina entra y sale, la rueda llega
      7. MIDI-CC       el LCD asigna el CC y la nota CC mueve CUTOFF
      8. ACCIONES      RANDOM mueve el APVTS y el pie; los congelados no se mueven
      9. ZRING         el arco morph-Z gira con LFO 2 -> Morph Z

    LAS CINCO QUE QUEDAN FUERA, y por que (no es pereza: es que no se pueden
    medir sin la pagina viva):

      - ENV-RUTAS, VOLVER y RESUMEN-RUTAS miden la NAVEGACION entre cajones: el
        opener que cierra al hermano, el velo, el boton de vuelta y el slot
        resaltado. Un host guionizado puede devolver `opened` y `highlighted`,
        pero eso seria comprobar el guion, no la pagina.
      - MORPH mide el pad y el aro con PointerEvent de verdad y HIT-TESTING: el
        centro del pad tiene que caer en el pad y no en el aro. Eso es geometria
        del DOM, que en seco no existe.
      - ESQUINA mide el clic en una esquina del pad y el cajon que abre. Misma
        razon que MORPH.

    LOS GUIONES TAMPOCO VIAJAN. Cada operacion del host (`readNeedles`,
    `pressRandomize`...) es un guion con nombre; el host del plugin lo traduce a
    SU guion de WebView2 y el host de pruebas contesta con un JSON. Asi los
    guiones siguen viviendo en un solo sitio y este fichero no guarda copia.

    LO QUE CADA DIRECCION ESPERA DE LA PAGINA (el contrato, campo a campo):

      readMatrix          {"error":"","opened":"drawer-modMatrix",
                           "veil":"drawer-modMatrix","slots":4,"cells":12,
                           "source":<indice>,"destination":<indice>,
                           "amount":<0..1 normalizado>}
      readModelSlots      "A|B|C|D"  (los cuatro nombres, en el orden del motor)
      readBaseline        "0.25" | "NO_BASELINE" | "NO_RESULT"
      writeBaseline       "DISPATCHED" | otro texto = no salio
      readGeneral         {"envAttack":0.5,"missing":[],"bad":[]}
      readModWheel        "64" | "NO_MOD"  (la pagina pinta 0..127)
      readCutoff          "0.40" | "NO_CUTOFF"  (normalizado)
      readNeedles         {"canvasAmp":{"visible":true,"y":15.2},
                           "canvasFilter":{"visible":true,"y":19.6},
                           "blocksAmp":{"visible":true,"y":15.2},
                           "blocksFilter":{"visible":true,"y":19.6},
                           "ampLevel":0.70,"filterLevel":0.60,
                           "blocksAmpLevel":0.70,"blocksFilterLevel":0.60,
                           "bars":[{"drawer":true,"slot":1,"envelope":0,
                                    "live":true,"level":0.70},...],
                           "meter":{"hidden":false,"active":1}}
                          (la forma EXACTA del guion de la pagina; sin alias)
      pressNoteOn/Off     "ON_SENT" / "OFF_SENT"
      pressPanic          el JSON de `readNeedles` DESPUES del clic
      pressRandomize      {"error":"","label":"RANDOM","closed":1,"enabled":1}
      readRandomizeValues {"missing":2,"values":{"<id>":<0..1>,...}}
      readZRing           {"span":<0..100>,"start":<0..100>}  por muestra
      armLcdLearn         "LEARN_SENT"
      readLcdScreen       "CC 75"
      readLcdGeometry     {"error":"","cssH":54,"cssW":320,"row":[0,0,320,54],
                           "btns":[[nombre,x,y,w,h],...],"clipped":[],
                           "screen":[x,y,w,h],"lines":[[y,h,w],[y,h,w]]}
                          (las CAJAS de la pagina; la regla de que quepan la
                           aplica este arnes, no el host)

    NOTA SOBRE LOS MARGENES. Los numeros son los del arnes con JUCE: 0.02 en
    los dos saltos del control base, 0.08 en la coherencia aguja<->motor, 0.01
    en la gemelidad de las dos copias de una curva y de las barras ENV, 1 px
    en el alto de la fila del LCD, 2 objetivos de holgura en el sorteo,
    300..800 ms entre cristas del arco. Bajar uno de esos margenes
    aqui y no alla seria tener dos verdades.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "SelftestHost.h"
#include "SelftestJson.h"

#include "State/ParameterIds.h"
#include "State/ParameterRandomizerTable.h"

namespace neuronik::selftest
{

// La tabla del sorteo vive en `NEURONiK::State` (sin JUCE). Este arnes
// vive en su propio espacio de nombres, asi que se trae el atajo.
namespace State = NEURONiK::State;

/** @brief Un numero con `decimals` decimales, para las lineas de traza. */
inline std::string text(double value, int decimals = 3)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    return buffer;
}

/** @brief El texto como numero; `false` si no lo es (los `NO_*` caen aqui). */
inline bool asNumber(const std::string& raw, double& out)
{
    if (raw.empty())
        return false;

    char* end          = nullptr;
    const double value = std::strtod(raw.c_str(), &end);

    if (end == raw.c_str() || *end != 0)
        return false;

    out = value;
    return true;
}

/**
 * @brief El arnes portado: diez direcciones, un host, un veredicto por direccion.
 *
 * El host llama a `start()` una vez; el arnes avanza solo por sus callbacks y
 * termina llamando a `finish()`. `passed()` es el AND de los diez veredictos,
 * como el `finish()` del arnes con JUCE.
 */
class Harness
{
public:
    enum class Stage
    {
        idle,
        matrix,
        models,
        needle,
        nativeToPage,
        pageToNative,
        general,
        midi,
        midiCc,
        actions,
        zring,
        done
    };

    struct Verdict
    {
        const char* name;
        bool ok;
    };

    explicit Harness(Host& hostToUse,
                     std::function<void()> onDoneToUse = {},
                     bool logResultToUse               = true)
        : host(hostToUse),
          onDone(std::move(onDoneToUse)),
          logResult(logResultToUse) {}

    /** @brief Arranca por la direccion 0 (MATRIZ). */
    void start()
    {
        matrixDirection();
    }

    [[nodiscard]] bool finished() const noexcept { return stage == Stage::done; }
    [[nodiscard]] bool passed() const noexcept { return allOk; }
    [[nodiscard]] Stage currentStage() const noexcept { return stage; }
    [[nodiscard]] const std::vector<Verdict>& verdicts() const noexcept { return table; }

    [[nodiscard]] static const char* stageName(Stage value)
    {
        switch (value)
        {
            case Stage::idle:
                return "idle";
            case Stage::matrix:
                return "MATRIZ";
            case Stage::models:
                return "MODELOS";
            case Stage::needle:
                return "AGUJA";
            case Stage::nativeToPage:
                return "NATIVO -> JS";
            case Stage::pageToNative:
                return "JS -> NATIVO";
            case Stage::general:
                return "GENERAL";
            case Stage::midi:
                return "MIDI";
            case Stage::midiCc:
                return "MIDI-CC";
            case Stage::actions:
                return "ACCIONES";
            case Stage::zring:
                return "ZRING";
            case Stage::done:
                return "hecho";
        }

        return "?";
    }

    // Cuantas tomas por colecta del arco. El arnes con JUCE usa 540/30/320 con
    // 30 ms de pacing; aqui sobra con menos porque el host avanza un reloj
    // virtual exacto y la corrida tiene que seguir siendo instantanea.
    int zringSamplesOn   = 80;
    int zringSamplesOff  = 24;
    int zringSamplesBack = 60;

    static constexpr int numMatrixSlots        = 4;
    static constexpr int numMatrixCellsPerSlot = 3;
    static constexpr int numSelfSlots          = 4;
    static constexpr int numPadOnlyTargets     = 2;
    static constexpr int midiCcSelfLearnNumber = 75;
    static constexpr double zringPeriodMinMs   = 300.0;
    static constexpr double zringPeriodMaxMs   = 800.0;

    // Tomas de los sondeos (una cada 30 ms, con salida temprana).
    static constexpr int needleHoldSamples    = 30;
    static constexpr int needleReleaseSamples = 150;
    static constexpr int lcdCutoffSamples     = 30;

    // La fila del LCD, en los numeros del contrato de la pagina (`GEOMETRY`
    // en WebUI/src/contracts/sections.js): alto de layout, botones del D-pad y
    // lineas de texto. Las CAJAS vienen del host; la regla vive aqui.
    static constexpr int lcdRowHeight     = 54;
    static constexpr int numLcdPadButtons = 6;
    static constexpr int numLcdTextLines  = 2;

private:
    // ========================================================================
    // 0. MATRIZ
    // ========================================================================

    void matrixDirection()
    {
        stage = Stage::matrix;

        expectedSource      = State::indexOfModSource("LFO 1");
        expectedDestination = destinationIndexFor(State::IDs::filterCutoff);

        host.setParameterReal(State::IDs::mod1Source, static_cast<double>(expectedSource));
        host.setParameterReal(State::IDs::mod1Destination, static_cast<double>(expectedDestination));
        host.setParameterReal(State::IDs::mod1Amount, 0.5);

        host.afterDelay(400, [this] {
            host.readMatrix([this](const std::string& raw) {
                const auto parsed  = json::parse(raw);
                const auto& object = parsed ? *parsed : json::Value{};

                const auto error       = object.find("error") ? object.find("error")->asString() : std::string("NO_JSON");
                const auto opened      = object.find("opened") ? object.find("opened")->asString() : std::string();
                const auto veil        = object.find("veil") ? object.find("veil")->asString() : std::string();
                const auto slots       = object.find("slots") ? object.find("slots")->asInt() : -1;
                const auto cells       = object.find("cells") ? object.find("cells")->asInt() : -1;
                const auto source      = object.find("source") ? object.find("source")->asInt() : -1;
                const auto destination = object.find("destination") ? object.find("destination")->asInt() : -1;
                const auto amount      = object.find("amount") ? object.find("amount")->number() : -1.0;

                matrixOk = error.empty() && !opened.empty() && opened == veil && slots == numMatrixSlots && cells == slots * numMatrixCellsPerSlot && source == expectedSource && destination == expectedDestination && amount > 0.5;

                host.log("[selftest] MATRIZ: cajon \"" + opened + "\" (velo \"" + veil + "\") con " + std::to_string(slots) + " rutas y " + std::to_string(cells) + " celdas; ruta 1 = fuente " + std::to_string(source) + " -> destino " + std::to_string(destination) + " (esperado " + std::to_string(expectedSource) + " -> " + std::to_string(expectedDestination) + "), cantidad " + text(amount) + (error.empty() ? "" : "  [" + error + "]") + " -> " + (matrixOk ? "OK" : "FAIL"));

                modelsDirection();
            });
        });
    }

    // ========================================================================
    // 1. MODELOS
    // ========================================================================

    void modelsDirection()
    {
        stage = Stage::models;

        bool loaded = true;
        std::string expected;

        for (int slot = 0; slot < numSelfSlots; ++slot)
        {
            const auto name = modelName(slot);
            loaded          = host.loadModel(name, slot) && loaded;

            if (!expected.empty())
                expected.push_back('|');

            expected += name;
        }

        host.readModelSlots([this, loaded, expected](const std::string& raw) {
            modelsOk = loaded && raw == expected;

            host.log("[selftest] MODELOS: cargados " + std::to_string(numSelfSlots) + " modelos, la ficha ensena \"" + raw + "\" (esperado \"" + expected + "\") -> " + (modelsOk ? "OK" : "FAIL"));

            needleDirection();
        });
    }

    /** @brief El nombre con el que el arnes llena cada ranura (el del fichero). */
    [[nodiscard]] static std::string modelName(int slot)
    {
        // Los cuatro del banco CZ101 que el plugin embebe en A-D. Son los
        // nombres reales: el host del plugin carga el fichero con este nombre.
        static const char* names[numSelfSlots]{"CZ-BASS1", "CZ-HAMOG", "CZ-PAD1", "CZ-SWEP1"};
        return slot >= 0 && slot < numSelfSlots ? names[slot] : std::string();
    }

    // ========================================================================
    // 2. AGUJA
    // ========================================================================

    /** @brief Una barra ENV: una fila, una envolvente, una de las DOS vistas. */
    struct EnvBar
    {
        bool live    = false;
        bool drawer  = false; // true = cajon de la MATRIZ; false = RESUMEN del lienzo
        int slot     = 0;     // data-slot de la fila (1..4)
        int envelope = -1;    // 0 = amp, 1 = filtro
        double level = 0.0;
    };

    struct NeedleFrame
    {
        bool visible        = false;
        double amp          = -1.0;
        double filter       = -1.0;
        double blocksAmp    = -1.0;
        double blocksFilter = -1.0;
        bool meterHidden    = true;
        int meterActive     = 0;
        std::vector<EnvBar> bars;
        bool valid = false; // las cuatro vistas y el medidor estaban en el JSON
    };

    /** @brief Las cuatro agujas (canvas y blocks), el medidor y las barras ENV.
     *
     *  Lee la forma EXACTA del guion de la pagina (`scriptReadNeedles` en
     *  `Source/WebUI/BridgeSelftest.h`): cada vista es un objeto con su
     *  `visible`, los niveles ya calculados viven en `ampLevel`/`filterLevel`/
     *  `blocksAmpLevel`/`blocksFilterLevel`, las barras en `bars` y el medidor
     *  en `meter`. Sin alias y sin traduccion: si la pagina cambia la forma, el
     *  arnes en seco lo ve como ILEGIBLE en vez de medir otra cosa.
     */
    [[nodiscard]] static NeedleFrame parseNeedles(const std::string& raw)
    {
        NeedleFrame frame;
        const auto parsed = json::parse(raw);

        if (!parsed)
            return frame;

        const auto& object = *parsed;

        const auto view = [&object](const char* name) {
            return object.find(name);
        };
        const auto viewVisible = [&view](const char* name) {
            const auto* needle = view(name);
            const auto* flag   = needle != nullptr ? needle->find("visible") : nullptr;
            return flag != nullptr && flag->asBool();
        };
        const auto level = [&view](const char* name) {
            const auto* value = view(name);
            return value != nullptr ? value->number(-1.0) : -1.0;
        };

        const auto* meter   = object.find("meter");
        const auto allViews = view("canvasAmp") != nullptr && view("canvasFilter") != nullptr && view("blocksAmp") != nullptr && view("blocksFilter") != nullptr;

        frame.valid        = allViews && meter != nullptr;
        frame.visible      = viewVisible("canvasAmp") && viewVisible("canvasFilter") && viewVisible("blocksAmp") && viewVisible("blocksFilter");
        frame.amp          = level("ampLevel");
        frame.filter       = level("filterLevel");
        frame.blocksAmp    = level("blocksAmpLevel");
        frame.blocksFilter = level("blocksFilterLevel");

        if (meter != nullptr)
        {
            const auto* hidden = meter->find("hidden");
            const auto* active = meter->find("active");
            frame.meterHidden  = hidden == nullptr || hidden->asBool(true);
            frame.meterActive  = active != nullptr ? active->asInt() : 0;
        }

        if (const auto* bars = object.find("bars"); bars != nullptr)
            for (const auto& item : bars->items)
                frame.bars.push_back({item.find("live") ? item.find("live")->asBool() : false,
                                      item.find("drawer") ? item.find("drawer")->asBool() : false,
                                      item.find("slot") ? item.find("slot")->asInt() : 0,
                                      item.find("envelope") ? item.find("envelope")->asInt(-1) : -1,
                                      item.find("level") ? item.find("level")->number() : 0.0});

        return frame;
    }

    [[nodiscard]] static bool needlesHidden(const NeedleFrame& frame)
    {
        return frame.valid && !frame.visible && frame.meterHidden;
    }

    [[nodiscard]] static bool needlesVisible(const NeedleFrame& frame)
    {
        return frame.valid && frame.visible && !frame.meterHidden;
    }

    static void logNeedles(Host& host, const char* prefix, const NeedleFrame& frame)
    {
        if (!frame.valid)
        {
            host.log(std::string(prefix) + ": ILEGIBLE (falta la forma de la pagina)");
            return;
        }

        host.log(std::string(prefix) + ": visible " + (frame.visible ? "si" : "no") + ", amp " + text(frame.amp, 2) + ", filtro " + text(frame.filter, 2) + ", medidor " + (frame.meterHidden ? "apagado" : std::to_string(frame.meterActive) + " led(s)"));
    }

    void needleDirection()
    {
        stage = Stage::needle;

        // Cola del release conocida al medir el PANIC (misma razon que el arnes
        // con JUCE: el RANDOM puede dejar envRelease en 2 s y volver la
        // direccion intermitente).
        host.setParameterReal(State::IDs::envRelease, 0.10);

        host.readNeedles([this](const std::string& silentRaw) {
            const auto silent           = parseNeedles(silentRaw);
            const auto hiddenWhenSilent = needlesHidden(silent);

            host.pressNoteOn(60, 0.9f, [this, silent, hiddenWhenSilent](const std::string& onRaw) {
                waitNeedles(needleHoldSamples, needlesVisible, [this, silent, hiddenWhenSilent, onRaw](const NeedleFrame& held) {
                    const auto noteEntered = onRaw == "ON_SENT";

                    float nativeAmp    = 0.0f;
                    float nativeFilter = 0.0f;
                    host.envelopeLevelsForUi(nativeAmp, nativeFilter);

                    const auto coherentAmp    = held.amp > 0.0 && std::abs(held.amp - static_cast<double>(nativeAmp)) < 0.08;
                    const auto coherentFilter = held.filter > 0.0 && std::abs(held.filter - static_cast<double>(nativeFilter)) < 0.08;
                    const auto twinAmp        = held.blocksAmp > 0.0 && std::abs(held.blocksAmp - held.amp) < 0.01;
                    const auto twinFilter     = held.blocksFilter > 0.0 && std::abs(held.blocksFilter - held.filter) < 0.01;
                    const auto meterUp        = !held.meterHidden && held.meterActive >= 1;
                    const auto sustained      = needlesVisible(held) && coherentAmp && coherentFilter && twinAmp && twinFilter && meterUp;

                    host.pressNoteOff(60, [this, silent, hiddenWhenSilent, noteEntered,
                                           onRaw, held, sustained](const std::string& offRaw) {
                        waitNeedles(needleReleaseSamples, [](const NeedleFrame& frame) { return needlesHidden(frame); }, [this, silent, hiddenWhenSilent, noteEntered, onRaw, held, sustained, offRaw](const NeedleFrame& released) {
                            const auto noteLeft = offRaw == "OFF_SENT";

                            float nativeAmpNow = 0.0f;
                            float nativeFilterNow = 0.0f;
                            host.envelopeLevelsForUi (nativeAmpNow, nativeFilterNow);

                            const auto ampFading = ! released.visible
                                || (released.amp > 0.0 && released.amp < held.amp
                                    && std::abs (released.amp - static_cast<double> (nativeAmpNow)) < 0.08);
                            const auto filterFading = ! released.visible
                                || (released.filter > 0.0 && released.filter < held.filter
                                    && std::abs (released.filter - static_cast<double> (nativeFilterNow)) < 0.08);
                            const auto blocksAmpFading = ! released.visible
                                || (released.blocksAmp > 0.0 && released.blocksAmp < held.blocksAmp
                                    && std::abs (released.blocksAmp - static_cast<double> (nativeAmpNow)) < 0.08);
                            const auto blocksFilterFading = ! released.visible
                                || (released.blocksFilter > 0.0 && released.blocksFilter < held.blocksFilter
                                    && std::abs (released.blocksFilter - static_cast<double> (nativeFilterNow)) < 0.08);

                            const auto hiddenAfterRelease = needlesHidden (released);
                            const auto releasedOk = hiddenAfterRelease
                                || (ampFading && filterFading && blocksAmpFading && blocksFilterFading);

                            // BARRAS ENV: en el sostenido, toda fila VIVA pinta el
                            // nivel de SU envolvente del MISMO frame que las agujas
                            // (ENV 1 -> amp, ENV 2 -> filtro). Tras el release, las
                            // vivas siguen la cola de su envolvente.
                            const auto barsOkInHold = std::all_of (held.bars.begin(), held.bars.end(),
                                [&held] (const EnvBar& bar)
                                {
                                    return ! bar.live
                                        || (bar.envelope == 0 && std::abs (bar.level - held.amp) < 0.08)
                                        || (bar.envelope == 1 && std::abs (bar.level - held.filter) < 0.08);
                                });

                            const auto barsOkAfterRelease = std::all_of (released.bars.begin(), released.bars.end(),
                                [&held, &released, nativeAmpNow, nativeFilterNow] (const EnvBar& bar)
                                {
                                    return ! bar.live
                                        || (bar.envelope == 0 && (! released.visible
                                                || (bar.level < held.amp * 0.5
                                                    && std::abs (bar.level - static_cast<double> (nativeAmpNow)) < 0.08)))
                                        || (bar.envelope == 1 && (! released.visible
                                                || (bar.level < held.filter * 0.5
                                                    && std::abs (bar.level - static_cast<double> (nativeFilterNow)) < 0.08)));
                                });

                            // GEMELIDAD: las dos copias de cada barra (cajon de la
                            // MATRIZ y RESUMEN del lienzo) pintan la MISMA fila, la
                            // MISMA envolvente y el MISMO frame. Sin pareja viva en
                            // cada lado, el array partido no puede dar OK gratis.
                            const auto twinBar = [&held] (const EnvBar& bar)
                            {
                                for (const auto& other : held.bars)
                                    if (other.drawer != bar.drawer && other.slot == bar.slot
                                        && other.envelope == bar.envelope
                                        && other.live && std::abs (other.level - bar.level) < 0.01)
                                        return true;

                                return false;
                            };

                            const auto barsTwinsOk = std::all_of (held.bars.begin(), held.bars.end(),
                                [&twinBar] (const EnvBar& bar) { return ! bar.live || twinBar (bar); })
                                && std::any_of (held.bars.begin(), held.bars.end(),
                                [] (const EnvBar& bar) { return bar.live && bar.drawer; })
                                && std::any_of (held.bars.begin(), held.bars.end(),
                                [] (const EnvBar& bar) { return bar.live && ! bar.drawer; });

                            // PANIC: se RE-ARMA una nota (el motor ya esta mudo
                            // tras el release; sin re-arme un silencio no
                            // demuestra nada) y el clic tiene que apagar medidor
                            // y agujas en el frame siguiente.
                            host.pressNoteOff (60, [=] (const std::string&)
                            {
                                host.pressNoteOn (60, 0.9f, [=] (const std::string& rearmRaw)
                                {
                                    waitNeedles (30,
                                                 [] (const NeedleFrame& frame)
                                                 { return ! frame.meterHidden && frame.meterActive >= 1; },
                                                 [=] (const NeedleFrame& armed)
                                    {
                                        host.pressPanic ([=] (const std::string& panicRaw)
                                        {
                                            const auto panic = parseNeedles (panicRaw);
                                            const auto armedOk = ! armed.meterHidden && armed.meterActive >= 1;
                                            const auto panicOk = armedOk
                                                && panic.meterHidden && panic.meterActive == 0
                                                && needlesHidden (panic);

                                            needleOk = noteEntered && noteLeft
                                                && hiddenWhenSilent && sustained && releasedOk && panicOk
                                                && barsOkInHold && barsOkAfterRelease && barsTwinsOk;

                                            host.log ("[selftest] AGUJA: silencio "
                                                      + std::string (hiddenWhenSilent ? "ocultas" : "SE VEIAN")
                                                      + ", nota 60 por la pagina "
                                                      + (noteEntered ? "entra" : "NO ENTRA")
                                                      + ", motor amp " + text (held.amp, 2)
                                                      + " / filtro " + text (held.filter, 2)
                                                      + " (" + (sustained ? "cantando" : "SIN NIVEL") + ")"
                                                      + ", barras " + std::to_string (held.bars.size())
                                                      + " (" + (barsOkInHold ? "OK" : "DESAJUSTE")
                                                      + ", gemelas " + (barsTwinsOk ? "OK" : "DIVERGENTES") + ")"
                                                      + (hiddenAfterRelease ? ", tras el release ocultas"
                                                                            : ", tras el release en cola coherente")
                                                      + " (" + (releasedOk ? "OK" : "SE QUEDARON") + ")"
                                                      + ", nota fuera " + (noteLeft ? "sale" : "NO SALE")
                                                      + ", re-arm " + rearmRaw
                                                      + (armedOk ? "" : " (el re-arm no encendio el medidor)")
                                                      + ", PANIC medidor "
                                                      + (panic.meterHidden ? "apagado" : "ENCENDIDO")
                                                      + " y agujas "
                                                      + (needlesHidden (panic) ? "ocultas" : "SE QUEDARON")
                                                      + " -> " + (needleOk ? "OK" : "FAIL"));

                                            logNeedles (host, "[selftest] AGUJA: sostenida", held);

                                            if (! needleOk)
                                            {
                                                nativeToPageDirection();
                                                return;
                                            }

                                            logNeedles (host, "[selftest] AGUJA: release", released);
                                            nativeToPageDirection();
                                        });
                                    });
                                });
                            }); });
                    });
                });
            });
        });
    }

    /** @brief Sondeo acotado de las agujas: una lectura cada 30 ms. */
    void waitNeedles(int remaining,
                     const std::function<bool(const NeedleFrame&)>& ready,
                     const std::function<void(const NeedleFrame&)>& done)
    {
        host.readNeedles([this, remaining, ready, done](const std::string& raw) {
            const auto frame = parseNeedles(raw);

            if (ready(frame) || remaining <= 1)
            {
                done(frame);
                return;
            }

            host.afterDelay(30, [this, remaining, ready, done] {
                waitNeedles(remaining - 1, ready, done);
            });
        });
    }

    // ========================================================================
    // 3. NATIVO -> JS
    // ========================================================================

    void nativeToPageDirection()
    {
        stage = Stage::nativeToPage;

        host.setParameterNormalized(State::IDs::masterLevel, 0.25);

        host.afterDelay(400, [this] {
            host.readBaseline([this](const std::string& raw) {
                double pageValue    = -1.0;
                const auto isNumber = asNumber(raw, pageValue);

                nativeToPageOk = isNumber && std::abs(pageValue - 0.25) < 0.02;

                host.log("[selftest] NATIVO -> JS: masterLevel nativo = 0.25, knob de la pagina = " + raw + " -> " + (nativeToPageOk ? "OK" : "FAIL"));

                pageToNativeDirection();
            });
        });
    }

    // ========================================================================
    // 4. JS -> NATIVO
    // ========================================================================

    void pageToNativeDirection()
    {
        stage = Stage::pageToNative;

        host.writeBaseline(0.75, [this](const std::string& raw) {
            host.afterDelay(600, [this, raw] {
                const auto nativeValue = host.parameterNormalized(State::IDs::masterLevel);
                pageToNativeOk         = raw == "DISPATCHED" && std::abs(nativeValue - 0.75) < 0.02;

                host.log("[selftest] JS -> NATIVO: knob de la pagina a 0.75 (" + raw + "), masterLevel nativo = " + text(nativeValue, 4) + " -> " + (pageToNativeOk ? "OK" : "FAIL"));

                generalDirection();
            });
        });
    }

    // ========================================================================
    // 5. GENERAL
    // ========================================================================

    void generalDirection()
    {
        stage = Stage::general;

        host.setParameterNormalized(State::IDs::envAttack, 0.5);

        host.afterDelay(400, [this] {
            host.readGeneral([this](const std::string& raw) {
                const auto parsed  = json::parse(raw);
                const auto& object = parsed ? *parsed : json::Value{};

                const auto* missing  = object.find("missing");
                const auto* bad      = object.find("bad");
                const auto envAttack = object.find("envAttack") ? object.find("envAttack")->number(-1.0) : -1.0;

                const auto listsEmpty = missing != nullptr && missing->items.empty() && bad != nullptr && bad->items.empty();

                generalOk = parsed.has_value() && listsEmpty && std::abs(envAttack - 0.5) < 0.02;

                host.log("[selftest] GENERAL: envAttack = " + text(envAttack) + " (nativo 0.5), missing " + std::to_string(missing ? missing->items.size() : 0) + ", bad " + std::to_string(bad ? bad->items.size() : 0) + " -> " + (generalOk ? "OK" : "FAIL"));

                midiDirection();
            });
        });
    }

    // ========================================================================
    // 6. MIDI
    // ========================================================================

    void midiDirection()
    {
        stage = Stage::midi;

        host.injectController(1, 1, 64); // rueda de modulacion a 64/127

        host.afterDelay(600, [this] {
            host.pressNoteOn(60, 0.9f, [this](const std::string& onRaw) {
                host.afterDelay(400, [this, onRaw] {
                    const auto held          = host.heldNotes();
                    const auto noteOnArrived = onRaw == "ON_SENT" && std::find(held.begin(), held.end(), 60) != held.end();

                    host.readModWheel([this, noteOnArrived](const std::string& modRaw) {
                        double pageValue    = -1.0;
                        const auto pressed  = asNumber(modRaw, pageValue);
                        const auto modWheel = pressed ? pageValue / 127.0 : -1.0;

                        host.pressNoteOff(60, [this, noteOnArrived, modWheel](const std::string& offRaw) {
                            host.afterDelay(400, [this, noteOnArrived, modWheel, offRaw] {
                                const auto held           = host.heldNotes();
                                const auto noteOffArrived = offRaw == "OFF_SENT" && std::find(held.begin(), held.end(), 60) == held.end();

                                midiOk = noteOnArrived && noteOffArrived && modWheel >= 0.0 && std::abs(modWheel - 0.5) < 0.1;

                                host.log("[selftest] MIDI: nota 60 de la pagina en nativo = " + std::string(noteOnArrived ? "on" : "STUCK") + "/" + (noteOffArrived ? "off" : "STUCK") + ", rueda de modulacion en la pagina = " + text(modWheel, 2) + " (nativo 0.5) -> " + (midiOk ? "OK" : "FAIL"));

                                midiCcDirection();
                            });
                        });
                    });
                });
            });
        });
    }

    // ========================================================================
    // 7. MIDI-CC
    // ========================================================================

    /** @brief El veredicto de la fila del LCD a partir de las CAJAS del host. */
    struct GeometryCheck
    {
        bool ok            = false;
        std::string detail = "NO_JSON";
    };

    /**
     * @brief La fila del LCD cabe en su chasis: la misma regla que el arnes con
     *        JUCE, aplicada a las cajas que publica el host.
     *
     * El host solo LEE el DOM (rects, dpr, zoom, cajas de botones, pantalla y
     * lineas). Decidir si caben es del arnes, y por eso la regla vive aqui y no
     * en cada host: alto de layout del contrato (54 +/- 1), seis botones del
     * D-pad, ninguno recortado, y las dos lineas dentro de la pantalla.
     */
    [[nodiscard]] static GeometryCheck checkLcdGeometry(const std::string& raw)
    {
        GeometryCheck out;
        const auto parsed = json::parse(raw);

        if (!parsed)
            return out;

        const auto& object  = *parsed;
        const auto numberAt = [](const json::Value* array, std::size_t index, double fallback) {
            return array != nullptr && index < array->items.size()
                       ? array->items[index].number(fallback)
                       : fallback;
        };

        const auto* error    = object.find("error");
        const auto errorText = error != nullptr ? error->asString() : std::string("NO_ERROR");
        const auto* row      = object.find("row");
        const auto* screen   = object.find("screen");
        const auto* lines    = object.find("lines");
        const auto* btns     = object.find("btns");
        const auto* clipped  = object.find("clipped");

        const auto cssH         = object.find("cssH") != nullptr ? object.find("cssH")->number(-1.0) : -1.0;
        const auto rowHeight    = numberAt(row, 3, -1.0);
        const auto buttonCount  = btns != nullptr ? static_cast<int>(btns->items.size()) : 0;
        const auto clippedCount = clipped != nullptr ? static_cast<int>(clipped->items.size()) : 0;
        const auto lineCount    = lines != nullptr ? static_cast<int>(lines->items.size()) : 0;

        // El alto del CONTRATO, en pixeles de LAYOUT, con 1 px de tolerancia.
        const auto heightOk  = std::abs(cssH - static_cast<double>(lcdRowHeight)) <= 1.0;
        const auto buttonsOk = buttonCount == numLcdPadButtons;

        auto linesFit = screen != nullptr && screen->items.size() >= 4 && lineCount == numLcdTextLines;

        if (linesFit)
        {
            const auto screenTop    = numberAt(screen, 1, 0.0);
            const auto screenWidth  = numberAt(screen, 2, 0.0);
            const auto screenBottom = screenTop + numberAt(screen, 3, 0.0);

            for (int i = 0; i < lineCount && linesFit; ++i)
            {
                const auto* line  = &lines->items[static_cast<std::size_t>(i)];
                const auto top    = numberAt(line, 0, -1.0);
                const auto height = numberAt(line, 1, -1.0);
                const auto width  = numberAt(line, 2, -1.0);

                linesFit = top >= screenTop - 0.5 && top + height <= screenBottom + 0.5 && width <= screenWidth + 0.5;
            }
        }

        out.ok     = errorText.empty() && heightOk && buttonsOk && clippedCount == 0 && linesFit;
        out.detail = "fila " + text(cssH, 0) + " de layout (contrato " + std::to_string(lcdRowHeight) + ", " + text(rowHeight, 0) + " en pantalla), " + std::to_string(buttonCount) + " boton(es), " + std::to_string(clippedCount) + " recorte(s), " + std::to_string(lineCount) + " linea(s) dentro";

        if (!errorText.empty())
            out.detail += "  [" + errorText + "]";

        return out;
    }

    void midiCcDirection()
    {
        stage = Stage::midiCc;

        const auto cutoffBefore = host.parameterNormalized(State::IDs::filterCutoff);

        host.readLcdGeometry([this, cutoffBefore](const std::string& geometryRaw) {
            const auto geometry   = checkLcdGeometry(geometryRaw);
            const auto geometryOk = geometry.ok;

            host.log("[selftest] MIDI-CC: fila del LCD: " + geometry.detail + " -> " + (geometryOk ? "OK" : "FAIL"));

            host.armLcdLearn([this, cutoffBefore, geometryOk](const std::string& armedRaw) {
                if (armedRaw != "LEARN_SENT")
                {
                    host.log("[selftest] MIDI-CC: el LCD no consiguio armar el learn (" + armedRaw + ") -> FAIL");
                    midiCcOk = false;
                    actionsDirection();
                    return;
                }

                host.afterDelay(400, [this, cutoffBefore, geometryOk] {
                    if (!host.isMidiLearnActive())
                    {
                        host.log("[selftest] MIDI-CC: el arm del learn no llego al motor -> FAIL");
                        midiCcOk = false;
                        actionsDirection();
                        return;
                    }

                    host.injectController(1, midiCcSelfLearnNumber, 127);

                    host.afterDelay(600, [this, cutoffBefore, geometryOk] {
                        const auto learnedCc = host.ccForParam(State::IDs::filterCutoff);
                        const auto learnOk   = learnedCc == midiCcSelfLearnNumber;

                        host.injectController(1, learnOk ? learnedCc : midiCcSelfLearnNumber, 0);

                        waitCutoff(lcdCutoffSamples, cutoffBefore,
                                   [this, cutoffBefore, learnedCc, learnOk, geometryOk](double pageCutoff) {
                                       const auto cutoffAfter = host.parameterNormalized(State::IDs::filterCutoff);
                                       const auto movedDown   = cutoffBefore > 0.0 && cutoffAfter >= 0.0 && cutoffAfter < cutoffBefore - 0.01 && pageCutoff >= 0.0 && pageCutoff < cutoffBefore - 0.01;

                                       host.readLcdScreen([this, cutoffBefore, cutoffAfter, movedDown,
                                                           learnedCc, learnOk, geometryOk](const std::string& screenRaw) {
                                           const auto expected = "CC " + std::to_string(learnedCc);
                                           midiCcOk            = learnOk && movedDown && screenRaw == expected && geometryOk;

                                           host.log("[selftest] MIDI-CC: learn del LCD sobre CUTOFF -> CC " + std::to_string(learnedCc) + " (" + (learnOk ? "OK" : "NO LLEGO") + "), nota CC (0/127): CUTOFF " + text(cutoffBefore) + " -> " + text(cutoffAfter) + (movedDown ? " (baja)" : " (SIN MOVER)") + ", pantalla \"" + screenRaw + "\" (esperado \"" + expected + "\"), fila " + (geometryOk ? "OK" : "CON RECORTES") + " -> " + (midiCcOk ? "OK" : "FAIL"));

                                           // Restauracion: tabla de fabrica y CUTOFF abierto,
                                           // que es el estado que asumen ACCIONES y ZRING.
                                           host.resetMidiMapping();
                                           host.setParameterReal(State::IDs::filterCutoff, 20000.0);

                                           host.afterDelay(200, [this] { actionsDirection(); });
                                       });
                                   });
                    });
                });
            });
        });
    }

    void waitCutoff(int remaining, double before, const std::function<void(double)>& done)
    {
        host.readCutoff([this, remaining, before, done](const std::string& raw) {
            double value        = -1.0;
            const auto isNumber = asNumber(raw, value);
            const auto moved    = isNumber && value >= 0.0 && before > 0.0 && value < before - 0.01;

            if (moved || remaining <= 1)
            {
                done(moved ? value : (isNumber ? value : -1.0));
                return;
            }

            host.afterDelay(30, [this, remaining, before, done] {
                waitCutoff(remaining - 1, before, done);
            });
        });
    }

    // ========================================================================
    // 8. ACCIONES (RANDOM con todo suelto y con el banco congelado)
    // ========================================================================

    void actionsDirection()
    {
        stage = Stage::actions;

        host.setParameterReal(State::IDs::randomStrength, 1.0);
        host.setParameterReal(State::IDs::freezeResonator, 0.0);
        host.setParameterReal(State::IDs::freezeFilter, 0.0);
        host.setParameterReal(State::IDs::freezeEnvelopes, 0.0);

        beforeRandomize = readRandomizeValues();

        host.afterDelay(400, [this] {
            host.pressRandomize([this](const std::string& raw) {
                const auto parsed  = json::parse(raw);
                const auto& object = parsed ? *parsed : json::Value{};

                const auto error   = object.find("error") ? object.find("error")->asString("NO_RESULT") : std::string("NO_RESULT");
                const auto label   = object.find("label") ? object.find("label")->asString() : std::string();
                const auto closed  = object.find("closed") ? object.find("closed")->asInt() : 0;
                const auto enabled = object.find("enabled") ? object.find("enabled")->asInt() : 0;

                host.afterDelay(600, [this, error, label, closed, enabled] {
                    const auto after = readRandomizeValues();
                    const auto total = static_cast<int>(after.size());
                    int moved        = 0;

                    for (std::size_t index = 0; index < after.size() && index < beforeRandomize.size(); ++index)
                        if (std::abs(after[index] - beforeRandomize[index]) > 1.0e-6)
                            ++moved;

                    const auto movedEnough = total > 0 && moved >= total - 2;
                    const auto& targets    = State::getRandomizeTargets();

                    host.readRandomizeValues([this, error, label, closed, enabled, after, moved, total,
                                              movedEnough, &targets](const std::string& pageRaw) {
                        const auto page    = json::parse(pageRaw);
                        const auto& object = page ? *page : json::Value{};
                        const auto* values = object.find("values");
                        const auto missing = object.find("missing") ? object.find("missing")->asInt(static_cast<int>(targets.size()))
                                                                    : static_cast<int>(targets.size());

                        int pageSeen   = 0;
                        int mismatched = 0;

                        for (std::size_t index = 0; index < targets.size() && index < after.size(); ++index)
                        {
                            const auto* value = values != nullptr ? values->find(targets[index].id) : nullptr;

                            if (value == nullptr)
                                continue;

                            ++pageSeen;

                            if (std::abs(value->number(-1.0) - after[index]) > 1.0e-3)
                                ++mismatched;
                        }

                        const auto pageOk = pageSeen > 0 && missing <= numPadOnlyTargets && mismatched == 0;

                        actionsOk = error.empty() && enabled == 1 && closed == 1 && movedEnough && pageOk;

                        host.log("[selftest] ACCIONES: RANDOM de la pagina (\"" + label + "\"" + (enabled == 1 ? ", habilitado" : ", DESHABILITADO") + ") con el cajon " + (closed == 1 ? "cerrado" : "SIN CERRAR") + "; APVTS movido en " + std::to_string(moved) + "/" + std::to_string(total) + " objetivos; el pie publica " + std::to_string(pageSeen) + " de esos ids (" + std::to_string(missing) + " sin publicar, " + std::to_string(numPadOnlyTargets) + " son del pad XY), " + std::to_string(mismatched) + " discrepancia(s)" + (error.empty() ? "" : "  [" + error + "]") + " -> " + (actionsOk ? "OK" : "FAIL"));

                        freezeGuardDirection();
                    });
                });
            });
        });
    }

    void freezeGuardDirection()
    {
        host.setParameterReal(State::IDs::freezeResonator, 1.0);
        beforeFreezeGuard = readRandomizeValues();

        host.afterDelay(400, [this] {
            host.pressRandomize([this](const std::string& raw) {
                const auto parsed  = json::parse(raw);
                const auto& object = parsed ? *parsed : json::Value{};

                const auto error   = object.find("error") ? object.find("error")->asString("NO_RESULT") : std::string("NO_RESULT");
                const auto closed  = object.find("closed") ? object.find("closed")->asInt() : 0;
                const auto enabled = object.find("enabled") ? object.find("enabled")->asInt() : 0;

                host.afterDelay(600, [this, error, closed, enabled] {
                    const auto after    = readRandomizeValues();
                    const auto& targets = State::getRandomizeTargets();

                    int frozenMoved = 0;
                    int looseMoved  = 0;
                    int looseTotal  = 0;

                    for (std::size_t index = 0; index < targets.size() && index < after.size(); ++index)
                    {
                        const auto changed = std::abs(after[index] - beforeFreezeGuard[index]) > 1.0e-6;

                        if (targets[index].freeze == State::FreezeGroup::resonator)
                        {
                            if (changed)
                                ++frozenMoved;
                        }
                        else
                        {
                            ++looseTotal;

                            if (changed)
                                ++looseMoved;
                        }
                    }

                    const auto looseMovedEnough = looseTotal > 0 && looseMoved >= looseTotal - 2;
                    freezeGuardOk               = error.empty() && enabled == 1 && closed == 1 && frozenMoved == 0 && looseMovedEnough;

                    host.log("[selftest] ACCIONES: RANDOM con freezeResonator movio " + std::to_string(looseMoved) + "/" + std::to_string(looseTotal) + " objetivos SUELTOS y " + std::to_string(frozenMoved) + " CONGELADOS -> " + (freezeGuardOk ? "OK" : "FAIL"));

                    // El congelado era de la medida, no del usuario.
                    host.setParameterReal(State::IDs::freezeResonator, 0.0);

                    zringDirection();
                });
            });
        });
    }

    [[nodiscard]] std::vector<double> readRandomizeValues()
    {
        std::vector<double> values;
        values.reserve(State::getRandomizeTargets().size());

        for (const auto& target : State::getRandomizeTargets())
            values.push_back(host.parameterNormalized(target.id));

        return values;
    }

    // ========================================================================
    // 9. ZRING
    // ========================================================================

    void zringDirection()
    {
        stage = Stage::zring;

        lfo2Source       = State::indexOfModSource("LFO 2");
        zringDestination = destinationIndexFor(State::IDs::morphZ);

        host.setParameterReal(State::IDs::mod1Source, static_cast<double>(lfo2Source));
        host.setParameterReal(State::IDs::mod1Destination, static_cast<double>(zringDestination));
        host.setParameterReal(State::IDs::mod1Amount, 1.0);
        host.setParameterReal(State::IDs::lfo2RateHz, 1.0);
        host.setParameterReal(State::IDs::lfo2Depth, 1.0);
        host.setParameterReal(State::IDs::lfo2SyncMode, 0.0); // Free: manda el rate
        host.setParameterReal(State::IDs::lfo2RhythmicDivision, 0.0);
        host.setParameterReal(State::IDs::morphZ, 0.0);

        host.log("[selftest] ZRING: ruta por APVTS = LFO 2 (fuente " + std::to_string(lfo2Source) + ") -> Morph Z (destino " + std::to_string(zringDestination) + "), amount 1.0, LFO2 a 1.0 Hz");

        host.afterDelay(600, [this] {
            sampleZRing(zringSamplesOn, [this] {
                zringMaxOn    = 0.0;
                zringPeriodOn = zringPeriodMs(zringMaxOn);

                const auto periodOk = zringPeriodOn > zringPeriodMinMs && zringPeriodOn < zringPeriodMaxMs;
                const auto sweepOk  = zringMaxOn > 40.0;

                int paintedNegative = 0;
                for (const double start : zringStarts)
                    if (start > 5.0 && start < 95.0)
                        ++paintedNegative;

                zringNegativeSeen = paintedNegative > 0;

                host.log("[selftest] ZRING: arco con LFO2 -> Morph Z: max " + text(zringMaxOn, 1) + " guiones, periodo " + text(zringPeriodOn, 0) + " ms (gate 300..800), " + std::to_string(paintedNegative) + " instantaneas en el lado ANTIHORARIO" + " -> " + (periodOk && sweepOk ? "OK" : "FAIL"));

                clearZRingSamples();

                // Control negativo: la fuente a Off tiene que clavar el arco.
                host.setParameterReal(State::IDs::mod1Source, 0.0);

                host.afterDelay(600, [this] {
                    sampleZRing(zringSamplesOff, [this] {
                        double maxOff = 0.0;
                        for (const double span : zringSpans)
                            maxOff = std::max(maxOff, std::abs(span));

                        zringOffOk = maxOff < 2.0;
                        host.log("[selftest] ZRING: control negativo (fuente Off): |arco| max " + text(maxOff, 1) + " guiones -> " + (zringOffOk ? "OK" : "FAIL"));

                        clearZRingSamples();

                        // Y A de nuevo: el arco se REANUDA (un arco que se apaga
                        // y no vuelve pasaria el control negativo por bueno).
                        host.setParameterReal(State::IDs::mod1Source, static_cast<double>(lfo2Source));

                        host.afterDelay(600, [this] {
                            sampleZRing(zringSamplesBack, [this] {
                                double maxBack = 0.0;
                                (void)zringPeriodMs(maxBack);
                                zringBackOk = maxBack > 40.0;

                                host.log("[selftest] ZRING: A de nuevo (LFO 2 vuelve): max " + text(maxBack, 1) + " guiones -> " + (zringBackOk ? "OK" : "FAIL"));

                                zringOk = zringPeriodOn > zringPeriodMinMs && zringPeriodOn < zringPeriodMaxMs && zringMaxOn > 40.0 && zringNegativeSeen && zringOffOk && zringBackOk;

                                host.log("[selftest] ZRING: la ruta nativa LFO 2 -> Morph Z (destino " + std::to_string(zringDestination) + ") gira el anillo con el arco CON SIGNO -> " + (zringOk ? "OK" : "FAIL"));

                                finish();
                            });
                        });
                    });
                });
            });
        });
    }

    void sampleZRing(int remaining, const std::function<void()>& done)
    {
        host.readZRing([this, remaining, done](const std::string& raw) {
            const auto parsed  = json::parse(raw);
            const auto& object = parsed ? *parsed : json::Value{};

            zringTimes.push_back(host.nowMs());
            zringSpans.push_back(object.find("span") ? object.find("span")->number(-1.0) : -1.0);
            zringStarts.push_back(object.find("start") ? object.find("start")->number(-1.0) : -1.0);

            if (remaining <= 1)
            {
                done();
                return;
            }

            host.afterDelay(30, [this, remaining, done] {
                sampleZRing(remaining - 1, done);
            });
        });
    }

    [[nodiscard]] double zringPeriodMs(double& outMax) const
    {
        outMax = 0.0;
        for (const double span : zringSpans)
            outMax = std::max(outMax, span);

        if (outMax <= 1.0 || zringTimes.size() < 8)
            return -1.0;

        const double peakLevel = outMax < 30.0 ? 0.7 * outMax : 0.35 * outMax;

        std::vector<double> peaks;

        for (std::size_t i = 1; i + 1 < zringSpans.size(); ++i)
            if (zringSpans[i] >= peakLevel && zringSpans[i] >= zringSpans[i - 1] && zringSpans[i] > zringSpans[i + 1])
                peaks.push_back(zringTimes[i]);

        std::vector<double> deduped;
        for (const double time : peaks)
            if (deduped.empty() || time - deduped.back() > 250.0)
                deduped.push_back(time);

        if (deduped.size() < 2)
            return -1.0;

        double sum = 0.0;
        for (std::size_t i = 1; i < deduped.size(); ++i)
            sum += deduped[i] - deduped[i - 1];

        return sum / static_cast<double>(deduped.size() - 1);
    }

    void clearZRingSamples()
    {
        zringTimes.clear();
        zringSpans.clear();
        zringStarts.clear();
    }

    // ========================================================================
    // El veredicto
    // ========================================================================

    void finish()
    {
        if (finished())
            return;

        stage = Stage::done;

        table = {
            {"MATRIZ", matrixOk},
            {"MODELOS", modelsOk},
            {"AGUJA", needleOk},
            {"NATIVO -> JS", nativeToPageOk},
            {"JS -> NATIVO", pageToNativeOk},
            {"GENERAL", generalOk},
            {"MIDI", midiOk},
            {"MIDI-CC", midiCcOk},
            {"ACCIONES", actionsOk && freezeGuardOk},
            {"ZRING", zringOk},
        };

        int failures = 0;

        for (const auto& verdict : table)
        {
            host.log(std::string("[selftest] veredicto ") + verdict.name + ": " + (verdict.ok ? "OK" : "FAIL"));

            if (!verdict.ok)
                ++failures;
        }

        allOk = failures == 0;

        // El dueno decide si quiere la linea: el plugin cierra el RESULT con
        // las cinco direcciones de la pagina, que corren detras de estas.
        if (logResult)
            host.log(std::string("[selftest] RESULT: ") + (allOk ? "OK" : "FAIL"));

        if (onDone != nullptr)
            onDone();
    }

    [[nodiscard]] static int destinationIndexFor(const char* parameterId)
    {
        const auto& table = State::getModDestinationTable();

        for (std::size_t index = 0; index < table.size(); ++index)
            if (table[index].parameterId != nullptr && std::string_view(table[index].parameterId) == parameterId)
                return static_cast<int>(index);

        return -1;
    }

    Host& host;
    std::function<void()> onDone;
    bool logResult = true;

    Stage stage = Stage::idle;

    bool matrixOk       = false;
    bool modelsOk       = false;
    bool needleOk       = false;
    bool nativeToPageOk = false;
    bool pageToNativeOk = false;
    bool generalOk      = false;
    bool midiOk         = false;
    bool midiCcOk       = false;
    bool actionsOk      = false;
    bool freezeGuardOk  = false;
    bool zringOk        = false;
    bool allOk          = false;

    int expectedSource      = -1;
    int expectedDestination = -1;

    int lfo2Source       = -1;
    int zringDestination = -1;

    double zringPeriodOn   = -1.0;
    double zringMaxOn      = 0.0;
    bool zringNegativeSeen = false;
    bool zringOffOk        = false;
    bool zringBackOk       = false;

    std::vector<double> beforeRandomize;
    std::vector<double> beforeFreezeGuard;

    std::vector<double> zringTimes;
    std::vector<double> zringSpans;
    std::vector<double> zringStarts;

    std::vector<Verdict> table;
};

} // namespace neuronik::selftest
