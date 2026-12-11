add_library(sparrow_core
    Private/SpApplication.cpp
)
add_library(sparrow::core ALIAS sparrow_core)

target_compile_features(sparrow_core PUBLIC cxx_std_17)
target_include_directories(sparrow_core
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

target_link_libraries(sparrow_core
    PUBLIC
        sparrow::foundation
)

sparrow_enable_warnings(sparrow_core)
