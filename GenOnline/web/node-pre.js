// A Node run has no window or speakers, and the game reads its settings from the environment of the process.
Module.preRun = (Module.preRun || []).concat([function () {
	for (var name in process.env) {
		ENV[name] = process.env[name];
	}
	if (ENV.SDL_VIDEO_DRIVER === undefined) {
		ENV.SDL_VIDEO_DRIVER = 'dummy';
	}
	if (ENV.SDL_AUDIO_DRIVER === undefined) {
		ENV.SDL_AUDIO_DRIVER = 'dummy';
	}
}]);
