// The scene through web/src/engine.js. node scene.mjs <soundverse.wasm> <scene.txt> <out.f32>
import { readFileSync, writeFileSync } from "node:fs";
import { Engine } from "../../web/src/engine.js";
const [wasm, scene, out] = process.argv.slice(2), e = new Engine(readFileSync(wasm), 48000), names = {}, blocks = [], took = [];
let block = 0;
for (const line of readFileSync(scene, "utf8").split("\n")) {
	if (!line || line[0] === "#") continue;
	const [at, what, ...a] = line.split(/\s+/), n = a.map(Number);
	for (; block < +at; ++block) { const l = new Float32Array(128), r = new Float32Array(128), t = performance.now(); e.tick(128 / 48000); e.render(l, r); took.push(performance.now() - t); const b = new Float32Array(256); for (let i = 0; i < 128; ++i) { b[2 * i] = l[i]; b[2 * i + 1] = r[i]; } blocks.push(b); }
	if (what === "end") break;
	else if (what === "ears") e.ears(n.slice(0, 3), n.slice(3, 6));
	else if (what === "play") names[a[0]] = e.play(a[1], { gain: n[2], ...(a.length > 3 ? { at: n.slice(3, 6), velocity: n.slice(6, 9) } : {}) });
	else if (what === "player") { names[a[0]] = e.openPlayer(); e.setPlayer(names[a[0]], n[1], n[2], n[3]); }
	else if (what === "place") e.placePlayer(names[a[0]], n.slice(1, 4));
	else if (what === "press") { if (!e.press(names[a[0]], n[1], n[2], n[3], n[4])) throw new Error("not pressed"); }
	else if (what === "release") e.release(names[a[0]], n[1], n[2]);
	else if (what === "bend") e.bend(names[a[0]], n[1]);
	else if (what === "breath") e.breath(names[a[0]], n[1]);
	else if (what === "move") e.move(names[a[0]], n.slice(1, 4), n.slice(4, 7));
	else if (what === "change") e.change(names[a[0]], n[1], n[2]);
	else if (what === "stop") e.stop(names[a[0]], n[1]);
	else if (what === "volume") e.volume(n[0], n[1]);
	else throw new Error("what is " + what);
}
writeFileSync(out, Buffer.concat(blocks.map((b) => Buffer.from(b.buffer))));
const sum = took.reduce((x, y) => x + y, 0);
// A sound made to order, against a pretended relay: asked for, locked without a plan, made with one.
const say = (o) => new TextEncoder().encode(JSON.stringify(o)); let open = false, bad = [];
const relay = () => { for (const r of e.requests()) e.answer(r.id, ...(open ? [200, say({ id: "a1", state: "waiting" })] : [402, say({ error: "NeedsPlan", message: "needs a monthly plan", link: "https://platform.soundverse.ai/enterprise-platform/plans" })])); };
const run = () => { for (let i = 0; i < 5; ++i) { e.tick(0.1); relay(); } };
const door = e.make({ text: "a heavy wooden door – slams", seconds: 2 }); run();
if (e.made(door).state !== "locked" || !e.made(door).link.endsWith("/plans")) bad.push("locked: " + JSON.stringify(e.made(door)));
open = true; const again = e.make({ text: "a heavy wooden door – slams", seconds: 2 }); run();
if (e.made(again).state !== "waiting") bad.push("open: " + JSON.stringify(e.made(again)));
if (!e.playMade(again, {}, "Crash")) bad.push("no stand-in");
try { e.play("Dragon"); bad.push("Dragon is not free"); } catch (x) { if (!/API key/.test(x.message)) bad.push(x.message); }
console.log(JSON.stringify({ blocks: block, ...e.stats(), mean_ms: +(sum / block).toFixed(4), worst_ms: +Math.max(...took).toFixed(4), share_of_time: +(sum / (block * 128 / 48)).toFixed(4), memory_mb: e.x.memory.buffer.byteLength / 1048576, bad }));
process.exit(bad.length);
