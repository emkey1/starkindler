// Updates for the Mac app, from this project's releases on GitHub, with nothing but what every Mac has: curl fetches, hdiutil opens
// the disk image, codesign and spctl make sure that the app inside is Starkindler, signed by its maker and notarized by Apple, and
// ditto copies it. Nothing is touched until all of that is settled, and the old app stays if the last step goes wrong.
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <thread>
#include <vector>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#include "../src/devlog.h"
#include "../src/platform.h"
#include "../src/version.h"
#include "update.h"
extern char** environ;

static std::mutex gLock; static Update gUp; static UpdateSource gFrom; static std::string gUrl, gSkip; static double gBytes = 0; static long long gLast = 0; // under the lock
static std::atomic<bool> gBusy{false}, gAsked{false}, gCancel{false}, gDone{false}; // asked: somebody is waiting for the answer
static void now(Update::State s, const std::string& why = "") { std::lock_guard<std::mutex> l(gLock); gUp.state = s; gUp.error = why; gUp.part = 0; if (!why.empty()) devLog("update: " + why); }
static void nap(double s) { std::this_thread::sleep_for(std::chrono::duration<double>(s)); }
static bool begins(const std::string& s, const std::string& with) { return s.compare(0, with.size(), with) == 0; }

// ---- running the system's tools ------------------------------------------------------------------------------------------------------------
static pid_t launch(const std::vector<std::string>& a, int out = -1, bool stays = false) { // stays: it goes on after this app has quit
    std::vector<char*> v; for (auto& s : a) v.push_back(const_cast<char*>(s.c_str())); v.push_back(nullptr); posix_spawn_file_actions_t f; posix_spawn_file_actions_init(&f); posix_spawn_file_actions_addopen(&f, 0, "/dev/null", O_RDONLY, 0);
    if (out >= 0) posix_spawn_file_actions_adddup2(&f, out, 1); else posix_spawn_file_actions_addopen(&f, 1, "/dev/null", O_WRONLY, 0); posix_spawn_file_actions_addopen(&f, 2, "/dev/null", O_WRONLY, 0);
    posix_spawnattr_t at; posix_spawnattr_init(&at); if (stays) { posix_spawnattr_setflags(&at, POSIX_SPAWN_SETPGROUP); posix_spawnattr_setpgroup(&at, 0); }
    pid_t p = 0; int r = posix_spawn(&p, a[0].c_str(), &f, &at, v.data(), environ); posix_spawn_file_actions_destroy(&f); posix_spawnattr_destroy(&at); return r == 0 ? p : 0;
}
static int result(pid_t p, bool wait) { int st = 0; pid_t r; do r = waitpid(p, &st, wait ? 0 : WNOHANG); while (r < 0 && errno == EINTR); return r == 0 ? -1 : r == p && WIFEXITED(st) ? WEXITSTATUS(st) : 255; } // -1: still at it
static int run(std::vector<std::string> a, std::string* said = nullptr) {
    a[0] = gFrom.tools + a[0]; int fd[2] = {-1, -1}; if (said) { if (pipe(fd) != 0) return 255; fcntl(fd[0], F_SETFD, FD_CLOEXEC); fcntl(fd[1], F_SETFD, FD_CLOEXEC); } pid_t p = launch(a, fd[1]); if (said) close(fd[1]);
    if (said) { char b[4096]; ssize_t n; while (p && ((n = read(fd[0], b, sizeof b)) > 0 || (n < 0 && errno == EINTR))) if (n > 0 && said->size() < 4000000) said->append(b, (size_t)n); close(fd[0]); } return p ? result(p, true) : 255;
}
static void clear(const std::string& path) { if (path.size() > 8 && access(path.c_str(), F_OK) == 0) run({"/bin/rm", "-rf", path}); }

// ---- just enough JSON for what GitHub answers ------------------------------------------------------------------------------------------------
struct Json {
    char t = 0; std::string s; std::vector<std::pair<std::string, Json>> in; // t: { [ " 0 t f n, or 0 for something broken
    const Json* at(const char* k) const { for (auto& q : in) if (q.first == k) return &q.second; return nullptr; } std::string text(const char* k) const { const Json* q = at(k); return q && q->t == '"' ? q->s : ""; } bool yes(const char* k) const { const Json* q = at(k); return q && q->t == 't'; }
};
struct Reader {
    const char *p, *end; int deep = 0; bool ok = true;
    bool is(char c) { while (p < end && strchr(" \t\r\n", *p) && *p) p++; if (p < end && *p == c) { p++; return true; } return false; }
    static void put(std::string& s, unsigned c) { if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } else { s += (char)(0xF0 | c >> 18); s += (char)(0x80 | (c >> 12 & 63)); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } }
    unsigned hex() { unsigned v = 0; for (int i = 0; i < 4; i++) { char c = p < end ? *p++ : 'x'; int d = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; if (d < 0) { ok = false; return 0; } v = v * 16 + (unsigned)d; } return v; }
    std::string str() { std::string s; while (ok) { if (p >= end) { ok = false; break; } char c = *p++; if (c == '"') break; if (c != '\\') { s += c; continue; } char e = p < end ? *p++ : 0; if (e == 'u') { unsigned v = hex(); if (v >= 0xD800 && v < 0xDC00 && end - p > 6 && p[0] == '\\' && p[1] == 'u') { p += 2; unsigned w = hex(); v = 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00); } put(s, v); } else if (const char* k = e ? strchr("n\nt\tr\rb\bf\f", e) : nullptr) s += k[1]; else if (e) s += e; else ok = false; } return s; }
    Json value() {
        Json j; if (++deep > 60) ok = false; if (!ok) return j;
        if (is('{')) { j.t = '{'; if (!is('}')) { do { if (!is('"')) { ok = false; break; } std::string k = str(); if (!is(':')) { ok = false; break; } j.in.push_back({k, value()}); } while (ok && is(',')); if (ok && !is('}')) ok = false; } }
        else if (is('[')) { j.t = '['; if (!is(']')) { do j.in.push_back({"", value()}); while (ok && is(',')); if (ok && !is(']')) ok = false; } }
        else if (is('"')) { j.t = '"'; j.s = str(); }
        else { while (p < end && (isalnum((unsigned char)*p) || strchr("+-.", *p)) && *p) j.s += *p++; if (j.s.empty()) ok = false; else j.t = j.s == "true" ? 't' : j.s == "false" ? 'f' : j.s == "null" ? 'n' : '0'; }
        deep--; return j;
    }
};
static std::string plain(const std::string& md) { // the notes are written for a web page
    std::string o; bool start = true; for (size_t i = 0; i < md.size() && o.size() < 6000; i++) { char c = md[i]; if (c == '\n' && md.compare(i + 1, 2, "  ") == 0) { size_t k = md.find_first_not_of(' ', i + 1); if (k != std::string::npos && md[k] != '-' && md[k] != '\n') { o += ' '; i = k - 1; continue; } } if (c == '\r' || c == '`' || (c == '*' && i + 1 < md.size() && (md[i + 1] == '*' || (i && md[i - 1] == '*')))) continue; if (start && c == '#') { while (i + 1 < md.size() && (md[i + 1] == '#' || md[i + 1] == ' ')) i++; continue; } if (c == '[') { size_t a = md.find("](", i), b = a == std::string::npos ? a : md.find(')', a); if (b != std::string::npos && md.find('\n', i) > b) { o += md.substr(i + 1, a - i - 1); i = b; start = false; continue; } } start = c == '\n'; o += c; } return o;
}
static bool numbers(const std::string& v) { bool dot = true; for (char c : v) { if (c == '.') { if (dot) return false; dot = true; } else if (c >= '0' && c <= '9') dot = false; else return false; } return !dot && v.size() < 20; }
static bool newer(const std::string& a, const std::string& b) { const char *p = a.c_str(), *q = b.c_str(); while (*p || *q) { long x = strtol(p, const_cast<char**>(&p), 10), y = strtol(q, const_cast<char**>(&q), 10); if (x != y) return x > y; if (*p == '.') p++; else if (*p) break; if (*q == '.') q++; else if (*q) break; } return false; } // 1.10 comes after 1.9

// ---- looking -----------------------------------------------------------------------------------------------------------------------------------
static std::string notesFile() { return gPlat.saveDir + "/updates.txt"; }
static void remember() { std::lock_guard<std::mutex> l(gLock); if (FILE* f = fopen(notesFile().c_str(), "w")) { fprintf(f, "auto %d\nlast %lld\nskip %s\n", (int)gUp.automatic, gLast, gSkip.empty() ? "-" : gSkip.c_str()); fclose(f); } }
static std::vector<std::string> fetch(const std::string& url, std::vector<std::string> more) { std::vector<std::string> a = {"/usr/bin/curl", "-sSL", "-A", "Starkindler/" + gFrom.version, "--connect-timeout", "20"}; if (begins(url, "https:")) a.insert(a.end(), {"--proto", "=https", "--proto-redir", "=https"}); a.insert(a.end(), more.begin(), more.end()); a.push_back(url); return a; }
static void look() {
    now(Update::LOOKING); std::string s; int r = run(fetch(gFrom.api, {"--max-time", "30", "-H", "Accept: application/vnd.github+json", "-w", "\n%{http_code}"}), &s); size_t cut = s.rfind('\n'); int code = cut == std::string::npos ? 0 : atoi(s.c_str() + cut + 1); if (cut != std::string::npos) s.resize(cut);
    auto no = [&](const char* why) { bool a = gAsked; now(a ? Update::FAILED : Update::IDLE, a ? why : ""); }; if (r != 0) return no("GitHub could not be reached. Check your connection and try again."); if (code == 403 || code == 429) return no("GitHub has answered enough questions for now. Try again in an hour.");
    auto seen = [&] { { std::lock_guard<std::mutex> l(gLock); gLast = (long long)time(nullptr); } remember(); }; if (code == 404) { seen(); return now(Update::LATEST); } if (code != 200 && code != 0) return no("GitHub gave an answer that makes no sense. Try again later."); // 404: nothing released yet
    Reader in{s.data(), s.data() + s.size()}; Json j = in.value(); std::string v = j.text("tag_name"); if (!v.empty() && v[0] == 'v') v.erase(0, 1); if (!in.ok || !numbers(v)) return no("GitHub gave an answer that makes no sense. Try again later."); seen(); if (j.yes("draft") || j.yes("prerelease") || !newer(v, gFrom.version)) return now(Update::LATEST);
    std::string url; double size = 0; if (const Json* a = j.at("assets")) for (const char* pass : {"-", ""}) for (auto& q : a->in) if (url.empty() && q.second.text("name") == (*pass ? "Starkindler-" + v + ".dmg" : "Starkindler.dmg")) { url = q.second.text("browser_download_url"); const Json* n = q.second.at("size"); size = n ? atof(n->s.c_str()) : 0; }
    if (!begins(url, gFrom.files) || url.find("..") != std::string::npos) return no(("Version " + v + " is out, but its Mac download is not there yet. Try again later.").c_str());
    std::lock_guard<std::mutex> l(gLock); gUrl = url; gBytes = size; gUp.version = v; gUp.notes = plain(j.text("body")); gUp.offer = gAsked || v != gSkip; gUp.state = Update::NEWER; gUp.error.clear();
}

// ---- installing --------------------------------------------------------------------------------------------------------------------------------
static std::string thisApp() {
#ifdef __APPLE__
    char b[PATH_MAX], r[PATH_MAX]; uint32_t n = sizeof b; if (_NSGetExecutablePath(b, &n) != 0 || !realpath(b, r)) return ""; std::string s = r; size_t k = s.rfind("/Contents/MacOS/"); return k == std::string::npos ? "" : s.substr(0, k);
#else
    return "";
#endif
}
static bool genuine(const std::string& app, const std::string& version) { // ours, untouched, passed by Apple, and the version it was said to be
    std::string v; if (run({"/usr/bin/codesign", "--verify", "--deep", "--strict", "-R=" + gFrom.rule, app}) != 0 || (gFrom.gatekeeper && run({"/usr/sbin/spctl", "--assess", "--type", "execute", app}) != 0) || run({"/usr/libexec/PlistBuddy", "-c", "Print CFBundleShortVersionString", app + "/Contents/Info.plist"}, &v) != 0) return false; while (!v.empty() && v.back() == '\n') v.pop_back(); return v == version;
}
static bool swap(const std::string& fresh, const std::string& app, const std::string& old) {
#if defined(__APPLE__) && defined(RENAME_SWAP)
    if (renamex_np(fresh.c_str(), app.c_str(), RENAME_SWAP) == 0) { rename(fresh.c_str(), old.c_str()); return true; } // in one step, where the disk can do that
#endif
    if (rename(app.c_str(), old.c_str()) != 0) return false; if (rename(fresh.c_str(), app.c_str()) == 0) return true; rename(old.c_str(), app.c_str()); return false;
}
static void install() {
    std::string app = gFrom.app.empty() ? thisApp() : gFrom.app, url, version; double bytes; { std::lock_guard<std::mutex> l(gLock); url = gUrl; version = gUp.version; bytes = gBytes; } size_t cut = app.rfind('/'); std::string dir = cut == std::string::npos ? "" : app.substr(0, cut), fresh = dir + "/.Starkindler-new.app", old = dir + "/.Starkindler-old.app";
    if (app.size() < 5 || app.compare(app.size() - 4, 4, ".app") != 0 || dir.empty()) return now(Update::FAILED, "This copy is not an app that can replace itself."); if (begins(app, "/Volumes/") || app.find("/AppTranslocation/") != std::string::npos) return now(Update::FAILED, "Move Starkindler to your Applications folder and open it from there. Then it can update itself.");
    if (access(dir.c_str(), W_OK) != 0) return now(Update::FAILED, "You are not allowed to change " + dir + ", where Starkindler is.");
    const char* t = getenv("TMPDIR"); std::string tmp = std::string(t && *t ? t : "/tmp"); while (tmp.size() > 1 && tmp.back() == '/') tmp.pop_back(); tmp += "/starkindler-update-XXXXXX"; if (!mkdtemp(tmp.data())) return now(Update::FAILED, "There is no room for the download."); std::string dmg = tmp + "/new.dmg", disk = tmp + "/disk"; bool open = false;
    auto shut = [&] { if (open) for (int i = 0; i < 5 && run({"/usr/bin/hdiutil", "detach", i < 3 ? "-quiet" : "-force", disk}) != 0; i++) nap(0.5); open = false; }; auto end = [&](Update::State s, const std::string& why = "") { shut(); clear(fresh); clear(tmp); now(s, why); };
    now(Update::FETCHING); auto a = fetch(url, {"-f", "--retry", "2", "-o", dmg}); a[0] = gFrom.tools + a[0]; pid_t p = launch(a); int r = p ? -1 : 255; while (r < 0) { nap(0.1); r = result(p, false); struct stat st; if (bytes > 0 && stat(dmg.c_str(), &st) == 0) { std::lock_guard<std::mutex> l(gLock); gUp.part = (float)std::min(1.0, (double)st.st_size / bytes); } if (gCancel && r < 0) { kill(p, SIGTERM); result(p, true); return end(Update::NEWER); } }
    struct stat st; if (r != 0 || stat(dmg.c_str(), &st) != 0 || (bytes > 0 && (double)st.st_size != bytes)) return end(Update::FAILED, "The download did not finish. Check your connection and try again.");
    now(Update::CHECKING); mkdir(disk.c_str(), 0700); open = run({"/usr/bin/hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint", disk, dmg}) == 0; if (!open) return end(Update::FAILED, "The download could not be opened."); std::string in = disk + "/Starkindler.app"; if (!genuine(in, version)) return end(Update::FAILED, "The download is not what it should be, so it was thrown away. Nothing has changed."); if (gCancel) return end(Update::NEWER);
    now(Update::INSTALLING); clear(fresh); clear(old); if (run({"/usr/bin/ditto", in, fresh}) != 0) return end(Update::FAILED, "There was no room for the new version."); shut(); if (!genuine(fresh, version)) return end(Update::FAILED, "The new version did not copy as it should. Nothing has changed."); if (gCancel) return end(Update::NEWER);
    if (!swap(fresh, app, old)) return end(Update::FAILED, "The new version could not be put in place. Nothing has changed."); clear(tmp);
    launch({gFrom.tools + "/bin/sh", "-c", "while kill -0 \"$1\" 2>/dev/null; do sleep 0.2; done; rm -rf \"$2\" \"$3\"; exec \"$4\" \"$5\"", "sh", std::to_string(getpid()), old, fresh, gFrom.tools + "/usr/bin/open", app}, -1, true); now(Update::DONE); devLog("update: " + version + " is in place"); gDone = true;
}

// ---- what the game asks for ----------------------------------------------------------------------------------------------------------------------
static void work(void (*f)()) { if (gBusy.exchange(true)) return; gCancel = false; std::thread([=] { f(); gAsked = false; gBusy = false; }).detach(); }
Update platUpdate() { std::lock_guard<std::mutex> l(gLock); return gUp; }
void platUpdateDo(UpdateAct a) {
    switch (a) {
        case UP_LOOK: gAsked = true; work(look); break; case UP_INSTALL: { std::lock_guard<std::mutex> l(gLock); if (gUrl.empty() || (gUp.state != Update::NEWER && gUp.state != Update::FAILED)) return; } work(install); break; case UP_CANCEL: gCancel = true; break;
        case UP_SKIP: { std::lock_guard<std::mutex> l(gLock); gSkip = gUp.version; gUp.offer = false; } remember(); break; case UP_AUTO: { std::lock_guard<std::mutex> l(gLock); gUp.automatic = !gUp.automatic; } remember(); break;
    }
}
void updateStart(const UpdateSource& from) {
    { std::lock_guard<std::mutex> l(gLock); gFrom = from; if (gFrom.version.empty()) gFrom.version = GAME_VERSION; gUp = Update(); gUp.state = Update::IDLE; gLast = 0; gSkip.clear(); gDone = false; if (FILE* f = fopen(notesFile().c_str(), "r")) { int a = 1; char s[64] = ""; if (fscanf(f, "auto %d last %lld skip %63s", &a, &gLast, s) >= 1) gUp.automatic = a != 0; gSkip = s; fclose(f); } }
    std::thread([wait = from.wait] { nap(wait); bool due; { std::lock_guard<std::mutex> l(gLock); long long ago = (long long)time(nullptr) - gLast; due = gUp.automatic && gUp.state == Update::IDLE && (ago > 86400 || ago < 0); } if (due) work(look); }).detach();
}
bool updateDone() { return gDone; }
void updateStop() { gCancel = true; for (int i = 0; i < 80 && gBusy && platUpdate().state >= Update::FETCHING; i++) nap(0.1); }
