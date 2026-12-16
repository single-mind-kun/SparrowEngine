cmake_minimum_required(VERSION 3.26)

project(SparrowEngineConsumer LANGUAGES CXX)

# The parent test passes -DCMAKE_PREFIX_PATH=<install-prefix> so this resolves
# to the installed SparrowEngine package, not the build tree.
find_package(SparrowEngine CONFIG REQUIRED)

add_executable(consumer main.cpp)
target_compile_features(consumer PRIVATE cxx_std_17)
target_link_libraries(consumer PRIVATE sparrow::renderer)

enable_testing()
add_test(NAME consumer COMMAND consumer)
