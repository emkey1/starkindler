// Saving and loading, the shelf of journeys, and carrying one from the Mac to the browser and back: both write the same file.
#include <chrono>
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
void Game::clearExtras() { seen.clear(); wayOn = homeSet = petHave = riding = false; rideY = 0; mealT = 0; bases.clear(); paint = 0; hull = 0; caps.clear(); capSel = -1; course = trip = -1; aimStar = -1; hullHp = 100; hullT = 99; hullCd = heat = 0; knock = {}; warpT = 0; sosWho = sosKind = -1; shellFor = 0; dockT = launchT = 0; creative = flying = false; job = Errand(); markets.clear(); haulers.clear(); rivals = {}; news.clear(); era = Era(); haps.clear(); floats.clear(); reshape = false; hold = {}; paidFor = {}; local = {}; localSys = -1; sentCrates = turnover = relit = 0; warT = relightT = lampT = slice = rivalT = 0; bidT = 420; feudT = 5400; ambush = -1; wireT = -9; tripAuto = false; advice = Quest(); starT = 200; fallT = fallenT = 0; sold.clear(); mapDirty = true; tradePoi = -1; }
template <class F> void Game::extrasIO(F& f) {
    io(f, wayOn); io(f, way); io(f, wayWorld); io(f, homeSet); io(f, homeSys); io(f, homePlanet); io(f, homePos); io(f, petHave); io(f, petSeed); io(f, petBiome); io(f, petKind); io(f, petSize);
    uint32_t n = (uint32_t)seen.size(); io(f, n); if (F::reading) { seen.clear(); for (uint32_t i = 0; i < n && f.ok; i++) { uint32_t k = 0; io(f, k); io(f, seen[k]); } if (petHave) { if (petBiome < 0 || petBiome >= BIOME_COUNT) { petHave = false; return; } Planet p = makePlanet(petSeed, (Biome)petBiome); if (petKind >= 0 && petKind < (int)p.fauna.size()) petSp = p.fauna[(size_t)petKind]; else petHave = false; } } else for (auto& s : seen) { uint32_t k = s.first; io(f, k); io(f, s.second); }
}
template <class F> void Game::basesIO(F& f, bool bays) { io(f, paint); if (paint < 0 || paint > PAINT_N) paint = 0; ioV(f, bases, [&](OwnBase& b) { io(f, b.sys); io(f, b.pos); io(f, b.seed); ioS(f, b.name); if (bays) io(f, b.bays); }); }
// 1.3: the star you chose, your ship, and your captains
template <class F> void Game::crewIO(F& f) {
    int N = (int)stars.size(); auto ok = [&](int i, int lo) { return i >= lo && i < N; }; io(f, course); if (course >= N) course = -1; io(f, trip); if (trip >= N) trip = -1; io(f, hull); hull = clampi(hull, 0, HULL_N - 1);
    ioV(f, caps, [&](Captain& c) { ioS(f, c.name); io(f, c.seed); io(f, c.trait); io(f, c.rank); io(f, c.paint); io(f, c.home); io(f, c.target); io(f, c.order); io(f, c.state); io(f, c.trips); io(f, c.paid); io(f, c.t); io(f, c.span); io(f, c.risk); io(f, c.failed); io(f, c.hurt); ioV(f, c.way, [&](int& k) { io(f, k); if (F::reading) k = clampi(k, 0, N - 1); }); if (F::reading) { c.trait = clampi(c.trait, 0, TRAIT_N - 1); c.paint = clampi(c.paint, 0, PAINT_N - 1); c.order = clampi(c.order, 0, ORDER_N - 1); if (!ok(c.home, 0)) c.home = 1; if (!ok(c.target, 0) && c.state != CA_IDLE && c.state != CA_REPAIR) { c.state = CA_IDLE; c.order = 0; c.target = -1; } } });
}
enum : uint32_t { SAVE_MARK = 0x534B3031, T_TUTORIAL = 0x54555431, T_EXTRAS = 0x45583131, T_ERRAND = 0x4A4F4231, T_MODE = 0x4D4F4445, T_BASES_OLD = 0x42415345, T_BASES = 0x42415332, T_CREW = 0x47313330, T_HULL = 0x48554C4C, T_TRADE = 0x54524431, T_TOWNS = 0x54574E31, T_ABOUT = 0x41424F54 }; // what comes after the 1.0 data, in this order
// 1.6: the second act. Markets by star, the rivals and their ships, your hold, the news, and what your captains carry
template <class F> void Game::tradeIO(F& f) {
    int N = (int)stars.size(), goods = GOOD_N, houses = HOUSE_N; io(f, goods); io(f, houses); if (goods != GOOD_N || houses != HOUSE_N) { f.ok = false; return; } ioV(f, markets, [&](Market& m) { io(f, m.stock); io(f, m.share); io(f, m.holder); io(f, m.gifts); io(f, m.fed); io(f, m.need); io(f, m.grade); io(f, m.works); io(f, m.mine); io(f, m.jubilee); }); ioV(f, haulers, [&](Hauler& q) { io(f, q.house); io(f, q.at); io(f, q.to); io(f, q.good); io(f, q.t); io(f, q.span); io(f, q.wait); });
    for (auto& r : rivals) { io(f, r.aim); io(f, r.bid); io(f, r.left); io(f, r.think); } ioV(f, news, [&](News& q) { io(f, q.when); io(f, q.house); ioS(f, q.text); }); io(f, hold); io(f, paidFor); io(f, local); io(f, localSys); io(f, sentCrates); io(f, turnover); io(f, relit); io(f, warT); io(f, relightT); io(f, rivalT); io(f, bidT); io(f, feudT); io(f, tripAuto); io(f, lampT); io(f, era); ioV(f, haps, [&](Happening& h) { io(f, h); });
    uint32_t n = (uint32_t)caps.size(); io(f, n); if (n != caps.size()) { f.ok = false; return; } for (auto& c : caps) { io(f, c.good); io(f, c.crates); io(f, c.cost); io(f, c.earned); } if (!F::reading) return;
    auto num = [](float& v, float lo, float hi, float normal) { v = std::isfinite(v) ? clampf(v, lo, hi) : normal; }; auto some = [](int& v) { v = clampi(v, 0, 1000000000); }; if (!f.ok || (int)markets.size() != N) { markets.clear(); return; } // starts over from the light coming back
    for (auto& m : markets) { for (float& q : m.stock) num(q, 0, 1, 0.5f); float sum = 0; for (float& q : m.share) { num(q, 0, 1, 0); sum += q; } if (sum > 1) for (float& q : m.share) q /= sum; if (m.holder < -1 || m.holder >= HOUSE_N) m.holder = -1; m.gifts = clampi(m.gifts, 0, 1000); num(m.fed, 0, 1e6f, 0); m.grade = clampi(m.grade, 1, GRADES); m.jubilee = clampi(m.jubilee, 0, 100000); m.works &= (1 << WORK_N) - 1 + (1 << 30); num(m.mine, 0, 1e6f, 0); for (float& q : m.need) num(q, 0, 50000, 0); }
    { Era& e = era; e.age = clampi(e.age, 1, 9999); e.aim = clampi(e.aim, 0, 3); e.aimAt = clampi(e.aimAt, 1, 1000000); e.season = clampi(e.season, 0, 1000000); e.theme = clampi(e.theme, 0, THEME_N - 1); e.lastTheme = clampi(e.lastTheme, -1, THEME_N - 1); e.goal = clampi(e.goal, 0, GOAL_N - 1); e.want = clampi(e.want, 1, 1000000); num(e.left, 0, 1e5f, 600); num(e.nextHap, 0, 1e4f, 200); num(e.renown, 0, 1e7f, 0); num(e.aged, 0, 1e5f, 0); e.taken = 0; for (int& q : e.perk) { q = clampi(q, 0, PERK_MAX); e.taken += q; } for (int& q : e.crest) q = clampi(q, 0, 1000); for (Tally* t : {&e.now, &e.last, &e.all}) for (int* q : {&t->sales, &t->crates, &t->won, &t->lost, &t->grown, &t->helped, &t->lit, &t->feasts}) some(*q); num(lampT, 0, 1e5f, 0); }
    std::erase_if(haps, [&](Happening& h) { num(h.left, 0, 1e5f, 0); num(h.span, 1, 1e5f, 600); h.need = clampi(h.need, 0, 5000); h.got = clampi(h.got, 0, h.need); h.mine = clampi(h.mine, 0, h.got); return h.kind < 0 || h.kind >= HP_N || h.star < 0 || h.star >= N || h.good < 0 || h.good >= GOOD_N; }); if (haps.size() > 12) haps.resize(12);
    std::erase_if(haulers, [&](Hauler& q) { num(q.t, 0, 1e6f, 0); num(q.span, 1, 1e4f, 30); num(q.wait, -10, 1e4f, 20); q.good = clampi(q.good, 0, GOOD_N - 1); return q.house < 1 || q.house >= HOUSE_N || q.at < 0 || q.at >= N || q.to < -1 || q.to >= N; }); if (haulers.size() > 40) haulers.resize(40); for (auto& r : rivals) { if (r.aim < -1 || r.aim >= N) { r.aim = -1; r.bid = false; } num(r.left, -10, 1e5f, 0); num(r.think, -10, 1e5f, 30); } for (auto& q : news) { num(q.when, 0, 1e8f, 0); if (q.house < -1 || q.house >= HOUSE_N) q.house = -1; } if (news.size() > 24) news.resize(24);
    for (size_t g = 0; g < GOOD_N; g++) { hold[g] = clampi(hold[g], 0, 999); some(paidFor[g]); local[g] = clampi(local[g], 0, hold[g]); } if (localSys < -1 || localSys >= N) localSys = -1; some(sentCrates); some(turnover); some(relit); num(warT, 0, 1e8f, 0); num(relightT, 0, 1e4f, 0); num(rivalT, 0, 1e8f, 0); num(bidT, -10, 1e5f, 420); num(feudT, -10, 1e5f, 900); for (auto& c : caps) { if (c.good < -1 || c.good >= GOOD_N) c.good = -1; if (c.good < 0) c.crates = 0; c.crates = clampi(c.crates, 0, 999); some(c.cost); some(c.earned); }
}
// 1.7: the towns. Every place in here says how long it is, so that a later version can add to it
template <class F> void Game::townsIO(F& f) {
    uint32_t n = (uint32_t)places.size(); io(f, n); if (n > 4000) { f.ok = false; return; } auto one = [&](Place& q) { uint32_t size = 60; io(f, size); if (size < 60 || size > 4096) { f.ok = false; return; } int32_t v[7] = {q.x, q.z, q.cap, q.own, q.deeds, q.met, q.wish}; float w[5] = {q.grown, q.due, q.life, q.esteem, q.last}; int32_t g[3] = {q.got[0], q.got[1], q.got[2]}; io(f, v); io(f, w); io(f, g); for (uint32_t k = 60; k < size && f.ok; k++) { uint8_t b = 0; io(f, b); } if (!F::reading) return;
        auto num = [](float x, float lo, float hi, float normal) { return std::isfinite(x) ? clampf(x, lo, hi) : normal; }; q.x = v[0]; q.z = v[1]; q.cap = clampi(v[2], 1, 5); q.own = std::max(-1, v[3]); q.deeds = clampi(v[4], 0, 1000000); q.met = v[5]; q.wish = clampi(v[6], 0, 1000000); q.grown = num(w[0], 0, 4, 0); q.due = num(w[1], 0, 9, 0); q.life = num(w[2], 0, 100, 100); q.esteem = num(w[3], 0, 1e6f, 0); q.last = num(w[4], 0, 1e8f, 0); for (size_t k = 0; k < 3; k++) q.got[k] = clampi(g[k], 0, 100000); if (q.x < 0 || q.z < 0 || q.x >= WSIZE || q.z >= WSIZE) q.x = q.z = -1; };
    if (!F::reading) { for (auto& p : places) { uint32_t id = p.first; io(f, id); one(p.second); } return; } places.clear(); for (uint32_t i = 0; i < n && f.ok; i++) { uint32_t id = 0; Place q; io(f, id); one(q); if (f.ok) places[id] = q; }
}
template <class F> static void errandIO(F& f, Errand& j) { io(f, j.kind); io(f, j.poi); io(f, j.target); io(f, j.n); io(f, j.base); io(f, j.lumen); io(f, j.item); io(f, j.gift); io(f, j.giftN); io(f, j.world); io(f, j.at); }
// The last thing in a file says what is in it, so that the list of journeys can be read without loading them.
struct Label { uint32_t tag = T_ABOUT, size = sizeof(Label); int64_t when = 0; float played = 0; int32_t lit = 0, dark = 0, lumen = 0, creative = 0; char world[40] = {}, star[28] = {}; }; static_assert(sizeof(Label) == 104);
static int64_t rightNow() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }
std::string Game::placeOf(int i) { return gPlat.saveDir + (i <= 1 ? std::string("/world.sav") : "/world-" + std::to_string(i) + ".sav"); }
bool Game::save() {
    if (!started) return false; if (!inSpace && world.planet) saved[planet.seed] = world.edits; std::string p = placeOf(journey), t = p + ".tmp"; Wr w{fopen(t.c_str(), "wb")}; if (!w.f) return false; auto mark = [&](uint32_t tag) { io(w, tag); };
    serialize(w); mark(T_TUTORIAL); io(w, tut); io(w, tips); mark(T_EXTRAS); extrasIO(w); mark(T_ERRAND); errandIO(w, job); mark(T_MODE); io(w, creative); mark(T_BASES); basesIO(w, true); mark(T_CREW); crewIO(w); mark(T_HULL); io(w, hullHp); if (won > 0) { mark(T_TRADE); tradeIO(w); } mark(T_TOWNS); townsIO(w);
    Label l; l.when = rightNow(); l.played = playTime; l.lit = litCount(); l.dark = darkCount(); l.lumen = lumen; l.creative = creative; snprintf(l.world, sizeof l.world, "%s", inSpace ? "In space" : planet.name.c_str()); snprintf(l.star, sizeof l.star, "%s", stars[(size_t)curSys].name.c_str()); io(w, l);
    shelfOld = true; if (fclose(w.f) != 0 || !w.ok) { remove(t.c_str()); return false; } return rename(t.c_str(), p.c_str()) == 0; // a full disk leaves the last good save alone
}
bool Game::loadSave() {
    Rd r{fopen(placeOf(journey).c_str(), "rb")}; if (!r.f) return false; { uint32_t m = 0; io(r, m); if (m != SAVE_MARK) { fclose(r.f); toast("That is not a Starkindler save.", {1, 0.5f, 0.4f}); return false; } rewind(r.f); }
    world.unload(); mobs.clear(); parts.clear(); beams.clear(); toasts.clear(); markers.clear(); raid = Raid(); serialize(r); bool good = r.ok; clearExtras(); places.clear(); placeT = 0; tut = TUT_N; tips = 0; // a save from an older version simply stops sooner
    auto next = [&](uint32_t a, uint32_t b = 0) { uint32_t t = 0; if (r.ok) io(r, t); if (r.ok && t != a && t != b) r.ok = false; return r.ok ? t : 0; };
    if (next(T_TUTORIAL)) { io(r, tut); io(r, tips); if (!r.ok) { tut = TUT_N; tips = 0; } }
    if (next(T_EXTRAS)) { extrasIO(r); if (!r.ok) clearExtras(); }
    if (next(T_ERRAND)) { errandIO(r, job); if (!r.ok) job = Errand(); }
    if (next(T_MODE)) { io(r, creative); if (!r.ok) creative = false; }
    if (uint32_t t = next(T_BASES_OLD, T_BASES)) { basesIO(r, t == T_BASES); if (!r.ok) { bases.clear(); paint = 0; } }
    if (next(T_CREW)) { crewIO(r); if (!r.ok) { caps.clear(); course = trip = -1; hull = 0; } }
    if (next(T_HULL)) { float h = 100; io(r, h); if (r.ok) hullHp = h; }
    if (won > 0 && next(T_TRADE)) { tradeIO(r); if (!r.ok) { markets.clear(); haulers.clear(); news.clear(); era = Era(); haps.clear(); hold = {}; paidFor = {}; local = {}; } }
    if (next(T_TOWNS)) { townsIO(r); if (!r.ok) places.clear(); }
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
    if (job.kind < 0 || job.kind > 11 || ((job.kind == 5 || job.kind == 8) && (job.target < 0 || job.target >= N)) || (job.kind == 8 && (job.base < 0 || job.base >= GOOD_N || !act2())) || !thing(job.item) || !thing(job.gift) || !at(job.at)) job = Errand(); some(job.n); some(job.base); some(job.lumen); some(job.giftN);
    for (auto& c : caps) { some(c.rank); some(c.trips); some(c.paid); real(c.t, 0); real(c.span, 1); if (c.span <= 0) c.span = 1; real(c.risk, 0); if (c.state < CA_IDLE || c.state > CA_ADRIFT) { c.state = CA_IDLE; c.order = OR_NONE; c.target = -1; c.t = 0; } } return true;
}
void Game::lookAtShelf() {
    if (!shelfOld) return; shelfOld = false; { std::string old = gPlat.saveDir + "/world.sav.old"; if (FILE* f = fopen(old.c_str(), "rb")) { fclose(f); for (int i = 2; i <= SLOTS; i++) if (FILE* g = fopen(placeOf(i).c_str(), "rb")) fclose(g); else { rename(old.c_str(), placeOf(i).c_str()); break; } } } // 1.4 had one place, and kept the journey before it like this
    for (int i = 1; i <= SLOTS; i++) {
        About& a = shelf[(size_t)i]; a = About(); FILE* f = fopen(placeOf(i).c_str(), "rb"); if (!f) continue; a.there = true; uint32_t m = 0; a.whole = fread(&m, 4, 1, f) == 1 && m == SAVE_MARK; if (a.whole && fseek(f, 16, SEEK_SET) == 0 && (fread(&a.played, 4, 1, f) != 1 || !(a.played >= 0 && a.played < 1e8f))) a.played = 0;
        Label l; if (a.whole && fseek(f, -(long)sizeof l, SEEK_END) == 0 && fread((void*)&l, sizeof l, 1, f) == 1 && l.tag == T_ABOUT && l.size == sizeof l) { l.world[sizeof l.world - 1] = l.star[sizeof l.star - 1] = 0; a.when = l.when; a.lit = l.lit; a.dark = l.dark; a.lumen = l.lumen; a.creative = l.creative != 0; a.world = l.world; a.star = l.star; } fclose(f);
    }
}
int Game::latest() { lookAtShelf(); int b = 0; for (int i = SLOTS; i >= 1; i--) if (shelf[(size_t)i].whole && (!b || shelf[(size_t)i].when >= shelf[(size_t)b].when)) b = i; return b; }
int Game::freeSlot() { lookAtShelf(); for (int i = 1; i <= SLOTS; i++) if (!shelf[(size_t)i].there) return i; return 0; }
// Deleting a journey sets it aside, so that a slip of the mouse can be undone until the next one goes.
bool Game::dropSlot(int i) { std::string bin = gPlat.saveDir + "/deleted.sav"; if (rename(placeOf(i).c_str(), bin.c_str()) != 0) return false; dropped = i; shelfOld = true; return true; }
bool Game::undropSlot() { int i = undoRow(); if (!i) return false; dropped = 0; shelfOld = true; return rename((gPlat.saveDir + "/deleted.sav").c_str(), placeOf(i).c_str()) == 0; }
int Game::undoRow() { lookAtShelf(); return !dropped ? 0 : shelf[(size_t)dropped].there ? freeSlot() : dropped; } // where a deleted journey would come back: its own place, or a free one if that is taken by now
static std::string hours(float s) { int m = std::max(1, (int)(s / 60)); return m < 60 ? std::to_string(m) + " min" : std::to_string(m / 60) + " h" + (m < 600 && m % 60 ? " " + std::to_string(m % 60) + " min" : ""); }
std::string Game::whenText(int64_t when) const { int64_t s = (rightNow() - when) / 1000; auto n = [](int64_t v, const char* one, const char* many) { return std::to_string(v) + (v == 1 ? one : many); }; return !when ? "" : s < 60 ? "just now" : s < 3600 ? n(s / 60, " minute ago", " minutes ago") : s < 86400 ? n(s / 3600, " hour ago", " hours ago") : s < 172800 ? "yesterday" : n(s / 86400, "", " days ago"); }
std::string Game::aboutText(int i, bool all) { // "1 h 52 min, 3 stars lit, 650 Lumen"
    lookAtShelf(); const About& a = shelf[(size_t)i]; if (!a.whole) return "This file cannot be read."; std::string t = hours(a.played); if (!all || a.world.empty()) return t; return t + (a.lit ? ", " + std::to_string(a.lit) + (a.lit == 1 ? " star lit, " : " stars lit, ") : std::string(", no star lit yet, ")) + (a.creative ? std::string("creative mode") : std::to_string(a.lumen) + " Lumen");
}
std::string Game::aboutName(int i) { lookAtShelf(); const About& a = shelf[(size_t)i]; return a.world.empty() ? "A journey" : a.star.empty() ? a.world : a.world + ", " + a.star; }
// A journey from somewhere else: the bytes of a save, or of a zip with one in it, which is how the claude.ai viewer hands it out.
// It gets a place of its own on the shelf. If it turns out to be no good, the journey you were on goes on.
int Game::bringIn(const uint8_t* d, size_t n) {
    auto u16 = [&](size_t i) { return (size_t)d[i] | (size_t)d[i + 1] << 8; }; auto u32 = [&](size_t i) { return u16(i) | u16(i + 2) << 16; };
    if (n > 30 && u32(0) == 0x04034B50) { size_t len = u32(18), from = 30 + u16(26) + u16(28); if (u16(8) != 0 || from > n || len > n - from) return NOT_A_SAVE; d += from; n = len; } // not compressed, or it is not one of ours
    uint32_t m = 0; if (n > 4) memcpy(&m, d, 4); if (m != SAVE_MARK) return NOT_A_SAVE; bool on = started; if (on) save(); int was = journey, to = freeSlot(); if (!to) return NO_ROOM; std::string p = placeOf(to), t = p + ".new"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return NOT_A_SAVE;
    bool ok = fwrite(d, 1, n, f) == n; if (fclose(f) != 0 || !ok || rename(t.c_str(), p.c_str()) != 0) { remove(t.c_str()); return NOT_A_SAVE; } shelfOld = true; journey = to; if (loadSave()) return OPENED;
    remove(p.c_str()); shelfOld = true; journey = was; if (on) loadSave(); toasts.clear(); return NOT_A_SAVE;
}
