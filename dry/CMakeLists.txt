cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build Universal Binary for macOS" FORCE)
endif()

project(NEURONiK VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# 1. ABDShared (100% JUCE-free modules + PluginWrapper)
set(ABDSHARED_BUILD_AUTOUPDATER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_AUDIOCOMPARATOR OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_PLUGINWRAPPER ON CACHE BOOL "" FORCE)

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code" "${CMAKE_BINARY_DIR}/ABDShared_build")

# 2. NEURONiK Pure C++20 DSP + PluginAdapter (0% JUCE)
set(NEURONIK_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include("${NEURONIK_ROOT}/DspSources.cmake")

set(NEURONIK_DRY_DSP_SOURCES "")
foreach(src IN LISTS NEURONIK_DSP_SOURCES)
    list(APPEND NEURONIK_DRY_DSP_SOURCES "${NEURONIK_ROOT}/${src}")
endforeach()

add_library(abdneural_engine STATIC
    ${NEURONIK_DRY_DSP_SOURCES}
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapter.cpp"
)

target_compile_definitions(abdneural_engine PUBLIC
    NEURONIK_NO_JUCE=1
)

target_include_directories(abdneural_engine PUBLIC
    "${NEURONIK_ROOT}/Source"
    "${NEURONIK_ROOT}/Source/DSP"
    "${NEURONIK_ROOT}/Source/Common"
    "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code"
    "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/SDKs/choc"
)

target_link_libraries(abdneural_engine PUBLIC
    ABDShared::DspCore
    ABDShared::SynthCore
    ABDShared::DspEffects
    ABDShared::PluginWrapper
)

if(WIN32)
    target_link_libraries(abdneural_engine PUBLIC comdlg32 shell32 ole32)
endif()

# 3. Emit CLAP, VST3, VST2, AUv2 (macOS), and Standalone
abd_add_synth_plugin(
    TARGET NEURONiK
    OUTPUT_NAME "NEURONiK"
    ENGINE_LIB abdneural_engine
    WEBUI_DIST_DIR "${NEURONIK_ROOT}/WebUI/dist"
    WEBUI_SOURCE_DIR "${NEURONIK_ROOT}/WebUI"
    BUNDLE_IDENTIFIER "com.abdsynths.abdneuronik"
    BUNDLE_VERSION "1.0.0"
    VST3_TUID "414244534E524E4B000000000000000A"
    AU_MANUFACTURER_NAME "ABD Synths"
    AU_MANUFACTURER_CODE "ABDS"
    AU_SUBTYPE_CODE "NRNK"
)

set(NEURONIK_ROM_BANK_SIDECAR "${NEURONIK_ROOT}/Roland_D50.abdbank")
if(NOT EXISTS "${NEURONIK_ROM_BANK_SIDECAR}")
    set(NEURONIK_ROM_BANK_SIDECAR "${NEURONIK_ROOT}/Tests/fixtures/Roland_D50.abdbank")
endif()
if(EXISTS "${NEURONIK_ROM_BANK_SIDECAR}")
    foreach(_tgt IN ITEMS NEURONiK_Standalone NEURONiK_VST3 NEURONiK_CLAP)
        if(TARGET ${_tgt})
            add_custom_command(TARGET ${_tgt} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/NEURONiK"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NEURONIK_ROM_BANK_SIDECAR}" "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/NEURONiK/Roland_D50.abdbank"
                COMMENT "Staging Roland_D50.abdbank sidecar seed next to ${_tgt}"
            )
        endif()
    endforeach()
endif()

# 4. El selftest del motor en seco: sin JUCE, sin pagina y sin WebView2.
#
# El selftest del puente (`Source/WebUI/BridgeSelftest.h`) NO vive aqui: conduce
# la pagina por el canal de WebView2 y necesita JUCE (String, JSON, Timer). Este
# target cubre la mitad que este build si posee: el motor. Prepara
# `NeuronikEngine`, le manda una nota, mide los bloques y comprueba que suena y
# que se calla. Ver la cabecera de `dry/Selftest.cpp`.
enable_testing()

add_executable(NEURONiK_DrySelftest
    "${CMAKE_CURRENT_LIST_DIR}/Selftest.cpp"
)

target_link_libraries(NEURONiK_DrySelftest PRIVATE abdneural_engine)

if(WIN32)
    target_link_libraries(NEURONiK_DrySelftest PRIVATE comdlg32 shell32 ole32)
endif()

add_test(NAME NEURONiK_DrySelftest COMMAND NEURONiK_DrySelftest)

# 5. El arnes del puente portado: las diez direcciones sin JUCE.
#
# `dry/BridgeSelftest.h` es la maquina de estados del arnes con el mundo detras
# de `SelftestHost`; `dry/ScriptedHost.h` es el host que contesta al instante y
# avanza un reloj virtual. La prueba corre las diez direcciones con el host
# sano (10/10) y con cinco fallos inyectados (la pagina miente, el learn no
# llega, el sorteo mueve lo congelado, las barras ENV no son gemelas y la fila
# del LCD no cabe), y exige que cada uno tumbe SU veredicto.
# Ver la cabecera de `dry/BridgeSelftest.h` y `dry/HarnessTest.cpp`.
add_executable(NEURONiK_DryHarness
    "${CMAKE_CURRENT_LIST_DIR}/HarnessTest.cpp"
)

target_link_libraries(NEURONiK_DryHarness PRIVATE abdneural_engine)

if(WIN32)
    target_link_libraries(NEURONiK_DryHarness PRIVATE comdlg32 shell32 ole32)
endif()

add_test(NAME NEURONiK_DryHarness COMMAND NEURONiK_DryHarness)
