add_library(sparrow_foundation STATIC
    Private/Foundation.cpp
    Private/Log.cpp
    Private/Assert.cpp
)
add_library(sparrow::foundation ALIAS sparrow_foundation)

sparrow_enable_warnings(sparrow_foundation)

target_sources(sparrow_foundation
    PUBLIC
        # Listed for IDE visibility; wrapped in BUILD_INTERFACE so the export
        # never references absolute source-tree paths (headers are installed via
        # install(DIRECTORY Public/ ...) instead).
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public/Sparrow/Foundation/Error.h>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public/Sparrow/Foundation/Result.h>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public/Sparrow/Foundation/Log.h>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public/Sparrow/Foundation/SourceLocation.h>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public/Sparrow/Foundation/Assert.h>"
)

target_compile_features(sparrow_foundation PUBLIC cxx_std_17)

# The vendored bundled fmt ships no compiled translation unit, so it must be
# consumed header-only. PUBLIC so every consumer of the Log.h header gets it.
target_compile_definitions(sparrow_foundation PUBLIC FMT_HEADER_ONLY)

target_include_directories(sparrow_foundation
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
        # Vendored fmt. PUBLIC so the Foundation Log.h header's <bundled/format.h>
        # include resolves for every consumer. The parent "spdlog/fmt" directory
        # is used (rather than the flat "bundled" directory) so that fmt's
        # deprecated locale.h shim is not exposed as a top-level <locale.h>,
        # which would collide with the C standard library header.
        "$<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/Platform/External/spdlog/fmt>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/Sparrow/ThirdParty/fmt>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
        "${CMAKE_SOURCE_DIR}/Platform/External"
)

set_target_properties(sparrow_foundation PROPERTIES EXPORT_NAME foundation)
install(TARGETS sparrow_foundation
    EXPORT SparrowEngineTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY "${CMAKE_SOURCE_DIR}/Platform/External/spdlog/fmt/bundled/"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Sparrow/ThirdParty/fmt/bundled)
