// The headless tests, compiled to WebAssembly: whatever the Mac version has to pass, the browser
// version has to pass too. Nothing is drawn; tests/web_tests.mjs runs it in Node.
#include <sys/stat.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include "../src/game.h"
#include "../src/jobs.h"
Platform gPlat; void platCapture(bool on) { gPlat.captured = on; } void platToggleFullscreen() {} void platQuit() { gPlat.quit = true; } void platSaves(const std::string&, const std::string&) {} void platOpenSave() {} static Update gUpdate; static std::vector<int> gActs; Update platUpdate() { return gUpdate; } void platUpdateDo(UpdateAct a) { gActs.push_back(a); if (a == UP_AUTO) gUpdate.automatic = !gUpdate.automatic; if (a == UP_SKIP) gUpdate.offer = false; }
static std::vector<std::vector<uint8_t>> post; static void serve(); // one make-believe Web Worker: it takes jobs as bytes and answers in bytes, a frame later
int platWorkers() { serve(); return 1; } bool platSend(const std::vector<uint8_t>& job) { if (post.size() > 1 && job[0] < JOB_CAMP) return false; post.push_back(job); return true; } double platSeconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
namespace gfx { // a graphics chip that says yes to everything
bool gSkipDraw = false; static uint32_t ids = 1; Buf newBuf(const void*, size_t n) { return n ? ids++ : 0; } void freeBuf(Buf) {} void setTerrainTex(int, int, const uint8_t*) {} void setUITex(int, int, int, const uint8_t*) {} bool traceReady(const uint8_t*, const uint8_t*) { return true; } bool traceWorks() { return true; } void traceChunk(int, int, const uint8_t*) {} void gathered(Target) {} bool begin(const Frame&) { return !gSkipDraw; } void target(Target) {} void shadowPart(int) {} void quads(Pipe, Buf, int, int, const DrawU&) {} void quadsTemp(Pipe, const void*, size_t, int, const DrawU&) {} void fullscreen(Pipe, const DrawU&, Target, Target, Target) {} void end() {} const char* deviceName() { return "none"; } void requestCapture() {} bool takeCapture(int&, int&, uint8_t*&) { return false; }
}
size_t glBufferBytes() { return 0; }
static void shot(const std::string&) {} void glReadBack(std::vector<uint8_t>& p) { p.assign((size_t)gPlat.pxW * (size_t)gPlat.pxH * 4, 0); } // so the test "pit", which looks at the picture, is for the Mac version only
#include "../headless/script.inc"
static void serve() {
    static bool busy = false; if (busy) return; busy = true; auto jobs = std::move(post); post.clear(); for (auto& j : jobs) { auto a = runJob(j.data(), j.size()); Unpack in{a.data(), a.data() + a.size()}; if (a[0] == JOB_CAMP) { in.get<int>(); campFound(in); } else if (a[0] == JOB_SITES) { in.get<int>(); sitesFound(in); } else if (g) g->world.receive(in); } busy = false;
}
extern "C" __attribute__((export_name("nap"), used)) void nap() { serve(); } // while the test sleeps, the worker gets on with it
int main(int c, char** v) { Game::watch = true; gPlat.pxW = 1280; gPlat.pxH = 800; gPlat.saveDir = "/save"; int r = script(c, v); fflush(stdout); return r; }
