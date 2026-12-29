cmake_minimum_required(VERSION 3.22)
project(TapeStop VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(BUILD_PLUGIN "Build the VST3 plugin (downloads JUCE)" ON)
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS core/*.cpp)
add_library(core INTERFACE)
target_include_directories(core INTERFACE ${CMAKE_SOURCE_DIR})
target_sources(core INTERFACE ${CORE_SOURCES})
enable_testing()
file(GLOB TESTS CONFIGURE_DEPENDS tests/test_*.cpp)
foreach(src ${TESTS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src})
  target_link_libraries(${name} PRIVATE core)
  if(MSVC)
    target_compile_options(${name} PRIVATE /UNDEBUG)
    target_compile_definitions(${name} PRIVATE _USE_MATH_DEFINES)
  else()
    target_compile_options(${name} PRIVATE -UNDEBUG -Wall -Wextra)
  endif()
  add_test(NAME ${name} COMMAND ${name})
endforeach()

if(BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
  juce_add_plugin(TapeStopPlugin
    PRODUCT_NAME "Tape Stop"
    COMPANY_NAME "cxlshbeats"
    PLUGIN_MANUFACTURER_CODE Cxls
    PLUGIN_CODE Tstp
    FORMATS VST3
    VST3_CATEGORIES Fx)
  target_sources(TapeStopPlugin PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
  target_compile_definitions(TapeStopPlugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(TapeStopPlugin
    PRIVATE core juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
endif()
