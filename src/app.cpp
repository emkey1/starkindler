// Glue between the platform layer and the game, plus the optional play-test log.
#include <cstdio>
#include <cstdlib>
#include <thread>
#include "devlog.h"
#include "game.h"
Game* G; static double acc = 0, worst = 0, sinceCap = 0; static int frames = 0, caps = 0;
void appInit() { devLog(std::string("device ") + gfx::deviceName() + "  " + std::to_string(gPlat.pxW) + "x" + std::to_string(gPlat.pxH)); G = new Game; }
void appFrame(double dt, Input& in) {
    bool log = devLogOn(); sinceCap += dt; if (log && ((caps < 3 && sinceCap > 6) || sinceCap > 45) && caps < 40) { gfx::requestCapture(); sinceCap = 0; } if (in.pressed[K_F11]) platToggleFullscreen();
    G->frame(dt, in);
    if (!log) return;
#ifndef __wasm__
    int w, h; uint8_t* px; if (gfx::takeCapture(w, h, px)) { char n[32]; snprintf(n, 32, "frame%02d.png", caps++); std::thread([=, name = std::string(n)] { devImage(name.c_str(), w, h, px); free(px); }).detach(); return; } // written off the main thread so it never costs a frame
#endif
    acc += dt; frames++; worst = std::max(worst, dt); if (acc >= 5) { char b[256]; snprintf(b, 256, "fps %.1f worst %.1f ms  chunks %d  screen %d  sys %d planet %s  pos %.0f %.0f %.0f  hp %.0f  mobs %zu  t %.0f  rays %d%s", frames / acc, worst * 1000, G->world.meshed, (int)G->screen, G->curSys, G->planet.name.c_str(), G->pl.pos.x, G->pl.pos.y, G->pl.pos.z, G->pl.hp, G->mobs.size(), G->playTime, gPlat.trace, gfx::traceWorks() ? "" : " cannot be done"); devLog(b); acc = 0; frames = 0; worst = 0; }
}
void appAudio(float* o, int n, int r) { audioMix(o, n, r); }
int appBring(const uint8_t* d, size_t n) { int r = G->bringIn(d, n); if (r != Game::OPENED) G->tell(r == Game::NO_ROOM ? "All six places are taken. Delete a journey first." : "That is not a Starkindler save, so nothing has changed."); return r; }
void appOpenSave(const char* path) {
    std::vector<uint8_t> d; if (FILE* f = fopen(path, "rb")) { uint8_t b[65536]; size_t n; while (d.size() < 100000000 && (n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f); } appBring(d.data(), d.size());
}
void appUpdates() { G->updates(); }
std::string appSaveFile() { if (G->started) G->save(); return Game::placeOf(G->started && !G->tryOut ? G->journey : std::max(1, G->latest())); }
void appShutdown() { G->save(); G->prefs(true); devLog("quit"); std::_Exit(0); }
