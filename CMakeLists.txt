cmake_minimum_required(VERSION 3.22)
project(Kit82 VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
  set(KIT82_FORMATS AU VST3 Standalone)
else()
  set(KIT82_FORMATS VST3 Standalone)
endif()
# Copying into C:/Program Files/Common Files/VST3 needs admin on Windows, so only auto-copy on macOS
if(APPLE)
  set(KIT82_COPY TRUE)
else()
  set(KIT82_COPY FALSE)
endif()
if(MSVC)
  add_compile_options(/utf-8 /MP)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # static CRT: no VC++ redist needed
endif()

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.9
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Kit82
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/installer/brand/icon.png"
  COMPANY_NAME "Paris Valas Audio"
  BUNDLE_ID com.parisvalas.kit82
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD ${KIT82_COPY}
  PLUGIN_MANUFACTURER_CODE Prsd
  PLUGIN_CODE K82d
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum
  FORMATS ${KIT82_FORMATS}
  PRODUCT_NAME "Kit82")

target_sources(Kit82 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Kit82 PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Kit82
  PRIVATE juce::juce_audio_utils juce::juce_audio_formats
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional: offline renderer that exports every built-in sound as WAV (e.g. for an Ableton Drum Rack)
option(KIT82_BUILD_RENDER "Build the Kit82Render WAV export tool" ON)
if(KIT82_BUILD_RENDER)
  juce_add_console_app(Kit82Render PRODUCT_NAME "Kit82Render")
  target_sources(Kit82Render PRIVATE Tools/RenderAll.cpp)
  target_compile_definitions(Kit82Render PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(Kit82Render PRIVATE juce::juce_audio_formats PUBLIC juce::juce_recommended_config_flags)
endif()
