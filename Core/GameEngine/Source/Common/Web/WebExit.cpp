#include <emscripten/emscripten.h>

// The browser runtime stays alive while the game thread runs, so an exit of the game thread has to end the runtime itself.
extern "C" void __wrap__exit(int status)
{
	emscripten_force_exit(status);
	__builtin_unreachable();
}
