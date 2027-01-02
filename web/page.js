// The page's side of Starkindler. The game itself is the WebAssembly file; this gives it a WebGL 2
// canvas to draw on, keys and mouse, sound, a place to keep saves, and Web Workers to share the
// digging of chunks. main() runs in the page and worker() in each worker; both use memoryFiles().
"use strict";

// ---- files: the game reads and writes a folder called /save, which lives in memory and is copied to the browser's own storage ----
function memoryFiles(files, changed, say) {
  let mem; const open = new Map(); let next = 10; const dec = new TextDecoder(), enc = new TextEncoder(), OK = 0, BADF = 8, NOENT = 44, line = ["", "", ""];
  const v = () => new DataView(mem.buffer), u8 = () => new Uint8Array(mem.buffer), str = (p, n) => dec.decode(u8().slice(p, p + n));
  const wasi = {
    fd_prestat_get(fd, p) { if (fd !== 3) return BADF; v().setUint32(p, 0, true); v().setUint32(p + 4, 5, true); return OK; },
    fd_prestat_dir_name(fd, p, n) { u8().set(enc.encode("/save").subarray(0, n), p); return OK; },
    fd_fdstat_get(fd, p) { const d = v(); d.setUint8(p, fd < 3 ? 2 : fd === 3 ? 3 : 4); d.setUint8(p + 1, 0); d.setUint16(p + 2, 0, true); d.setBigUint64(p + 8, ~0n & 0xffffffffffffffffn, true); d.setBigUint64(p + 16, 0xffffffffffffffffn, true); return OK; },
    fd_fdstat_set_flags() { return OK; },
    path_open(fd, look, p, n, oflags, rights, inherit, fdflags, out) {
      const name = str(p, n), make = oflags & 1, cut = oflags & 8; if (!files.has(name) && !make) return NOENT; const had = files.get(name), f = { name, data: cut || !had ? new Uint8Array(0) : had, at: 0, dirty: !had || !!cut };
      f.size = f.data.length; const id = next++; open.set(id, f); v().setUint32(out, id, true); return OK; },
    fd_read(fd, iov, n, out) { const f = open.get(fd); if (!f) return BADF; const d = v(), m = u8(); let got = 0; for (let i = 0; i < n; i++) { const p = d.getUint32(iov + i * 8, true), k = Math.min(d.getUint32(iov + i * 8 + 4, true), f.size - f.at); if (k <= 0) break; m.set(f.data.subarray(f.at, f.at + k), p); f.at += k; got += k; } d.setUint32(out, got, true); return OK; },
    fd_write(fd, iov, n, out) {
      const d = v(), m = u8(); let put = 0; const f = open.get(fd); for (let i = 0; i < n; i++) { const p = d.getUint32(iov + i * 8, true), k = d.getUint32(iov + i * 8 + 4, true); put += k; if (fd === 1 || fd === 2) { line[fd] += str(p, k); continue; } if (!f) return BADF;
        if (f.at + k > f.data.length) { const b = new Uint8Array(Math.max(4096, (f.at + k) * 2)); b.set(f.data.subarray(0, f.size)); f.data = b; } f.data.set(m.subarray(p, p + k), f.at); f.at += k; f.size = Math.max(f.size, f.at); f.dirty = true; }
      if (fd < 3) { const parts = line[fd].split("\n"); line[fd] = parts.pop(); for (const s of parts) say(s); } d.setUint32(out, put, true); return OK; },
    fd_seek(fd, off, whence, out) { const f = open.get(fd); if (!f) return fd < 4 ? 70 : BADF; f.at = Math.max(0, Number(off) + (whence === 1 ? f.at : whence === 2 ? f.size : 0)); v().setBigUint64(out, BigInt(f.at), true); return OK; },
    fd_close(fd) { const f = open.get(fd); if (!f) return OK; open.delete(fd); if (f.dirty) { files.set(f.name, f.data.slice(0, f.size)); changed(f.name); } return OK; },
    path_unlink_file(a, p, n) { const k = str(p, n); if (!files.delete(k)) return NOENT; changed(k); return OK; }, path_remove_directory() { return NOENT; },
    path_rename(a, p, n, b, q, m) { const from = str(p, n), to = str(q, m); if (!files.has(from)) return NOENT; files.set(to, files.get(from)); files.delete(from); changed(to); changed(from); return OK; },
    clock_time_get(id, precision, out) { v().setBigUint64(out, BigInt(Math.floor((id === 0 ? Date.now() : performance.now()) * 1e6)), true); return OK; },
    proc_exit(code) { throw new Error("The game stopped (" + code + ")"); },
  };
  return { wasi, use(m) { mem = m; } };
}

// ---- a Web Worker: a second copy of the game that only ever does jobs ---------------------------------------------------------------
function worker() {
  let ex; onmessage = async (e) => {
    if (e.data.module) { const nothing = new Proxy({}, { get: () => () => 0 }), files = memoryFiles(new Map(), () => {}, (s) => console.log(s)); const imports = { wasi_snapshot_preview1: files.wasi, gl: {}, page: {} }; for (const i of WebAssembly.Module.imports(e.data.module)) if (i.module !== "wasi_snapshot_preview1") imports[i.module][i.name] = nothing.any; const it = await WebAssembly.instantiate(e.data.module, imports); ex = it.exports; files.use(ex.memory); ex._initialize(); postMessage({ ready: true }); return; }
    const job = new Uint8Array(e.data), p = ex.room(job.length); new Uint8Array(ex.memory.buffer).set(job, p); const q = ex.work(job.length), out = ex.memory.buffer.slice(q, q + ex.workSize()); postMessage(out, [out]);
  };
}

// ---- drawing -------------------------------------------------------------------------------------------------------------------------
function drawing(gl, mem) {
  const made = [null], free = []; const keep = (o) => { const i = free.length ? free.pop() : made.length; made[i] = o; return i; }, drop = (i) => { made[i] = null; free.push(i); }; const places = [];
  let U8, I32, F32, U32; const fresh = () => { const b = mem().buffer; if (!U8 || U8.buffer !== b) { U8 = new Uint8Array(b); I32 = new Int32Array(b); F32 = new Float32Array(b); U32 = new Uint32Array(b); } }; const dec = new TextDecoder();
  const cstr = (p) => { fresh(); let e = p; while (U8[e]) e++; return dec.decode(U8.slice(p, e)); }, many = (make) => (n, out) => { fresh(); for (let i = 0; i < n; i++) U32[(out >> 2) + i] = keep(make()); }, gone = (kill) => (n, p) => { fresh(); for (let i = 0; i < n; i++) { const k = U32[(p >> 2) + i]; if (k) { kill(made[k]); drop(k); } } }, log = (get) => (id, max, len, out) => { fresh(); const s = new TextEncoder().encode((get(made[id]) || "").slice(0, max - 1)); U8.set(s, out); U8[out + s.length] = 0; };
  return {
    glGenBuffers: many(() => gl.createBuffer()), glGenVertexArrays: many(() => gl.createVertexArray()), glGenTextures: many(() => gl.createTexture()), glGenFramebuffers: many(() => gl.createFramebuffer()), glDeleteBuffers: gone((b) => gl.deleteBuffer(b)), glDeleteVertexArrays: gone((b) => gl.deleteVertexArray(b)),
    glBindBuffer: (t, b) => gl.bindBuffer(t, made[b]), glBufferData: (t, n, p, use) => { fresh(); if (p) gl.bufferData(t, U8, use, p, n); else gl.bufferData(t, n, use); }, glBindBufferBase: (t, i, b) => gl.bindBufferBase(t, i, made[b]),
    glCreateShader: (t) => keep(gl.createShader(t)), glShaderSource: (s, n, src) => { fresh(); gl.shaderSource(made[s], cstr(U32[src >> 2])); }, glCompileShader: (s) => gl.compileShader(made[s]), glGetShaderiv: (s, what, out) => { const r = gl.getShaderParameter(made[s], what); fresh(); I32[out >> 2] = r; }, glGetShaderInfoLog: log((s) => gl.getShaderInfoLog(s)),
    glCreateProgram: () => keep(gl.createProgram()), glAttachShader: (p, s) => gl.attachShader(made[p], made[s]), glLinkProgram: (p) => gl.linkProgram(made[p]), glGetProgramiv: (p, what, out) => { const r = gl.getProgramParameter(made[p], what); fresh(); I32[out >> 2] = r; }, glGetProgramInfoLog: log((p) => gl.getProgramInfoLog(p)), glUseProgram: (p) => gl.useProgram(made[p]),
    glGetUniformLocation: (p, name) => { const l = gl.getUniformLocation(made[p], cstr(name)); if (!l) return -1; places.push(l); return places.length - 1; }, glGetUniformBlockIndex: (p, name) => gl.getUniformBlockIndex(made[p], cstr(name)), glUniformBlockBinding: (p, b, s) => gl.uniformBlockBinding(made[p], b, s), glUniform1i: (l, x) => gl.uniform1i(places[l], x),
    glUniformMatrix4fv: (l, n, flip, p) => { fresh(); gl.uniformMatrix4fv(places[l], false, F32, p >> 2, 16 * n); }, glUniform4fv: (l, n, p) => { fresh(); gl.uniform4fv(places[l], F32, p >> 2, 4 * n); },
    glBindVertexArray: (a) => gl.bindVertexArray(made[a]), glEnableVertexAttribArray: (i) => gl.enableVertexAttribArray(i), glVertexAttribPointer: (i, n, t, norm, stride, off) => gl.vertexAttribPointer(i, n, t, !!norm, stride, off),
    glBindTexture: (t, x) => gl.bindTexture(t, made[x]), glActiveTexture: (t) => gl.activeTexture(t), glTexParameteri: (t, what, x) => gl.texParameteri(t, what, x), glGenerateMipmap: (t) => gl.generateMipmap(t),
    glTexImage2D: (t, level, kind, w, h, border, form, type, p) => { fresh(); if (p) gl.texImage2D(t, level, kind, w, h, border, form, type, U8, p); else gl.texImage2D(t, level, kind, w, h, border, form, type, null); }, glTexImage3D: (t, level, kind, w, h, d, border, form, type, p) => { fresh(); gl.texImage3D(t, level, kind, w, h, d, border, form, type, U8, p); }, glTexSubImage3D: (t, level, x, y, z, w, h, d, form, type, p) => { fresh(); gl.texSubImage3D(t, level, x, y, z, w, h, d, form, type, U8, p); }, glDeleteShader: (s) => gl.deleteShader(made[s]),
    glBindFramebuffer: (t, f) => gl.bindFramebuffer(t, made[f]), glFramebufferTexture2D: (t, at, kind, x, level) => gl.framebufferTexture2D(t, at, kind, made[x], level), glCheckFramebufferStatus: (t) => gl.checkFramebufferStatus(t), glDrawBuffers: (n, p) => { fresh(); gl.drawBuffers(Array.from(U32.subarray(p >> 2, (p >> 2) + n))); }, glReadBuffer: (b) => gl.readBuffer(b),
    glViewport: (x, y, w, h) => gl.viewport(x, y, w, h), glClear: (m) => gl.clear(m), glClearColor: (r, g, b, a) => gl.clearColor(r, g, b, a), glEnable: (c) => gl.enable(c), glDisable: (c) => gl.disable(c), glDepthFunc: (f) => gl.depthFunc(f), glDepthMask: (on) => gl.depthMask(!!on), glBlendFuncSeparate: (a, b, c, d) => gl.blendFuncSeparate(a, b, c, d), glCullFace: (f) => gl.cullFace(f), glFrontFace: (f) => gl.frontFace(f), glPolygonOffset: (f, u) => gl.polygonOffset(f, u),
    glDrawElements: (m, n, t, off) => gl.drawElements(m, n, t, off), glDrawArrays: (m, first, n) => gl.drawArrays(m, first, n),
  };
}

// ---- saves: kept in this browser ----------------------------------------------------------------------------------------------------------
const store = {
  db: null, open() { return new Promise((done) => { try { const r = indexedDB.open("starkindler", 1); r.onupgradeneeded = () => r.result.createObjectStore("files"); r.onsuccess = () => { this.db = r.result; done(); }; r.onerror = () => done(); setTimeout(done, 1500); } catch { done(); } }); },
  all() { return new Promise((done) => { const m = new Map(); if (!this.db) return done(m); const c = this.db.transaction("files").objectStore("files").openCursor(); c.onsuccess = () => { const k = c.result; if (!k) return done(m); m.set(k.key, new Uint8Array(k.value)); k.continue(); }; c.onerror = () => done(m); }); },
  put(name, data) { if (!this.db) return; try { const s = this.db.transaction("files", "readwrite").objectStore("files"); if (data) { s.put(data, name); s.put(new TextEncoder().encode(String(Date.now())), "at " + name); } else { s.delete(name); s.delete("at " + name); } s.transaction.commit?.(); /* or it would wait for a quiet moment, and the page may close first */ } catch (e) { console.warn("could not keep", name, e); } },
  last(files, name) { // the page is closing: the database may not finish in time, so the journey under way also goes where writing is immediate
    const d = files.get(name); if (!d || d.length > 1.5e6) return; try { let s = ""; for (let i = 0; i < d.length; i += 8192) s += String.fromCharCode(...d.subarray(i, i + 8192)); localStorage.setItem("starkindler", JSON.stringify({ at: Date.now(), name, d: btoa(s) })); } catch {} },
  kept() { try { const q = JSON.parse(localStorage.getItem("starkindler") || "null"); if (q) q.name ||= "world.sav"; return q; } catch { return null; } }, // 1.4 had only the one
  gone(name) { try { if (this.kept()?.name === name) localStorage.removeItem("starkindler"); } catch {} }, // or a deleted journey would come back
  newer(files) { const q = this.kept(), at = q && files.get("at " + q.name); try { if (q && !(at && +new TextDecoder().decode(at) >= q.at)) files.set(q.name, Uint8Array.from(atob(q.d), (c) => c.charCodeAt(0))); } catch {} for (const k of [...files.keys()]) if (k.startsWith("at ")) files.delete(k); },
};

// A zip with one file in it, not compressed: the claude.ai viewer hands out zips but not .sav files. The game opens these as well (saves.cpp).
function zip(name, d) {
  let c = -1; for (const b of d) { c ^= b; for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xedb88320 : c >>> 1; } const crc = ~c >>> 0, n = new TextEncoder().encode(name), mid = 30 + n.length + d.length, now = new Date(), when = now.getHours() << 11 | now.getMinutes() << 5 | now.getSeconds() >> 1, day = (now.getFullYear() - 1980) << 9 | (now.getMonth() + 1) << 5 | now.getDate();
  const out = new Uint8Array(mid + 46 + n.length + 22), v = new DataView(out.buffer), put = (at, ...pairs) => { for (const [size, x] of pairs) { if (size === 2) v.setUint16(at, x, true); else v.setUint32(at, x, true); at += size; } return at; }, about = [[2, 20], [2, 0], [2, 0], [2, when], [2, day], [4, crc], [4, d.length], [4, d.length], [2, n.length], [2, 0]];
  out.set(n, put(0, [4, 0x04034b50], ...about)); out.set(d, 30 + n.length); out.set(n, put(mid, [4, 0x02014b50], [2, 0x0314], ...about, [2, 0], [2, 0], [2, 0], [4, 0x81a40000], [4, 0])); put(mid + 46 + n.length, [4, 0x06054b50], [2, 0], [2, 0], [2, 1], [2, 1], [4, 46 + n.length], [4, mid], [2, 0]); return out;
}

// ---- the page --------------------------------------------------------------------------------------------------------------------------------
const KEYS = { Backspace: 8, Tab: 9, Enter: 13, NumpadEnter: 13, Escape: 27, Space: 32, ShiftLeft: 128, ShiftRight: 128, ControlLeft: 129, ControlRight: 129, AltLeft: 130, AltRight: 130, MetaLeft: 131, MetaRight: 131, ArrowLeft: 132, ArrowRight: 133, ArrowUp: 134, ArrowDown: 135, Minus: 45, Equal: 61, BracketLeft: 91, BracketRight: 93, Quote: 39, Semicolon: 59, Backslash: 92, Comma: 44, Slash: 47, Period: 46, Backquote: 96 };
for (let i = 0; i < 26; i++) KEYS["Key" + String.fromCharCode(65 + i)] = 65 + i; for (let i = 0; i < 10; i++) KEYS["Digit" + i] = 48 + i; for (let i = 1; i <= 12; i++) KEYS["F" + i] = 135 + i;

// How many people play, and nothing about who: GoatCounter keeps no cookies and no addresses. Only at the game's own address, never in a copy of the page, and not in a browser that has once
// opened the page with #nocount behind it (#count takes that back). COUNTER is the name of the site at goatcounter.com; without one, nothing is counted.
const COUNTER = "starkindler";
function tally(back) {
  let off = !COUNTER || location.hostname !== "emkey1.github.io" || window !== window.top || navigator.webdriver; try { if (location.hash === "#nocount") localStorage.setItem("starkindler-nocount", "1"); if (location.hash === "#count") localStorage.removeItem("starkindler-nocount"); off ||= !!localStorage.getItem("starkindler-nocount"); } catch {}
  const tell = (what, event) => { if (off) return; const q = new URLSearchParams({ p: what, t: "Starkindler", rnd: Math.random().toString(36).slice(2, 8) }); if (event) q.set("e", "true"); else if (document.referrer) q.set("r", document.referrer); new Image().src = `https://${COUNTER}.goatcounter.com/count?${q}`; };
  let on = 0; const marks = [[600, "played-10-minutes"], [3600, "played-an-hour"]]; tell("/starkindler/");
  return (dt) => { if (!on) tell(back ? "play-again" : "play-first", true); on += dt; while (marks.length && on >= marks[0][0]) tell(marks.shift()[1], true); }; // called with every moment somebody is in a journey
}
async function main(wasm) {
  const $ = (id) => document.getElementById(id), canvas = $("view"), stop = (why, more) => { $("load").hidden = false; $("load").className = "bad"; $("say").textContent = why; $("more").textContent = more || ""; $("bar").hidden = true; };
  const has = (q) => matchMedia(`(any-pointer: ${q})`).matches; if (has("coarse") && !has("fine")) return stop("Starkindler needs a keyboard and a mouse or trackpad.", "Open this page on a computer to play."); // a phone, most likely
  const gl = canvas.getContext("webgl2", { alpha: false, antialias: false, depth: false, stencil: false, powerPreference: "high-performance" });
  if (!gl) return stop("This browser cannot draw the game.", "It needs WebGL 2. Any current Chrome, Edge, Firefox or Safari has it, unless graphics acceleration is turned off in the browser's settings.");
  if (!gl.getExtension("EXT_color_buffer_float") && !gl.getExtension("EXT_color_buffer_half_float")) return stop("This graphics chip cannot draw the game.", "It has no way to draw into half-float pictures, which the lighting needs.");
  canvas.addEventListener("webglcontextlost", (e) => { e.preventDefault(); if (ex) ex.keep(); dead = true; stop("The graphics chip was reset.", "Your game is saved. Reload the page to go on."); });
  const params = new URLSearchParams(location.search), said = [], say = (s) => { said.push(s); console.log(s); }; let ex, dead = false, want = false, locked = false, asked = 0; const lib = $("load"); await store.open(); const saved = await store.all(); store.newer(saved);
  let recent = ""; const files = memoryFiles(saved, (name) => {
    const d = saved.get(name); store.put(name, d); if (!/^world(-\d)?\.sav$/.test(name)) return; if (d) recent = name; else { store.gone(name); if (recent === name) recent = ""; }
    if (d && !store.asked && window === window.top && !/Firefox/.test(navigator.userAgent)) { store.asked = true; navigator.storage?.persist?.().catch(() => {}); } // please keep this; Firefox would ask the player, so there it stays as it is
  }, say);
  // Web Workers, if the page may have any; without them the game digs its chunks itself, a little each frame
  const crew = []; const cores = navigator.hardwareConcurrency || 4, most = params.has("workers") ? +params.get("workers") : Math.max(1, Math.min(4, cores - 2)); const module = await WebAssembly.compile(wasm);
  try { const url = URL.createObjectURL(new Blob([`"use strict";${memoryFiles}(${worker})();`], { type: "text/javascript" })); for (let i = 0; i < most; i++) { const w = { w: new Worker(url), busy: 0, ready: false }; w.w.onmessage = (e) => { if (e.data.ready) { w.ready = true; return; } w.busy--; if (dead) return; const a = new Uint8Array(e.data), p = ex.room(a.length); new Uint8Array(ex.memory.buffer).set(a, p); ex.answer(a.length); }; w.w.onerror = (e) => { say("worker: " + e.message); w.ready = false; ex?.lost(); }; w.w.postMessage({ module }); crew.push(w); } } catch (e) { say("no workers: " + e.message); }
  const page = {
    capture(on) { want = !!on; if (!want) { if (document.pointerLockElement) document.exitPointerLock(); $("hint").hidden = true; } else grab(); }, fullscreen() { wide = true; setTimeout(() => { if (wide) full(); }, 250); }, saves(p, n, q, m) { const t = (p, n) => new TextDecoder().decode(new Uint8Array(ex.memory.buffer, p, n)); shelf(t(p, n), t(q, m)); }, open() { if (navigator.userActivation?.isActive === false) shelf(recent, ""); else $("file").click(); }, quit() { ex.keep(); if (document.fullscreenElement) document.exitFullscreen(); }, seconds: () => performance.now() / 1000,
    workers: () => { let n = 0; for (const w of crew) n += w.ready; return n; },
    send(p, n) { const must = new Int32Array(ex.memory.buffer, p, 1)[0] === 2; let best = null; for (const w of crew) if (w.ready && (w.busy < 2 || must) && (!best || w.busy < best.busy)) best = w; if (!best) return 0; const job = ex.memory.buffer.slice(p, p + n); best.busy++; best.w.postMessage(job, [job]); return 1; },
  };
  const it = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: files.wasi, gl: drawing(gl, () => ex.memory), page }); ex = it.exports; files.use(ex.memory); ex._initialize(); ex.drawSetup();
  // size
  let cw = 0, ch = 0, cs = 0, fit = 1; const measure = () => { // the screens are laid out for 960 x 600 and up, as in the Mac version; in anything smaller all of it shrinks
    const wide = canvas.clientWidth, high = canvas.clientHeight, s = (window.devicePixelRatio || 1) * ex.renderScale(), w = Math.max(16, Math.round(wide * s)), h = Math.max(16, Math.round(high * s)); fit = Math.max(0.2, Math.min(1, wide / 960, high / 600));
    if (w !== cw || h !== ch || s * fit !== cs) { cw = canvas.width = w; ch = canvas.height = h; cs = s * fit; ex.resize(w, h, cs); } }; measure(); ex.start(); measure(); const played = tally([...saved.keys()].some((k) => k.startsWith("world")));
  // mouse and keys
  let wide = false; const full = () => { wide = false; if (document.fullscreenElement) document.exitFullscreen(); else { const p = document.documentElement.requestFullscreen?.(); p?.then(() => navigator.keyboard?.lock?.(["Escape"]).catch(() => {})).catch(() => {}); } };
  function grab() { if (!want || locked || !document.hasFocus()) return; const now = performance.now(); if (now - asked < 150) return; asked = now; try { const p = canvas.requestPointerLock(); p?.catch?.(() => {}); } catch {} }
  document.addEventListener("pointerlockchange", () => { const on = document.pointerLockElement === canvas; if (locked && !on && want) { ex.key(27, 1, 0); ex.key(27, 0, 0); } locked = on; ex.captured(on ? 1 : 0); $("hint").hidden = true; }); // the browser lets go of the mouse on Esc before the game hears of it, so tell it
  const at = (e) => { const r = canvas.getBoundingClientRect(); ex.move((e.clientX - r.left) / fit, (e.clientY - r.top) / fit, locked ? e.movementX : 0, locked ? e.movementY : 0); }; const B = [0, 2, 1]; // the page numbers the buttons left, middle, right
  canvas.addEventListener("mousemove", at); canvas.addEventListener("mousedown", (e) => { e.preventDefault(); canvas.focus(); wake(); if (want && !locked) { grab(); return; } at(e); if (e.button < 3) ex.button(B[e.button], 1); }); addEventListener("mouseup", (e) => { if (e.button < 3) ex.button(B[e.button], 0); if (wide) full(); if (want && !locked) grab(); }); canvas.addEventListener("contextmenu", (e) => e.preventDefault());
  canvas.addEventListener("wheel", (e) => { e.preventDefault(); const d = e.deltaMode ? -e.deltaY : Math.abs(e.deltaY) >= 80 ? -Math.sign(e.deltaY) : -e.deltaY * 0.05; ex.wheel(d); }, { passive: false });
  addEventListener("keydown", (e) => { const k = KEYS[e.code]; wake(); if (e.metaKey || $("saves").open) return; if (e.key.length === 1 && !e.repeat && !e.ctrlKey) ex.text(e.key.charCodeAt(0)); if (!k || k === 146 || k === 147) return; e.preventDefault(); ex.key(k, 1, e.repeat ? 1 : 0); }); // what a key writes counts even where its place is unknown: ? sits elsewhere on every keyboard
  addEventListener("keyup", (e) => { const k = KEYS[e.code]; if (k) ex.key(k, 0, 0); if (want && !locked) grab(); }); let away = false; addEventListener("blur", () => { away = true; ex.focus(0); }); addEventListener("focus", () => { away = false; ex.focus(1); }); document.addEventListener("visibilitychange", () => { if (document.hidden) { ex.focus(0); ex.keep(); store.last(saved, recent); } else ex.focus(document.hasFocus() ? 1 : 0); }); addEventListener("pagehide", () => { ex.keep(); store.last(saved, recent); }); ex.focus(1);
  // a game controller. The page can only ask how it stands, once a frame; after the mouse moves, the mouse counts again
  let padded = false, had = false; addEventListener("mousemove", () => { if (padded) { padded = false; canvas.style.cursor = ""; } });
  function pads() {
    let g = null; try { for (const q of navigator.getGamepads?.() ?? []) if (q?.connected && q.mapping === "standard") { g = q; break; } } catch {}
    if (!g || $("saves").open) { if (had) ex.pad(0, 0, 0, 0, 0, 0, 0, 0, 0); had = false; return; } had = true;
    const a = g.axes, b = g.buttons, v = (i) => b[i]?.value ?? 0; let bits = 0; [0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15].forEach((from, to) => { if (b[from]?.pressed) bits |= 1 << to; });
    if (!padded && (bits || v(6) > 0.4 || v(7) > 0.4 || a.some((x, i) => i < 4 && Math.abs(x) > 0.4))) { padded = true; canvas.style.cursor = "none"; wake(); }
    ex.pad(1, /054c|dualsense|dualshock|playstation/i.test(g.id) ? 1 : 0, bits, a[0] || 0, a[1] || 0, a[2] || 0, a[3] || 0, v(6), v(7));
  }
  // carrying a journey between here and the Mac: both versions use the same file
  let taking = "", called = "";
  function shelf(file, name) { ex.keep(); taking = file; called = ("Starkindler " + name).replace(/[^\w -]/g, "").trim(); $("which").textContent = name; $("tell").textContent = ""; $("out").disabled = !saved.has(file); if (!$("saves").open) $("saves").showModal(); }
  const bring = (d) => { let r = 0; if (d.length < 1e8) { const p = ex.room(d.length); new Uint8Array(ex.memory.buffer).set(d, p); r = ex.bring(d.length); } if (r === 1) { $("saves").close(); canvas.focus(); return; } $("tell").textContent = r === 2 ? "All six places are taken. Delete a journey first." : "That is not a Starkindler save, so nothing has changed."; };
  $("out").onclick = async () => {
    const d = saved.get(taking), tell = $("tell"), name = called + ".sav"; if (!d) return; let viewer = null; if (window.claude?.use) try { viewer = await window.claude.use("downloads"); } catch {}
    if (viewer) { try { await viewer.save({ filename: called + ".zip", data: zip(name, d) }); tell.textContent = `Saved as ${called}.zip, with your journey inside.`; } catch (e) { tell.textContent = e.code === "declined" ? "It was not saved." : "It could not be saved here. " + (e.message || ""); } return; }
    if (window.claude?.use) { tell.textContent = "Files cannot be saved from this view."; return; }
    const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([d], { type: "application/octet-stream" })); a.download = name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000); tell.textContent = `Saved as ${name} in your downloads.`;
  };
  $("in").onclick = () => $("file").click(); $("file").onchange = async (e) => { const f = e.target.files[0]; e.target.value = ""; if (f) bring(new Uint8Array(await f.arrayBuffer())); }; $("shut").onclick = () => { $("saves").close(); canvas.focus(); };
  $("week").hidden = !(/Safari\//.test(navigator.userAgent) && !/Chrom|Edg|Firefox|Android/.test(navigator.userAgent)); // Safari clears what a page has kept once a week goes by without a visit
  // sound: a little ahead of time, so that a slow frame does not leave a gap
  let ac = null, next = 0; const wake = () => { if (!ac) { try { ac = new AudioContext({ latencyHint: "interactive" }); } catch { ac = false; } } if (ac && ac.state === "suspended") ac.resume().catch(() => {}); };
  const hum = () => { if (!ac || ac.state !== "running") return; if (next < ac.currentTime) next = ac.currentTime + 0.03; while (next < ac.currentTime + 0.14) { const n = 1024, p = ex.sound(n, ac.sampleRate) >> 2, f = new Float32Array(ex.memory.buffer), b = ac.createBuffer(2, n, ac.sampleRate), l = b.getChannelData(0), r = b.getChannelData(1); for (let i = 0; i < n; i++) { l[i] = f[p + i * 2]; r[i] = f[p + i * 2 + 1]; } const s = ac.createBufferSource(); s.buffer = b; s.connect(ac.destination); s.start(next); next += n / ac.sampleRate; } };
  // and round we go
  const stats = { total: 0, frames: 0, cpu: 0, worst: 0, since: performance.now(), fps: 0, ms: 0, max: 0 }; let last = performance.now(); const turn = (now) => {
    if (dead) return; if (away && !$("saves").open && now - last < 60) return void requestAnimationFrame(turn); // easy on the battery while you are doing something else
    const dt = Math.min(0.1, Math.max(0.0005, (now - last) / 1000)); last = now; measure(); pads(); const t0 = performance.now(); try { ex.frame(dt); } catch (e) { dead = true; console.error(e); stop("The game ran into a problem and stopped.", String(e.message || e) + (said.length ? " · " + said.slice(-3).join(" · ") : "")); return; } if (ex.playing() & 1 && !away) played(dt); hum(); const t = performance.now() - t0; stats.total++; stats.frames++; stats.cpu += t; stats.worst = Math.max(stats.worst, dt * 1000);
    if (now - stats.since > 1000) { stats.fps = stats.frames * 1000 / (now - stats.since); stats.ms = stats.cpu / stats.frames; stats.max = stats.worst; stats.frames = stats.cpu = stats.worst = 0; stats.since = now; if (!$("fps").hidden) $("fps").textContent = `${stats.fps.toFixed(0)} frames a second, game ${stats.ms.toFixed(1)} ms, slowest ${stats.max.toFixed(0)} ms, ${cw}×${ch}, ${page.workers()} workers`; }
    if ($("share").hidden === (ex.playing() === 4)) $("share").hidden = !$("share").hidden; // on claude.ai the title screen carries the button that shares the page; anywhere else the tag stays empty
    $("hint").hidden = !(want && !locked && !padded && now - asked > 400 && document.hasFocus()); requestAnimationFrame(turn); };
  if (params.has("fps")) $("fps").hidden = false; addEventListener("keydown", (e) => { if (e.code === "F3") { $("fps").hidden = !$("fps").hidden; } }); lib.hidden = true; if (window === window.top) canvas.focus(); window.starkindler = { ex, stats, page, saved, crew, gl, get locked() { return locked; } }; requestAnimationFrame(turn);
}
