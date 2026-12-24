// Headless driver: plays the real game with scripted input and writes screenshots.
#include <sys/stat.h>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include "../src/game.h"
Platform gPlat; bool glInitHeadless(); void glReadBack(std::vector<uint8_t>&);
void platCapture(bool on) { gPlat.captured = on; } void platToggleFullscreen() {} void platQuit() { gPlat.quit = true; } void platSaves(const std::string&, const std::string&) {} void platOpenSave() {} static Update gUpdate; static std::vector<int> gActs; Update platUpdate() { return gUpdate; } void platUpdateDo(UpdateAct a) { gActs.push_back(a); if (a == UP_AUTO) gUpdate.automatic = !gUpdate.automatic; if (a == UP_SKIP) gUpdate.offer = false; }
static void shot(const std::string& name) { std::vector<uint8_t> p; glReadBack(p); mkdir("/tmp/shots", 0755); FILE* f = fopen(("/tmp/shots/" + name + ".ppm").c_str(), "wb"); fprintf(f, "P6\n%d %d\n255\n", gPlat.pxW, gPlat.pxH); for (size_t i = 0; i < p.size(); i += 4) fwrite(&p[i], 1, 3, f); fclose(f); printf("shot %s\n", name.c_str()); fflush(stdout); }
#include "script.inc"
int main(int c, char** v) {
    gPlat.pxW = 1280; gPlat.pxH = 800; mkdir("/tmp/sksave", 0755); gPlat.saveDir = getenv("SAVEDIR") ? getenv("SAVEDIR") : "/tmp/sksave"; if (!glInitHeadless()) { puts("no GL"); return 1; } Game::watch = true; // every test that takes a picture also checks that the words in it fit
    int r = script(c, v); fflush(stdout); std::_Exit(r);
}
