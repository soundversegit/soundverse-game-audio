// node web/build.mjs <soundverse.wasm>: fills web/dist with the three files a page needs.
import { copyFileSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
const here = dirname(fileURLToPath(import.meta.url)), src = (f) => readFileSync(join(here, "src", f), "utf8");
mkdirSync(join(here, "dist"), { recursive: true });
writeFileSync(join(here, "dist/soundverse-processor.js"), src("engine.js").replace(/^export /gm, "") + "\n" + src("processor.js").replace(/^import .*\n/gm, ""));
writeFileSync(join(here, "dist/index.js"), src("index.js"));
copyFileSync(process.argv[2], join(here, "dist/soundverse.wasm"));
