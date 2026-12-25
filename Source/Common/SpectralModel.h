/*
  ==============================================================================

    SpectralModel.h
    Created: 27 Jan 2026
    Description: Shared definition of the Spectral Model structure.
                 Used by both NEURONiK Plugin and Model Maker.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <array>
#include <string>

namespace NEURONiK::Common {
using ModelString = std::string;
template <typename T>
constexpr T jlimitVal(T minVal, T maxVal, T v) noexcept { return std::clamp(v, minVal, maxVal); }
}

namespace NEURONiK::Common {

/**
 * @struct SpectralModel
 * @brief Holds a snapshot of 64 partials, including amplitudes and frequency offsets.
 * This structure defines a specific timbre that the Resonator can synthesize.
 *
 * FASE 10 (2026-09-22): el modelo es TEMPORAL. `amplitudes`/`frequencyOffsets`
 * siguen siendo EL frame canonico (indice 0) en layout 1D — todo el codigo v1
 * (bridge WASM con memcpy de 128 floats, ModelMaker, cargador de presets)
 * compila sin cambios y lee el frame 0. Los frames 1..N-1 de la evolucion
 * temporal viven en extraAmps/extraOffsets; frameCount==1 significa modelo
 * estatico (todo el legado) y el motor no toca nada de lo nuevo.
 */
struct SpectralModel
{
    static constexpr int kMaxFrames = 16;

    // FASE 11.1: presupuesto de CAPAS del plan de separacion (kPolydroneMaxLayers).
    // Una capa es una pelicula espectral propia sobre la MISMA rejilla n*f0; el
    // motor las suma. 1 capa = modelo v2 puro: todo el legado, bit a bit.
    static constexpr int kMaxLayers = 3;
    static_assert (kMaxLayers >= 2, "extraLayers necesita al menos una capa extra");

    // Frame 0 (canonico) — layout v1 EXACTO. Compat: bridge WASM, ModelMaker,
    // cargador de presets y cualquier consumidor externo.
    // 2026-09-25: inicializados en el CONSTRUCTOR ({}), como el resto de los
    // arrays del struct. Eran los UNICOS sin inicializador, asi que un
    // SpectralModel por defecto llevaba basura de pila en los 64 parciales; lo
    // destapo el test de la vista de capas (11.5), que lee el modelo entero.
    // Un modelo por defecto tiene que estar VACIO, no con lo que hubiera antes.
    std::array<float, 64> amplitudes {};
    std::array<float, 64> frequencyOffsets {};

    // Frames 1..kMaxFrames-1 (evolucion temporal; solo validos si
    // frameCount > k). frameCount==1 => estatico, aqui no hay nada util.
    //
    // Estos DOS son los que faltaban cuando el arreglo anterior se hizo: el
    // comentario de arriba decia "los unicos sin inicializador" y se cubrieron
    // `amplitudes` y `frequencyOffsets`, pero estos quedaron fuera. Se nota solo
    // en un modelo que declare MAS DE UN frame, porque `ampsOf(0)` cae en
    // `amplitudes` (que si estaba a cero) y `ampsOf(1)` cae en `extraAmps` (que
    // no). Asi que un SpectralModel recien construido con frameCount = 3 traia
    // el patron 0xCDCDCDCD de MSVC en los frames 1 y 2, y la vista de capas lo
    // leia como 64 parciales activos con energia de 1e8: de ahi los 7 fallos del
    // LayerViewTest, que no son del test sino del modelo.
    std::array<std::array<float, 64>, kMaxFrames - 1> extraAmps {};
    std::array<std::array<float, 64>, kMaxFrames - 1> extraOffsets {};

    int  frameCount = 1;        // 1..kMaxFrames; 1 = modelo estatico (legado)
    // FASE 10: espaciado entre parciales del analisis (f0 del frame), en Hz.
    // 0 = desconocido (modelos sinteticos): el sampler usa el espaciado
    // armonico unitario n*f0. Dimensiona la envoltura de offsets (camino corto).
    float frameSpanHz = 0.0f;
    // FASE 10.6: raiz POR FRAME en Hz (0 = la del frame canonico). Un modelo
    // con frames f0 distintos "canta" el barrido de pitch del WAV original
    // (CZ-RRISE): el motor remapea la rejilla n*base al renderizar.
    std::array<float, kMaxFrames - 1> extraF0 {};
    // FASE 10.6: raiz del ULTIMO snapshot (solo la rellena sampleFrame;
    // 0 = sin remapeo: el modelo canonico/estatico no mueve la rejilla).
    float frameF0 = 0.0f;
    // 2026-09-25: REJILLA FIJA — el modo declarado del ModelMaker. true = el
    // usuario FIJO la f0 y el analizador no sigue el pitch por ventana: los
    // frameF0 son la rejilla declarada, no una trayectoria medida. Es
    // procedencia (un lector que remapee pitch debe saber que no hay trayectoria
    // que seguir y que el f0 no lo confirmo el estimador). Aditivo: en el JSON
    // solo aparece cuando es true, asi que los ficheros de siempre no cambian ni
    // un byte y los lectores viejos no ven nada nuevo.
    bool gridFixed = false;
    // 2026-09-25: OFFSETS TRANSPONIBLES (modo delta-n/n). true = los
    // frequencyOffsets guardados (en Hz) se midieron contra UNA rejilla de
    // referencia (offsetRootHz, normalmente frameSpanHz) y deben
    // INTERPRETARSE como ratios r_n = 1 + offset/(n*f0_ref): al renderizar a
    // otra base el motor los escala por baseFrequency/offsetRootHz, de modo
    // que la desviacion en cents de cada parcial respecto de su armonico
    // (offset/(n*f0)) NO cambia al transportar con el teclado. Sin el modo
    // (false, todo el legado) el factor es 1.0 exacto y el motor suma el
    // offset tal cual, bit a bit como siempre. Aditivo: en el JSON solo
    // aparece cuando es true, asi que los ficheros de siempre no cambian ni
    // un byte y los lectores viejos no ven nada nuevo.
    bool offsetsTranspose = false;
    // Rejilla de referencia (Hz) contra la que se midieron los offsets del
    // modo anterior; 0 = desconocida (el modo queda inerte: factor 1.0). El
    // sampler la TRANSPORTA al snapshot desde frameSpanHz, porque el motor
    // lee el snapshot muestreado, no el modelo fuente.
    float offsetRootHz = 0.0f;
    bool isValid = false;

    // ===================== FASE 11.1: CAPAS =================================
    // Extension ADITIVA y OPCIONAL: con layerCount == 1 (el default, y todo el
    // legado) los campos de aqui abajo quedan inertes y el sonido es el de
    // siempre. Los indices de capa son 0-based: la capa 0 ES la raiz; las capas
    // 1..kMaxLayers-1 viven en extraLayers.

    /** Los frames de una capa que NO es la raiz. La capa 0 no tiene copia aqui:
        SUS frames SON los de la raiz de arriba (amplitudes/extraAmps/
        extraOffsets/extraF0/frameSpanHz), asi que un lector v2 antiguo que solo
        lee la raiz suena la capa 0 sin enterarse de que hay mas — y no hay dos
        copias de lo mismo que puedan divergir. */
    struct LayerFrames
    {
        std::array<std::array<float, 64>, kMaxFrames> amplitudes {};
        std::array<std::array<float, 64>, kMaxFrames> frequencyOffsets {};
        std::array<float, kMaxFrames> f0 {};   // 0 = no declarada (rejilla comun)
        int frameCount = 1;
    };

    /** Capas 1..kMaxLayers-1 (la capa l vive en extraLayers[l-1]). */
    std::array<LayerFrames, kMaxLayers - 1> extraLayers {};

    /** Numero de capas activas (1..kMaxLayers). 1 = v2 puro. */
    int layerCount = 1;

    /** Mezcla estatica por capa (0..1). Indice 0 = la raiz. */
    std::array<float, kMaxLayers> layerWeights { 1.0f, 1.0f, 1.0f };

    /** Peso temporal por frame y capa (0..1). 1.0 = la capa suena tal cual: es
        el valor de un modelo v2 puro, que no trae frameWeights. */
    std::array<std::array<float, kMaxFrames>, kMaxLayers> layerFrameWeights = []
    {
        std::array<std::array<float, kMaxFrames>, kMaxLayers> rows {};

        for (auto& row : rows)
            row.fill (1.0f);

        return rows;
    } ();

    /** Nombre de capa que viaja en el fichero v2.1 (vacio en v2 puro). */
    std::array<ModelString, kMaxLayers> layerNames {};

    int numFrames() const noexcept { return frameCount; }

    /** @brief Factor que escala UN offset del modo transpuesto cuando la
        nota renderizada es `baseHz`: baseHz/rejilla. */
    float offsetScaleAt (float baseHz) const noexcept;

    /** @brief Amplitud del parcial i en el frame k (0..frameCount-1), sin copia. */
    float ampAt (int frame, int partial) const noexcept;

    /** @brief Offset de frecuencia del parcial i en el frame k. */
    float offsetAt (int frame, int partial) const noexcept;

    float* ampsOf (int frame) noexcept;
    float* offsetsOf (int frame) noexcept;

    /** @brief Raiz (f0) del frame k en Hz. Frame 0 => frameSpanHz (canonico). */
    float f0At (int frame) const noexcept;

    /** @brief Fija la raiz del frame k (solo frames >= 1: el canonico es frameSpanHz). */
    void setF0At (int frame, float f0Hz) noexcept;

    const float* ampsOf (int frame) const noexcept;
    const float* offsetsOf (int frame) const noexcept;

    // --- API de CAPAS (Fase 11.1) -------------------------------------------
    bool isLayered() const noexcept { return layerCount > 1; }
    void setLayerCount (int layers) noexcept;

    /** @brief Frames de la capa l (una capa no declarada tiene 1). */
    int numFramesOf (int layer) const noexcept;
    void setNumFramesOf (int layer, int frames) noexcept;

    /** @brief Amplitud del parcial i en el frame f de la capa l. */
    float ampAt (int layer, int frame, int partial) const noexcept;

    /** @brief Offset de frecuencia del parcial i en el frame f de la capa l. */
    float offsetAt (int layer, int frame, int partial) const noexcept;

    const float* ampsOf (int layer, int frame) const noexcept;
    float* ampsOf (int layer, int frame) noexcept;
    const float* offsetsOf (int layer, int frame) const noexcept;
    float* offsetsOf (int layer, int frame) noexcept;

    /** @brief Raiz (f0) del frame f de la capa l. */
    float f0At (int layer, int frame) const noexcept;
    void setF0At (int layer, int frame, float f0Hz) noexcept;

    /** @brief Peso temporal del frame f de la capa l (1.0 = sin modulacion). */
    float frameWeightAt (int layer, int frame) const noexcept;
    void setFrameWeightAt (int layer, int frame, float weight) noexcept;

    /** @brief Mezcla estatica de la capa l (0..1). La capa 0 es la raiz. */
    float layerWeightAt (int layer) const noexcept;
    void setLayerWeightAt (int layer, float weight) noexcept;

    const ModelString& layerNameAt (int layer) const noexcept;
    void setLayerNameAt (int layer, const ModelString& name);
};

} // namespace NEURONiK::Common

#include "SpectralModelInlines.h"
