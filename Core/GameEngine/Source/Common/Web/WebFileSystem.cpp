#include "Common/Web/WebFileSystem.h"

#include <emscripten/wasmfs.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

// The page imports the Zero Hour folder to /opfs/game and the Generals folder to /opfs/game/ZH_Generals.
bool WebMountGameFiles()
{
	backend_t opfs = wasmfs_create_opfs_backend();
	if (opfs == nullptr || wasmfs_create_directory("/opfs", 0777, opfs) != 0)
	{
		fprintf(stderr, "The browser storage cannot be mounted\n");
		return false;
	}
	mkdir("/opfs/home", 0777);
	setenv("HOME", "/opfs/home", 1);
	// WasmFS leaves out the name of a folder mounted at the root, so the working folder reads back as //game and needs /game to exist.
	symlink("/opfs/game", "/game");
	if (chdir("/game") != 0)
	{
		fprintf(stderr, "The browser storage holds no game folder\n");
		return false;
	}
	return true;
}
