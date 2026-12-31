// The browser's side of platform.h. The page (page.js) calls what is marked OUT, and the game
// reaches the page through what is marked JS. The same file runs inside the Web Workers, which
// only ever call room() and work().
#include <cstring>
#include "../src/devlog.h"
#include "../src/game.h"
#include "../src/jobs.h"
#include "../src/platform.h"
#define JS(name) __attribute__((import_module("page"), import_name(#name)))
#define OUT(name) __attribute__((export_name(#name), used))
extern "C" {
JS(capture) void pageCapture(int on);
JS(fullscreen) void pageFullscreen();
JS(quit) void pageQuit();
JS(saves) void pageSaves(const char* file, int n, const char* name, int m);
JS(open) void pageOpen();
JS(workers) int pageWorkers();
JS(send) int pageSend(const void* p, int n);
JS(seconds) double pageSeconds();
}

Platform gPlat; static Input gIn; extern Game* G; static bool started = false; static std::vector<uint8_t> box, reply;
void platCapture(bool on) { static int was = -1; if (was != (int)on) { was = on; pageCapture(on); } }
void platToggleFullscreen() { pageFullscreen(); }
void platQuit() { pageQuit(); }
void platSaves(const std::string& file, const std::string& name) { std::string f = file.substr(file.rfind('/') + 1); pageSaves(f.data(), (int)f.size(), name.data(), (int)name.size()); }
void platOpenSave() { pageOpen(); }
Update platUpdate() { return {}; } // opening the page is all it takes
void platUpdateDo(UpdateAct) {}
int platWorkers() { return pageWorkers(); }
bool platSend(const std::vector<uint8_t>& job) { return pageSend(job.data(), (int)job.size()) != 0; }
double platSeconds() { return pageSeconds(); }

extern "C" {
OUT(resize) void resize(int w, int h, float scale) { gPlat.pxW = w; gPlat.pxH = h; gPlat.scale = scale; }
OUT(renderScale) float renderScale() { return gPlat.renderScale; }
OUT(start) void start() { gPlat.saveDir = "/save"; gPlat.web = true; appInit(); started = true; }
OUT(frame) void frame(double dt) { appFrame(dt, gIn); gIn.endFrame(); }
OUT(key) void key(int k, int down, int repeat) { if (k <= 0 || k >= K_COUNT) return; if (down && !repeat) gIn.pressed[k] = true; gIn.down[k] = down != 0; }
OUT(pad) void pad(int on, int kind, int buttons, float lx, float ly, float rx, float ry, float lt, float rt) { Gamepad p; if (on) { p.on = true; p.kind = kind; p.buttons = (uint32_t)buttons; p.lx = lx; p.ly = -ly; p.rx = rx; p.ry = -ry; p.lt = lt; p.rt = rt; } gPlat.pad = p; }
OUT(text) void text(int c) { if (c >= 32 && c < 127) gIn.text.push_back((char)c); }
OUT(move) void move(float x, float y, float dx, float dy) { gIn.mx = x; gIn.my = y; gIn.dx += dx; gIn.dy += dy; }
OUT(button) void button(int b, int down) { if (b < 0 || b > 2) return; if (down) { gIn.mdown[b] = gIn.mpressed[b] = true; } else { gIn.mdown[b] = false; gIn.mreleased[b] = true; } }
OUT(wheel) void wheel(float d) { gIn.wheel += d; }
OUT(focus) void focus(int on) { gPlat.focused = on != 0; if (!on) gIn.releaseAll(); }
OUT(captured) void captured(int on) { gPlat.captured = on != 0; }
OUT(keep) void keep() { if (started && G) { G->save(); G->prefs(true); } }                    // the page may be about to go away
OUT(bring) int bring(int n) { return started && G ? appBring(box.data(), std::min((size_t)n, box.size())) : 0; } // a save from elsewhere, put in room()
OUT(playing) int playing() { return started && G ? (G->started ? 1 : 0) | (G->screen == UI_NONE ? 2 : 0) | (G->screen == UI_PAUSE || G->screen == UI_TITLE ? 4 : 0) : 0; }
OUT(sound) float* sound(int frames, int rate) { static std::vector<float> b; b.resize((size_t)frames * 2); appAudio(b.data(), frames, rate); return b.data(); }
OUT(room) uint8_t* room(int n) { box.resize((size_t)n); return box.data(); }                     // where the page puts a job or an answer
OUT(work) const uint8_t* work(int n) { reply = runJob(box.data(), (size_t)n); return reply.data(); } // in a worker
OUT(workSize) int workSize() { return (int)reply.size(); }
OUT(lost) void lost() { if (G) G->world.retry(); }                                               // a worker died with jobs in hand
OUT(answer) void answer(int n) { Unpack in{box.data(), box.data() + n}; int kind = -1; if (n >= 4) memcpy(&kind, box.data(), 4); if (kind == JOB_CAMP) { in.get<int>(); campFound(in); } else if (kind == JOB_SITES) { in.get<int>(); sitesFound(in); } else if (G) G->world.receive(in); }
}
