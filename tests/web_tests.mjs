// Runs the headless tests on the WebAssembly build, in Node:  node tests/web_tests.mjs [test ...]
// With no names it runs all of them. "build_web.sh tests" makes build/web/tests.wasm. The files the
// game reads and writes go through the page's own code, so that is tested as well.
import fs from "node:fs"; import path from "node:path"; import vm from "node:vm"; import { fileURLToPath } from "node:url";
const root = path.join(path.dirname(fileURLToPath(import.meta.url)), ".."), module = new WebAssembly.Module(fs.readFileSync(path.join(root, "build/web/tests.wasm")));
const memoryFiles = vm.runInThisContext(fs.readFileSync(path.join(root, "web/page.js"), "utf8") + "\nmemoryFiles");
const all = ["stars", "captains", "ships", "hits", "carry", "journeys", "updates", "cards", "outpost", "trade", "towns", "life", "fits", "bases", "dock", "leave", "run", "crew", "extras", "creative", "kits", "gadgets", "reels", "log", "places", "trips", "market", "quest", "doorstep", "overlap", "factory", "reach", "end", "intro", "ui", "looks"], args = process.argv.slice(2), loud = args.includes("-v"), want = args.filter((a) => a !== "-v"); let bad = 0;
for (const spec of want.length ? want : all) {
  const [name, seed = name === "ui" ? "1" : "777"] = spec.split(":"), text = [], t = Date.now(), files = memoryFiles(new Map(), () => {}, (s) => { text.push(s); if (loud) console.log(s); }); let ex, code = 0; const argv = ["sk", seed, ...(name === "play" ? [] : [name])], env = name === "play" ? ["FOES=1"] : [], enc = new TextEncoder();
  const list = (a) => [(n, size) => { const v = new DataView(ex.memory.buffer); v.setUint32(n, a.length, true); v.setUint32(size, a.reduce((s, x) => s + enc.encode(x).length + 1, 0), true); return 0; }, (ptrs, buf) => { const v = new DataView(ex.memory.buffer), m = new Uint8Array(ex.memory.buffer); for (const x of a) { v.setUint32(ptrs, buf, true); ptrs += 4; const b = enc.encode(x); m.set(b, buf); m[buf + b.length] = 0; buf += b.length + 1; } return 0; }];
  const [as, ag] = list(argv), [es, eg] = list(env), wasi = { ...files.wasi, args_sizes_get: as, args_get: ag, environ_sizes_get: es, environ_get: eg, poll_oneoff: (i, o, n, out) => { ex.nap(); new DataView(ex.memory.buffer).setUint32(out, n, true); return 0; }, proc_exit: (c) => { throw { exit: c }; } };
  try { ex = new WebAssembly.Instance(module, { wasi_snapshot_preview1: wasi }).exports; files.use(ex.memory); ex._start(); } catch (e) { if (typeof e.exit === "number") code = e.exit; else { code = -1; text.push("FAIL " + (e.stack || e)); } }
  const fails = text.filter((l) => /^FAIL/.test(l)), ok = code === 0 && !fails.length; if (!ok) bad++; console.log(`${ok ? "passed" : "FAILED"}  ${name.padEnd(9)} ${((Date.now() - t) / 1000).toFixed(1)} s, ${text.filter((l) => /^ok/.test(l)).length} checks${ok ? "" : "\n    " + (fails.slice(0, 6).join("\n    ") || text.slice(-4).join("\n    "))}`);
}
console.log(bad ? `${bad} failed` : "All passed on the browser build."); process.exit(bad ? 1 : 0);
