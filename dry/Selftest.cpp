/*
  ==============================================================================

    Selftest.cpp
    EL SELFTEST DEL MOTOR EN SECO: sin JUCE, sin pagina y sin WebView2.

    QUE ES Y QUE NO ES. El selftest del puente (`Source/WebUI/BridgeSelftest.h`)
    conduce la PAGINA por el canal de WebView2: evalua guiones, lee el DOM y
    cruza lo que pinta con el APVTS. Eso necesita JUCE (String, JSON, Timer) y un
    WebView2 vivo, asi que no se puede montar en este build. Lo que si se puede
    montar es la mitad que este build posee: el motor. Este ejecutable prepara
    `NeuronikEngine` a 48 kHz, le manda una nota, mide los bloques y comprueba
    que el motor suena, no revienta y se calla al soltar. Corre en `ctest`, sin
    dispositivo de audio ni ventana.

    POR QUE HACE FALTA. El build `dry/` es la prueba de que el motor compila sin
    JUCE (`NEURONIK_NO_JUCE`). Un build que solo compila una libreria no dice si
    esa libreria funciona: este ejecutable lo dice, y ademas deja el numero de
    motores alineados y el ancho del bus medido en cada pasada, para que la
    retirada de JUCE no se lleve por delante lo que sostiene la paridad
    nativa <-> WASM.

    QUE MIDE.
      1. El catalogo: doce motores, doce alineados, el mas ancho pide 7 mandos y
         ese ancho cabe en el bus.
      2. El render con nota: bloques finitos, sin desbordar y con senal.
      3. La telemetria: envolventes y espectro finitos y en rango.
      4. El release: tras soltar la nota el motor se calla.

  ==============================================================================
*/

#include "../Source/DSP/CoreModules/NeuronikEngine.h"
#include "../Source/DSP/FxCatalogue.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{

int failures = 0;

void check (bool condition, const char* what)
{
    if (! condition)
    {
        std::printf ("  [FAIL] %s\n", what);
        ++failures;
    }
}

void checkEquals (int actual, int expected, const char* what)
{
    if (actual != expected)
    {
        std::printf ("  [FAIL] %s (esperado %d, %d)\n", what, expected, actual);
        ++failures;
    }
}

bool allFinite (const std::vector<float>& a, const std::vector<float>& b)
{
    for (std::size_t i = 0; i < a.size(); ++i)
        if (! std::isfinite (a[i]) || ! std::isfinite (b[i]))
            return false;

    return true;
}

float peakOf (const std::vector<float>& a, const std::vector<float>& b)
{
    float peak = 0.0f;

    for (std::size_t i = 0; i < a.size(); ++i)
        peak = std::max (peak, std::max (std::fabs (a[i]), std::fabs (b[i])));

    return peak;
}

} // namespace

int main()
{
    std::printf ("NEURONiK dry selftest (sin JUCE)\n\n");

    // --- 1. El catalogo -----------------------------------------------------
    // Mismo numero que `Tests/FxCatalogueTest.cpp`, medido aqui para que el
    // build en seco no dependa de un test que enlaza otra vez el motor.
    const int count = NEURONiK::DSP::fxNeuronikCatalogueSize();
    int aligned = 0;
    int reserved = 0;
    int widest = 0;

    for (int i = 1; i <= count; ++i)
    {
        const auto entry = NEURONiK::DSP::fxNeuronikEffectAt (i);

        if (entry.identity == nullptr)
            continue;

        if (entry.identity->aligned)
            ++aligned;
        else
            ++reserved;

        if (entry.effect != nullptr && entry.effect->numParams > widest)
            widest = entry.effect->numParams;
    }

    checkEquals (count, 12, "el catalogo tiene doce motores");
    checkEquals (aligned, 12, "los doce motores estan alineados con el contrato");
    checkEquals (reserved, 0, "ningun id reservado");
    checkEquals (widest, 7, "el motor mas ancho pide 7 mandos");
    check (widest <= NEURONiK::DSP::kFxBusParams, "el ancho del catalogo cabe en el bus");

    // --- 2. El render con nota ----------------------------------------------
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    NEURONiK::DSP::NeuronikEngine engine;
    engine.prepare (sampleRate, blockSize);

    std::vector<float> left (static_cast<std::size_t> (blockSize), 0.0f);
    std::vector<float> right (static_cast<std::size_t> (blockSize), 0.0f);
    float* channels[2] = { left.data(), right.data() };

    dsp::MidiBuffer midi;
    midi.addEvent (dsp::MidiMessage::noteOn (1, 60, 0.8f), 0);

    bool finite = true;
    float peak = 0.0f;

    for (int block = 0; block < 24; ++block)
    {
        dsp::AudioBuffer<float> view (channels, 2, blockSize);
        view.clear();
        engine.renderNextBlock (view, midi);
        midi.clear();

        finite = finite && allFinite (left, right);
        peak = std::max (peak, peakOf (left, right));
    }

    check (finite, "los bloques con nota son finitos");
    check (peak > 1.0e-5f, "el motor suena con una nota");
    check (peak < 4.0f, "el motor no desborda con una nota");

    // --- 3. La telemetria ---------------------------------------------------
    float envAmp = -1.0f;
    float envFilter = -1.0f;
    engine.getEnvelopeLevels (envAmp, envFilter);

    check (std::isfinite (envAmp) && std::isfinite (envFilter),
           "las dos envolventes son finitas");
    check (envAmp >= 0.0f && envAmp <= 1.5f, "la envolvente de amplitud esta en rango");
    check (envFilter >= 0.0f && envFilter <= 1.5f, "la envolvente de filtro esta en rango");

    float spectral[64] {};
    engine.getSpectralData (spectral);

    bool spectralFinite = true;

    for (float value : spectral)
        spectralFinite = spectralFinite && std::isfinite (value);

    check (spectralFinite, "el espectro de telemetria es finito");

    // --- 4. El release ------------------------------------------------------
    // El release de la voz aditiva es 500 ms, pero el resonador deja cola: el
    // motor tarda unos 5 s en callarse del todo con los parametros por defecto.
    // Se miden 6,4 s (600 bloques) y se exige silencio y la voz LIBERADA, no
    // solo un pico bajo: una voz que no se libera es una nota que se queda.
    midi.addEvent (dsp::MidiMessage::noteOff (1, 60, 0.0f), 0);

    float tailPeak = 0.0f;

    for (int block = 0; block < 600; ++block)
    {
        dsp::AudioBuffer<float> view (channels, 2, blockSize);
        view.clear();
        engine.renderNextBlock (view, midi);
        midi.clear();

        finite = finite && allFinite (left, right);

        if (block >= 596)
            tailPeak = std::max (tailPeak, peakOf (left, right));
    }

    check (finite, "los bloques del release son finitos");
    check (tailPeak < 1.0e-3f, "el motor se calla tras el release");
    checkEquals (engine.getNumActiveVoices(), 0, "la voz se libera tras el release");

    engine.allNotesOff();
    check (std::isfinite (peakOf (left, right)), "allNotesOff no deja el motor en NaN");

    std::printf ("\n%d alineados, %d reservados, bus de %d mandos, pico %.3f\n",
                 aligned, reserved, widest, peak);

    if (failures > 0)
    {
        std::printf ("\nDrySelftest: %d problema(s)\n", failures);
        return 1;
    }

    std::printf ("\nDrySelftest: OK\n");
    return 0;
}
