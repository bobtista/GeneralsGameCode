# Generals Online settings of the Emscripten web build, included from genonline.cmake.

# The GameSpy platform header detects Linux and Apple only, so the web build names its POSIX branch.
# Its asynchronous hostname lookup starts a thread, which a build without pthreads cannot do.
target_compile_definitions(gsinterface INTERFACE _UNIX GSI_NO_ASYNC_DNS)

# The GameSpy common sources pick their POSIX implementation by __linux__, which Emscripten does not define.
target_compile_definitions(gscommon PRIVATE __linux__=1)

# WebAssembly raises no floating point exceptions, so the Emscripten fenv.h leaves the exception flags out.
target_compile_definitions(gamemath PRIVATE FE_INVALID=0 FE_DIVBYZERO=0 FE_OVERFLOW=0 FE_UNDERFLOW=0 FE_INEXACT=0)
