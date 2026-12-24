// Drives the Mac app's updater for tests/update_test.sh, which sets the scene and looks at what is left afterwards.
//   update_test quiet|look [install] [cancel] [quit] [skip] [auto]      with the scene in the environment
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include "../mac/update.h"
#include "../src/platform.h"
Platform gPlat;
void devLogInit(const std::string&) {}
void devLog(const std::string&) {}
static std::string env(const char* n, const std::string& other) { const char* v = getenv(n); return v ? v : other; }
static const char* NAME[] = {"never", "idle", "looking", "latest", "newer", "failed", "fetching", "checking", "installing", "done"};
int main(int n, char** v) {
    gPlat.saveDir = env("SAVE", "."); UpdateSource u; u.tools = env("TOOLS", ""); u.api = env("API", u.api); u.files = env("FILES", u.files); u.rule = env("RULE", u.rule); u.gatekeeper = env("GATE", "1") == "1"; u.app = env("APP", ""); u.version = env("HAVE", "1.5"); u.wait = 0.05; bool quiet = n > 1 && !strcmp(v[1], "quiet"); if (!quiet) u.wait = 3600;
    int was = -1; float part = 0; auto tell = [&] { Update s = platUpdate(); if (s.state == was) { part = std::max(part, s.part); return s; } if (was == Update::FETCHING) printf("part %.2f\n", part); was = s.state; printf("%s%s%s\n", NAME[s.state], s.error.empty() ? "" : ": ", s.error.c_str()); fflush(stdout); return s; };
    auto settle = [&](double most) { for (int i = 0; i < most * 200; i++) { Update s = tell(); if (s.state != Update::LOOKING && s.state < Update::FETCHING && i > 60) break; if (updateDone()) break; usleep(5000); } return tell(); };
    updateStart(u); if (!quiet) platUpdateDo(UP_LOOK); Update s = settle(20);
    for (int i = 2; i < n; i++) {
        std::string a = v[i]; if (a == "look") platUpdateDo(UP_LOOK); if (a == "skip") platUpdateDo(UP_SKIP); if (a == "auto") platUpdateDo(UP_AUTO);
        if (a == "install" || a == "cancel" || a == "quit") { platUpdateDo(UP_INSTALL); if (a == "cancel") { usleep(600000); tell(); platUpdateDo(UP_CANCEL); } if (a == "quit") { usleep(600000); tell(); updateStop(); break; } } s = settle(120);
    }
    s = tell(); printf("version %s offer %d auto %d\nnotes %s\n", s.version.c_str(), s.offer, s.automatic, s.notes.c_str()); fflush(stdout); _exit(0); // as the app quits
}
