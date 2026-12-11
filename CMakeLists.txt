cmake_minimum_required(VERSION 3.26)

project(SparrowEngine LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SparrowWarnings)
include(CTest)

option(SPARROW_BUILD_SAMPLES "Build SparrowEngine samples" ON)
option(SPARROW_BUILD_EDITOR "Build SparrowEngine editor" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

foreach(config_name IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config_name}" config_name_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/bin/${config_name}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
endforeach()

# Compatibility settings removed after every first-party target owns its usage requirements.
add_definitions(-DSE_DEFINE_RES_ROOT_DIR=\"${CMAKE_SOURCE_DIR}/Resource/\")

if(WIN32)
    add_definitions(-DSP_ENGINE_PLATFORM_WIN32)
elseif(APPLE)
    add_definitions(-DSP_ENGINE_PLATFORM_MACOS)
elseif(UNIX)
    add_definitions(-DSP_ENGINE_PLATFORM_LINUX)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

include_directories(Platform/Public)
include_directories(Core/Public)

add_subdirectory(Platform)
add_subdirectory(Core)

if(SPARROW_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()

if(SPARROW_BUILD_SAMPLES)
    add_subdirectory(Sample)
endif()

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
