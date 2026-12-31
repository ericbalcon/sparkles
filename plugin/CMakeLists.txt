cmake_minimum_required(VERSION 3.22)

# 10.13 (et pas 11) : une cible 11.0 empêche l'AU de s'ouvrir dans Logic sur Catalina (Mac Intel)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary" FORCE)
endif()
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(diamondRain VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(DIAMONDRAIN_HOST_TEST "Build the test host" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.15
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(diamondRain
  COMPANY_NAME "Eric Tripper"
  COMPANY_WEBSITE "https://erictrippermusic.com"
  BUNDLE_ID com.erictripper.diamondrain
  PLUGIN_MANUFACTURER_CODE Etrp
  PLUGIN_CODE Dmdr
  FORMATS AU VST3
  PRODUCT_NAME "diamondRain"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Reverb
  NEEDS_WEB_BROWSER TRUE
  NEEDS_WEBVIEW2 TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB DR_EXAMPLES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../src/examples/*.mp3)
juce_add_binary_data(diamondRainUI SOURCES Resources/ui.html ${DR_EXAMPLES} ../src/examples/list.json)

target_sources(diamondRain PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(diamondRain PRIVATE ../engine)

target_compile_definitions(diamondRain PUBLIC
  JUCE_WEB_BROWSER=1
  JUCE_USE_CURL=0
  JUCE_USE_MP3AUDIOFORMAT=1
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)

if(MSVC)
  target_compile_options(diamondRain PRIVATE /utf-8)
endif()

target_link_libraries(diamondRain
  PRIVATE diamondRainUI juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(DIAMONDRAIN_HOST_TEST)
  juce_add_console_app(HostTest PRODUCT_NAME "HostTest")
  target_sources(HostTest PRIVATE ../tests/HostTest.cpp)
  target_include_directories(HostTest PRIVATE ../engine)
  target_compile_definitions(HostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  if(MSVC)
    target_compile_options(HostTest PRIVATE /utf-8)
  endif()
  target_link_libraries(HostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
  add_executable(ExampleTest ../tests/ExampleTest.cpp)
  target_include_directories(ExampleTest PRIVATE $<TARGET_PROPERTY:diamondRain,INCLUDE_DIRECTORIES> Source)
  target_compile_definitions(ExampleTest PRIVATE $<TARGET_PROPERTY:diamondRain,COMPILE_DEFINITIONS>)
  if(MSVC)
    target_compile_options(ExampleTest PRIVATE /utf-8)
  endif()
  target_link_libraries(ExampleTest PRIVATE diamondRain diamondRainUI)
endif()
