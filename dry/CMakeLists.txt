cmake_minimum_required(VERSION 3.22)
project(NEURONiK VERSION 0.1.0 LANGUAGES C CXX)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code")
endif()
set(ABDSHARED_CODE_DIR "${ABDSHARED_CODE_DIR}" CACHE PATH "Path to ABDShared Code directory")

include("${ABDSHARED_CODE_DIR}/PluginWrapper/PluginWrapper.cmake")
abd_init_dry_project()
add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
include("${ABDSHARED_CODE_DIR}/PluginWrapper/SynthFactory.cmake")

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
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterMidiAudio.cpp"
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterBridge.cpp"
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterJson.cpp"
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterPaths.cpp"
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterStorage.cpp"
    "${NEURONIK_ROOT}/Source/Main/ABDNeuronikPluginAdapterModelJson.cpp"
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

abd_declare_synth_plugin_from_manifest(
    TARGET NEURONiK
    ROOT_DIR "${NEURONIK_ROOT}"
    ENGINE_LIB abdneural_engine
    OUTPUT_NAME "NEURONiK"
    VERSION "0.1.0"
)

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

if(WIN32 AND TARGET NEURONiK_Standalone AND EXISTS "${NEURONIK_ROOT}/Assets/icons/abdneural.rc")
    target_sources(NEURONiK_Standalone PRIVATE "${NEURONIK_ROOT}/Assets/icons/abdneural.rc")
endif()

abd_add_synth_tier1_gate(
    TARGET ABDNeural_Tier1Gate
    PLUGIN_TARGET NEURONiK
    ENGINE_LIB abdneural_engine
    GOLDEN_FILE "${NEURONIK_ROOT}/Tests/fixtures/golden_audio.json"
)
