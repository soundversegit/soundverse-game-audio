// processor.js   the engine inside the browser's sound thread. The page sends it calls, it sends back what the page has to know.
//                The build puts engine.js in front of this, so that a page has one file to load.
import { Engine } from "./engine.js";

class SoundverseProcessor extends AudioWorkletProcessor {
	constructor({ processorOptions }) {
		super();
		this.engine = new Engine(processorOptions.wasm, sampleRate);
		this.handles = new Map(); this.players = new Map(); this.sounds = new Map(); this.makes = new Map(); this.told = new Map(); this.blocks = 0; this.over = false;
		// Players are opened now, while nobody hears it: opening one takes memory, and that takes time.
		this.spare = Array.from({ length: processorOptions.players ?? 4 }, () => this.engine.openPlayer());
		this.port.onmessage = ({ data }) => { for (const c of Array.isArray(data[0]) ? data : [data]) { try { this[c[0]](...c.slice(1)); } catch (e) { this.port.postMessage(["error", String(e.message ?? e)]); } } };
		this.port.postMessage(["ready", { instruments: this.engine.instruments, sounds: this.engine.sounds, scales: this.engine.scales }]);
	}
	// The page chooses the numbers of its sounds and players itself, so that it never has to wait for one.
	sound(id) { return typeof id === "string" && id[0] === "#" ? this.sounds.get(id) ?? -1 : id; }
	addWav(id, bytes) { const s = this.engine.addWav(bytes); this.sounds.set(id, s); if (s < 0) throw new Error("that is not a WAV file the engine can read"); }
	addPcm(id, data, channels, rate) { this.sounds.set(id, this.engine.addPcm(data, channels, rate)); }
	play(id, sound, how) { const h = this.engine.play(this.sound(sound), how); if (h) this.handles.set(id, h); else this.port.postMessage(["ended", id]); }
	playMade(id, made, how, standIn) { const h = this.engine.playMade(this.makes.get(made) ?? -1, how, this.sound(standIn)); if (h) this.handles.set(id, h); else this.port.postMessage(["ended", id]); }
	move(id, at, velocity) { this.engine.move(this.handles.get(id) ?? 0, at, velocity); }
	change(id, gain, pitch) { this.engine.change(this.handles.get(id) ?? 0, gain, pitch); }
	stop(id, fade) { this.engine.stop(this.handles.get(id) ?? 0, fade); }
	ears(at, right, velocity) { this.engine.ears(at, right, velocity); }
	volume(bus, gain) { this.engine.volume(bus, gain); }
	openPlayer(id, instrument, root, scale) { const p = this.spare.length ? this.spare.pop() : this.engine.openPlayer(); if (p < 0) throw new Error("all players are taken"); this.players.set(id, p); this.engine.setPlayer(p, instrument, root, scale); }
	setPlayer(id, instrument, root, scale) { this.engine.setPlayer(this.players.get(id) ?? -1, instrument, root, scale); }
	placePlayer(id, at) { this.engine.placePlayer(this.players.get(id) ?? -1, at); }
	press(id, key, midi, strength, delay) { this.engine.press(this.players.get(id) ?? -1, key, midi, strength, delay); }
	release(id, key, delay) { this.engine.release(this.players.get(id) ?? -1, key, delay); }
	bend(id, v) { this.engine.bend(this.players.get(id) ?? -1, v); }
	breath(id, v) { this.engine.breath(this.players.get(id) ?? -1, v); }
	pedal(id, v) { this.engine.pedal(this.players.get(id) ?? -1, v); }
	closePlayer(id, ring) { this.engine.closePlayer(this.players.get(id) ?? -1, ring); this.players.delete(id); }
	make(id, wish) { this.makes.set(id, this.engine.make(wish)); }
	answer(id, status, bytes) { this.engine.answer(id, status, bytes); }
	stats() { this.port.postMessage(["stats", { ...this.engine.stats(), blocks: this.blocks }]); }
	close() { this.over = true; }

	process(_, [out]) {
		if (this.over) { this.engine.destroy(); return false; }
		const left = out[0], right = out[1] ?? (this.mono ??= new Float32Array(left.length));
		this.engine.render(left, right);
		if (!out[1]) for (let i = 0; i < left.length; ++i) left[i] = 0.5 * (left[i] + right[i]);
		// Once in 8 blocks (21 ms at 48 kHz) is a frame of the game.
		if (++this.blocks % 8 === 0) {
			this.engine.tick(8 * left.length / sampleRate);
			for (const r of this.engine.requests()) this.port.postMessage(["ask", r]);
			for (const [id, h] of this.handles) if (!this.engine.isPlaying(h)) { this.handles.delete(id); this.port.postMessage(["ended", id]); }
			for (const [id, m] of this.makes) { const now = this.engine.made(m); if (this.told.get(id) !== now.state) { this.told.set(id, now.state); this.port.postMessage(["made", id, now]); } }
		}
		return true;
	}
}
registerProcessor("soundverse", SoundverseProcessor);
