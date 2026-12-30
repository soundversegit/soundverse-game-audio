// index.js       the Soundverse Game Audio Engine on a web page: plain JavaScript, Three.js, Babylon.js, Phaser, WebXR.
//
//                    import { Soundverse } from "@soundverse/game-audio";
//                    const sound = await Soundverse.start({ base: "/soundverse/" });   // in a click: browsers want one before sound
//                    sound.play("Rain", { gain: 0.4 });
//                    sound.play("Crash", { at: [6, 3, 0] });
//                    const me = sound.openPlayer("Violin");
//                    me.press(0, 62);
//                    sound.follow(camera);                                             // once a frame, with a Three.js or Babylon.js camera
//
//                Everything returns at once. The engine itself runs on the browser's sound thread, so a slow frame is not heard.
//                There is no API key in here. For sounds made to order give start() the address of your own relay.
export class Playing {
	constructor(sv, id) { this.sv = sv; this.id = id; this.ended = new Promise((done) => { this.end = done; }); this.isPlaying = true; }
	move(at, velocity) { this.sv.tell("move", this.id, at, velocity); }
	change(gain, pitch = 1) { this.sv.tell("change", this.id, gain, pitch); }
	stop(fade = 0.02) { this.sv.tell("stop", this.id, fade); }
}
export class Player {
	constructor(sv, id) { this.sv = sv; this.id = id; }
	set(instrument, root = 0, scale = 0) { this.sv.tell("setPlayer", this.id, instrument, root, scale); }
	place(at) { this.sv.tell("placePlayer", this.id, at); }
	press(key, midi, strength = 0.8, delay = 0) { this.sv.tell("press", this.id, key, midi, strength, delay); }
	release(key, delay = 0) { this.sv.tell("release", this.id, key, delay); }
	bend(semitones) { this.sv.tell("bend", this.id, semitones); }
	breath(amount) { this.sv.tell("breath", this.id, amount); }
	pedal(down) { this.sv.tell("pedal", this.id, down); }
	close(ring = 6) { this.sv.tell("closePlayer", this.id, ring); }
}
export class Made {
	constructor(sv, id) { this.sv = sv; this.id = id; this.state = "waiting"; this.why = this.link = ""; this.settled = new Promise((done) => { this.settle = done; }); }
	/** Now: the made sound if it is here, or else the stand-in. */
	play(how, standIn) { return this.sv.begin("playMade", this.id, how, standIn); }
}

export class Soundverse {
	/** base: where soundverse.wasm and soundverse-processor.js are. relay: the address of your own relay. context: your AudioContext, if you have one. */
	static async start({ base = "./", relay = "", context, players = 4, destination, onError = (m) => console.warn("Soundverse:", m) } = {}) {
		const ctx = context ?? new AudioContext({ sampleRate: 48000, latencyHint: "interactive" });
		const [wasm] = await Promise.all([fetch(base + "soundverse.wasm").then((r) => { if (!r.ok) throw new Error(`${base}soundverse.wasm: ${r.status}`); return r.arrayBuffer(); }), ctx.audioWorklet.addModule(base + "soundverse-processor.js")]);
		const node = new AudioWorkletNode(ctx, "soundverse", { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { wasm, players } });
		const sv = new Soundverse(ctx, node, relay, onError);
		await sv.ready; node.connect(destination ?? ctx.destination);
		if (ctx.state !== "running") await Promise.race([ctx.resume(), new Promise((r) => setTimeout(r, 300))]);
		return sv;
	}
	constructor(context, node, relay, onError) {
		this.context = context; this.node = node; this.relay = relay.replace(/\/$/, ""); this.onError = onError; this.last = 0; this.live = new Map(); this.mades = new Map(); this.asking = [];
		this.ready = new Promise((done, failed) => {
			node.onprocessorerror = () => failed(new Error("the sound thread could not start the engine"));
			node.port.onmessage = ({ data: [what, a, b] }) => {
				if (what === "ready") { Object.assign(this, a); done(); }
				else if (what === "ended") { const p = this.live.get(a); if (p) { this.live.delete(a); p.isPlaying = false; p.end(); } }
				else if (what === "made") { const m = this.mades.get(a); if (m) { Object.assign(m, b); if (b.state !== "waiting") m.settle(m); } }
				else if (what === "ask") this.ask(a);
				else if (what === "stats") this.asking.splice(0).forEach((f) => f(a));
				else if (what === "error") this.onError(a);
			};
		});
	}
	tell(...call) { this.node.port.postMessage(call); }
	begin(what, ...rest) { const p = new Playing(this, ++this.last); this.live.set(p.id, p); this.tell(what, p.id, ...rest); return p; }

	/** sound: "Rain", or what load gave you. how: { gain, pan, pitch, delay, fadeIn, loop, bus, at: [x, y, z], velocity, near, far } */
	play(sound, how) { return this.begin("play", sound, how); }
	/** A recording of your own: an address of any sound file the browser can read. */
	async load(url) { const r = await fetch(url); if (!r.ok) throw new Error(`${url}: ${r.status}`); return this.add(await this.context.decodeAudioData(await r.arrayBuffer())); }
	add(buffer) {
		const c = Math.min(2, buffer.numberOfChannels), n = buffer.length, data = new Int16Array(n * c), id = "#" + ++this.last;
		for (let k = 0; k < c; ++k) { const from = buffer.getChannelData(k); for (let i = 0; i < n; ++i) data[i * c + k] = Math.round(Math.max(-1, Math.min(1, from[i])) * 32767); }
		this.node.port.postMessage(["addPcm", id, data, c, buffer.sampleRate], [data.buffer]); return id;
	}
	openPlayer(instrument = "Acoustic guitar", root = 0, scale = 0) { const p = new Player(this, ++this.last); this.tell("openPlayer", p.id, instrument, root, scale); return p; }
	ears(at, right, velocity) { this.tell("ears", at, right, velocity); }
	/** Hears from where a camera is. Takes a Three.js or Babylon.js camera, or any 16 numbers of a world matrix (WebXR: view.transform.matrix). */
	follow(camera) {
		const m = camera.matrixWorld?.elements ?? (camera.getWorldMatrix ? camera.getWorldMatrix().asArray?.() ?? camera.getWorldMatrix().m : camera);
		const long = Math.hypot(m[0], m[1], m[2]) || 1, at = [m[12], m[13], m[14]], now = performance.now(), dt = (now - (this.earsAt ?? now)) / 1000;
		// A jump is not a speed: whoever is moved elsewhere must not hear everything howl.
		const v = dt > 0.001 && this.was ? at.map((x, i) => (x - this.was[i]) / dt) : [0, 0, 0], fast = Math.hypot(...v);
		this.was = at; this.earsAt = now; this.ears(at, [m[0] / long, m[1] / long, m[2] / long], fast < 100 ? v : [0, 0, 0]);
	}
	volume(bus, gain) { this.tell("volume", bus, gain); }
	/** A sound made by Soundverse, through your relay: { text, kind: "effect" | "music" | "song", lyrics, seconds, variant }. Ask early, play later. */
	make(wish) { const m = new Made(this, ++this.last); this.mades.set(m.id, m); this.tell("make", m.id, wish); return m; }
	async ask({ id, method, path, body }) {
		let status = 0, bytes = new Uint8Array(0);
		if (this.relay) { try { const r = await fetch(this.relay + path, { method, body: body || undefined, headers: body ? { "Content-Type": "application/json" } : {} }); status = r.status; bytes = new Uint8Array(await r.arrayBuffer()); } catch { status = 0; } }
		else { status = 400; bytes = new TextEncoder().encode('{"message":"no relay: give Soundverse.start the address of your relay"}'); }
		this.node.port.postMessage(["answer", id, status, bytes], [bytes.buffer]);
	}
	stats() { return new Promise((done) => { this.asking.push(done); this.tell("stats"); }); }
	close() { this.tell("close"); this.node.disconnect(); }
}
