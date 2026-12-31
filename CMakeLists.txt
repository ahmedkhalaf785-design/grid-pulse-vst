cmake_minimum_required(VERSION 3.22)

project(GridPulse VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GRIDPULSE_BUILD_VERIFIER "Build DSP/MIDI/UI verification tool" OFF)

set(JUCE_PATH "" CACHE PATH "Path to local JUCE checkout")
if (JUCE_PATH STREQUAL "" AND EXISTS "/home/antigravity/JUCE/CMakeLists.txt")
    set(JUCE_PATH "/home/antigravity/JUCE")
endif()

if (JUCE_PATH AND EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(STATUS "Using local JUCE from: ${JUCE_PATH}")
    add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE 9.0.7 via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(GridPulse
    COMPANY_NAME                "Grid Pulse Audio"
    PLUGIN_MANUFACTURER_CODE    Gpls
    PLUGIN_CODE                 Grdp
    PRODUCT_NAME                "Grid Pulse"
    BUNDLE_ID                   "com.gridpulseaudio.gridpulse"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             "Instrument" "Synth"
    NEEDS_WEB_BROWSER           FALSE
    NEEDS_CURL                  FALSE
)

target_sources(GridPulse
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/Parameters.h
        Source/DSP/ClubSynth.h
        Source/DSP/ClubSynth.cpp
        Source/DSP/ClubFxRack.h
        Source/DSP/ClubFxRack.cpp
        Source/Presets/PresetManager.h
        Source/Presets/PresetManager.cpp
        Source/MIDI/MiniLabMapper.h
        Source/MIDI/MiniLabMapper.cpp
        Source/UI/GridPulseLookAndFeel.h
        Source/UI/GridPulseLookAndFeel.cpp
        Source/UI/HardwareWidgets.h
        Source/UI/HardwareWidgets.cpp
)

target_include_directories(GridPulse
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(GridPulse
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=1
)

if (MSVC)
    target_compile_options(GridPulse PRIVATE /utf-8 /W4 /wd4100 /wd4244 /wd4305 /wd4458)
else()
    target_compile_options(GridPulse PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(GridPulse
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if (GRIDPULSE_BUILD_VERIFIER)
    juce_add_console_app(GridPulseVerifier
        PRODUCT_NAME "GridPulseVerifier"
    )

    target_sources(GridPulseVerifier
        PRIVATE
            Tests/GridPulseVerifier.cpp
    )

    target_link_libraries(GridPulseVerifier
        PRIVATE
            GridPulse
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_basics
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    target_compile_definitions(GridPulseVerifier
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_MODAL_LOOPS_PERMITTED=1
    )
endif()
