# Emscripten implements OpenAL on top of Web Audio in its own system libraries.
if(NOT TARGET OpenAL::OpenAL)
    add_library(OpenAL::OpenAL INTERFACE IMPORTED)
    set_target_properties(OpenAL::OpenAL PROPERTIES INTERFACE_LINK_OPTIONS "-lopenal")
endif()
set(OpenAL_FOUND TRUE)
