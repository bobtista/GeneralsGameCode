# Generals Online platform profiles, included before the Core and game directories.
# A profile names the adapter of each port for one platform and starts from the adapters of its parent profile.
# A port that no profile names uses its Null adapter.
# A build names another adapter of a port with the cache variable GENONLINE_PLATFORM_ADAPTER_<port>, for example the
# plugin keys of another publisher. Empty keeps the adapter of the profile.

set(GENONLINE_PLATFORM_PROFILE_DIR "${CMAKE_CURRENT_LIST_DIR}/platform-profiles")

if(EMSCRIPTEN)
    set(GENONLINE_PLATFORM_DEFAULT web)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(GENONLINE_PLATFORM_DEFAULT windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(GENONLINE_PLATFORM_DEFAULT macos)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(GENONLINE_PLATFORM_DEFAULT linux)
else()
    set(GENONLINE_PLATFORM_DEFAULT posix)
endif()

set(GENONLINE_PLATFORM "${GENONLINE_PLATFORM_DEFAULT}" CACHE STRING "Platform profile from GenOnline/cmake/platform-profiles")

file(GLOB GENONLINE_PLATFORM_PROFILE_FILES RELATIVE "${GENONLINE_PLATFORM_PROFILE_DIR}" "${GENONLINE_PLATFORM_PROFILE_DIR}/*.cmake")
string(REPLACE ".cmake" "" GENONLINE_PLATFORM_PROFILES "${GENONLINE_PLATFORM_PROFILE_FILES}")
set_property(CACHE GENONLINE_PLATFORM PROPERTY STRINGS ${GENONLINE_PLATFORM_PROFILES})

if(NOT GENONLINE_PLATFORM IN_LIST GENONLINE_PLATFORM_PROFILES)
    list(JOIN GENONLINE_PLATFORM_PROFILES ", " profiles_text)
    message(FATAL_ERROR "Invalid GENONLINE_PLATFORM: '${GENONLINE_PLATFORM}'. Must be one of: ${profiles_text}.")
endif()

macro(genonline_platform_profile parent)
    include("${GENONLINE_PLATFORM_PROFILE_DIR}/${parent}.cmake")
endmacro()

function(genonline_platform_use port adapter)
    set_property(GLOBAL PROPERTY "GENONLINE_PLATFORM_${port}" "${adapter}")
endfunction()

# Sets out_var to the adapter that the build names for the port, else the one the profile names, else Null.
function(genonline_platform_adapter port out_var)
    set(chosen "${GENONLINE_PLATFORM_ADAPTER_${port}}")
    if(NOT chosen)
        get_property(chosen GLOBAL PROPERTY "GENONLINE_PLATFORM_${port}")
    endif()
    if(NOT chosen)
        set(chosen Null)
    endif()

    set(${out_var} "${chosen}" PARENT_SCOPE)
endfunction()

# Appends the sources of the adapter that the build or the profile names for the port to out_var.
# genonline_platform_sources(<port> <out_var> ADAPTER <name> <source>... [ADAPTER <name> <source>...])
function(genonline_platform_sources port out_var)
    genonline_platform_adapter(${port} chosen)

    set(adapters "")
    set(sources "")
    set(current "")
    set(expect_name FALSE)
    foreach(item IN LISTS ARGN)
        if(item STREQUAL "ADAPTER")
            set(expect_name TRUE)
        elseif(expect_name)
            set(current "${item}")
            list(APPEND adapters "${item}")
            set(expect_name FALSE)
        elseif(current STREQUAL chosen)
            list(APPEND sources "${item}")
        endif()
    endforeach()

    if(NOT chosen IN_LIST adapters)
        list(JOIN adapters ", " adapters_text)
        message(FATAL_ERROR "The ${GENONLINE_PLATFORM} build names the adapter ${chosen} for ${port}, which has the adapters: ${adapters_text}.")
    endif()

    message(STATUS "Generals Online platform ${GENONLINE_PLATFORM}: ${port}=${chosen}")
    set(${out_var} ${${out_var}} ${sources} PARENT_SCOPE)
endfunction()

include("${GENONLINE_PLATFORM_PROFILE_DIR}/${GENONLINE_PLATFORM}.cmake")
