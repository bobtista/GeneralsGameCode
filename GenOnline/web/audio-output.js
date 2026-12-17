// Starts and stops the page side of the game audio, which runs on the browser main thread.
Module.genonlineAudio = {};

Module.genonlineAudioStart = (id, base, sampleRate) => {
	const context = new AudioContext({ sampleRate, latencyHint: 'interactive' });
	const entry = { context, node: null, closed: false };
	// A browser starts audio only after the player interacts with the page.
	entry.resume = () => {
		if (context.state === 'suspended') {
			context.resume();
		}
	};
	Module.genonlineAudio[id] = entry;
	document.addEventListener('pointerdown', entry.resume);
	document.addEventListener('keydown', entry.resume);
	context.audioWorklet.addModule('audio-worklet.js').then(() => {
		if (entry.closed) {
			return;
		}
		entry.node = new AudioWorkletNode(context, 'genonline-audio', {
			numberOfInputs: 0,
			outputChannelCount: [2],
			processorOptions: { buffer: wasmMemory.buffer, base },
		});
		entry.node.connect(context.destination);
		entry.resume();
	}).catch((error) => err('The web audio output did not start: ' + error));
};

Module.genonlineAudioStop = (id) => {
	const entry = Module.genonlineAudio[id];
	if (!entry) {
		return;
	}
	entry.closed = true;
	document.removeEventListener('pointerdown', entry.resume);
	document.removeEventListener('keydown', entry.resume);
	if (entry.node) {
		entry.node.disconnect();
	}
	entry.context.close();
	delete Module.genonlineAudio[id];
};
