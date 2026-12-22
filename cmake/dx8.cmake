if(NOT WIN32)
    # The D3D8 type headers for non-Windows bgfx builds. There is no D3D8 runtime to link.
    add_library(d3d8lib INTERFACE)
    target_include_directories(d3d8lib INTERFACE ${CMAKE_SOURCE_DIR}/Core/Libraries/Source/WWVegas/WW3D2/dx8sdk)
    target_compile_definitions(d3d8lib INTERFACE -DBUILD_WITH_D3D8)
    return()
endif()

FetchContent_Declare(
    dx8
    GIT_REPOSITORY https://github.com/TheSuperHackers/min-dx8-sdk.git
    GIT_TAG        7bddff8c01f5fb931c3cb73d4aa8e66d303d97bc
)

FetchContent_MakeAvailable(dx8)
