# The native build (docs/PORT.md, "Building it"): src/ with port/platform/ in Windows' place, by clang.
cmake_minimum_required(VERSION 3.20)
project(TerranDomain C CXX)

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "src/ is built with clang, not ${CMAKE_CXX_COMPILER_ID} (docs/PORT.md, \"Decided\")")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
set(TD_SANITIZE "" CACHE STRING "clang's sanitizers to build with: address,undefined or thread")

# the language's version and what src/ asks of the compiler are in flags.txt, each with its reason
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS flags.txt)
file(STRINGS flags.txt flags REGEX "^[^#]")
# A bool of any byte but 0 is true, as for VC6: scenarios have some that were never set when they were saved.
# Not in flags.txt, as only a recent clang knows it
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-fno-strict-bool=nonzero TD_HAS_NONZERO_BOOL)
if(TD_HAS_NONZERO_BOOL)
    list(APPEND flags -fno-strict-bool=nonzero)
    # but the state's hash has a bool's byte as it is
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/StateHash.cpp" PROPERTIES COMPILE_OPTIONS -fstrict-bool)
else()
    message(WARNING "this clang has no -fno-strict-bool=nonzero: flags that a scenario has unset may be read wrong")
endif()
if(TD_SANITIZE)
    add_compile_options(-fsanitize=${TD_SANITIZE} -fno-sanitize=bool -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${TD_SANITIZE})
endif()

if(WIN32)
    # The libraries are DLLs, which tools/port.py and tools/package.py put beside the program: within it they would call
    # platform/'s functions, which have the names of Windows' own
    enable_language(RC)
    set(CMAKE_RC_FLAGS "--preprocessor=${CMAKE_C_COMPILER} --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED")
    # with gcc's C++ library (flake.nix); clang's own is a DLL, too
    find_library(MCFGTHREAD mcfgthread)
    if(MCFGTHREAD)          # but for the compiler's
        add_link_options(-static)
        string(APPEND CMAKE_CXX_STANDARD_LIBRARIES " -lmcfgthread")
    endif()
    string(APPEND CMAKE_CXX_STANDARD_LIBRARIES " -lntdll")
endif()

if(EMSCRIPTEN)
    # WebAssembly's own exceptions, and the threads as workers. The first thread is a worker, too, so that it may wait
    add_compile_options(-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm)
    add_link_options(-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm -sPROXY_TO_PTHREAD -sEXIT_RUNTIME
                     -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=4GB -sINITIAL_MEMORY=512MB -sSTACK_SIZE=8MB
                     -sDEFAULT_PTHREAD_STACK_SIZE=8MB -Wno-pthreads-mem-growth
                     "SHELL:--js-library ${CMAKE_CURRENT_BINARY_DIR}/../web-js/library.js")
endif()

set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")

# everything that includes src/'s headers
add_library(dialect INTERFACE)
target_include_directories(dialect INTERFACE include)
target_compile_options(dialect INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${flags}> $<$<COMPILE_LANGUAGE:CXX>:-w>)
target_precompile_headers(dialect INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/include/msvc.h>")

find_package(Threads REQUIRED)
find_package(JPEG REQUIRED)
find_package(Freetype REQUIRED)

file(GLOB platform CONFIGURE_DEPENDS platform/*.cpp)
add_library(platform STATIC ${platform} "${root}/tools/dcl.c")
target_link_libraries(platform PUBLIC dialect Threads::Threads PRIVATE Freetype::Freetype)

file(GLOB engine CONFIGURE_DEPENDS "${root}/src/lle/*.cpp")
list(APPEND engine "${root}/src/aoc/GETerrainMeshSpace.cpp" Planets.cpp)
add_library(engine STATIC ${engine})
target_link_libraries(engine PUBLIC platform JPEG::JPEG)

file(GLOB rmap CONFIGURE_DEPENDS "${root}/src/rmap/*.cpp")
add_library(rmap STATIC ${rmap} RandomMaps.cpp)
target_link_libraries(rmap PUBLIC engine)

file(GLOB render CONFIGURE_DEPENDS render/*.cpp)
add_library(render STATIC ${render})
target_link_libraries(render PUBLIC engine)

# GOG's installer, unpacked: nothing of the engine or of include/
file(GLOB installer CONFIGURE_DEPENDS installer/*.cpp installer/lzma/*.c)
add_library(installer STATIC ${installer})
target_compile_features(installer PUBLIC cxx_std_17)

# the device that draws and the sound, where there is SDL3
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL3 IMPORTED_TARGET sdl3)
if(SDL3_FOUND)
    file(GLOB picture CONFIGURE_DEPENDS picture/*.cpp)
    add_library(picture STATIC ${picture})
    target_link_libraries(picture PUBLIC render installer PkgConfig::SDL3)
    target_compile_definitions(picture PUBLIC TD_HAS_PICTURE)

    pkg_check_modules(MPG123 REQUIRED IMPORTED_TARGET libmpg123)
    file(GLOB sound CONFIGURE_DEPENDS sound/*.cpp)
    add_library(sound STATIC ${sound})
    target_link_libraries(sound PUBLIC engine PkgConfig::SDL3 PkgConfig::MPG123)
    target_compile_definitions(sound PUBLIC TD_HAS_SOUND)
    file(GLOB music CONFIGURE_DEPENDS music/*.cpp)
    add_library(music STATIC ${music})
    target_link_libraries(music PUBLIC sound)

    pkg_check_modules(FFMPEG IMPORTED_TARGET libavformat libavcodec libswresample libswscale libavutil)
    if(FFMPEG_FOUND)
        file(GLOB film CONFIGURE_DEPENDS film/*.cpp)
        add_library(film STATIC ${film})
        target_link_libraries(film PUBLIC render sound PkgConfig::FFMPEG)
        target_compile_definitions(film PUBLIC TD_HAS_FILM)
    endif()
endif()

# with The Art of Conquest's own classes
file(GLOB game CONFIGURE_DEPENDS "${root}/src/ee/*.cpp" "${root}/src/aoc/*.cpp")
list(REMOVE_ITEM game "${root}/src/aoc/GETerrainMeshSpace.cpp")
# orders at random are the harness's
add_library(game STATIC ${game} CalamityChecks.cpp Comforts.cpp ComputerChecks.cpp FairComputer.cpp GameChecks.cpp Inlines.cpp OrderChecks.cpp PowerChecks.cpp Replay.cpp Smooth.cpp StateHash.cpp "${root}/hook/ee/orders.cpp")
target_link_libraries(game PUBLIC engine network)

# the sockets see the system's headers, not include/'s
add_library(sockets STATIC network/Sockets.cpp)
if(WIN32)
    target_link_libraries(sockets PUBLIC ws2_32)
endif()
add_library(network STATIC network/Network.cpp)
target_link_libraries(network PUBLIC engine sockets)

file(GLOB silent CONFIGURE_DEPENDS silent/*.cpp)
add_library(silent OBJECT ${silent})
target_link_libraries(silent PUBLIC game)

# one program for each source in programs/
file(GLOB programs CONFIGURE_DEPENDS programs/*.cpp)
if(WIN32)           # only for a test on Linux
    list(FILTER programs EXCLUDE REGEX "/unpack\\.cpp$")
endif()
foreach(source IN LISTS programs)
    get_filename_component(name "${source}" NAME_WE)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE render rmap)
    if(EMSCRIPTEN AND NOT name STREQUAL terrandomain)
        # by Node, on the computer's own files
        target_link_options(${name} PRIVATE -sENVIRONMENT=node,worker -sNODERAWFS)
    elseif(WIN32)
        target_sources(${name} PRIVATE programs/windows.rc)
    endif()
endforeach()
target_link_libraries(play PRIVATE silent network)
target_link_libraries(packets PRIVATE silent)
if(TARGET unpack)
    target_link_libraries(unpack PRIVATE installer)
endif()
target_link_libraries(terrandomain PRIVATE silent network)
set(TD_RELEASE "development" CACHE STRING "what --version says: a release's tag")
target_compile_definitions(terrandomain PRIVATE "TD_RELEASE=\"${TD_RELEASE}\"")
set_target_properties(terrandomain PROPERTIES WIN32_EXECUTABLE ON)      # no console on Windows
if(SDL3_FOUND)
    if(NOT EMSCRIPTEN)          # Node has nothing to draw with
        target_link_libraries(play PRIVATE picture)
    endif()
    target_link_libraries(terrandomain PRIVATE picture music)
    target_link_libraries(sounds PRIVATE sound)
    target_link_libraries(tunes PRIVATE music silent)
    if(FFMPEG_FOUND)
        target_link_libraries(terrandomain PRIVATE film)
    endif()
endif()

if(EMSCRIPTEN)
    # the game on a page (web/), with the files in the browser's own storage and free fonts beside it
    set_target_properties(terrandomain PROPERTIES RUNTIME_OUTPUT_DIRECTORY site
                          LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/../web-js/page.js;${CMAKE_CURRENT_BINARY_DIR}/../web-js/headers.js;${CMAKE_CURRENT_SOURCE_DIR}/web/index.html")
    target_link_options(terrandomain PRIVATE -g0 -sENVIRONMENT=web,worker -sWASMFS -sFORCE_FILESYSTEM -sMODULARIZE
                        -sEXPORT_NAME=startTerranDomain -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sPTHREAD_POOL_SIZE=12
                        "--preload-file" "$ENV{TD_WEB_FONTS}@/usr/share/fonts")
    add_custom_command(TARGET terrandomain POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy
                       "${CMAKE_CURRENT_BINARY_DIR}/../web-js/page.js" "${CMAKE_CURRENT_BINARY_DIR}/../web-js/headers.js"
                       "${CMAKE_CURRENT_SOURCE_DIR}/web/index.html" "${CMAKE_CURRENT_BINARY_DIR}/site"
                       COMMAND ${CMAKE_COMMAND} -E copy "$ENV{TD_WEB_LICENSES}" "${CMAKE_CURRENT_BINARY_DIR}/site/licenses.txt"
                       COMMAND ${CMAKE_COMMAND} -E copy "${root}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/site/LICENSE.txt")
endif()

# they put functions of their own in the place of ours in memory, by POSIX' calls
if(WIN32 OR EMSCRIPTEN OR APPLE)
    return()
endif()

# the tests of a module's functions, against what the original does under Wine (tools/nativetest.py). What isn't there:
# what only the program under Wine needs, our side's containers and what the original supplies
file(GLOB tests CONFIGURE_DEPENDS "${root}/tests/lle/*.cpp")
list(FILTER tests EXCLUDE REGEX "/(Containers|Module|Private)\\.cpp$")
add_executable(difftest-lle "${root}/tests/difftest/Native.cc" "${root}/tests/difftest/Shared.cpp" "${root}/tests/lle/Native.cc" ${tests})
# all of the engine, as the tests only have its functions' names. What it uses of Windows and the platform layer
# hasn't yet is left open: a test that calls such a function crashes
target_link_libraries(difftest-lle PRIVATE -Wl,--whole-archive engine -Wl,--no-whole-archive engine)
# where a test needs a function to be one of its own: it replaces it, or calls a static one. The precompiled header is
# only for the options that it was made with
set_source_files_properties("${root}/src/lle/ErrorSystem.cpp" "${root}/src/lle/UITLScrolling.cpp" PROPERTIES
                            SKIP_PRECOMPILE_HEADERS ON
                            COMPILE_OPTIONS "-fno-inline;-include;${CMAKE_CURRENT_SOURCE_DIR}/include/msvc.h")
# a destructor that only calls its base's has a name of its own there, too
set_source_files_properties("${root}/tests/lle/Native.cc" PROPERTIES COMPILE_OPTIONS "-Xclang;-mno-constructor-aliases")
target_link_options(difftest-lle PRIVATE -no-pie -Wl,--unresolved-symbols=ignore-all)
