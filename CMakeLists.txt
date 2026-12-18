cmake_minimum_required(VERSION 3.22)
project(VocalMatcher VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

if(APPLE)
    set(VM_FORMATS AU VST3 Standalone)
else()
    set(VM_FORMATS VST3 Standalone)
endif()

juce_add_plugin(VocalMatcher
    COMPANY_NAME "VocalMatcher"
    BUNDLE_ID "com.vocalmatcher.plugin"
    PLUGIN_MANUFACTURER_CODE Vmch
    PLUGIN_CODE Vmtc
    FORMATS ${VM_FORMATS}
    PRODUCT_NAME "Vocal Matcher"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx EQ Dynamics Reverb
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

set(VM_CORE_SOURCES
    Source/VocalAnalyzer.cpp
    Source/VocalMatch.cpp
    Source/VocalChain.cpp)

target_sources(VocalMatcher PRIVATE
    ${VM_CORE_SOURCES}
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

set(VM_DEFINES
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(VocalMatcher PUBLIC ${VM_DEFINES})

target_link_libraries(VocalMatcher
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline test tool: analyse a reference + an input file, match, render.
option(VM_BUILD_TESTS "Build the offline matcher test tool" ON)
if(VM_BUILD_TESTS)
    juce_add_console_app(VocalMatchTest PRODUCT_NAME "VocalMatchTest")
    target_sources(VocalMatchTest PRIVATE ${VM_CORE_SOURCES} Tests/VocalMatchTest.cpp)
    target_include_directories(VocalMatchTest PRIVATE Source)
    target_compile_definitions(VocalMatchTest PRIVATE ${VM_DEFINES})
    target_link_libraries(VocalMatchTest
        PRIVATE
            juce::juce_audio_formats
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
