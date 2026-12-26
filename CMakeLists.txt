cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

project(BellRoomPlugin VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)

if(WIN32)
    # Fetch WebView2 NuGet package
    FetchContent_Declare(
        webview2_nuget
        URL https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.4370.26/microsoft.web.webview2.1.0.4370.26.nupkg
    )
    FetchContent_MakeAvailable(webview2_nuget)

    set(WebView2_include_dir "${webview2_nuget_SOURCE_DIR}/build/native/include")
    set(WebView2_library "${webview2_nuget_SOURCE_DIR}/build/native/x64/WebView2LoaderStatic.lib")
    if(EXISTS "${WebView2_include_dir}/WebView2.h" AND EXISTS "${WebView2_library}")
        add_library(juce_webview2 INTERFACE)
        add_library(juce::juce_webview2 ALIAS juce_webview2)
        target_include_directories(juce_webview2 INTERFACE "${WebView2_include_dir}")
        target_link_libraries(juce_webview2 INTERFACE "${WebView2_library}")
    endif()
endif()

# Fetch JUCE 8
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# Fetch clap-juce-extensions
FetchContent_Declare(
    clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG main
    GIT_SHALLOW TRUE
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(clap_juce_extensions)

# Embedded Audio Data (18 WAV files)
file(GLOB BELL_AUDIO_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/*.wav")
juce_add_binary_data(BellRoomAudioData
    HEADER_NAME "BellRoomAudioData.h"
    NAMESPACE BellRoomAudioData
    SOURCES ${BELL_AUDIO_FILES}
)
set_target_properties(BellRoomAudioData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# Embedded UI Data (HTML/CSS/JS/Three.js/GLB/HDR/Textures)
file(GLOB_RECURSE BELL_UI_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.html"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.css"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.glb"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.hdr"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/*.jpg"
)
juce_add_binary_data(BellRoomUIData
    HEADER_NAME "BellRoomUIData.h"
    NAMESPACE BellRoomUIData
    SOURCES ${BELL_UI_FILES}
)
set_target_properties(BellRoomUIData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

if(APPLE)
    set(BELL_PLUGIN_FORMATS VST3 AU Standalone)
    set(BELL_NEEDS_WEBVIEW2 FALSE)
else()
    set(BELL_PLUGIN_FORMATS VST3 Standalone)
    set(BELL_NEEDS_WEBVIEW2 TRUE)
endif()

# Main Plugin Target
juce_add_plugin(BellRoomPlugin
    COMPANY_NAME "mtyas"
    COMPANY_WEBSITE "https://mtyas.com"
    PRODUCT_NAME "The Bell Room"
    PLUGIN_MANUFACTURER_CODE Mtya
    PLUGIN_CODE Blrm
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEBVIEW2 ${BELL_NEEDS_WEBVIEW2}
    FORMATS ${BELL_PLUGIN_FORMATS}
)

target_sources(BellRoomPlugin PRIVATE
    Source/Parameters.h
    Source/Striker.h
    Source/StrokeLog.h
    Source/StrokeRecorder.h
    Source/PresetLibrary.h
    Source/ImpulseHandover.h
    Source/NewPresets.h
    Source/Presets.h
    Source/SampleBank.h
    Source/SampleBank.cpp
    Source/ShakingEngine.h
    Source/ShakingEngine.cpp
    Source/ModalBellVoice.h
    Source/ModalBellVoice.cpp
    Source/RoomReverb.h
    Source/RoomReverb.cpp
    Source/BellRoomSynth.h
    Source/ChangeRinger.cpp
    Source/SpaceReverb.cpp
    Source/UserAudio.cpp
    Source/BellRoomSynth.cpp
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_compile_definitions(BellRoomPlugin PUBLIC
    BELL_ROOM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

if(WIN32)
    target_compile_definitions(BellRoomPlugin PUBLIC
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    )
endif()

target_link_libraries(BellRoomPlugin
    PRIVATE
        BellRoomAudioData
        BellRoomUIData
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_osc
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# CLAP Instrument Extension
clap_juce_extensions_plugin(
    TARGET BellRoomPlugin
    CLAP_ID "com.mtyas.the-bell-room"
    CLAP_MANUAL_URL "https://github.com/mtyas/the-bell-room"
    CLAP_SUPPORT_URL "https://mtyas.com"
    CLAP_FEATURES instrument synthesizer
    CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES 64
)

# Automated Verification Test Executable
add_executable(BellRoomTests
    tests/BellRoomTests.cpp
    tests/FeatureTests.cpp
    Source/SampleBank.cpp
    Source/ShakingEngine.cpp
    Source/ModalBellVoice.cpp
    Source/RoomReverb.cpp
    Source/ChangeRinger.cpp
    Source/SpaceReverb.cpp
    Source/UserAudio.cpp
    Source/BellRoomSynth.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(BellRoomTests PRIVATE
    BELL_ROOM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_MODAL_LOOPS_PERMITTED=1
)

if(WIN32)
    target_compile_definitions(BellRoomTests PRIVATE
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    )
endif()

target_include_directories(BellRoomTests PRIVATE
    "${clap_juce_extensions_SOURCE_DIR}/clap-libs/clap/include"
)

target_link_libraries(BellRoomTests PRIVATE
    BellRoomAudioData
    BellRoomUIData
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_gui_extra
        juce::juce_osc
    $<$<BOOL:${WIN32}>:juce::juce_webview2>
    juce::juce_recommended_config_flags
)

# Windows gives a program 1 MB of stack, macOS and Linux 8 MB. The tests keep whole plugins there
if(MSVC)
    target_link_options(BellRoomTests PRIVATE /STACK:8388608)
endif()
