cmake_minimum_required(VERSION 3.26)

project(SparrowEngine LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SparrowWarnings)
include(SparrowShaders)
include(CTest)
sparrow_find_glslc()

option(SPARROW_BUILD_SAMPLES "Build SparrowEngine samples" ON)
option(SPARROW_BUILD_EDITOR "Build SparrowEngine editor" OFF)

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

add_subdirectory(Foundation)
add_subdirectory(Core/RHI)
add_subdirectory(Core/Renderer)
add_subdirectory(Platform)
add_subdirectory(Core)
add_subdirectory(Core/Backends/Vulkan)
add_subdirectory(Resource/Shaders)

if(SPARROW_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()

if(SPARROW_BUILD_SAMPLES)
    add_subdirectory(Sample)
endif()

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
