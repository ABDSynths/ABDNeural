cmake_minimum_required(VERSION 3.22)
project(NEURONiK_WASM LANGUAGES CXX)

# ============================================================================
# NEURONiK DSP -> WebAssembly (Pure C++20, 0% JUCE)
#
# Compiles the REAL DSP (no port, no duplicated source list) through the
# Phase-1 boundary:
#   JS -> NeuronikWasmBridge (extern "C") -> Runtime::DspEngineFacade -> engine
#
# Build:  build_wasm.bat   (or:  emcmake cmake -G Ninja -S wasm -B build-wasm)
# ============================================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(NEURONIK_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# ============================================================================
# ABDSHARED - shared DSP substrate (DspCore / SynthCore / DspEffects)
# ============================================================================
if(EXISTS "${NEURONIK_ROOT}/../ABDShared/Code/CMakeLists.txt")
    set(ABDSHARED_CODE_DIR "${NEURONIK_ROOT}/../ABDShared/Code")
    message(STATUS "NEURONiK WASM: ABDShared en ${ABDSHARED_CODE_DIR}")
elseif(EXISTS "${NEURONIK_ROOT}/../ABDSharedCode/CMakeLists.txt")
    set(ABDSHARED_CODE_DIR "${NEURONIK_ROOT}/../ABDSharedCode")
    message(STATUS "NEURONiK WASM: ABDSharedCode en ${ABDSHARED_CODE_DIR}")
else()
    message(FATAL_ERROR
        "ABDShared no encontrado en ${NEURONIK_ROOT}/../ABDShared/Code ni ABDSharedCode en ${NEURONIK_ROOT}/../ABDSharedCode: "
        "el motor toma de ahi el sustrato DSP (DspCore).")
endif()

# Shared DSP source list (single-source, anti-drift).
include("${NEURONIK_ROOT}/DspSources.cmake")

set(WASM_DSP_SOURCES
    ${NEURONIK_ROOT}/Source/Wasm/NeuronikWasmBridge.cpp
    ${NEURONIK_ROOT}/Source/Wasm/NeuronikWasmModels.cpp
    ${NEURONIK_ROOT}/Source/Wasm/NeuronikWasmLayout.cpp
    ${NEURONIK_DSP_SOURCES}
)

set(WASM_DSP_SOURCES_ABS "")
foreach(rel_src ${WASM_DSP_SOURCES})
    if(IS_ABSOLUTE "${rel_src}")
        list(APPEND WASM_DSP_SOURCES_ABS "${rel_src}")
    else()
        get_filename_component(abs_src "${NEURONIK_ROOT}/${rel_src}" ABSOLUTE)
        list(APPEND WASM_DSP_SOURCES_ABS "${abs_src}")
    endif()
endforeach()

add_executable(neuronik_dsp ${WASM_DSP_SOURCES_ABS})

target_include_directories(neuronik_dsp PRIVATE
    "${NEURONIK_ROOT}/Source"
    "${NEURONIK_ROOT}/Source/DSP"
    "${NEURONIK_ROOT}/Source/Common"
    "${ABDSHARED_CODE_DIR}"
)

# Sin contraccion FMA: clang puede fusionar a*b+c en fmaf mientras MSVC /O2 no contrae.
# La matematica determinista de DspCore/DspMath.h exige evaluacion identica.
target_compile_options(neuronik_dsp PRIVATE "-ffp-contract=off")

# ============================================================================
# Enlazado: ES6 + MODULARIZE (AudioWorklet-friendly, convencion DEViLBOX),
# exports planas del bridge (convencion ABDMS2000).
# ============================================================================
set_target_properties(neuronik_dsp PROPERTIES
    OUTPUT_NAME "neuronik_dsp"
    SUFFIX ".js"
    LINK_FLAGS "-s MODULARIZE=1 -s EXPORT_ES6=1 -s ALLOW_MEMORY_GROWTH=1 \
-s MALLOC=emmalloc -s ENVIRONMENT=web,worker \
-s EXPORTED_RUNTIME_METHODS=['ccall','cwrap','getValue','setValue','HEAPF32','HEAP32'] \
-s EXPORTED_FUNCTIONS=['_neuronikInit','_neuronikSetEngine','_neuronikProcess','_neuronikSetGlobalParams','_neuronikGlobalParamsSize','_neuronikGlobalParamsLayout','_neuronikModMatrixLayout','_neuronikAllNotesOff','_neuronikNumActiveVoices','_neuronikGetLfo','_malloc','_free'] \
-O2"
)
