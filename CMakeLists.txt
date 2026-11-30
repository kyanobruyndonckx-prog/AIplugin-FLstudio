cmake_minimum_required(VERSION 3.22)

project(MCKRainbowKickEngine VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static runtime: the plugin does not need any extra Microsoft redistributables
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --- JUCE -------------------------------------------------------------------
# If you put a JUCE folder next to this file (JUCE/CMakeLists.txt) it is used.
# Otherwise CMake downloads JUCE 8.0.6 automatically (internet needed once).
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.6.zip)
    FetchContent_MakeAvailable(juce)
endif()

# --- Plugin -----------------------------------------------------------------
juce_add_plugin(MCKRainbowKickEngine
    COMPANY_NAME                "MCK"
    PRODUCT_NAME                "MCK RAINBOW KICK ENGINE"
    PLUGIN_MANUFACTURER_CODE    Mckx
    PLUGIN_CODE                 Rbkk
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Instrument Synth
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(MCKRainbowKickEngine PRIVATE
    Source/Params.h
    Source/Parameters.h
    Source/KickEngine.h
    Source/PresetManager.h
    Source/UIComponents.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_compile_definitions(MCKRainbowKickEngine PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MCKRainbowKickEngine
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
