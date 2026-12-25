/*
  ==============================================================================

    FxCatalogue.h
    QUE EFECTOS HAY EN NEURONiK, con la identidad que habla el VOCABULARIO
    COMPARTIDO. Namespace NEURONiK::DSP.

    QUE ES. El motor de los efectos es del modulo compartido y ya esta montado
    (`FxEngine` + `fxDefaultCatalogue()`, en `FxSlots.h`): doce motores, JUCE-free,
    que es lo que sostiene la paridad nativa <-> WASM. Lo que NO existia era la
    IDENTIDAD de cada uno fuera de C++: un nombre tecnico, un `displayName` y su
    posicion en una tabla. Sin eso la pagina no puede pintar un hueco de efecto
    sin escribir a mano la lista de los motores, y en cuanto el catalogo crezca
    habria dos listas y la que se olvide.

    POR QUE HAY UN `id` COMPARTIDO Y NO EL NOMBRE. El contrato de efectos
    compartido (`ABDShared/Contracts/fx-effects.json`, 65 ids: 0 es bypass
    y 1..64 son efectos) es el sitio donde ya viven el nombre y la FAMILIA de cada
    efecto, y la familia es lo que decide el tema del modulo (`fxTheme.js`, once
    temas, no sesenta y cinco). El identificador de una fila del motor
    (`FxEffectInfo`) es tecnico, sin espacios, y solo se busca por
    `fxFindEffect`; no es un id que ninguna otra superficie pueda citar. Traer el
    `id` compartido aqui es lo que hace que la pagina, el tema y (el dia que
    quiera) otro producto hablen el mismo numero para el mismo efecto.

    Y LA COLUMNA `params` DEL CONTRATO NO ES TRASLADABLE. Dice cuantos mandos
    ACEPTA LA IMPLEMENTACION DE ABDEep, y las implementaciones no son las mismas:
    ahi el coro tiene 11 y el delay 12, mientras que los motores de este
    catalogo van de 1 a 7. El numero que vale para pintar es el del
    motor (`FxEffectInfo::numParams`), y por eso la exportacion lo lee de ahi y no
    del JSON. Es el mismo descuido que el contrato ya documenta dos veces sobre
    los NOMBRES: una tabla compartida describe el vocabulario, no la
    implementacion de cada producto.

    LAS DOCE FILAS ESTAN ALINEADAS. Los doce motores tienen fila propia en
    el contrato compartido:

        chorus     -> 10  "Stereo Chorus"   misma clase (Chorus)
        delay      -> 13  "Delay"           misma clase (Delay)
        reverb     -> 57  "FreeVerb Reverb"  motor compartido (Reverb)
        saturation -> 58  "Saturation"       motor compartido (Saturation)
        schroeder  -> 59  "Schroeder Reverb" motor compartido (SchroederReverb)
        bbd        -> 36  "BBD Chorus"      misma clase (RolandBBDChorus)
        shelf      -> 60  "Shelf Filter"     motor compartido (ShelfFilter)
        phaser     ->  9  "Stereo Phaser"   misma clase (Phaser)

    Y las cuatro ultimas desde 2026-12-10, con id propio en el contrato
    (61..64), porque el catalogo compartido las gano al final y esta tabla no:

        akaiDerivedReverb -> 61  "Akai Derived Reverb"        motor ABDShared (reverb)
        akaiDerivedChorus -> 62  "Akai Derived Chorus"        motor ABDShared (chorus)
        akaiDerivedDelay  -> 63  "Akai Derived Delay"         motor ABDShared (delay)
        akaiS2000Delay    -> 64  "Akai S2000 Delay (derived)" motor ABDShared (delay)

    HASTA 2026-09-29 ESTA TABLA TENIA SEIS FILAS Y EL CATALOGO COMPARTIDO, OCHO,
    Y ESO NO DABA UN AVISO: daba un catalogo VACIO. `fxNeuronikEffectAt` exige
    que las dos tablas midan lo mismo (es la comprobacion que esta misma
    cabecera pide, mas abajo), asi que con 6 contra 8 devolvia `{nullptr,
    nullptr}` para CADA indice. El desplegable de tipo del hueco se quedaba con
    una sola entrada, "Bypass" --porque `ParameterDefinitions.h` solo anade un
    efecto cuando la fila no es nula--, con un indice por defecto (4) que no
    existia en la lista. Ni error, ni excepcion, ni motor mal: un catalogo de
    un solo efecto que era el de ninguno. Las dos filas que faltaban eran las
    dos ULTIMAS del modulo (repisa y phaser), las que estan al final porque son
    las menos usuales, y por eso se nota al final de la lista y no en la
    primera fila.

    LAS DOS FILAS NUEVAS TOMARON SU ID DEL CONTRATO, Y UNA LO PIDIO. El phaser
    es el 9, "Stereo Phaser", cuya `engine` es la clase `Phaser`: es el mismo
    motor que el nuestro (`Phaser4<4>`), asi que la fila dice la verdad y el
    test de paridad la puede comprobar. La repisa no tenia fila, porque el
    contrato lo genera la fabrica de ABDEep y alli no hay ningun filtro de
    repisa; la fila 60 la produce este modulo, como las 57..59, y su `engine`
    es el nombre de la clase real (`ShelfFilter`). Reservar un id ajeno habria
    sido mas corto, y es el parche que este mismo fichero critica arriba.

    HASTA 2026-09-29 LOS ULTIMOS TRES NO TENIAN FILA, y ocupaban ids ajenos como
    RESERVA: el 1 ("Hall"), el 50 ("Oversampled Dist") y el 22 ("Deep Verb"). Una
    reserva es un parche: funciona, pero significa "aqui vendria esto" sobre un id
    que hoy habla de otra cosa, y el aviso leeria el nombre del efecto equivocado.
    El contrato gano las tres filas y los ids se movieron, que es lo que la
    cabecera pedia: cambiar el flag Y el numero, en ESTE fichero y en ningun otro
    sitio, y dejar que el test de paridad (que si lee el JSON de verdad) lo
    compruebe.

    Los ids 57..59 los produce `ABDSharedCode/DspEffects`, no la fabrica de
    ABDEep: son las primeras filas del contrato que no salen de `generatedFrom`.
    Por eso son AL FINAL del array y por eso no se pueden insertar en su sitio por
    familia sin renumerar el resto.

  ==============================================================================
*/

#pragma once

#include "DspEffects/FxDefaultCatalogue.h"
#include "DspEffects/FxRegistry.h"

#include "DspTypes.h"

namespace NEURONiK::DSP
{

//==============================================================================
/**
    La identidad compartida de un efecto del catalogo.

    @param id        el id en el vocabulario compartido (0 = bypass)
    @param name      como se llama en ESE vocabulario
    @param family    la familia del tema (`fx-effects.json` -> `family`)
    @param aligned   true si el contrato compartido tiene una fila para este motor
                     con ese id. Las doce la tienen hoy; el campo sigue en la
                     tabla porque un motor nuevo sin fila todavia necesita un id
                     que no sea el de otro efecto, y ese caso tiene que verse
                     MARCADO en la pagina y no solo en un comentario (ver la
                     cabecera).

    POR QUE EL NOMBRE COMPARTE ESTA TABLA Y NO SE SACA DEL JSON. El generador es
    un ejecutable de C++ que no puede leer el fichero de otro repositorio sin
    anadir una dependencia de rutas, y el nombre de un efecto es POLITICA DE
    PRODUCTO: lo que la pagina pinta es el `displayName` del motor. El nombre
    compartido viaja entonces como una COLUMNA mas, y es el test de paridad (que
    si lee el JSON de verdad) quien obliga a que las dos copias digan lo mismo.
*/
struct FxSharedIdentity
{
    int         id;
    const char* name;
    const char* family;
    bool        aligned;
};

//==============================================================================
/**
    Las identidades, en el MISMO orden que `abd::dsp::fxDefaultCatalogue()`.

    Y EN EL MISMO ORDEN, que es la parte que no se ve y es la que importa: esta
    tabla se une por indice con la del modulo compartido, asi que una fila
    insertada en una de las dos y no en la otra asignaria a un motor el nombre y
    la familia de otro, y el sintoma seria un modulo con el tema equivocado y
    los knobs del efecto equivocado. Por eso el test de paridad comprueba el
    emparejamiento uno a uno (cada motor con SU id y SU familia), no solo que
    las dos tablas tengan el mismo tamano: dos tablas del mismo tamano y
    distinta permutacion pasan cualquier comprobacion de recuento.
*/
inline const FxSharedIdentity* fxNeuronikIdentities (int& count) noexcept
{
    static const FxSharedIdentity table[] = {
        {  10, "Stereo Chorus",      "chorus",     true  },   // chorus
        {  13, "Delay",              "delay",      true  },   // delay
        {  57, "FreeVerb Reverb",    "reverb",     true  },   // reverb
        {  58, "Saturation",         "distortion", true  },   // saturation
        {  59, "Schroeder Reverb",   "reverb",     true  },   // schroeder
        {  36, "BBD Chorus",         "chorus",     true  },   // bbd
        {  60, "Shelf Filter",       "filter",     true  },   // shelf
        {   9, "Stereo Phaser",      "modulation", true  },   // phaser

        // Las cuatro filas Akai que el catalogo compartido gano al final. Se
        // anaden aqui EN EL MISMO ORDEN en que estan alli (9..12) y con su id
        // del contrato (61..64), porque el emparejamiento es por indice: sin
        // estas filas, `fxNeuronikEffectAt` devolvia nulo desde la novena y el
        // exportador abortaba sin escribir el catalogo.
        {  61, "Akai Derived Reverb",        "reverb",   true },   // akaiDerivedReverb
        {  62, "Akai Derived Chorus",        "chorus",   true },   // akaiDerivedChorus
        {  63, "Akai Derived Delay",         "delay",    true },   // akaiDerivedDelay
        {  64, "Akai S2000 Delay (derived)", "delay",    true },   // akaiS2000Delay
    };

    count = static_cast<int> (sizeof (table) / sizeof (table[0]));
    return table;
}

//==============================================================================
/**
    Que efecto va de serie en cada hueco: la CADENA POR DEFECTO del producto.

    Vive aqui y no en `FxSlots.h` porque lo necesitan los DOS lados y tienen que
    ser el mismo numero: el APVTS lo usa para el valor por defecto de `fx1Type`
    (que es lo que hace que un preset nuevo suene como el anterior y no en
    silencio), y el motor lo usa al preparar. Con el numero en dos sitios, un
    hueco recien migrado arrancaria en bypass o con el efecto equivocado, y
    ninguno de los dos fallos suena a error: suenan a "no suena" o a "suena
    distinto".

    Los indices son del CATALOGO + 1, porque el 0 es bypass en `fxEffectAt`. El
    orden es el de la cadena de siempre: saturacion, coro, retardo,
    reverberacion.
*/
inline constexpr int fxDefaultTypeForSlot (int slot) noexcept
{
    switch (slot)
    {
        case 0:  return 4;   // saturacion
        case 1:  return 1;   // coro
        case 2:  return 2;   // retardo
        case 3:  return 3;   // reverberacion
        default: return 0;   // bypass
    }
}

/** La misma tabla, como puntero y tamano. */
inline const FxSharedIdentity* fxNeuronikIdentities() noexcept
{
    int count = 0;
    return fxNeuronikIdentities (count);
}

/** Cuantas filas tiene el catalogo de NEURONiK. */
inline int fxNeuronikCatalogueSize() noexcept
{
    int count = 0;
    (void) fxNeuronikIdentities (count);
    return count;
}

//==============================================================================
/**
    El catalogo de NEURONiK: la fila del motor con su identidad compartida,
    ya emparejados. El indice 0 es SIEMPRE bypass, como en `fxEffectAt`, para que
    el panel pueda elegir "nada" sin que ningun producto tenga que acordarlo.

    @param index  0 = bypass; 1..N = el indice de la tabla + 1
    @returns      la fila, o nullptr si el indice no vale
*/
struct FxCatalogueEntry
{
    const abd::dsp::FxEffectInfo* effect;    ///< la fila del modulo compartido
    const FxSharedIdentity*       identity;  ///< su id y su familia
};

inline FxCatalogueEntry fxNeuronikEffectAt (int index) noexcept
{
    if (index <= 0)
        return { nullptr, nullptr };

    int identityCount = 0;
    const auto* identities = fxNeuronikIdentities (identityCount);
    int effectCount = 0;
    const auto* effects = abd::dsp::fxDefaultCatalogue (effectCount);

    // Las dos tablas tienen que medir lo mismo. Si un motor entra en el modulo
    // compartido y aqui no se le anade su identidad, la pagina lo recibiria sin
    // id ni familia: se veria, pero el fallo se nota tarde. Se comprueba al
    // mirar el catalogo, no solo en un test, porque esta funcion se llama al
    // pintar.
    if (identityCount != effectCount)
        return { nullptr, nullptr };

    const auto* effect = abd::dsp::fxEffectAt (effects, effectCount, index);

    return { effect, effect != nullptr ? &identities[index - 1] : nullptr };
}

//==============================================================================
/**
    La fila del catalogo que va de serie en un hueco, o nullptr si el indice no
    vale. Es `fxNeuronikEffectAt (fxDefaultTypeForSlot (slot))` sin repetir la
    cuenta, y la usan el APVTS (para el default de los mandos), el motor (para
    `setType` al preparar) y la migracion de presets (para las unidades de la
    fila). Tres sitios, un numero.
*/
inline const abd::dsp::FxEffectInfo* fxNeuronikDefaultRow (int slot) noexcept
{
    return fxNeuronikEffectAt (fxDefaultTypeForSlot (slot)).effect;
}

} // namespace NEURONiK::DSP

#include "FxCatalogueDefaults.h"
