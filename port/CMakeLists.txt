# The native build (docs/PORT.md, "Building it"): src/ with port/platform/ in Windows' place, by clang.
cmake_minimum_required(VERSION 3.20)
project(TerranDomain C CXX)

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "src/ is built with clang, not ${CMAKE_CXX_COMPILER_ID} (docs/PORT.md, \"Decided\")")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(TD_SANITIZE "with clang's address and undefined behaviour sanitizers" OFF)

# the language's version and what src/ asks of the compiler are in flags.txt, each with its reason
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS flags.txt)
file(STRINGS flags.txt flags REGEX "^[^#]")
if(TD_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")

# everything that includes src/'s headers
add_library(dialect INTERFACE)
target_include_directories(dialect INTERFACE include)
target_compile_options(dialect INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${flags}> $<$<COMPILE_LANGUAGE:CXX>:-w>)
target_precompile_headers(dialect INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/include/msvc.h>")

find_package(Threads REQUIRED)
find_package(JPEG REQUIRED)

file(GLOB platform CONFIGURE_DEPENDS platform/*.cpp)
add_library(platform STATIC ${platform} "${root}/tools/dcl.c")
target_link_libraries(platform PUBLIC dialect Threads::Threads)

file(GLOB engine CONFIGURE_DEPENDS "${root}/src/lle/*.cpp")
add_library(engine STATIC ${engine})
target_link_libraries(engine PUBLIC platform JPEG::JPEG)

file(GLOB rmap CONFIGURE_DEPENDS "${root}/src/rmap/*.cpp")
add_library(rmap STATIC ${rmap})
target_link_libraries(rmap PUBLIC engine)

file(GLOB render CONFIGURE_DEPENDS render/*.cpp)
add_library(render STATIC ${render})
target_link_libraries(render PUBLIC engine)

# one program for each source in programs/
file(GLOB programs CONFIGURE_DEPENDS programs/*.cpp)
foreach(source IN LISTS programs)
    get_filename_component(name "${source}" NAME_WE)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE render rmap)
endforeach()
