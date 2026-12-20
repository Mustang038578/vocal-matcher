cmake_minimum_required(VERSION 3.22)
project(VocalMatcher VERSION 2.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    # Static C++ runtime: the plug-in works without installing the Visual C++ redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    # Sources and generated tables are UTF-8; /bigobj for the large generated preset table.
    add_compile_options(/utf-8 /bigobj /MP)
endif()

# Use a local JUCE checkout if present, otherwise download the pinned version.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# Core: DSP engine, analysis, match, parameter/preset tables. Plain C++17, no JUCE,
# shared by the plugin and the test tool so both run exactly the same code.
add_library(VMCore STATIC
    Source/dsp/PitchEngine.cpp
    Source/dsp/Engine.cpp
    Source/core/Params.cpp
    Source/core/Analysis.cpp
    Source/core/Match.cpp
    Source/core/AutoMix.cpp
    Source/core/Beat.cpp
    Source/core/RefPreset.cpp
    Source/core/Studio.cpp)
target_include_directories(VMCore PUBLIC Source)
set_target_properties(VMCore PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(VMCore PRIVATE /W4)
else()
    target_compile_options(VMCore PRIVATE -Wall -Wextra -O2)
endif()

# ---------------------------------------------------------------------------
# Embedded fonts (Inter, JetBrains Mono — SIL Open Font License, see Resources/fonts/OFL-Inter.txt and OFL-JetBrainsMono.txt)
juce_add_binary_data(VMBinaryData SOURCES
    Resources/fonts/Inter-Regular.ttf
    Resources/fonts/Inter-SemiBold.ttf
    Resources/fonts/Inter-Bold.ttf
    Resources/fonts/JetBrainsMono-Regular.ttf
    Resources/fonts/JetBrainsMono-Medium.ttf)
set_target_properties(VMBinaryData PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    set(VM_FORMATS AU VST3 Standalone)
else()
    set(VM_FORMATS VST3 Standalone)
endif()

juce_add_plugin(VocalMatcher
    VERSION 2.1.0
    COMPANY_NAME "VocalMatcher"
    BUNDLE_ID "com.vocalmatcher.plugin"
    PLUGIN_MANUFACTURER_CODE Vmch
    PLUGIN_CODE Vmtc
    FORMATS ${VM_FORMATS}
    PRODUCT_NAME "Vocal Matcher"
    DESCRIPTION "One-click vocal matching with a complete vocal chain"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Pitch Dynamics Reverb
    HARDENED_RUNTIME_ENABLED TRUE
    # The standalone studio records from the microphone: macOS needs the usage text and, with the
    # hardened runtime, the audio-input entitlement, or the input is silent.
    HARDENED_RUNTIME_OPTIONS com.apple.security.device.audio-input
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Vocal Matcher records your vocal in the standalone studio."
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(VocalMatcher PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginStudio.cpp
    Source/PluginEditor.cpp
    Source/ui/LookAndFeel.cpp
    Source/ui/Widgets.cpp
    Source/ui/Panels.cpp
    Source/ui/StudioPanel.cpp)

set(VM_DEFINES
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(VocalMatcher PUBLIC ${VM_DEFINES})

target_link_libraries(VocalMatcher
    PRIVATE
        VMCore
        VMBinaryData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Test tool: parity with the prototype, pitch-engine tests, preset checks, file matching.
option(VM_BUILD_TESTS "Build the test tool" ON)
if(VM_BUILD_TESTS)
    juce_add_console_app(VocalMatcherTests PRODUCT_NAME "VocalMatcherTests")
    target_sources(VocalMatcherTests PRIVATE Tests/VocalMatcherTests.cpp)
    target_compile_definitions(VocalMatcherTests PRIVATE ${VM_DEFINES})
    target_link_libraries(VocalMatcherTests
        PRIVATE
            VMCore
            juce::juce_audio_formats
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

# App tests: processor self-test (presets, locks, undo, slots, user presets, state) and
# editor snapshots (renders every page / drawer / overlay to PNG).
# Not shipped.
option(VM_BUILD_APPTESTS "Build the app test tool" ON)
if(VM_BUILD_APPTESTS)
    juce_add_gui_app(VocalMatcherAppTests PRODUCT_NAME "VocalMatcherAppTests")
    target_sources(VocalMatcherAppTests PRIVATE
        Tests/AppTests.cpp
        Source/PluginProcessor.cpp
        Source/PluginStudio.cpp
        Source/PluginEditor.cpp
        Source/ui/LookAndFeel.cpp
        Source/ui/Widgets.cpp
        Source/ui/Panels.cpp
        Source/ui/StudioPanel.cpp)
    target_compile_definitions(VocalMatcherAppTests PRIVATE ${VM_DEFINES}
        JUCE_APPLICATION_NAME_STRING="VocalMatcherAppTests"
        JUCE_APPLICATION_VERSION_STRING="2.1.0"
        JucePlugin_VersionString="2.1.0"
        JucePlugin_Name="Vocal Matcher")
    target_link_libraries(VocalMatcherAppTests
        PRIVATE
            VMCore
            VMBinaryData
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
