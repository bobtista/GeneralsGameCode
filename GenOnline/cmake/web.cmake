# Generals Online settings of the Emscripten web build, included from genonline.cmake.

# The GameSpy platform header detects Linux and Apple only, so the web build names its POSIX branch.
# A browser has no hostname lookup, so the asynchronous lookup thread is left out.
target_compile_definitions(gsinterface INTERFACE _UNIX GSI_NO_ASYNC_DNS)

# The GameSpy common sources pick their POSIX implementation by __linux__, which Emscripten does not define.
target_compile_definitions(gscommon PRIVATE __linux__=1)

# WebAssembly raises no floating point exceptions, so the Emscripten fenv.h leaves the exception flags out.
target_compile_definitions(gamemath PRIVATE FE_INVALID=0 FE_DIVBYZERO=0 FE_OVERFLOW=0 FE_UNDERFLOW=0 FE_INEXACT=0)

# The web build compiles the peer code against the GameNetworkingSockets headers of the vcpkg port, without its library.
include(FetchContent)
FetchContent_Declare(genonline_gns_headers
    URL https://github.com/community-outpost/genonline-networkingsockets/archive/v1.6.1-1.tar.gz
    URL_HASH SHA512=4bdb38aa55e37106245ee9892cde44edcbe03b45abfce3b269bce2b4ef6c68286e147d630c188adb94ac5b735fba537edc51d956696684179b606e0260b2f7bd
    SOURCE_SUBDIR include
)
FetchContent_MakeAvailable(genonline_gns_headers)
add_library(genonline_gns_headers INTERFACE)
target_include_directories(genonline_gns_headers SYSTEM INTERFACE "${genonline_gns_headers_SOURCE_DIR}/include")

# The web preset compiles every target with pthreads and WebAssembly exceptions, as the native builds catch exceptions.
add_link_options(-pthread -fwasm-exceptions -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=8MB)

# A Node build runs headless replays from the game files on disk and exits with the result of the run.
option(GENONLINE_WEB_NODE "Build the web client for Node, for headless replays" OFF)
if(GENONLINE_WEB_NODE)
    add_link_options(-sENVIRONMENT=node -sNODERAWFS=1 -sEXIT_RUNTIME=1
        "SHELL:--pre-js \"${CMAKE_SOURCE_DIR}/GenOnline/web/node-pre.js\"")
else()
    # The game loop and the load screens block, so the game runs in a worker and draws to the canvas from there.
    add_compile_definitions(GENONLINE_WEB_BROWSER)
    foreach(_genonline_web_file index.html import-worker.js audio-worklet.js serve.py)
        configure_file("${CMAKE_SOURCE_DIR}/GenOnline/web/${_genonline_web_file}" "${CMAKE_BINARY_DIR}/GeneralsMD/${_genonline_web_file}" COPYONLY)
    endforeach()
    # SDL3 cleans up dropped files through the JavaScript file system interface, which a WasmFS build leaves out unless forced.
    # The page side of the game audio runs on the main thread, so it ships in the main script.
    add_link_options("SHELL:--pre-js \"${CMAKE_SOURCE_DIR}/GenOnline/web/audio-output.js\"")
    add_link_options(-sWASMFS -sFORCE_FILESYSTEM=1 -sPROXY_TO_PTHREAD -sOFFSCREENCANVAS_SUPPORT=1 "-sOFFSCREENCANVASES_TO_PTHREAD=#canvas"
        -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sEXIT_RUNTIME=1 -Wl,--wrap=_exit)
endif()
