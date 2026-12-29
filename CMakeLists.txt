cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
project(Sawhenge VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Use a local JUCE checkout with -DSAWHENGE_JUCE_PATH=/path/to/JUCE, otherwise JUCE 8.0.9 is fetched.
set(SAWHENGE_JUCE_PATH "" CACHE PATH "Path to a JUCE checkout")
option(SAWHENGE_INSTALL "Copy the plugins into the user plugin folders after building" ON)
option(SAWHENGE_BUILD_TOOLS "Build the offline render and screenshot harness" OFF)

if(SAWHENGE_JUCE_PATH)
    add_subdirectory(${SAWHENGE_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(SAWHENGE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SAWHENGE_FORMATS AU)
endif()

juce_add_plugin(Sawhenge
    COMPANY_NAME "Fintonlabs"
    BUNDLE_ID com.fintonlabs.sawhenge
    PLUGIN_MANUFACTURER_CODE Fntn
    PLUGIN_CODE Swhg
    FORMATS ${SAWHENGE_FORMATS}
    PRODUCT_NAME "Sawhenge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${SAWHENGE_INSTALL}
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

# CLAP, through clap-juce-extensions: a local checkout with -DSAWHENGE_CLAP_PATH, otherwise the pinned commit is fetched.
# CLAP_ID never changes: hosts find the plug-in by it.
set(SAWHENGE_CLAP_PATH "" CACHE PATH "Path to a clap-juce-extensions checkout (optional)")
if(SAWHENGE_CLAP_PATH)
    add_subdirectory("${SAWHENGE_CLAP_PATH}" clap-juce-extensions EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(clap-juce-extensions GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git GIT_TAG 7adee3a1bd4684d4caa5601100e364abccff4b4d)
    FetchContent_MakeAvailable(clap-juce-extensions)
endif()
clap_juce_extensions_plugin(TARGET Sawhenge CLAP_ID "com.fintonlabs.sawhenge" CLAP_FEATURES instrument synthesizer)

juce_add_binary_data(SawhengeAssets SOURCES
    assets/Archivo-Text.ttf assets/Archivo-Strong.ttf assets/Archivo-Hero.ttf)
set_target_properties(SawhengeAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(SAWHENGE_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(SAWHENGE_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_MODAL_LOOPS_PERMITTED=0 JUCE_REPORT_APP_USAGE=0)

target_sources(Sawhenge PRIVATE ${SAWHENGE_SOURCES})
target_include_directories(Sawhenge PRIVATE core Source)
target_compile_definitions(Sawhenge PUBLIC ${SAWHENGE_DEFS})
target_link_libraries(Sawhenge PRIVATE SawhengeAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)

if(SAWHENGE_BUILD_TOOLS)
    juce_add_console_app(SawhengeShot PRODUCT_NAME "SawhengeShot")
    target_sources(SawhengeShot PRIVATE tools/shot.cpp ${SAWHENGE_SOURCES})
    target_include_directories(SawhengeShot PRIVATE core Source)
    target_compile_definitions(SawhengeShot PRIVATE ${SAWHENGE_DEFS} SAWHENGE_NO_PLUGIN_ENTRY=1)
    target_link_libraries(SawhengeShot PRIVATE SawhengeAssets juce::juce_audio_utils juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
