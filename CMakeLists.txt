cmake_minimum_required(VERSION 3.31)
project(test_kvit)

set(CMAKE_CXX_STANDARD 17)

add_compile_options(-O3 -flto -funroll-loops -fprefetch-loop-arrays)

add_library(stb_lib STATIC libs/libs_wrap.cpp)
target_include_directories(stb_lib PUBLIC libs)

add_executable(test_kvit main.cpp)

target_link_libraries(test_kvit PRIVATE stb_lib)

configure_file(mask.png mask.png COPYONLY)
configure_file(color_mask.png color_mask.png COPYONLY)

if (APPLE AND CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    add_custom_command(TARGET test_kvit POST_BUILD
        COMMAND dsymutil $<TARGET_FILE:test_kvit>
    )
endif()
