cmake_minimum_required(VERSION 3.22)
project(TG12412 VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
  add_subdirectory(JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(TG12412
  PRODUCT_NAME "TG12412 Tone Control EQ"
  COMPANY_NAME "TG12412"
  PLUGIN_MANUFACTURER_CODE Tg12
  PLUGIN_CODE Tceq
  FORMATS ${FORMATS}
  VST3_CATEGORIES Fx EQ
  IS_SYNTH FALSE)

target_sources(TG12412 PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(TG12412 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TG12412 PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(TG_TESTS "Compilar pruebas" OFF)
if(TG_TESTS)
  add_executable(plugin_test tests/plugin_test.cpp)
  target_link_libraries(plugin_test PRIVATE TG12412)
  target_include_directories(plugin_test PRIVATE $<TARGET_PROPERTY:TG12412,INCLUDE_DIRECTORIES>)
  target_compile_definitions(plugin_test PRIVATE $<TARGET_PROPERTY:TG12412,COMPILE_DEFINITIONS>)
endif()
