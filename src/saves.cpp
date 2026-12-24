// Saving and loading, and carrying a journey from the Mac to the browser and back: both write the same file.
#include <cmath>
#include <cstdio>
#include <cstring>
#include "game.h"

namespace {
struct Wr { FILE* f; bool ok = true; static constexpr bool reading = false; void raw(void* p, size_t n) { ok &= fwrite(p, 1, n, f) == n; } };
struct Rd { FILE* f; bool ok = true; static constexpr bool reading = true; void raw(void* p, size_t n) { if (ok && fread(p, 1, n, f) != n) { ok = false; memset(p, 0, n); } } };
template <class F, class T> void io(F& f, T& v) { f.raw(&v, sizeof v); }
template <class F> void io(F& f, bool& v) { uint8_t b = v; f.raw(&b, 1); v = b != 0; }
static void tidy(bool& v) { uint8_t b; memcpy(&b, &v, 1); v = b != 0; }
template <class F> void ioS(F& f, std::string& s) { uint32_t n = (uint32_t)s.size(); io(f, n); if (n > 4096) { f.ok = false; return; } s.resize(n); if (n) f.raw(s.data(), n); }
template <class F, class T, class G> void ioV(F& f, std::vector<T>& v, G g) { uint32_t n = (uint32_t)v.size(); io(f, n); if (n > 100000) { f.ok = false; return; } v.resize(n); for (auto& e : v) g(e); }
}
template <class F> void Game::serialize(F& f) {
    uint32_t magic = 0x534B3031; io(f, magic); if (magic != 0x534B3031) { f.ok = false; return; } io(f, seed); io(f, time); io(f, tod); io(f, playTime); io(f, curSys); io(f, curPlanet); io(f, inSpace); io(f, aboard); { int m = mode; io(f, m); mode = (ShipMode)clampi(m, 0, 2); } io(f, ship); if (F::reading) { tidy(ship.boost); tidy(ship.ok); }
    io(f, pl.pos); io(f, pl.yaw); io(f, pl.pitch); io(f, pl.hp); io(f, pl.suit); io(f, pl.inv); io(f, pl.sel); io(f, pl.lamp); io(f, vault); io(f, tech); if (F::reading) for (bool& t : tech) tidy(t); io(f, lumen); io(f, cycle); io(f, cycleT); io(f, stat); io(f, everLit); io(f, firstRaid); io(f, won);
    if (F::reading) makeGalaxy(); for (auto& s : stars) { io(f, s.visited); io(f, s.known); io(f, s.lit); io(f, s.hush); io(f, s.raids); }
    ioV(f, posts, [&](Outpost& o) { io(f, o.sys); io(f, o.planet); io(f, o.spire); io(f, o.kindled); io(f, o.hp); ioS(f, o.name); ioV(f, o.m, [&](Mach& m) { io(f, m); }); if (F::reading) refreshPost(o); });
    ioV(f, codex, [&](Log& l) { ioS(f, l.cat); ioS(f, l.name); ioS(f, l.text); }); uint32_t n = (uint32_t)discovered.size(); io(f, n); if (F::reading) { discovered.clear(); for (uint32_t i = 0; i < n && f.ok; i++) { uint32_t k = 0; float v = 0; io(f, k); io(f, v); discovered[k] = v; } } else for (auto& d : discovered) { uint32_t k = d.first; float v = d.second; io(f, k); io(f, v); }
    n = (uint32_t)saved.size(); io(f, n); auto edits = [&](Edits& e) { uint32_t c = (uint32_t)e.size(); io(f, c); if (F::reading) for (uint32_t i = 0; i < c && f.ok; i++) { int ci = 0; uint32_t m = 0; io(f, ci); io(f, m); if (ci < 0 || ci >= NC * NC) { f.ok = false; break; } auto& q = e[ci]; for (uint32_t k = 0; k < m && f.ok; k++) { uint16_t a = 0; uint8_t b = 0; io(f, a); io(f, b); if (a >= CS * CS * WH || b >= B_COUNT) f.ok = false; else q[a] = b; } } else for (auto& x : e) { int ci = x.first; uint32_t m = (uint32_t)x.second.size(); io(f, ci); io(f, m); for (auto& y : x.second) { uint16_t a = y.first; uint8_t b = y.second; io(f, a); io(f, b); } } };
    if (F::reading) { saved.clear(); for (uint32_t i = 0; i < n && f.ok; i++) { uint32_t k = 0; io(f, k); edits(saved[k]); } } else for (auto& s : saved) { uint32_t k = s.first; io(f, k); edits(s.second); }
}
// Everything 1.1 added sits after the old data, so older saves still load and older versions ignore it.
void Game::clearExtras() { seen.clear(); wayOn = homeSet = petHave = riding = false; rideY = 0; mealT = 0; bases.clear(); paint = 0; hull = 0; caps.clear(); capSel = -1; course = trip = -1; aimStar = -1; hullHp = 100; hullT = 99; hullCd = heat = 0; knock = {}; warpT = 0; sosWho = sosKind = -1; shellFor = 0; dockT = launchT = 0; creative = flying = false; job = Errand(); starT = 200; fallT = fallenT = 0; sold.clear(); mapDirty = true; tradePoi = -1; }
template <class F> void Game::extrasIO(F& f) {
    io(f, wayOn); io(f, way); io(f, wayWorld); io(f, homeSet); io(f, homeSys); io(f, homePlanet); io(f, homePos); io(f, petHave); io(f, petSeed); io(f, petBiome); io(f, petKind); io(f, petSize);
    uint32_t n = (uint32_t)seen.size(); io(f, n); if (F::reading) { seen.clear(); for (uint32_t i = 0; i < n && f.ok; i++) { uint32_t k = 0; io(f, k); io(f, seen[k]); } if (petHave) { if (petBiome < 0 || petBiome >= BIOME_COUNT) { petHave = false; return; } Planet p = makePlanet(petSeed, (Biome)petBiome); if (petKind >= 0 && petKind < (int)p.fauna.size()) petSp = p.fauna[(size_t)petKind]; else petHave = false; } } else for (auto& s : seen) { uint32_t k = s.first; io(f, k); io(f, s.second); }
}
template <class F> void Game::basesIO(F& f, bool bays) { io(f, paint); if (paint < 0 || paint >= PAINT_N) paint = 0; ioV(f, bases, [&](OwnBase& b) { io(f, b.sys); io(f, b.pos); io(f, b.seed); ioS(f, b.name); if (bays) io(f, b.bays); }); }
// 1.3: the star you chose, your ship, and your captains
template <class F> void Game::crewIO(F& f) {
    int N = (int)stars.size(); auto ok = [&](int i, int lo) { return i >= lo && i < N; }; io(f, course); if (course >= N) course = -1; io(f, trip); if (trip >= N) trip = -1; io(f, hull); hull = clampi(hull, 0, HULL_N - 1);
    ioV(f, caps, [&](Captain& c) { ioS(f, c.name); io(f, c.seed); io(f, c.trait); io(f, c.rank); io(f, c.paint); io(f, c.home); io(f, c.target); io(f, c.order); io(f, c.state); io(f, c.trips); io(f, c.paid); io(f, c.t); io(f, c.span); io(f, c.risk); io(f, c.failed); io(f, c.hurt); ioV(f, c.way, [&](int& k) { io(f, k); if (F::reading) k = clampi(k, 0, N - 1); }); if (F::reading) { c.trait = clampi(c.trait, 0, TRAIT_N - 1); c.paint = clampi(c.paint, 0, PAINT_N - 1); c.order = clampi(c.order, 0, ORDER_N - 1); if (!ok(c.home, 0)) c.home = 1; if (!ok(c.target, 0) && c.state != CA_IDLE && c.state != CA_REPAIR) { c.state = CA_IDLE; c.order = 0; c.target = -1; } } });
}
static std::string savePath() { return gPlat.saveDir + "/world.sav"; }
bool Game::hasSave() const { FILE* f = fopen(savePath().c_str(), "rb"); if (!f) return false; fclose(f); return true; }
enum : uint32_t { SAVE_MARK = 0x534B3031, T_TUTORIAL = 0x54555431, T_EXTRAS = 0x45583131, T_ERRAND = 0x4A4F4231, T_MODE = 0x4D4F4445, T_BASES_OLD = 0x42415345, T_BASES = 0x42415332, T_CREW = 0x47313330, T_HULL = 0x48554C4C }; // what comes after the 1.0 data, in this order
template <class F> static void errandIO(F& f, Errand& j) { io(f, j.kind); io(f, j.poi); io(f, j.target); io(f, j.n); io(f, j.base); io(f, j.lumen); io(f, j.item); io(f, j.gift); io(f, j.giftN); io(f, j.world); io(f, j.at); }
bool Game::save() {
    if (!started) return false; if (!inSpace && world.planet) saved[planet.seed] = world.edits; std::string p = savePath(), t = p + ".tmp"; Wr w{fopen(t.c_str(), "wb")}; if (!w.f) return false; auto mark = [&](uint32_t tag) { io(w, tag); };
    serialize(w); mark(T_TUTORIAL); io(w, tut); io(w, tips); mark(T_EXTRAS); extrasIO(w); mark(T_ERRAND); errandIO(w, job); mark(T_MODE); io(w, creative); mark(T_BASES); basesIO(w, true); mark(T_CREW); crewIO(w); mark(T_HULL); io(w, hullHp);
    if (fclose(w.f) != 0 || !w.ok) { remove(t.c_str()); return false; } return rename(t.c_str(), p.c_str()) == 0; // a full disk leaves the last good save alone
}
bool Game::loadSave() {
    Rd r{fopen(savePath().c_str(), "rb")}; if (!r.f) return false; { uint32_t m = 0; io(r, m); if (m != SAVE_MARK) { fclose(r.f); toast("That is not a Starkindler save.", {1, 0.5f, 0.4f}); return false; } rewind(r.f); }
    world.unload(); mobs.clear(); parts.clear(); beams.clear(); toasts.clear(); markers.clear(); raid = Raid(); serialize(r); bool good = r.ok; clearExtras(); tut = TUT_N; tips = 0; // a save from an older version simply stops sooner
    auto next = [&](uint32_t a, uint32_t b = 0) { uint32_t t = 0; if (r.ok) io(r, t); if (r.ok && t != a && t != b) r.ok = false; return r.ok ? t : 0; };
    if (next(T_TUTORIAL)) { io(r, tut); io(r, tips); if (!r.ok) { tut = TUT_N; tips = 0; } }
    if (next(T_EXTRAS)) { extrasIO(r); if (!r.ok) clearExtras(); }
    if (next(T_ERRAND)) { errandIO(r, job); if (!r.ok) job = Errand(); }
    if (next(T_MODE)) { io(r, creative); if (!r.ok) creative = false; }
    if (uint32_t t = next(T_BASES_OLD, T_BASES)) { basesIO(r, t == T_BASES); if (!r.ok) { bases.clear(); paint = 0; } }
    if (next(T_CREW)) { crewIO(r); if (!r.ok) { caps.clear(); course = trip = -1; hull = 0; } }
    if (next(T_HULL)) { float h = 100; io(r, h); if (r.ok) hullHp = h; }
    fclose(r.f); tutT = tutOk = tutA = 0; tutHas = false; tipQ.clear(); black = wakeT = 0; cardT = 99; if (!good || !sane()) { started = false; screen = UI_TITLE; toast("That save could not be read.", {1, 0.5f, 0.4f}); titleState = 0; return false; }
    started = true; screen = UI_NONE; storm = 0; stormOn = false; stormT = 150; pl.vel = {}; if (inSpace) { setupSpace(); camPos = ship.pos; } else { bool ab = aboard; vec3 at = ab ? ship.pos : pl.pos; float sy = ship.yaw; vec3 sp = ship.pos; int ss = ship.sys, spn = ship.planet; enterPlanet(curSys, curPlanet, at, ab); ship.yaw = sy; if (!ab) { ship.pos = sp; ship.sys = ss; ship.planet = spn; mode = SH_PARKED; } if (!ab && collide(pl.pos, 0.3f, 1.78f)) pl.pos.y = (float)world.groundY(pl.pos.x, pl.pos.z) + 0.05f; } toast("Welcome back.", {0.8f, 0.95f, 1}); return true;
}
// A save can come from anywhere now, so every number in it that picks something out of a list gets looked at before the game acts on it.
// What cannot be right is dropped or set back to normal; only a save that does not say where you are is refused.
bool Game::sane() {
    int N = (int)stars.size(); auto num = [](float v, float far = 1e7f) { return std::isfinite(v) && fabsf(v) <= far; }; auto at = [&](vec3 v) { return num(v.x) && num(v.y) && num(v.z); }; auto world = [&](int s, int p) { return s >= 0 && s < N && p >= 0 && p < stars[(size_t)s].nPlanets; }; auto spot = [&](int s, int p) { return world(s, p) || (s >= 0 && s < N && p >= AT_BASE && p <= AT_BASE + (int)bases.size()); };
    auto cell = [](ivec3 p) { return abs(p.x) < 1000000 && abs(p.z) < 1000000 && p.y >= 0 && p.y < WH; }; auto thing = [](uint8_t i) { return itemName(i)[0] != '?'; }; auto some = [](int& n) { n = clampi(n, 0, 1000000000); }; auto real = [&](float& v, float normal) { if (!num(v)) v = normal; }; // places are kept as they were walked to, so x and z may lie outside the map
    std::erase_if(bases, [&](OwnBase& b) { some(b.bays); return b.sys < 0 || b.sys >= N || !at(b.pos); }); if (!spot(curSys, curPlanet) || !at(pl.pos) || (inSpace && !at(ship.pos))) return false;
    if (!spot(ship.sys, ship.planet) || !at(ship.pos)) { ship = Ship(); ship.ok = true; ship.sys = curSys; ship.planet = curPlanet; ship.pos = pl.pos + vec3(4, 0, 0); } if (!at(ship.vel)) ship.vel = {}; if (inSpace) mode = SH_SPACE; else if (mode == SH_SPACE) mode = SH_PARKED; pl.sel = clampi(pl.sel, 0, HOT - 1);
    real(time, 0); real(tod, 0.1f); real(playTime, 0); real(pl.yaw, 0); real(pl.pitch, 0); real(pl.hp, 100); real(pl.suit, 100); real(cycleT, 0); real(firstRaid, -1); real(ship.yaw, 0); real(ship.pitch, 0); real(ship.roll, 0); real(ship.throttle, 0); real(ship.speed, 0); real(ship.gear, 1); real(ship.lift, 0); real(hullHp, 100); hullHp = clampf(hullHp, 1, 100);
    for (auto& s : pl.inv) if (!thing(s.item) || s.n <= 0) s = Slot(); else some(s.n); for (int& v : vault) some(v); for (int& v : stat) some(v); some(lumen); some(cycle); tut = clampi(tut, 0, TUT_N); for (auto& s : stars) { real(s.hush, 0); some(s.raids); } for (auto& d : discovered) real(d.second, 1);
    std::erase_if(posts, [&](Outpost& o) { real(o.hp, 100); std::erase_if(o.m, [&](Mach& m) { m.mode = clampi(m.mode, 0, 3); real(m.cd, 0); real(m.yaw, 0); real(m.pitch, 0); return !isMachine(m.type) || !cell(m.p); }); refreshPost(o); return !world(o.sys, o.planet) || !cell(o.spire); });
    if (!at(way)) wayOn = false, way = {}; if (homeSet && (!at(homePos) || !spot(homeSys, homePlanet))) homeSet = false; if (!(petSize > 0.05f && petSize < 20)) petSize = 1;
    if (job.kind < 0 || job.kind > 7 || (job.kind == 5 && (job.target < 0 || job.target >= N)) || !thing(job.item) || !thing(job.gift) || !at(job.at)) job = Errand(); some(job.n); some(job.base); some(job.lumen); some(job.giftN);
    for (auto& c : caps) { some(c.rank); some(c.trips); some(c.paid); real(c.t, 0); real(c.span, 1); if (c.span <= 0) c.span = 1; real(c.risk, 0); if (c.state < CA_IDLE || c.state > CA_ADRIFT) { c.state = CA_IDLE; c.order = OR_NONE; c.target = -1; c.t = 0; } } return true;
}
// A journey from somewhere else: the bytes of a world.sav, or of a zip with one in it, which is how the claude.ai viewer hands it out.
// The journey that was here is kept beside it as world.sav.old, and nothing changes if the new one turns out to be no good.
bool Game::bringIn(const uint8_t* d, size_t n) {
    auto u16 = [&](size_t i) { return (size_t)d[i] | (size_t)d[i + 1] << 8; }; auto u32 = [&](size_t i) { return u16(i) | u16(i + 2) << 16; };
    if (n > 30 && u32(0) == 0x04034B50) { size_t len = u32(18), from = 30 + u16(26) + u16(28); if (u16(8) != 0 || from > n || len > n - from) return false; d += from; n = len; } // not compressed, or it is not one of ours
    uint32_t m = 0; if (n > 4) memcpy(&m, d, 4); if (m != SAVE_MARK) return false; bool was = started; if (was) save(); std::string p = savePath(), in = p + ".new", keep = p + ".was"; FILE* f = fopen(in.c_str(), "wb"); if (!f) return false;
    bool ok = fwrite(d, 1, n, f) == n; if (fclose(f) != 0 || !ok) { remove(in.c_str()); return false; } bool had = hasSave(); if (had && rename(p.c_str(), keep.c_str()) != 0) { remove(in.c_str()); return false; }
    ok = rename(in.c_str(), p.c_str()) == 0 && loadSave(); if (ok) { if (had) rename(keep.c_str(), (p + ".old").c_str()); return true; }
    if (had) rename(keep.c_str(), p.c_str()); else remove(p.c_str()); if (was && had) loadSave(); toasts.clear(); return false;
}
