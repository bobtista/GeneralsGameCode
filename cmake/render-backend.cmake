# Selects the WW3D2 render backend at configure time.
#   dx8  - DirectX 8 backend. Default.
#   bgfx - bgfx backend. Requires a modern toolchain.
#   multi - Both backends in one 32 bit Windows Zero Hour exe, which picks one at startup.

set(GGC_RENDER_BACKEND "dx8" CACHE STRING "Render backend for WW3D2: dx8, bgfx or multi")
set_property(CACHE GGC_RENDER_BACKEND PROPERTY STRINGS dx8 bgfx multi)

if(NOT GGC_RENDER_BACKEND STREQUAL "dx8" AND NOT GGC_RENDER_BACKEND STREQUAL "bgfx" AND NOT GGC_RENDER_BACKEND STREQUAL "multi")
    message(FATAL_ERROR "Invalid GGC_RENDER_BACKEND: '${GGC_RENDER_BACKEND}'. Must be one of: dx8, bgfx, multi.")
endif()

message(STATUS "WW3D2 render backend: ${GGC_RENDER_BACKEND}")

# Code that needs the D3D8 runtime, D3DX or bgfx keys on these and not on the backend choice. A bgfx build has neither D3D8 nor D3DX.
if(GGC_RENDER_BACKEND STREQUAL "bgfx")
    set(GGC_HAS_D3D8 OFF)
    set(GGC_HAS_D3DX OFF)
    set(GGC_HAS_BGFX ON)
    add_compile_definitions(GGC_HAS_BGFX=1)
elseif(GGC_RENDER_BACKEND STREQUAL "multi")
    include(${CMAKE_SOURCE_DIR}/GenOnline/cmake/render-multi-backend.cmake)
else()
    set(GGC_HAS_D3D8 ON)
    set(GGC_HAS_D3DX ON)
    set(GGC_HAS_BGFX OFF)
    add_compile_definitions(GGC_HAS_D3D8=1 GGC_HAS_D3DX=1)
endif()

# The D3D8 type headers stay. Only the runtime libraries a build lacks leave the link.
if(WIN32 AND TARGET d3d8lib AND (NOT GGC_HAS_D3D8 OR NOT GGC_HAS_D3DX))
    get_target_property(_d3d8lib_libs d3d8lib INTERFACE_LINK_LIBRARIES)
    if(NOT GGC_HAS_D3D8)
        list(REMOVE_ITEM _d3d8lib_libs d3d8)
    endif()
    if(NOT GGC_HAS_D3DX)
        list(REMOVE_ITEM _d3d8lib_libs d3dx8 d3dx8d)
    endif()
    set_property(TARGET d3d8lib PROPERTY INTERFACE_LINK_LIBRARIES ${_d3d8lib_libs})

    # The SDK folder holds x86 libraries only, so the x64 link takes dinput8 and dxguid from the Windows SDK.
    if(NOT GGC_HAS_D3D8 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        set_property(TARGET d3d8lib PROPERTY INTERFACE_LINK_DIRECTORIES "")
        get_target_property(_d3d8lib_options d3d8lib INTERFACE_LINK_OPTIONS)
        list(REMOVE_ITEM _d3d8lib_options /SAFESEH:NO)
        set_property(TARGET d3d8lib PROPERTY INTERFACE_LINK_OPTIONS ${_d3d8lib_options})
    endif()
endif()

if(GGC_HAS_BGFX)
    if(IS_VS6_BUILD)
        message(FATAL_ERROR "GGC_RENDER_BACKEND=bgfx requires a modern C++ toolchain. VC6 builds must use GGC_RENDER_BACKEND=dx8.")
    endif()

    if(NOT DEFINED GGC_BGFX_RENDERER)
        if(EMSCRIPTEN)
            set(GGC_BGFX_RENDERER "essl" CACHE STRING "bgfx renderer for GGC_RENDER_BACKEND=bgfx: dx11, metal, vulkan or essl")
        elseif(APPLE)
            set(GGC_BGFX_RENDERER "metal" CACHE STRING "bgfx renderer for GGC_RENDER_BACKEND=bgfx: dx11, metal or vulkan")
        elseif(UNIX)
            set(GGC_BGFX_RENDERER "vulkan" CACHE STRING "bgfx renderer for GGC_RENDER_BACKEND=bgfx: dx11, metal or vulkan")
        else()
            set(GGC_BGFX_RENDERER "dx11" CACHE STRING "bgfx renderer for GGC_RENDER_BACKEND=bgfx: dx11, metal or vulkan")
        endif()
    endif()
    set_property(CACHE GGC_BGFX_RENDERER PROPERTY STRINGS dx11 metal vulkan essl)

    if(NOT GGC_BGFX_RENDERER STREQUAL "dx11" AND
       NOT GGC_BGFX_RENDERER STREQUAL "metal" AND
       NOT GGC_BGFX_RENDERER STREQUAL "vulkan" AND
       NOT GGC_BGFX_RENDERER STREQUAL "essl")
        message(FATAL_ERROR "Invalid GGC_BGFX_RENDERER: '${GGC_BGFX_RENDERER}'. Must be one of: dx11, metal, vulkan, essl.")
    endif()

    message(STATUS "bgfx renderer: ${GGC_BGFX_RENDERER}")

    # Every target sees the backend and renderer selection, not just WW3D2. A multi build keeps the D3D8 paths, so it does not define GGC_RENDER_BACKEND_BGFX.
    if(GGC_RENDER_BACKEND STREQUAL "bgfx")
        add_compile_definitions(GGC_RENDER_BACKEND_BGFX=1)
    endif()
    if(GGC_BGFX_RENDERER STREQUAL "metal")
        add_compile_definitions(GGC_BGFX_RENDERER_METAL=1)
    elseif(GGC_BGFX_RENDERER STREQUAL "vulkan")
        add_compile_definitions(GGC_BGFX_RENDERER_VULKAN=1)
    elseif(GGC_BGFX_RENDERER STREQUAL "essl")
        add_compile_definitions(GGC_BGFX_RENDERER_ESSL=1)
    else()
        add_compile_definitions(GGC_BGFX_RENDERER_DX11=1)
    endif()

    option(GGC_DIAGNOSTIC_TOOLS "Compile diagnostic- and probe-tier GGC_* runtime flags into the bgfx build." OFF)
    if(GGC_DIAGNOSTIC_TOOLS)
        add_compile_definitions(GGC_DIAGNOSTIC_TOOLS)
    endif()

    include(${CMAKE_CURRENT_LIST_DIR}/bgfx.cmake)
endif()
