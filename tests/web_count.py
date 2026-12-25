# What the page tells GoatCounter, and when it keeps quiet. Nothing leaves this machine: a stand-in answers for both addresses.
# python3 tests/web_count.py   (needs playwright and Chrome, and ./build_web.sh first)
import os, pathlib, re, sys, tempfile
from urllib.parse import urlparse, parse_qs
from playwright.sync_api import sync_playwright
page = (pathlib.Path(__file__).resolve().parent.parent / "build/web/starkindler.html").read_text(); HOME = "https://emkey1.github.io/starkindler/"; fails = 0
def swap(t, a, b): out, n = re.subn(a, lambda m: b, t); assert n == 1, a; return out
def body(name): return swap(swap(swap(page, r'const COUNTER = "\w*"', f'const COUNTER = "{name}"'), r"\[600, ", "[4, "), r"\[3600, ", "[6, ") # ten minutes go by in four seconds
def visit(prof, url, name="test", human=True, play=False):
    seen = []; args = ["--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist", "--no-sandbox"]
    def answer(r):
        q = urlparse(r.request.url)
        if q.hostname in ("emkey1.github.io", "example.org"): return r.fulfill(status=200, content_type="text/html", body=body(name))
        if q.hostname.endswith("goatcounter.com"): k = parse_qs(q.query); seen.append((q.hostname, k["p"][0], "e" in k))
        r.fulfill(status=200, content_type="image/gif", body=b"GIF89a")
    with sync_playwright() as p:
        c = p.chromium.launch_persistent_context(prof, executable_path=os.environ.get("CHROME", "/usr/bin/google-chrome"), args=args, viewport={"width": 1000, "height": 640}); g = c.pages[0]
        if human: g.add_init_script("Object.defineProperty(Navigator.prototype, 'webdriver', { get: () => false })")
        c.route("**/*", answer); g.goto(url); g.wait_for_function("() => window.starkindler && starkindler.stats.total > 3", timeout=60000); g.wait_for_timeout(1500)
        if play: g.mouse.click(220, 343); g.wait_for_timeout(3000); g.keyboard.press("Space"); g.wait_for_timeout(20000); g.evaluate("() => starkindler.ex.keep()"); g.wait_for_timeout(1500)
        c.close()
    return seen
def check(got, want, what):
    global fails; ok = got == [("test.goatcounter.com", w, w[0] != "/") for w in want]; fails += not ok; print(("ok   " if ok else "FAIL ") + what + ("" if ok else f": {got}"))
one = tempfile.mkdtemp(); new = tempfile.mkdtemp
check(visit(one, HOME, play=True), ["/starkindler/", "play-first", "played-10-minutes", "played-an-hour"], "opened, started, ten minutes, an hour, once each")
check(visit(one, HOME, play=True), ["/starkindler/", "play-again", "played-10-minutes", "played-an-hour"], "somebody who comes back")
check(visit(one, HOME + "#nocount"), [], "#nocount leaves this browser out"); check(visit(one, HOME), [], "and the next time too"); check(visit(one, HOME + "#count"), ["/starkindler/"], "until #count")
check(visit(new(), "https://example.org/"), [], "a copy somewhere else says nothing"); check(visit(new(), HOME, human=False), [], "nor does a robot"); check(visit(new(), HOME, name=""), [], "and without a name nothing is counted")
print("COUNT TEST " + ("FAILED" if fails else "PASSED")); sys.exit(1 if fails else 0)
