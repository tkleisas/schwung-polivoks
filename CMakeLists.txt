cmake_minimum_required(VERSION 3.15)
project(schwung-polivoks VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
# No -ffast-math: clamps on the realtime path must stay meaningful.
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

set(POLIVOKS_STATIC_RUNTIME -static-libstdc++ -static-libgcc)

add_library(polivoks SHARED
    src/dsp/PolivoksEngine.cpp
    src/dsp/polivoks_plugin.cpp)
target_include_directories(polivoks PRIVATE src src/dsp)
target_link_libraries(polivoks PRIVATE m)
target_link_options(polivoks PRIVATE ${POLIVOKS_STATIC_RUNTIME})
# glibc keeps any DSO exporting an STB_GNU_UNIQUE symbol resident. The flag
# keeps reloads honest; --exclude-libs keeps the static C++ runtime local.
target_compile_options(polivoks PRIVATE -fno-gnu-unique -Wall -Wextra)
target_link_options(polivoks PRIVATE -Wl,--exclude-libs,ALL)
set_target_properties(polivoks PROPERTIES
    OUTPUT_NAME "dsp" PREFIX "" SUFFIX ".so")

# dlopen smoke test, run natively in the build container and optionally on Move.
add_executable(polivoks_loadtest tests/test_plugin.cpp)
target_include_directories(polivoks_loadtest PRIVATE src src/dsp)
target_link_libraries(polivoks_loadtest PRIVATE dl)
target_link_options(polivoks_loadtest PRIVATE ${POLIVOKS_STATIC_RUNTIME})
