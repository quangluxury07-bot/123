cmake_minimum_required(VERSION 3.22)
project(DukeNeuroX4 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(DukeNeuroX4
    COMPANY_NAME "Duke Entertainment"
    BUNDLE_ID "com.dukeentertainment.neurox4"
    PLUGIN_MANUFACTURER_CODE DkEn
    PLUGIN_CODE N4x4
    PRODUCT_NAME "DUKE NEURO X4"
    DESCRIPTION "Modular MIDI arpeggiator and sound design instrument"
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Generate the JUCE amalgamated header used by the plugin source files.
juce_generate_juce_header(DukeNeuroX4)

target_sources(DukeNeuroX4 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(DukeNeuroX4 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DukeNeuroX4 PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)


# Runtime smoke test: instantiate the processor and construct its editor on Windows CI.
juce_add_console_app(DukeNeuroX4_SmokeTest PRODUCT_NAME "DUKE NEURO X4 Runtime Smoke Test")
target_sources(DukeNeuroX4_SmokeTest PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Tests/PluginSmokeTest.cpp)
juce_generate_juce_header(DukeNeuroX4_SmokeTest)
target_compile_definitions(DukeNeuroX4_SmokeTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DukeNeuroX4_SmokeTest PRIVATE
    juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
