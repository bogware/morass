cmake_minimum_required(VERSION 3.22)

# ----------------------------------------------------------------------------
#  VocalForge — vocal-shaping audio plugin
#
#  Branding lives here: change PROJECT_*, COMPANY_*, and the *_CODE values
#  below to rebrand the plugin. Everything else derives from these.
# ----------------------------------------------------------------------------
project(VocalForge VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS universal binary")

option(VOCALFORGE_BUILD_TESTS "Build the VocalForge DSP test suite" OFF)
option(VOCALFORGE_COPY_AFTER_BUILD "Install the plugin to the user plugin folders after building" OFF)

# ----------------------------------------------------------------------------
#  Dependencies — fetch JUCE (no submodules required).
# ----------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ----------------------------------------------------------------------------
#  Pure-DSP static library (no UI, no host dependency) — kept separate so it
#  can be unit-tested in isolation.
# ----------------------------------------------------------------------------
add_library(VocalForgeDSP STATIC
    src/dsp/VocalChain.cpp
)
target_include_directories(VocalForgeDSP PUBLIC src)
target_compile_features(VocalForgeDSP PUBLIC cxx_std_20)
target_link_libraries(VocalForgeDSP
    PUBLIC
        juce::juce_dsp
        juce::juce_audio_basics
    PRIVATE
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# ----------------------------------------------------------------------------
#  Preset library (factory presets + manager). Kept separate so the preset
#  logic can be unit-tested without instantiating the full plugin/UI.
# ----------------------------------------------------------------------------
add_library(VocalForgePresets STATIC
    src/presets/PresetManager.cpp
)
target_include_directories(VocalForgePresets PUBLIC src)
target_compile_features(VocalForgePresets PUBLIC cxx_std_20)
target_link_libraries(VocalForgePresets
    PUBLIC
        juce::juce_audio_processors
    PRIVATE
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
if (MSVC)
    # The factory preset tables use integer literals for float values
    # (e.g. { hpFreq, 90 }); silence the int->float narrowing notice for this
    # data-only translation unit.
    target_compile_options(VocalForgePresets PRIVATE /wd4244)
endif()

# ----------------------------------------------------------------------------
#  The plugin target — produces AU, AUv3, VST3, and a Standalone app.
# ----------------------------------------------------------------------------
juce_add_plugin(VocalForge
    PRODUCT_NAME              "VocalForge"
    COMPANY_NAME              "Morass Audio"
    COMPANY_WEBSITE           "https://example.com"
    BUNDLE_ID                 "com.morassaudio.vocalforge"
    PLUGIN_MANUFACTURER_CODE  Mrss        # 4 chars, must contain >=1 uppercase
    PLUGIN_CODE               Vcfg        # 4 chars, unique per plugin
    FORMATS                   AU AUv3 VST3 Standalone
    VST3_CATEGORIES           Fx Dynamics EQ
    AU_MAIN_TYPE              kAudioUnitType_Effect
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   ${VOCALFORGE_COPY_AFTER_BUILD}
    MICROPHONE_PERMISSION_ENABLED TRUE    # required for AUv3 / Standalone audio input
    MICROPHONE_PERMISSION_TEXT "VocalForge needs audio input to process your vocal track.")

juce_generate_juce_header(VocalForge)

target_sources(VocalForge PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

target_include_directories(VocalForge PRIVATE src)

target_compile_definitions(VocalForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0      # requires a JUCE license; remove if unlicensed
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(VocalForge
    PRIVATE
        VocalForgeDSP
        VocalForgePresets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ----------------------------------------------------------------------------
#  Tests
# ----------------------------------------------------------------------------
if (VOCALFORGE_BUILD_TESTS)
    enable_testing()
    add_executable(VocalForgeTests tests/dsp_smoke_test.cpp)
    target_link_libraries(VocalForgeTests
        PRIVATE
            VocalForgeDSP
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME VocalForgeTests COMMAND VocalForgeTests)

    add_executable(VocalForgePresetTests tests/preset_test.cpp)
    target_link_libraries(VocalForgePresetTests
        PRIVATE
            VocalForgePresets
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME VocalForgePresetTests COMMAND VocalForgePresetTests)
endif()
