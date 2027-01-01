# MÄNNERSCHNUPFEN: the plugin (VST3, AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DMFS_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: the MSVC runtime built in (no MSVCP140.dll needed)
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the release's own number (VERSION), also the one the DAW shows
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PLUGIN_VERSION LIMIT_COUNT 1)
string(STRIP "${PLUGIN_VERSION}" PLUGIN_VERSION)
project(MAENNERSCHNUPFEN VERSION ${PLUGIN_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MFS_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(MFS_JUCE_DIR)
    add_subdirectory(${MFS_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(MFS_FORMATS VST3 Standalone)
if(MFS_LOCAL_TEST)
    set(MFS_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND MFS_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND MFS_FORMATS LV2)
endif()

juce_add_plugin(Maennerschnupfen
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "MAENNERSCHNUPFEN"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.maennerschnupfen"
    LV2URI "https://github.com/swtdr34mz-afk/MAENNERSCHNUPFEN"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Mfsn
    FORMATS ${MFS_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "MAENNERSCHNUPFEN uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(MfsData SOURCES fonts/Print.ttf fonts/Title.ttf res/panel.jpg res/case.jpg res/led.png res/parts/knob_turn.png res/wear.png res/swtdr34mz-tag.png)

set(MFS_SOURCES src/PluginProcessor.cpp src/PluginEditor.cpp src/Panel.cpp dsp/Engine.cpp)
target_sources(Maennerschnupfen PRIVATE ${MFS_SOURCES})
target_include_directories(Maennerschnupfen PRIVATE dsp src common)
target_compile_definitions(Maennerschnupfen PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Maennerschnupfen PRIVATE
    MfsData
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# the engine's tests (no JUCE): ctest, or build/mfs_engine_tests
enable_testing()
add_executable(mfs_engine_tests tests/engine_tests.cpp dsp/Engine.cpp)
target_include_directories(mfs_engine_tests PRIVATE dsp common)
add_test(NAME engine COMMAND mfs_engine_tests)
add_executable(mfs_known_tests tests/known_tests.cpp dsp/Engine.cpp)
target_include_directories(mfs_known_tests PRIVATE dsp common)
add_test(NAME known COMMAND mfs_known_tests)

# the editor's picture without a window (tools/snapshot.cpp): -DMFS_SNAPSHOT=ON
option(MFS_PTEST "build the plugin's own tests" OFF)
if(MFS_PTEST)
    juce_add_console_app(MfsProgramTests PRODUCT_NAME "MfsProgramTests")
    target_sources(MfsProgramTests PRIVATE tests/program_tests.cpp ${MFS_SOURCES})
    target_include_directories(MfsProgramTests PRIVATE dsp src common)
    target_compile_definitions(MfsProgramTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Build_Standalone=0)
    target_link_libraries(MfsProgramTests PRIVATE MfsData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
option(MFS_SNAPSHOT "build MfsShot" OFF)
if(MFS_SNAPSHOT)
    juce_add_console_app(MfsShot PRODUCT_NAME "MfsShot")
    target_sources(MfsShot PRIVATE tools/snapshot.cpp ${MFS_SOURCES})
    target_include_directories(MfsShot PRIVATE dsp src common)
    target_compile_definitions(MfsShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0)
    target_link_libraries(MfsShot PRIVATE MfsData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

# the plugin standard, measured (common/tools): -DSWTD_STANDARD=ON
include(${CMAKE_CURRENT_SOURCE_DIR}/common/tools/standard.cmake)
