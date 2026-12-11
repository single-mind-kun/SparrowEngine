add_library(sparrow_foundation STATIC
    Private/Foundation.cpp
    Private/Log.cpp
    Private/Assert.cpp
)
add_library(sparrow::foundation ALIAS sparrow_foundation)

target_sources(sparrow_foundation
    PUBLIC
        Public/Sparrow/Foundation/Error.h
        Public/Sparrow/Foundation/Result.h
        Public/Sparrow/Foundation/Log.h
        Public/Sparrow/Foundation/SourceLocation.h
        Public/Sparrow/Foundation/Assert.h
)

target_compile_features(sparrow_foundation PUBLIC cxx_std_17)

target_include_directories(sparrow_foundation
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
        "${CMAKE_SOURCE_DIR}/Platform/External"
)
