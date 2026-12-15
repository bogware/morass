cmake_minimum_required(VERSION 3.22)

# ----------------------------------------------------------------------------
#  Morass — vocal-shaping audio plugin
#
#  Branding lives here: change PROJECT_*, COMPANY_*, and the *_CODE values
#  below to rebrand the plugin. Everything else derives from these.
# ----------------------------------------------------------------------------
# ----------------------------------------------------------------------------
#  macOS architecture / deployment target.
#
#  CRITICAL: these MUST be set BEFORE project(). project() runs the compiler
#  detection that locks in the target architecture(s); setting them afterwards
#  is a well-known CMake footgun that silently yields a HOST-ONLY binary — e.g.
#  an arm64-only build on an Apple-Silicon CI runner, which will NOT load on an
#  Intel Mac (or in older Logic on Intel). We force a universal arm64 + x86_64
#  binary so a single artifact runs on both Intel and Apple Silicon Macs.
#  (No-ops on Windows / Linux.)
#
#  Note: clang automatically raises the arm64 slice's minimum to macOS 11.0
#  (arm64 macOS never existed before 11); the x86_64 slice honors 10.13.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version (x86_64 slice)")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS universal binary (Intel + Apple Silicon)")

# Version is tag-derived for releases: CI exports MORASS_VERSION from the git tag
# (v1.0.3 -> 1.0.3); local/dev builds fall back to the default below. Keep the
# default in step with the latest release tag. Must be a clean numeric X.Y.Z.
if (DEFINED ENV{MORASS_VERSION} AND NOT "$ENV{MORASS_VERSION}" STREQUAL "")
    string(REGEX REPLACE "^v" "" MORASS_VERSION "$ENV{MORASS_VERSION}")
else()
    set(MORASS_VERSION "1.0.3")
endif()

project(Morass VERSION ${MORASS_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The static libs (MorassDSP/MorassPresets) are linked into the plugin's shared
# object; on Linux/GCC every object in a .so must be position-independent, or the
# link fails with "relocation ... can not be used when making a shared object".
# No-op on Windows (MSVC) and macOS (already PIC).
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(MORASS_BUILD_TESTS "Build the Morass DSP test suite" OFF)
option(MORASS_COPY_AFTER_BUILD "Install the plugin to the user plugin folders after building" OFF)

# ----------------------------------------------------------------------------
#  Dependencies — fetch JUCE (no submodules required).
# ----------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    # Pinned to the immutable commit SHA of the 8.0.4 tag: a mutable tag could be
    # re-pointed upstream and silently compile different source into the plugin.
    GIT_TAG        51d11a2be6d5c97ccf12b4e5e827006e19f0555a  # 8.0.4
    GIT_SHALLOW    FALSE
)
FetchContent_MakeAvailable(JUCE)

# ----------------------------------------------------------------------------
#  Pure-DSP static library (no UI, no host dependency) — kept separate so it
#  can be unit-tested in isolation.
# ----------------------------------------------------------------------------
add_library(MorassDSP STATIC
    src/dsp/VocalChain.cpp
)
target_include_directories(MorassDSP PUBLIC src)
target_compile_features(MorassDSP PUBLIC cxx_std_20)
# PUBLIC so anything linking this lib (incl. the test exes that recompile
# juce_core) also disables JUCE's Linux libcurl/GTK dependencies.
target_compile_definitions(MorassDSP PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
target_link_libraries(MorassDSP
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
add_library(MorassPresets STATIC
    src/presets/PresetManager.cpp
)
target_include_directories(MorassPresets PUBLIC src)
target_compile_features(MorassPresets PUBLIC cxx_std_20)
# PUBLIC so MorassPresetTests (which recompiles juce_gui_extra/juce_core)
# also disables JUCE's Linux GTK WebBrowser + libcurl dependencies.
target_compile_definitions(MorassPresets PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
target_link_libraries(MorassPresets
    PUBLIC
        juce::juce_audio_processors
    PRIVATE
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
if (MSVC)
    # The factory preset tables use integer literals for float values
    # (e.g. { hpFreq, 90 }); silence the int->float narrowing notice for this
    # data-only translation unit.
    target_compile_options(MorassPresets PRIVATE /wd4244)
endif()

# ----------------------------------------------------------------------------
#  The plugin target — produces AU, AUv3, VST3, and a Standalone app.
# ----------------------------------------------------------------------------
juce_add_plugin(Morass
    PRODUCT_NAME              "Morass"
    COMPANY_NAME              "Morass Audio"
    COMPANY_WEBSITE           "https://github.com/bogware/morass"
    BUNDLE_ID                 "com.morassaudio.morass"
    PLUGIN_MANUFACTURER_CODE  Mrss        # 4 chars, must contain >=1 uppercase
    PLUGIN_CODE               Mora        # 4 chars, unique per plugin
    FORMATS                   AU AUv3 VST3 Standalone
    VST3_CATEGORIES           Fx Dynamics EQ
    AU_MAIN_TYPE              kAudioUnitType_Effect
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   ${MORASS_COPY_AFTER_BUILD}
    MICROPHONE_PERMISSION_ENABLED TRUE    # required for AUv3 / Standalone audio input
    MICROPHONE_PERMISSION_TEXT "Morass needs audio input to process your vocal track.")

juce_generate_juce_header(Morass)

target_sources(Morass PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

target_include_directories(Morass PRIVATE src)

target_compile_definitions(Morass PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0      # requires a JUCE license; remove if unlicensed
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Morass
    PRIVATE
        MorassDSP
        MorassPresets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
# NOTE: LTO (juce_recommended_lto_flags) is intentionally omitted. On Linux/GCC it
# breaks the plugin .so link ("ld: final link failed: bad value"), especially with
# ccache caching the LTO bytecode objects; the optimization gain here is marginal.

# ----------------------------------------------------------------------------
#  morass-render: the vocal chain without a host. Lists the parameters and
#  presets as JSON and renders a file through a preset, for people and agents
#  checking a sound before it goes on a track.
# ----------------------------------------------------------------------------
option(MORASS_BUILD_TOOLS "Build the morass-render CLI" ON)
if (MORASS_BUILD_TOOLS)
    add_executable(morass-render tools/render/morass_render.cpp)
    target_link_libraries(morass-render
        PRIVATE
            MorassDSP
            MorassPresets
            juce::juce_audio_formats
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    if (MSVC)
        target_compile_options(morass-render PRIVATE /wd4244)
    endif()
endif()

# ----------------------------------------------------------------------------
#  Tests
# ----------------------------------------------------------------------------
if (MORASS_BUILD_TESTS)
    enable_testing()
    add_executable(MorassTests tests/dsp_smoke_test.cpp)
    target_link_libraries(MorassTests
        PRIVATE
            MorassDSP
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME MorassTests COMMAND MorassTests)

    add_executable(MorassPresetTests tests/preset_test.cpp)
    target_link_libraries(MorassPresetTests
        PRIVATE
            MorassPresets
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME MorassPresetTests COMMAND MorassPresetTests)

    add_executable(MorassGoldenTests tests/golden_test.cpp)
    target_compile_definitions(MorassGoldenTests PRIVATE
        MORASS_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/golden")
    target_link_libraries(MorassGoldenTests
        PRIVATE
            MorassDSP
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME MorassGoldenTests COMMAND MorassGoldenTests)

    if (TARGET morass-render)
        add_test(NAME MorassRenderCliTests
                 COMMAND ${CMAKE_COMMAND} -DRENDER=$<TARGET_FILE:morass-render>
                         -DOUT=${CMAKE_CURRENT_BINARY_DIR}/render-cli-test
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/render_cli_test.cmake)
    endif()
endif()
