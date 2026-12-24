# Puts the game, its script and its page into one file.
import base64, re, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
wasm = (root / "build/web/starkindler.wasm").read_bytes(); page = (root / "web/index.html").read_text(); script = (root / "web/page.js").read_text()
version = re.search(r'GAME_VERSION "([0-9.]+)"', (root / "src/version.h").read_text()).group(1)
out = page.replace("/*VERSION*/", version).replace("/*SCRIPT*/", script).replace("/*WASM*/", base64.b64encode(wasm).decode())
(root / "build/web/starkindler.html").write_text(out)
print(f"starkindler.html, version {version}: game {len(wasm) / 1e6:.2f} MB, page {len(out) / 1e6:.2f} MB")
