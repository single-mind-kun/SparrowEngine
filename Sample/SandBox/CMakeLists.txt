add_executable(SandBox
    Main.cpp
)

target_compile_features(SandBox PRIVATE cxx_std_17)
target_link_libraries(SandBox
    PRIVATE
        sparrow::core
        sparrow::platform
        sparrow::foundation
)
sparrow_enable_warnings(SandBox)
