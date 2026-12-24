# Opens the browser version in Chrome and uses it the way a person would: clicks, keys, closing the
# tab, moving a save in and out.  python3 tests/web_page.py [page.html]   (needs playwright and Chrome)
import io, json, os, sys, time, tempfile, pathlib, zipfile
from playwright.sync_api import sync_playwright
root = pathlib.Path(__file__).resolve().parent.parent; page_file = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / "build/web/starkindler.html"; shots = pathlib.Path(os.environ.get("SHOTS", "/tmp/web")); shots.mkdir(exist_ok=True)
fails = 0
def check(ok, what):
    global fails; print(("ok   " if ok else "FAIL ") + what); fails += not ok
W, H = 1000, 640
with sync_playwright() as p:
    prof = tempfile.mkdtemp(); args = ["--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist", "--no-sandbox", "--autoplay-policy=user-gesture-required"]
    def start(query=""):
        c = p.chromium.launch_persistent_context(prof, executable_path=os.environ.get("CHROME", "/usr/bin/google-chrome"), args=args, viewport={"width": W, "height": H}, accept_downloads=True); g = c.pages[0]; bad = []
        g.on("console", lambda m: bad.append(m.text) if m.type == "error" else None); g.on("pageerror", lambda e: bad.append(str(e))); g.goto(page_file.as_uri() + query); g.wait_for_function("() => window.starkindler && starkindler.stats.total > 2", timeout=90000); time.sleep(1.5); return c, g, bad
    S = lambda g, js: g.evaluate("() => { const s = starkindler, ex = s.ex; return " + js + "; }")
    c, g, bad = start(); btn = lambda n: (W * 0.09 + 130, H * 0.5 + 23 + 58 * n)
    check(S(g, "ex.playing()") == 4, "the title shows"); g.screenshot(path=shots / "p_title.png"); check(S(g, "s.gl.getError()") == 0, "nothing the graphics chip objects to")
    g.mouse.click(*btn(0)); time.sleep(3); check(S(g, "ex.playing()") == 1, "New journey starts the intro"); g.keyboard.press("Space"); g.wait_for_function("() => starkindler.ex.playing() === 3", timeout=30000); time.sleep(4); check(S(g, "s.locked"), "the mouse is held while you play"); check(S(g, "s.page.workers()") >= 1, f"{S(g, 's.page.workers()')} Web Worker(s) digging")
    a = S(g, "(() => { const p = ex.sound(4096, 48000) >> 2, f = new Float32Array(ex.memory.buffer, p * 4, 8192); let e = 0; for (const v of f) e += v * v; return Math.sqrt(e / 8192); })()"); check(a > 0.0005, f"there is sound ({a:.4f})")
    g.mouse.move(600, 320); g.mouse.move(700, 320); g.keyboard.down("KeyW"); time.sleep(2.5); g.keyboard.up("KeyW"); g.mouse.down(); time.sleep(3); g.mouse.up(); g.screenshot(path=shots / "p_play.png"); check(S(g, "s.gl.getError()") == 0, "still nothing after walking and mining")
    g.keyboard.press("Tab"); time.sleep(1.5); check(not S(g, "s.locked") and S(g, "ex.playing()") == 1, "Tab opens the backpack and frees the mouse"); g.screenshot(path=shots / "p_pack.png"); g.keyboard.press("Tab"); time.sleep(1.5); check(S(g, "s.locked"), "and closing it holds the mouse again")
    g.evaluate("() => document.exitPointerLock()"); time.sleep(1.5); check(S(g, "ex.playing()") & 4, "letting go of the mouse, as Esc does, pauses"); g.screenshot(path=shots / "p_pause.png")
    x0, y0 = W / 2, H / 2 - 291 + 66; g.mouse.click(x0 + 90, y0 + 455); time.sleep(1.5); check(g.evaluate("() => document.getElementById('saves').open"), "Save file opens the panel"); g.screenshot(path=shots / "p_saves.png")
    with g.expect_download() as d: g.click("#out")
    out = pathlib.Path(d.value.path()).read_bytes(); check(d.value.suggested_filename == "world.sav" and len(out) > 500, f"the journey goes out as a file ({len(out)} bytes)"); g.click("#shut"); t0 = S(g, "s.saved.get('world.sav').length"); check(not bad, "no errors so far: " + "; ".join(bad)[:300]); g.goto("about:blank"); c.close()
    c, g, bad = start(); g.mouse.click(*btn(0)); time.sleep(4); check(S(g, "ex.playing()") & 1, "after closing the browser, Continue picks the journey up again")
    g.evaluate("() => document.exitPointerLock()"); time.sleep(1.5); g.mouse.click(x0 + 90, y0 + 455); time.sleep(1.2); g.set_input_files("#file", files=[{"name": "junk.sav", "mimeType": "application/octet-stream", "buffer": b"this is not a save"}]); time.sleep(1.5); check("not a Starkindler save" in g.inner_text("#tell"), "a file that is no save is refused: " + g.inner_text("#tell"))
    z = io.BytesIO(); zf = zipfile.ZipFile(z, "w"); zf.writestr("world.sav", pathlib.Path(os.environ["SAVE"]).read_bytes() if "SAVE" in os.environ else out); zf.close(); is_open = lambda: g.evaluate("() => document.getElementById('saves').open"); lum = lambda: S(g, "s.saved.get('world.sav').length")
    g.set_input_files("#file", files=[{"name": "Starkindler save.zip", "mimeType": "application/zip", "buffer": z.getvalue()}]); time.sleep(4); check(not is_open() and S(g, "ex.playing()") & 1 and S(g, "s.saved.has('world.sav.old')"), "a save in a zip opens, and the journey before it is kept"); g.mouse.click(500, 300); time.sleep(3); g.screenshot(path=shots / "p_native.png"); check(S(g, "s.gl.getError()") == 0, "and draws")
    g.evaluate("() => document.exitPointerLock()"); time.sleep(1.5); g.mouse.click(x0 + 90, y0 + 455); time.sleep(1.2); g.click("#back"); time.sleep(4); check(not is_open() and S(g, "ex.playing()") & 1, "going back to the journey before works too")
    g.set_viewport_size({"width": 1280, "height": 720}); time.sleep(1.5); check(S(g, "document.getElementById('view').width") == 1280, "the picture follows the window"); g.set_viewport_size({"width": 640, "height": 420}); time.sleep(1.5); g.evaluate("() => document.exitPointerLock()"); time.sleep(1); k = min(640 / 960, 420 / 600); check(S(g, "ex.playing()") & 4, "paused"); g.mouse.click(320, 210 + (-291 + 66 + 26) * k); time.sleep(1.5); g.screenshot(path=shots / "p_tiny.png"); check(S(g, "ex.playing()") == 3, "in a tiny window everything shrinks, and the buttons still work")
    check(not bad, "no errors: " + "; ".join(bad)[:300]); c.close()
    c, g, bad = start("?workers=0"); check(S(g, "s.page.workers()") == 0, "it also runs without Web Workers"); g.mouse.click(*btn(0)); time.sleep(6); check(S(g, "ex.playing()") & 1 and not bad, "and plays: " + "; ".join(bad)[:200]); g.screenshot(path=shots / "p_alone.png"); c.close()
with sync_playwright() as p:
    b = p.chromium.launch(executable_path=os.environ.get("CHROME", "/usr/bin/google-chrome"), args=args); g = b.new_context(**p.devices["iPhone 14"]).new_page(); g.goto(page_file.as_uri()); time.sleep(2); check("keyboard and a mouse" in g.inner_text("#say"), "a phone is told what the game needs"); b.close()
print("PAGE TEST " + ("FAILED" if fails else "PASSED") + f": {fails} failures"); sys.exit(1 if fails else 0)
