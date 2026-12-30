// engine.js      soundverse.wasm from JavaScript: the calls of soundverse.h with names, strings and arrays. It runs wherever
//                WebAssembly runs, without a page: inside the AudioWorklet (processor.js), in Node, in a test.
const BUS = { world: 0, music: 1, effects: 2, speech: 3 };
const KIND = { effect: 0, music: 1, song: 2 };
const STATE = ["none", "waiting", "ready", "failed", "locked"];
const HOW_BYTES = 68;

// An AudioWorklet has no TextEncoder and no TextDecoder.
function toBytes(text) { const s = unescape(encodeURIComponent(String(text))), out = new Uint8Array(s.length + 1); for (let i = 0; i < s.length; ++i) out[i] = s.charCodeAt(i); return out; }
function toText(bytes, from) { let s = "", i = from; for (; bytes[i]; ++i) s += String.fromCharCode(bytes[i]); try { return decodeURIComponent(escape(s)); } catch { return s; } }

export class Engine {
	/** module: a WebAssembly.Module, or the bytes of soundverse.wasm. */
	constructor(module, rate) {
		const m = module instanceof WebAssembly.Module ? module : new WebAssembly.Module(module);
		// The engine asks the system for nothing. What the C library could ask for is answered with "there is none".
		const imports = {};
		for (const { module: from, name } of WebAssembly.Module.imports(m)) (imports[from] ??= {})[name] = name === "proc_exit" ? (code) => { throw new Error("soundverse.wasm stopped: " + code); } : () => 52;
		this.x = new WebAssembly.Instance(m, imports).exports;
		this.x._initialize?.();
		if (this.x.sv_version() !== 1) throw new Error("this soundverse.wasm belongs to another version");
		this.e = this.x.sv_create(rate);
		if (!this.e) throw new Error("no memory for the engine");
		this.how = this.x.sv_alloc(HOW_BYTES); this.space = 0; this.out = 0; this.look();
		this.instruments = this.list(this.x.sv_instrument_count(), this.x.sv_instrument_name);
		this.sounds = this.list(this.x.sv_sound_count(), this.x.sv_sound_name);
		this.scales = this.list(this.x.sv_scale_count(), this.x.sv_scale_name);
	}
	destroy() { if (this.e) { this.x.sv_destroy(this.e); this.e = 0; } }

	// The memory moves when it grows; then every view on it is dead.
	look() { if (this.buffer !== this.x.memory.buffer) { this.buffer = this.x.memory.buffer; this.u8 = new Uint8Array(this.buffer); this.f32 = new Float32Array(this.buffer); this.view = new DataView(this.buffer); } }
	list(count, name) { const out = []; for (let i = 0; i < count; ++i) { const p = name(i); this.look(); out.push(toText(this.u8, p)); } return out; }
	text(p) { this.look(); return toText(this.u8, p); }
	lend(bytes, use) { const p = this.x.sv_alloc(bytes.length || 1); this.look(); this.u8.set(bytes, p); try { return use(p); } finally { this.x.sv_free(p); } }
	lendText(text, use) { return this.lend(toBytes(text), use); }
	which(names, one, what) { const i = typeof one === "number" ? one : names.findIndex((n) => n.toLowerCase() === String(one).toLowerCase()); if (i < 0 || i >= names.length) throw new Error(`no ${what} called ${one}: ${names.join(", ")}`); return i; }

	/** Two arrays of the same length, one a side. */
	render(left, right) {
		const n = left.length;
		if (this.space < n) { this.x.sv_free(this.out); this.out = this.x.sv_alloc(8 * n); this.space = n; }
		this.x.sv_render_split(this.e, this.out, this.out + 4 * n, n); this.look();
		const at = this.out >> 2; left.set(this.f32.subarray(at, at + n)); right.set(this.f32.subarray(at + n, at + 2 * n));
	}
	tick(seconds) { this.x.sv_tick(this.e, seconds); }
	/** at, right, velocity: [x, y, z] in metres. */
	ears(at, right, velocity = [0, 0, 0]) { this.x.sv_ears(this.e, ...at, ...right, ...velocity); }
	volume(bus, gain) { this.x.sv_volume(this.e, BUS[bus] ?? bus, gain); }

	named(name) { return this.lendText(name, (p) => this.x.sv_named(p)); }
	why(name) { return this.lendText(name, (p) => this.text(this.x.sv_why(p))); }
	addWav(bytes) { return this.lend(bytes, (p) => this.x.sv_add_wav(this.e, p, bytes.length)); }
	/** data: Int16Array, both channels taking turns. */
	addPcm(data, channels, rate) { return this.lend(new Uint8Array(data.buffer, data.byteOffset, data.byteLength), (p) => this.x.sv_add_pcm(this.e, p, data.length / channels, channels, rate)); }
	/** how: { gain, pan, pitch, delay, fadeIn, loop, bus, at, velocity, near, far } */
	fill(how = {}) {
		this.x.sv_how_default(this.how); this.look();
		const f = (at, v) => { if (v !== undefined) this.view.setFloat32(this.how + at, v, true); }, i = (at, v) => this.view.setInt32(this.how + at, v, true);
		f(4, how.gain); f(8, how.pan); f(12, how.pitch); f(16, how.delay); f(20, how.fadeIn);
		if (how.loop) i(24, 1);
		if (how.bus !== undefined) i(28, BUS[how.bus] ?? how.bus);
		if (how.at) { i(32, 1); how.at.forEach((v, k) => f(36 + 4 * k, v)); (how.velocity ?? []).forEach((v, k) => f(48 + 4 * k, v)); }
		f(60, how.near); f(64, how.far);
		return this.how;
	}
	/** sound: a name of the free ones, or the number addWav gave. 0 = not played. */
	play(sound, how) {
		const id = typeof sound === "number" ? sound : this.named(sound);
		if (id < 0) throw new Error(`${sound} ${this.why(sound)}`);
		return this.x.sv_play(this.e, id, this.fill(how));
	}
	isPlaying(h) { return this.x.sv_is_playing(this.e, h) === 1; }
	move(h, at, velocity = [0, 0, 0]) { this.x.sv_move(this.e, h, ...at, ...velocity); }
	change(h, gain, pitch = 1) { this.x.sv_change(this.e, h, gain, pitch); }
	stop(h, fade = 0.02) { this.x.sv_stop(this.e, h, fade); }

	note(instrument, root, scale, octave, degree) { return this.x.sv_note(this.which(this.instruments, instrument, "instrument"), root, this.which(this.scales, scale, "scale"), octave, degree); }
	openPlayer() { return this.x.sv_open_player(this.e); }
	setPlayer(p, instrument, root = 0, scale = 0) { this.x.sv_set_player(this.e, p, this.which(this.instruments, instrument, "instrument"), root, this.which(this.scales, scale, "scale")); }
	placePlayer(p, at) { this.x.sv_place_player(this.e, p, ...at); }
	press(p, key, midi, strength = 0.8, delay = 0) { return this.x.sv_press(this.e, p, key, midi, strength, delay) === 1; }
	release(p, key, delay = 0) { this.x.sv_release(this.e, p, key, delay); }
	bend(p, semitones) { this.x.sv_bend(this.e, p, semitones); }
	breath(p, amount) { this.x.sv_breath(this.e, p, amount); }
	pedal(p, down) { this.x.sv_pedal(this.e, p, down ? 1 : 0); }
	closePlayer(p, ring = 6) { this.x.sv_close_player(this.e, p, ring); }

	/** wish: { kind, text, lyrics, seconds, variant } */
	make(wish) { return this.lendText(wish.text ?? "", (t) => this.lendText(wish.lyrics ?? "", (l) => this.x.sv_make(this.e, KIND[wish.kind ?? "effect"] ?? -1, t, l, wish.seconds ?? 0, wish.variant ?? 1))); }
	made(id) { return { state: STATE[this.x.sv_made_state(this.e, id)] ?? "none", why: this.text(this.x.sv_made_why(this.e, id)), link: this.text(this.x.sv_made_link(this.e, id)) }; }
	playMade(id, how, standIn) { return this.x.sv_play_made(this.e, id, this.fill(how), standIn === undefined ? -1 : typeof standIn === "number" ? standIn : this.named(standIn)); }
	/** What to ask the relay now: [{ id, method, path, body }]. */
	requests() { const out = []; for (let id; (id = this.x.sv_next_request(this.e)); ) out.push({ id, method: this.text(this.x.sv_request_method(this.e)), path: this.text(this.x.sv_request_path(this.e)), body: this.text(this.x.sv_request_body(this.e)) }); return out; }
	answer(id, status, bytes = new Uint8Array(0)) { this.lend(bytes, (p) => this.x.sv_answer(this.e, id, status, p, bytes.length)); }

	stats() { return { sounding: this.x.sv_sounding(this.e), players: this.x.sv_players(this.e), lost: this.x.sv_lost(this.e), peak: this.x.sv_peak(this.e) }; }
}
