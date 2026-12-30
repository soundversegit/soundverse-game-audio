// Opens the page in a Chrome of its own, without a window, and says what was heard. node web/test/browser.mjs <chrome>
import { spawn } from "node:child_process"; import { createServer } from "node:http"; import { mkdtempSync, readFileSync, rmSync } from "node:fs"; import { join, dirname, normalize } from "node:path"; import { tmpdir } from "node:os"; import { fileURLToPath } from "node:url";
const root = join(dirname(fileURLToPath(import.meta.url)), ".."), type = { js: "text/javascript", html: "text/html", wasm: "application/wasm" };
const server = createServer((q, a) => { try { const p = normalize(new URL(q.url, "http://x").pathname); const b = readFileSync(join(root, p)); a.writeHead(200, { "Content-Type": type[p.split(".").pop()] ?? "text/plain" }); a.end(b); } catch { a.writeHead(404); a.end(); } }).listen(0, "127.0.0.1");
await new Promise((r) => server.once("listening", r));
const home = mkdtempSync(join(tmpdir(), "sv-chrome-"));
const chrome = spawn(process.argv[2], ["--headless=new", "--mute-audio", "--no-first-run", "--autoplay-policy=no-user-gesture-required", "--use-mock-keychain", "--remote-debugging-port=0", "--user-data-dir=" + home, `http://127.0.0.1:${server.address().port}/test/page.html`], { stdio: ["ignore", "ignore", "pipe"] });
let code = 1;
try {
	const port = await new Promise((r, no) => { let s = ""; chrome.stderr.on("data", (d) => { s += d; const m = /127\.0\.0\.1:(\d+)\/devtools/.exec(s); if (m) r(m[1]); }); setTimeout(() => no(new Error("Chrome did not start: " + s.slice(0, 300))), 40000); });
	let page; for (let i = 0; i < 40 && !page; ++i) { page = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find((t) => t.url.includes("page.html")); if (!page) await new Promise((r) => setTimeout(r, 250)); }
	const ws = new WebSocket(page.webSocketDebuggerUrl); await new Promise((r) => { ws.onopen = r; });
	const ask = (method, params) => new Promise((r) => { ws.onmessage = ({ data }) => { const m = JSON.parse(data); if (m.id) r(m.result); }; ws.send(JSON.stringify({ id: 1, method, params })); });
	await new Promise((r) => setTimeout(r, 1000));
	const got = await Promise.race([ask("Runtime.evaluate", { expression: "window.run()", awaitPromise: true, returnByValue: true }), new Promise((_, no) => setTimeout(() => no(new Error("no answer in 40 s")), 40000))]);
	const o = got.result?.value; if (!o) throw new Error(JSON.stringify(got).slice(0, 600));
	const checks = { "silent before": Math.max(...o.silent) < 1e-6, "rain is heard": Math.min(...o.rain) > 0.005, "and stops": Math.max(...o.after) < 1e-5, "helicopter on the right": o.right[1] > 1.5 * o.right[0], "turned round: on the left": o.turned[0] > 1.5 * o.turned[1], "violin is heard": Math.min(...o.violin) > 0.003, "an own recording ends": o.own_ended, "Dragon says what it takes": o.said.some((s) => /API key/.test(s)), "no relay, said so": o.no_relay[0] === "failed" && /relay/.test(o.no_relay[1]), "nothing lost": o.stats.lost === 0 };
	console.log(JSON.stringify(o)); for (const [k, v] of Object.entries(checks)) console.log(v ? "ok  " : "BAD ", k); code = Object.values(checks).filter((v) => !v).length;
} catch (e) { console.log("BAD ", e.message); }
chrome.kill(); server.close(); await new Promise((r) => setTimeout(r, 800)); try { rmSync(home, { recursive: true, force: true }); } catch {} process.exit(code);
