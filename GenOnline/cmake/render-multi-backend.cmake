# The multi render backend builds the D3D8 backend, with its D3D9Ex translation layer, and the bgfx backend into one
# Zero Hour exe for 32 bit Windows. The exe picks one at startup. Included from cmake/render-backend.cmake.

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "GGC_RENDER_BACKEND=multi builds 32 bit Windows only, because the D3D8 runtime libraries are x86 only.")
endif()
if(IS_VS6_BUILD)
    message(FATAL_ERROR "GGC_RENDER_BACKEND=multi requires a modern C++ toolchain. VC6 builds must use GGC_RENDER_BACKEND=dx8.")
endif()
if(SAGE_USE_SDL3)
    message(FATAL_ERROR "GGC_RENDER_BACKEND=multi does not support SAGE_USE_SDL3. The D3D8 backend needs the native window.")
endif()
if(RTS_BUILD_GENERALS)
    message(FATAL_ERROR "GGC_RENDER_BACKEND=multi supports Zero Hour only. Set RTS_BUILD_GENERALS=OFF.")
endif()
if(DEFINED GGC_BGFX_RENDERER AND NOT GGC_BGFX_RENDERER STREQUAL "dx11")
    message(FATAL_ERROR "GGC_RENDER_BACKEND=multi uses the dx11 bgfx renderer. GGC_BGFX_RENDERER is '${GGC_BGFX_RENDERER}'.")
endif()

set(GGC_HAS_D3D8 ON)
set(GGC_HAS_D3DX ON)
set(GGC_HAS_BGFX ON)
set(GGC_RENDER_MULTI_BACKEND ON)
add_compile_definitions(GGC_HAS_D3D8=1 GGC_HAS_D3DX=1 GGC_HAS_BGFX=1 GGC_RENDER_MULTI_BACKEND=1)
