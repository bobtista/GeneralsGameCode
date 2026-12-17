// Plays the stereo mix the game renders into a ring buffer in its shared memory.
class GenOnlineAudio extends AudioWorkletProcessor {
	constructor(options) {
		super();
		const { buffer, base } = options.processorOptions;
		// The counters are the written and read frame totals, the ring size in frames and the channel count.
		this.counters = new Uint32Array(buffer, base, 4);
		this.capacity = this.counters[2];
		this.channels = this.counters[3];
		this.samples = new Float32Array(buffer, base + 16, this.capacity * this.channels);
	}

	process(inputs, outputs) {
		const output = outputs[0];
		const frames = output[0].length;
		const read = Atomics.load(this.counters, 1);
		const available = (Atomics.load(this.counters, 0) - read) >>> 0;
		const count = Math.min(frames, available);
		for (let channel = 0; channel < output.length; ++channel) {
			const target = output[channel];
			const source = Math.min(channel, this.channels - 1);
			for (let frame = 0; frame < count; ++frame) {
				target[frame] = this.samples[(((read + frame) >>> 0) & (this.capacity - 1)) * this.channels + source];
			}
			target.fill(0, count);
		}
		Atomics.store(this.counters, 1, (read + count) >>> 0);
		return true;
	}
}

registerProcessor('genonline-audio', GenOnlineAudio);
