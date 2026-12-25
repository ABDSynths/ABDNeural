/*
  ==============================================================================

    SelftestHost.h
    LO QUE EL ARNES LE PIDE AL MUNDO: LA INTERFAZ DE HOST.

    El arnes del puente (`Source/WebUI/BridgeSelftest.h`) pide dos mundos a la
    vez: el puente de la pagina (guiones, DOM, JSON) y el motor (APVTS, MIDI,
    modelos). Con JUCE los dos llegan por tipos de JUCE — `juce::String`,
    `juce::JSON`, `juce::Timer`, `NEURONiKProcessor&` — y por eso el arnes no
    compila fuera del plugin.

    Esta interfaz separa esos dos mundos en operaciones con nombre. El arnes ya
    no sabe si detras hay un WebView2, un navegador de pruebas o una tabla
    escrita a mano: pide "lee la aguja", "pulsa RANDOM", "dame el valor de
    `masterLevel`", y el host contesta.

    POR QUE OPERACIONES CON NOMBRE Y NO GUIONES. Un `evaluate(script)` obligaria
    a cada host a llevar copia de los guiones JS, que son el contrato de la
    pagina y hoy viven en un solo sitio. Con operaciones con nombre, el host del
    plugin traduce `readNeedles()` a SU guion, y el host de pruebas contesta con
    un JSON. La pagina y el arnes pueden cambiar por separado.

    LAS REGLAS DEL CONTRATO, que todo host tiene que cumplir:

      - UN CALLBACK, UNA VEZ. Cada operacion llama a su `Result` exactamente una
        vez, en el orden en que se pidieron las operaciones (el host del plugin
        ya lo garantiza porque encola en un solo canal).
      - `afterDelay` NO duerme: encola. El arnes encadena fases con el, y en
        `dry/` el host de pruebas avanza un reloj virtual, asi que una corrida
        entera es instantanea y determinista.
      - LOS TEXTOS SON EL CONTRATO DE LA PAGINA. `readNeedles()` devuelve el
        JSON que pinta el colector de la pagina; un valor que no se pudo leer
        viaja como `NO_RESULT` (o `NO_BASELINE`, `NO_CUTOFF`, `NO_MOD`), NUNCA
        como una cadena vacia que luego se compare como si fuera un cero.
      - EL MOTOR ES EL DE VERDAD. `parameterNormalized` y `setParameterReal`
        hablan del APVTS real; `heldNotes` del FIFO del motor; `loadModel` del
        lector de produccion. El arnes mide el efecto, no la promesa.

    QUE NO ENTRA AQUI, y es la mitad del puerto: la geometria viva del DOM
    (hit-testing del pad, velo de los cajones), los gestos con PointerEvent y la
    navegacion entre cajones. Eso se mide en la pagina de verdad y queda fuera
    de `dry/` (ver `dry/BridgeSelftest.h`).

    LAS CAJAS DEL LCD SI ENTRAN, como DATOS: el host lee los rects del DOM y
    los entrega; la regla de que la fila quepa la aplica el arnes en seco, no
    el host. Un host sin pagina puede devolver cajas sinteticas y el veredicto
    sigue siendo del arnes.

  ==============================================================================
*/

#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace neuronik::selftest
{

/** @brief Todo lo que devuelve una lectura: el texto crudo de la pagina. */
using Result = std::function<void(const std::string&)>;

/**
 * @brief El mundo que el arnes necesita, en operaciones con nombre.
 *
 * Los comentarios de cada metodo dicen QUE texto espera el arnes, porque ese
 * texto es el contrato entre las dos mitades y el sitio donde se rompe.
 */
class Host
{
public:
    virtual ~Host() = default;

    // --- servicio ---------------------------------------------------------

    /** @brief Una linea de traza del arnes (el host decide donde va). */
    virtual void log(const std::string& line) = 0;

    /** @brief Encola `fn` para dentro de `ms` milisegundos. No duerme. */
    virtual void afterDelay(int ms, std::function<void()> fn) = 0;

    /** @brief Reloj del host, en milisegundos. Lo usa ZRING para medir periodos. */
    [[nodiscard]] virtual double nowMs() const = 0;

    /** @brief Una variable de entorno (NEURONIK_SELFTEST_BUDGET), o vacio. */
    [[nodiscard]] virtual std::string env(std::string_view name) const = 0;

    // --- motor (el APVTS y el procesador) ---------------------------------

    /** @brief Valor NORMALIZADO 0..1 del parametro, o -1 si no existe. */
    [[nodiscard]] virtual double parameterNormalized(std::string_view id) = 0;

    /** @brief Escribe el parametro en NORMALIZADO 0..1 (el gesto nativo). */
    virtual void setParameterNormalized(std::string_view id, double value) = 0;

    /** @brief Escribe el parametro en unidades REALES (indices, Hz, segundos). */
    virtual void setParameterReal(std::string_view id, double value) = 0;

    /** @brief Carga un modelo en una ranura A-D. `false` si el lector lo rechaza. */
    virtual bool loadModel(const std::string& name, int slot) = 0;

    virtual void clearModelSlot(int slot) = 0;

    /** @brief Las notas retenidas en el FIFO del motor. */
    virtual std::vector<int> heldNotes() = 0;

    /** @brief Inyecta un CC como lo haria el MIDI externo. */
    virtual void injectController(int channel, int cc, int value) = 0;

    [[nodiscard]] virtual bool isMidiLearnActive() = 0;

    /** @brief El CC mapeado a ese parametro, o -1. */
    [[nodiscard]] virtual int ccForParam(std::string_view id) = 0;

    virtual void resetMidiMapping() = 0;

    /** @brief Los dos niveles que el motor publica para el frame de UI. */
    virtual void envelopeLevelsForUi(float& amp, float& filter) = 0;

    // --- pagina -----------------------------------------------------------
    // Cada lectura devuelve el JSON (o el texto) que pinta la pagina. Las
    // formas exactas estan documentadas en `dry/BridgeSelftest.h`, junto al
    // veredicto que las consume.

    virtual void readMatrix(Result onResult)                  = 0;
    virtual void readModelSlots(Result onResult)              = 0;
    virtual void readBaseline(Result onResult)                = 0;
    virtual void writeBaseline(double value, Result onResult) = 0;
    virtual void readGeneral(Result onResult)                 = 0;
    virtual void readModWheel(Result onResult)                = 0;
    virtual void readCutoff(Result onResult)                  = 0;
    /** \brief Agujas, medidor y las barras ENV del cajon y del resumen. */
    virtual void readNeedles(Result onResult)                           = 0;
    virtual void pressNoteOn(int note, float velocity, Result onResult) = 0;
    virtual void pressNoteOff(int note, Result onResult)                = 0;
    virtual void pressPanic(Result onResult)                            = 0;
    virtual void pressRandomize(Result onResult)                        = 0;
    virtual void readRandomizeValues(Result onResult)                   = 0;
    virtual void readZRing(Result onResult)                             = 0;
    virtual void armLcdLearn(Result onResult)                           = 0;
    virtual void readLcdScreen(Result onResult)                         = 0;
    /** \brief Las CAJAS de la fila del LCD; el arnes decide si caben. */
    virtual void readLcdGeometry(Result onResult) = 0;
};

} // namespace neuronik::selftest
