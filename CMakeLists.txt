cmake_minimum_required(VERSION 3.22)

# Plugin nativo (CLAP + VST3 + VST2 + AUv2 + Standalone)
# vía ABDShared::PluginWrapper (0 % JUCE, ADR-010).
# Toda la definición del target vive en dry/CMakeLists.txt:
# project(), C++20, ABDShared::PluginWrapper, abd_add_synth_plugin(),
# VST3_TUID, BUNDLE_IDENTIFIER, AU identifiers.
include("${CMAKE_CURRENT_LIST_DIR}/dry/CMakeLists.txt")
enable_testing()
