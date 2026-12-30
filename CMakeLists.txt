cmake_minimum_required(VERSION 3.22)

project(NACHTVOX VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(NACHTVOX
    COMPANY_NAME "NachtvoxLab"
    BUNDLE_ID "com.nachtvoxlab.nachtvox"
    PLUGIN_MANUFACTURER_CODE Nvxl
    PLUGIN_CODE Nvx1
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "NACHTVOX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Vocal
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "NACHTVOX requires microphone access for live vocal processing in standalone mode."
)

juce_generate_juce_header(NACHTVOX)

juce_add_binary_data(NachtvoxAssets
    NAMESPACE NachtvoxBinaryData
    SOURCES
        Assets/wizard_dwarf.png
        Assets/wizard_dwarf_inhale.png
        Assets/wizard_dwarf_exhale.png
        Assets/dreamcore_bg.png
        Assets/potion_icon.png
)

set_target_properties(NachtvoxAssets PROPERTIES
    POSITION_INDEPENDENT_CODE TRUE
)

target_sources(NACHTVOX
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_include_directories(NACHTVOX
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(NACHTVOX
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if (MSVC)
    target_compile_options(NACHTVOX PRIVATE /utf-8)
endif()

target_link_libraries(NACHTVOX
    PRIVATE
        NachtvoxAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
