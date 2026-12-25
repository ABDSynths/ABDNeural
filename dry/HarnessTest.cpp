/*
  ==============================================================================

    HarnessTest.cpp
    LA PRUEBA DEL ARNES EN SECO: diez direcciones, un host guionizado.

    QUE MIDE, y por que hacia falta.

      1. EL ARNES CORRE SIN JUCE. Compila con `NEURONIK_NO_JUCE` y termina las
         diez direcciones contra un host que no abre ventanas. Si el puerto se
         deja una dependencia de JUCE, este target no compila: es la misma
         prueba de compilacion que ya hacia `NEURONIK_DrySelftest` con el motor.
      2. NINGUNA DIRECCION SE OMITE. El veredicto es el AND de las diez y la
         tabla las nombra: una direccion que dejara de correr no puede pasar
         por "no aplicable".
      3. EL VEREDICTO DISCULPA LO QUE NO DEBE. Con el host sano las diez dan OK;
         con un fallo inyectado la direccion que lo mide da FAIL y el RESULT
         global tambien. Un arnes que solo sabe decir OK no es un arnes.

    LOS CINCO FALLOS INYECTADOS son los que mas facil se cuelan en un puerto:
    una lectura de la pagina que no coincide con el motor (NATIVO -> JS), un
    learn que la pagina dice haber armado y el motor nunca vio (MIDI-CC), un
    sorteo que ignora los congelados (ACCIONES), unas barras ENV que no son
    gemelas entre el cajon y el resumen (AGUJA), y una fila de LCD que no cabe
    en su chasis (MIDI-CC, geometria).

  ==============================================================================
*/

#include <cstdio>
#include <string>

#include "BridgeSelftest.h"
#include "ScriptedHost.h"

namespace
{

int failures = 0;

void check(bool condition, const std::string& what)
{
    if (!condition)
    {
        std::printf("  [FAIL] %s\n", what.c_str());
        ++failures;
    }
}

std::string verdictsOf(const neuronik::selftest::Harness& harness)
{
    std::string text;

    for (const auto& verdict : harness.verdicts())
    {
        if (!text.empty())
            text += ", ";

        text += std::string(verdict.name) + "=" + (verdict.ok ? "OK" : "FAIL");
    }

    return text;
}

const neuronik::selftest::Harness::Verdict* findVerdict(const neuronik::selftest::Harness& harness,
                                                        const char* name)
{
    for (const auto& verdict : harness.verdicts())
        if (std::string(verdict.name) == name)
            return &verdict;

    return nullptr;
}

} // namespace

int main()
{
    std::printf("NEURONiK dry harness (sin JUCE)\n\n");

    using neuronik::selftest::Faults;
    using neuronik::selftest::Harness;
    using neuronik::selftest::ScriptedHost;

    // --- 1. Host sano: las diez direcciones en verde ----------------------
    {
        ScriptedHost host;
        Harness harness(host);
        harness.start();
        host.pump();

        check(harness.finished(), "el arnes termina");
        check(harness.verdicts().size() == 10,
              "el veredicto tiene diez direcciones (" + std::to_string(harness.verdicts().size()) + ")");
        check(harness.passed(), "las diez direcciones dan OK: " + verdictsOf(harness));

        for (const auto& verdict : harness.verdicts())
            check(verdict.ok, std::string("veredicto ") + verdict.name);

        bool resultOk = false;

        for (const auto& line : host.lines)
            if (line.find("RESULT: OK") != std::string::npos)
                resultOk = true;

        check(resultOk, "la traza cierra con RESULT: OK");

        bool barsLogged     = false;
        bool geometryLogged = false;

        for (const auto& line : host.lines)
        {
            barsLogged     = barsLogged || line.find("gemelas OK") != std::string::npos;
            geometryLogged = geometryLogged || line.find("fila del LCD: fila 54 de layout") != std::string::npos;
        }

        check(barsLogged, "AGUJA mide las barras ENV y su gemelidad");
        check(geometryLogged, "MIDI-CC mide la fila del LCD desde sus cajas");

        std::puts(verdictsOf(harness).c_str());

        if (failures > 0)
        {
            std::printf("\n--- traza ---\n");

            for (const auto& line : host.lines)
                std::printf("  %s\n", line.c_str());
        }
    }

    // --- 2. La pagina no ensena el valor del motor ------------------------
    {
        Faults faults;
        faults.pageMasterWrong = true;
        ScriptedHost host(faults);
        Harness harness(host);
        harness.start();
        host.pump();

        const auto* verdict = findVerdict(harness, "NATIVO -> JS");

        check(verdict != nullptr, "existe el veredicto NATIVO -> JS");
        check(verdict != nullptr && !verdict->ok, "NATIVO -> JS falla si la pagina no coincide");
        check(!harness.passed(), "un fallo de direccion tumba el RESULT global");
    }

    // --- 3. El learn del LCD no llega al motor ----------------------------
    {
        Faults faults;
        faults.ccLearnIgnored = true;
        ScriptedHost host(faults);
        Harness harness(host);
        harness.start();
        host.pump();

        const auto* verdict = findVerdict(harness, "MIDI-CC");

        check(verdict != nullptr, "existe el veredicto MIDI-CC");
        check(verdict != nullptr && !verdict->ok, "MIDI-CC falla si el learn no llega");
        check(!harness.passed(), "un fallo de MIDI-CC tumba el RESULT global");
    }

    // --- 4. El sorteo mueve lo congelado ----------------------------------
    {
        Faults faults;
        faults.freezeIgnored = true;
        ScriptedHost host(faults);
        Harness harness(host);
        harness.start();
        host.pump();

        const auto* verdict = findVerdict(harness, "ACCIONES");

        check(verdict != nullptr, "existe el veredicto ACCIONES");
        check(verdict != nullptr && !verdict->ok, "ACCIONES falla si el sorteo ignora los congelados");
        check(!harness.passed(), "un fallo de ACCIONES tumba el RESULT global");
    }

    // --- 5. Las barras ENV no son gemelas --------------------------------
    {
        Faults faults;
        faults.barsDiverge = true;
        ScriptedHost host(faults);
        Harness harness(host);
        harness.start();
        host.pump();

        const auto* verdict = findVerdict(harness, "AGUJA");

        check(verdict != nullptr, "existe el veredicto AGUJA");
        check(verdict != nullptr && !verdict->ok,
              "AGUJA falla si el resumen y el cajon no pintan la misma barra");
        check(!harness.passed(), "unas barras divergentes tumban el RESULT global");
    }

    // --- 6. La fila del LCD no cabe --------------------------------------
    {
        Faults faults;
        faults.lcdRowClipped = true;
        ScriptedHost host(faults);
        Harness harness(host);
        harness.start();
        host.pump();

        const auto* verdict = findVerdict(harness, "MIDI-CC");

        check(verdict != nullptr, "existe el veredicto MIDI-CC");
        check(verdict != nullptr && !verdict->ok,
              "MIDI-CC falla si la fila del LCD no cabe en su chasis");
        check(!harness.passed(), "una fila recortada tumba el RESULT global");
    }

    if (failures > 0)
    {
        std::printf("\nDryHarness: %d problema(s)\n", failures);
        return 1;
    }

    std::printf("\nDryHarness: OK (10 direcciones)\n");
    return 0;
}
