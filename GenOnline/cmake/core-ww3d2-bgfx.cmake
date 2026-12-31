# Sources, shaders and links of the bgfx backend, for bgfx builds and the multi build. Included from core-ww3d2.cmake
# in the WW3D2 directory, so the shader commands and the source properties belong to that directory.

# Sources only the bgfx backend compiles.
set(GGC_BGFX_EXTRA_SOURCES
    RenderStateDefs.h
    fixedfunctionlegacytypes.h
    Backend/BgfxBackendTypes.h
    Backend/BgfxRenderer.cpp
    Backend/BgfxBackend.h
    Backend/BgfxBackend.cpp
    Backend/BgfxBackendState.h
    Backend/BgfxBackendTextures.cpp
    Backend/BgfxTextureData.h
    Backend/BgfxFvfCompat.h
    Backend/BgfxSettings.cpp
    Backend/RenderBackendWater.h
    Backend/RenderBackendWater.cpp
    BgfxRenderProfile.h
    DrawCallLog.h
    DrawCallLog.cpp
    RenderDocTrigger.h
    RenderDocTrigger.cpp
    DXTUtils.h
    WW3DDeviceInit.h
    WW3DDeviceInit.cpp
)

list(APPEND WW3D2_SRC ${GGC_BGFX_EXTRA_SOURCES})

ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_passthrough.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_passthrough.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_uber.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_uber_instanced.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_uber.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_uber.sc NAME fs_uber_array DEFINES "GGC_UBER_STAGE0_ARRAY=1")
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_uber.sc NAME vs_uber_array DEFINES "GGC_UBER_STAGE0_ARRAY=1")
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_uber.sc NAME fs_uber_frameconst DEFINES "GGC_UBER_FRAME_TEXTURE=1")
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_trees.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_shadow_volume.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shadow_volume.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_shadow_apply.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shadow_apply.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_composite.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_scene_composite.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_bloom_bright.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_bloom_blur.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_ssao.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_ssao_blur.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_local_light.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_copy.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_gamma.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_depth.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_depth_instanced.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_scene_depth.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_depth_cutout.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_depth_cutout_instanced.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene_depth_tree.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_scene_depth_cutout.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_shadow_caster.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_shadow_caster_instanced.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shadow_caster.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_smudge.sc)
ggc_compile_bgfx_shader(${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_smudge.sc)

get_property(GGC_BGFX_GENERATED_SHADER_HEADERS GLOBAL PROPERTY GGC_BGFX_SHADER_HEADERS)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/Backend/BgfxBackend.cpp PROPERTIES
    OBJECT_DEPENDS "${GGC_BGFX_GENERATED_SHADER_HEADERS}"
)

# corei_ww3d2 is declared after this file is included, so the links wait for the end of the directory.
cmake_language(DEFER CALL target_link_libraries corei_ww3d2 INTERFACE
    ggc_bgfx_shaders
    bgfx
    bx
    bimg
)

if(SAGE_USE_SDL3)
    cmake_language(DEFER CALL target_link_libraries corei_ww3d2 INTERFACE sdl3lib)
endif()

if(RTS_BUILD_OPTION_PROFILE_TRACY)
    target_compile_definitions(bgfx PUBLIC BGFX_CONFIG_PROFILER=1)
endif()
