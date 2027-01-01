cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(SimpleHaas VERSION 1.1.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SimpleHaas
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.simplehaas"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             Haas
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "ReviDelay HS"
    DESCRIPTION             "Haas-effect (precedence effect) stereo widener using a single short delay"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Delay Spatial
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(SimpleHaas)

target_sources(SimpleHaas PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(SimpleHaas PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SimpleHaas
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Headless editor-sequence test harness (Linux local check). Build with
# -DSIMPLEHAAS_BUILD_TESTS=ON and run the produced console app.
option(SIMPLEHAAS_BUILD_TESTS "Build the editor-sequence test harness" OFF)
if(SIMPLEHAAS_BUILD_TESTS)
    juce_add_console_app(SimpleHaasTest PRODUCT_NAME "SimpleHaasTest" VERSION 1.1.0)
    juce_generate_juce_header(SimpleHaasTest)
    target_sources(SimpleHaasTest PRIVATE Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(SimpleHaasTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ReviDelay HS" JucePlugin_Desc="Haas-effect (precedence effect) stereo widener using a single short delay" JucePlugin_Manufacturer="keiso" JucePlugin_ManufacturerCode=0x4b656973 JucePlugin_PluginCode=0x48616173 JucePlugin_VersionString="1.1.0")
    target_link_libraries(SimpleHaasTest PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# UI capture tool (Linux local check): renders the editor without a
# window frame to ui-capture.png in the project folder. Build with
# -DSIMPLEHAAS_BUILD_CAPTURE=ON, run the console app from the
# project folder, then LOOK at the PNG for overflow / overlap /
# clipped labels (standing rule, 2026-12-07).
option(SIMPLEHAAS_BUILD_CAPTURE "Build the UI capture tool" OFF)
if(SIMPLEHAAS_BUILD_CAPTURE)
    juce_add_console_app(SimpleHaasCapture PRODUCT_NAME "SimpleHaasCapture" VERSION 1.1.0)
    juce_generate_juce_header(SimpleHaasCapture)
    target_sources(SimpleHaasCapture PRIVATE Tools/CaptureMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(SimpleHaasCapture PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ReviDelay HS" JucePlugin_Desc="Haas-effect (precedence effect) stereo widener using a single short delay" JucePlugin_Manufacturer="keiso" JucePlugin_ManufacturerCode=0x4b656973 JucePlugin_PluginCode=0x48616173 JucePlugin_VersionString="1.1.0")
    target_link_libraries(SimpleHaasCapture PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
