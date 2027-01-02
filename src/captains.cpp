// Captains: pilots you hire at space bases and send out from the star map to light stars, haul ore, survey and stand guard.
#include <algorithm>
#include <map>
#include <queue>
#include "game.h"
#include "jobs.h"
#include "uikit.h"

const char* TRAIT_NAME[TRAIT_N] = {"Quick", "Careful", "Strong back", "Lamplighter", "Sharp eye"};
const char* TRAIT_TEXT[TRAIT_N] = {"Trips take a third less time.", "Runs into far less trouble.", "Hauls twice as much home.", "Lights a star with half the Ember.", "Surveys farther and finds exotics on the way."};
const char* ORDER_NAME[ORDER_N] = {"", "Light it", "Haul ore", "Survey", "Stand guard", "Trade route", "Settle there"};
static const char* DOING[ORDER_N] = {"", "lighting", "hauling from", "surveying", "guarding", "trading with", "moving to"};
static constexpr float PACE = 1 / 230.0f; // how much of the star map a ship crosses in a second

int Game::capMax() const { return act2() ? std::max((int)caps.size(), capsAt(rankOf(era.renown))) : std::min(6, 2 + litCount()); } // your rank once the Heart is lit, and nobody you lead already is sent away
int Game::capNext() const { int r = rankOf(era.renown); while (r < CAP_RANK && capsAt(r) <= capMax()) r++; return r; } // the rank that lets you lead one more
bool Game::captainFor(int sys) const { for (auto& c : caps) if (c.order == OR_LIGHT && c.target == sys && (c.state == CA_OUT || c.state == CA_WORK)) return true; return false; }
float Game::guardAt(int sys) const { float d = 0; for (auto& c : caps) if (c.state == CA_GUARD && c.target == sys) d += 4 + 1.6f * c.rank; return d; }

// ---- routes, time and risk -------------------------------------------------------------------------------------------------------
std::vector<int> Game::starPath(int a, int b, float& len, int& darks) const { // along the lines of the map, keeping out of the dark where that is not much farther
    size_t n = stars.size(); std::vector<float> cost(n, 1e9f); std::vector<int> from(n, -1); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> next; cost[(size_t)a] = 0; next.push({0, a}); auto dist = [&](int i, int k) { return hypotf(stars[(size_t)i].pos.x - stars[(size_t)k].pos.x, stars[(size_t)i].pos.y - stars[(size_t)k].pos.y); }; auto dark = [&](int i) { return stars[(size_t)i].hush >= 1 && !stars[(size_t)i].lit; };
    while (!next.empty()) { auto [c, i] = next.top(); next.pop(); if (c > cost[(size_t)i]) continue; if (i == b) break; for (int k = 0; k < (int)n; k++) { if (k == i) continue; float d = dist(i, k); bool link = std::find(stars[(size_t)i].links.begin(), stars[(size_t)i].links.end(), k) != stars[(size_t)i].links.end(); if (!link && d > 0.36f) continue; float w = c + d + 0.02f + (dark(k) && k != b ? 0.22f : 0); if (w < cost[(size_t)k]) { cost[(size_t)k] = w; from[(size_t)k] = i; next.push({w, k}); } } }
    std::vector<int> p; for (int i = b; i != -1; i = from[(size_t)i]) p.push_back(i); std::reverse(p.begin(), p.end()); len = 0; darks = 0; for (size_t i = 1; i < p.size(); i++) { len += dist(p[i - 1], p[i]); if (i + 1 < p.size()) darks += dark(p[i]); } return p.empty() || p[0] != a ? std::vector<int>{a, b} : p;
}
float Game::capTravel(const Captain& c, int sys, int order) const { /* a trader calls at everybody on the way */ float len; int d; starPath(c.home, sys, len, d); return std::max(14.0f, len / PACE) * (order == OR_TRADE ? 1.5f : 1) * (c.trait == TR_QUICK ? 0.66f : 1) * (1 - 0.05f * c.rank) * (1 - 0.12f * (float)era.perk[PK_FAST]); }
float Game::capWork(const Captain& c, int order) const { static const float T[ORDER_N] = {0, 60, 45, 25, 0, 0, 0}; return T[order] * (c.trait == TR_QUICK ? 0.66f : 1); }
float Game::capRisk(const Captain& c, int order, int sys) const {
    if (creative || order == OR_MOVE) return 0; if (order == OR_TRADE) { if (!foes) return 0; float r = (foes == 1 ? 0.05f : 0.10f) - 0.008f * c.rank; if (guardAt(sys) > 0 || guardAt(c.home) > 0 || standing(sys, WK_LIGHT) || standing(c.home, WK_LIGHT)) r *= 0.3f; if (hapAt(sys, HP_NEST) >= 0 || hapAt(c.home, HP_NEST) >= 0) r *= 3; if (era.theme == TH_RAID) r *= 1.6f; return clampf(c.trait == TR_CAREFUL ? r * 0.35f : r, 0.005f, 0.2f); } /* raiders, on each leg; a captain on guard at either end keeps most of them off */
    const StarSys& s = stars[(size_t)sys]; float len; int d; starPath(c.home, sys, len, d); static const float B[ORDER_N] = {0, 0.08f, 0.06f, 0.04f, 0.03f, 0, 0}; float r = B[order] + 0.06f * d + (s.lit ? 0 : s.hush >= 1 ? 0.12f : s.hush * 0.05f) - 0.02f * c.rank; if (c.trait == TR_CAREFUL) r *= 0.35f; if (!foes) r *= 0.35f; return clampf(r, 0.01f, 0.6f);
}
void Game::capCost(const Captain& c, int sys, int& alloy, int& circuit, int& ember) const { alloy = 4; circuit = 2; ember = 6 + emberFor(sys); if (c.trait == TR_LAMP) ember = (ember + 1) / 2; }
bool Game::capCan(const Captain& c, int order, int sys, std::string& why) const {
    const StarSys& s = stars[(size_t)sys]; auto no = [&](const char* w) { why = w; return false; }; why.clear(); if (c.state != CA_IDLE) return no("Busy."); if (s.core) return no("Nobody but you goes to the Heart.");
    if (order == OR_LIGHT) { if (s.lit) return no("Already lit."); if (captainFor(sys)) return no("Somebody is on it."); int a, k, e; capCost(c, sys, a, k, e); if (stock(I_ALLOY) < a || stock(I_CIRCUIT) < k || stock(I_EMBER) < e) return no("Not enough supplies."); }
    if (order == OR_HAUL && !s.known) return no("Survey it first."); if (order == OR_SURVEY) { bool all = s.known; for (int p = 0; p < s.nPlanets; p++) all &= discovered.count(s.pseed[p]) > 0; if (all) return no("Nothing left to survey."); } if (order == OR_GUARD && !s.lit) return no("Only lit stars need a guard.");
    if (order == OR_TRADE || order == OR_MOVE) { if (!act2()) return no("Not before the Heart is lit."); if (sys == c.home) return no(order == OR_MOVE ? "They live here." : "That is where they live. Pick another star."); if (!openPort(sys)) return no("Its base is still dark."); if (order == OR_TRADE && !openPort(c.home)) return no("Their own star is still dark."); if (order == OR_TRADE && routeGain(c, sys) <= 0) return no("Nothing to gain there just now."); } return true;
}
int Game::stock(uint8_t it) const { return creative ? 999 : count(it) + (everLit ? vault[it] : 0); } // captains draw on your backpack and the Vault, wherever you are
void Game::spend(uint8_t it, int n) { if (creative) return; int v = everLit ? std::min(n, vault[it]) : 0; vault[it] -= v; n -= v; for (auto& s : pl.inv) if (n > 0 && s.item == it) { int k = std::min(n, s.n); s.n -= k; n -= k; if (!s.n) s.item = 0; } }

// ---- giving orders ------------------------------------------------------------------------------------------------------------------
bool Game::sendCaptain(int i, int order, int sys) {
    if (i < 0 || i >= (int)caps.size()) return false; Captain& c = caps[(size_t)i]; std::string why; if (!capCan(c, order, sys, why)) { toast(why, {1, 0.65f, 0.5f}); sfx(S_DENY); return false; }
    if (order == OR_LIGHT) { int a, k, e; capCost(c, sys, a, k, e); spend(I_ALLOY, a); spend(I_CIRCUIT, k); spend(I_EMBER, e); c.paid = e; }
    float len; int d; c.way = starPath(c.home, sys, len, d); c.order = order; c.target = sys; c.state = CA_OUT; c.t = 0; c.span = capTravel(c, sys, order); c.risk = capRisk(c, order, sys); c.failed = false; if (order == OR_TRADE) { c.empty = 0; c.last = LAST_NONE; c.route = 0; c.since = 0; waitForCargo(c); toast(c.name + " trades between " + stars[(size_t)c.home].name + " and " + stars[(size_t)sys].name + " from now on.", {0.6f, 0.9f, 1}); refreshAdvice(); } else toast(c.name + " is on the way to " + stars[(size_t)sys].name + ".", {0.6f, 0.9f, 1}); sfx(S_LAUNCH, 0.5f, 1.2f); return true;
}
void Game::recallCaptain(int i) { Captain& c = caps[(size_t)i]; if (c.state == CA_ADRIFT) { if (lumen < 40 && !creative) { toast("A tug costs 40 Lumen.", {1, 0.65f, 0.5f}); sfx(S_DENY); return; } if (!creative) lumen -= 40; record("A tug has " + c.name + ".", {0.6f, 0.9f, 1}); } else if (c.order == OR_TRADE) { if (c.failed) return; c.failed = true; toast(c.name + " will finish this trip and stop.", {0.6f, 0.9f, 1}); if (c.state == CA_REPAIR) c.order = 0, c.target = -1, c.way.clear(); if (c.state != CA_OUT) { sfx(S_CLICK); return; } /* turn round where they are */ c.t = c.span * (1 - sat(c.t / c.span)); c.state = CA_BACK; sfx(S_CLICK); return; } else if (c.state == CA_GUARD) toast(c.name + " is coming home.", {0.6f, 0.9f, 1}); else return; c.state = CA_BACK; c.t = 0; c.span = capTravel(c, c.target); c.failed = true; sfx(S_CLICK); }

// ---- what they get done -----------------------------------------------------------------------------------------------------------------
struct Camp { ivec3 at, more[3]; };
static Camp campSite(uint32_t seed, Biome b) { // dry, level ground for a Spire and a few machines
    Planet p = makePlanet(seed, b); p.prepare(); auto towns = p.townSites(5); Rng r(seed ^ 0xCA9); float best = -1e9f; vec3 at(512, 0, 512); for (int i = 0; i < 700; i++) { float x = floorf(r.f(20, WSIZE - 20)), z = floorf(r.f(20, WSIZE - 20)), h = p.hmAt(x, z), s = 0; for (int k = 0; k < 8; k++) s -= fabsf(p.hmAt(x + 5 * cosf(k * PI / 4), z + 5 * sinf(k * PI / 4)) - h); if (h < SEA + 2) s -= 100; if (h > 100) s -= 60; for (size_t k = 0; k < std::min<size_t>(6, towns.size()); k++) if (Town::norm(wrapd((float)towns[k].x - x), wrapd((float)towns[k].z - z)) < 190) s -= k ? 6 : 70; /* leave room for a town */ for (auto& q : p.pois) if (hypotf(wrapd(q.x - x), wrapd(q.z - z)) < 26) s -= 50; if (s > best) { best = s; at = {x, 0, z}; } }
    auto top = [&](int x, int z) { return ivec3{x, p.topSolid(x, z) + 1, z}; }; int x = (int)at.x, z = (int)at.z; return {top(x, z), {top(x + 3, z + 1), top(x - 3, z + 1), top(x, z - 4)}};
}
// working out the ground takes a moment, so it happens away from the main thread while they fly
#ifndef __wasm__
static std::map<uint32_t, std::future<Camp>> scouting;
static void lookAhead(uint32_t id, Biome b) { if (!scouting.count(id)) scouting[id] = std::async(std::launch::async, [id, b] { return campSite(id, b); }); }
static Camp lookedUp(uint32_t id, Biome b) { lookAhead(id, b); Camp c = scouting[id].get(); scouting.erase(id); return c; }
#else
static std::map<uint32_t, Camp> camps; static std::map<uint32_t, bool> asked;
std::vector<uint8_t> campJob(Unpack in) { uint32_t id = in.get<uint32_t>(); Biome b = (Biome)in.get<int>(); Pack o; o.put((int)JOB_CAMP); o.put(id); o.put(campSite(id, b)); return std::move(o.b); }
void campFound(Unpack in) { uint32_t id = in.get<uint32_t>(); camps[id] = in.get<Camp>(); }
static void lookAhead(uint32_t id, Biome b) { if (camps.count(id) || asked.count(id)) return; Pack o; o.put((int)JOB_CAMP); o.put(id); o.put((int)b); if (platSend(o.b)) asked[id] = true; }
static Camp lookedUp(uint32_t id, Biome b) { asked.erase(id); auto it = camps.find(id); if (it == camps.end()) return campSite(id, b); Camp c = it->second; camps.erase(it); return c; }
#endif
int Game::campWorld(int sys) const { const StarSys& s = stars[(size_t)sys]; int p = 0; for (int k = s.nPlanets - 1; k >= 0; k--) if (postAt(sys, k) < 0 && (s.pbiome[k] == LUSH || s.pbiome[k] == OCEAN || s.pbiome[k] == PRISMATIC || p == 0)) p = k; return p; }
void Game::scoutCamp(int sys) { const StarSys& s = stars[(size_t)sys]; int p = campWorld(sys); lookAhead(s.pseed[p], (Biome)s.pbiome[p]); }
void Game::lightFrom(int sys, const std::string& by) { // a Spire, a Solar Array, an Extractor and a Turret, really standing on one of its worlds
    StarSys& s = stars[(size_t)sys]; int p = campWorld(sys); Camp site = lookedUp(s.pseed[p], (Biome)s.pbiome[p]); if (const Place* t = placeOn(sys, p); t && t->x >= 0) { float dx = wrapd((float)(site.at.x - t->x)), dz = wrapd((float)(site.at.z - t->z)), n = Town::norm(dx, dz), R = Town::reach(t->cap) + 34 + Town::BLEND + 14; if (n < R) { Planet q = makePlanet(s.pseed[p], (Biome)s.pbiome[p]); q.prepare(); float k = R / std::max(1.0f, n); if (n < 1) dx = 1, k = R; auto top = [&](float x, float z) { int X = wrapi((int)(t->x + x)), Z = wrapi((int)(t->z + z)); return ivec3{X, q.topSolid(X, Z) + 1, Z}; }; dx *= k; dz *= k; site = {top(dx, dz), {top(dx + 3, dz + 1), top(dx - 3, dz + 1), top(dx, dz - 4)}}; } } ivec3 *m = site.more, at = site.at; static const uint8_t T[3] = {B_SOLAR, B_EXTRACTOR, B_TURRET};
    bool here = !inSpace && curSys == sys && curPlanet == p; auto put = [&](ivec3 q, uint8_t b) { if (q.y < 2 || q.y >= WH - 2) return; if (here) world.set(q.x, q.y, q.z, b); else saved[s.pseed[p]][(q.z / CS) * NC + q.x / CS][(uint16_t)Planet::idx(q.x % CS, q.y, q.z % CS)] = b; };
    Outpost o; o.sys = sys; o.planet = p; o.spire = at; o.name = s.pname[p] + " Camp"; put(at, B_SPIRE); for (int k = 0; k < 3; k++) { put(m[k], T[k]); Mach q; q.type = T[k]; q.p = m[k]; q.mode = T[k] == B_EXTRACTOR ? 3 : 0; o.m.push_back(q); } o.kindled = true; o.hp = o.maxHp; refreshPost(o); posts.push_back(o); discovered[s.pseed[p]] = 1;
    s.known = true; if (!s.lit) { s.lit = true; s.hush = 0; stat[4]++; gain(BK_CAPTAIN, 30); if (!everLit) { everLit = true; firstRaid = 600; } litByYou(sys); townWakes(sys); } if (curSys == sys && inSpace) for (auto& B : spaceBases) if (B.kind == 2) { B.kind = 1; B.name = starBaseName(); } done(by + " has lit " + s.name + ".  +30 Lumen", {1, 0.85f, 0.45f}); sfx(S_KINDLE, 0.7f);
}
void Game::capDone(Captain& c) { // the work is over, one way or the other
    static Rng r(97); StarSys& s = stars[(size_t)c.target]; vec3 bad(1, 0.62f, 0.45f), good(0.62f, 1, 0.72f); bool fail = !creative && r.f() < c.risk; c.failed = fail; c.trips++;
    if (fail) { float q = r.f(); if (c.order == OR_LIGHT) vault[I_EMBER] += c.paid / 2; if (q < 0.22f && c.trait != TR_CAREFUL) { c.state = CA_ADRIFT; c.t = 0; record(c.name + " is adrift at " + s.name + ". Fly there, or send a tug from the star map.", {1, 0.5f, 0.4f}); sfx(S_ALARM, 0.5f, 1.3f); return; } record(c.name + (q < 0.6f ? " ran into trouble at " + s.name + " and is limping home." : " had to turn back from " + s.name + "."), bad); c.hurt = q < 0.6f; }
    else if (c.order == OR_LIGHT) { const int was = lumen; lightFrom(c.target, c.name); c.earned += lumen - was; }
    else if (c.order == OR_SURVEY) { int found = 0; auto see = [&](int i) { StarSys& q = stars[(size_t)i]; if (!q.known) found++; q.known = true; }; see(c.target); for (int k : s.links) { see(k); if (c.trait == TR_EYE) for (int j : stars[(size_t)k].links) see(j); } for (int p = 0; p < s.nPlanets; p++) discovered[s.pseed[p]] = 1; int pay = 12 + found * 6; capEarns(c, pay); if (c.trait == TR_EYE) vault[(size_t)exoticOf(s.pbiome[0])] += 3; done(c.name + " has charted " + s.name + (found ? fmt(" and found %d more stars.", found) : ".") + fmt("  +%d Lumen", pay), good); sfx(S_DISCOVER, 0.5f); }
    c.state = CA_BACK; c.t = 0; c.span = capTravel(c, c.target);
}
void Game::routeStop(Captain& c) { // one end of a trade route reached
    static Rng r(98); bool out = c.state == CA_OUT, robbed = !creative && c.crates > 0 && r.f() < c.risk; int at = out ? c.target : c.home, other = out ? c.home : c.target; c.trips++;
    if (robbed) { record("Raiders took " + std::to_string(c.crates) + " " + GOODS[c.good].name + " from " + c.name + " near " + stars[(size_t)at].name + ".", {1, 0.5f, 0.4f}); addNews(0, "Raiders robbed " + c.name + " near " + stars[(size_t)at].name + ". A captain on guard there would keep them off."); sfx(S_ALARM, 0.4f, 1.3f); c.good = -1; c.crates = c.cost = 0; c.hurt = true; c.last = LAST_ROBBED; } else tradeStop(c, at, c.hurt || (c.failed && !out) ? -1 : other);
    c.t = 0; c.span = capTravel(c, c.target, OR_TRADE); if (!out && c.rank < 5 && c.trips % 4 == 0 && !c.hurt) { c.rank++; record(c.name + fmt(" is now rank %d, and carries more.", c.rank), {1, 0.85f, 0.5f}); } if (out) c.state = CA_BACK;
    else { if (c.failed) { c.order = 0; c.target = -1; c.way.clear(); c.failed = false; record(c.name + " is back at " + stars[(size_t)c.home].name + ".", {0.6f, 0.9f, 1}); } if (c.hurt) { c.hurt = false; c.state = CA_REPAIR; c.span = 90; return; } if (!c.order) { c.state = CA_IDLE; return; } c.state = CA_OUT; c.risk = capRisk(c, OR_TRADE, c.target); }
    c.empty = 0; if (!c.hurt && !c.failed) waitForCargo(c);
}
void Game::waitForCargo(Captain& c) { // with nothing to take along and nothing to fetch either, they stay in port and look again a little later
    int from = c.state == CA_OUT ? c.home : c.target, to = c.state == CA_OUT ? c.target : c.home, n, up; if (c.failed) { c.t = 0; c.empty = 0; return; } if (!c.crates) loadUp(c, from, to); if (c.crates || bestLoad(c, to, from, n, up) >= 0) { c.t = 0; c.empty = 0; return; } c.t = -40; if (++c.empty < 6) return;
    record(c.name + " finds nothing worth carrying between " + stars[(size_t)c.home].name + " and " + stars[(size_t)c.target].name + ". Pick another star for them.", {1, 0.62f, 0.45f}); c.empty = 0; c.t = 0; if (c.state == CA_BACK) c.failed = true; else { c.state = CA_IDLE; c.order = 0; c.target = -1; c.way.clear(); }
}
void Game::stepCaptains(float dt) {
    stepBook(dt); for (auto& c : caps) if (c.order == OR_TRADE) c.since += dt;
    for (size_t i = 0; i < caps.size(); i++) {
        Captain& c = caps[i]; if (c.state == CA_IDLE) continue; bool waited = c.t < 0; c.t += dt; if (waited) { if (c.t >= 0) waitForCargo(c); continue; } if (c.state == CA_GUARD) { if (!stars[(size_t)c.target].lit) { record(c.name + " has nothing left to guard and is coming home.", {1, 0.62f, 0.45f}); c.state = CA_BACK; c.t = 0; c.span = capTravel(c, c.target); c.failed = true; } continue; } if (c.state == CA_ADRIFT || c.t < c.span) continue; vec3 good(0.62f, 1, 0.72f);
        if (c.order == OR_TRADE && c.state != CA_REPAIR) { routeStop(c); continue; } if (c.order == OR_MOVE) { c.home = c.target; c.order = 0; c.target = -1; c.state = CA_IDLE; c.t = 0; c.way.clear(); record(c.name + " works out of " + stars[(size_t)c.home].name + " now.", good); continue; }
        if (c.state == CA_OUT) { if (c.order == OR_GUARD) { c.state = CA_GUARD; c.t = 0; record(c.name + " is standing guard at " + stars[(size_t)c.target].name + ".", good); } else { c.state = CA_WORK; c.t = 0; c.span = capWork(c, c.order); if (c.order == OR_LIGHT) scoutCamp(c.target); } }
        else if (c.state == CA_WORK) capDone(c);
        else if (c.state == CA_BACK) {
            if (!c.failed) { if (c.order == OR_HAUL) { const StarSys& s = stars[(size_t)c.target]; int n = (12 + 2 * c.rank) * (c.trait == TR_STRONG ? 2 : 1); uint8_t ex = (uint8_t)exoticOf(s.pbiome[hash2(c.trips, (int)c.seed, 5) % (uint32_t)s.nPlanets]); int k = (3 + c.rank / 2) * (c.trait == TR_STRONG ? 2 : 1); vault[I_FERRITE] += n; vault[I_COPPER] += n; vault[I_EMBER] += n; vault[ex] += k; done(c.name + fmt(" is back: %d ore and %d %s for the Vault.", n * 3, k, itemName(ex)), good); sfx(S_PICK, 0.7f, 0.8f); } else record(c.name + " is back at " + stars[(size_t)c.home].name + ".", {0.6f, 0.9f, 1}); if (c.rank < 5 && c.trips % 2 == 0) { c.rank++; record(c.name + fmt(" is now rank %d: faster and safer.", c.rank), {1, 0.85f, 0.5f}); } }
            c.t = 0; c.order = 0; c.target = -1; c.way.clear(); if (c.hurt) { c.hurt = false; c.state = CA_REPAIR; c.span = 90; } else c.state = CA_IDLE; }
        else if (c.state == CA_REPAIR) { c.state = CA_IDLE; c.t = 0; record(c.name + "'s ship is mended.", {0.6f, 0.9f, 1}); if (c.order == OR_TRADE) { c.state = CA_OUT; c.span = capTravel(c, c.target, OR_TRADE); c.risk = capRisk(c, OR_TRADE, c.target); waitForCargo(c); } }
    }
}
void Game::raidMet(int sys, bool held) { for (auto& c : caps) if (c.state == CA_GUARD && c.target == sys) { if (held) { if (c.rank < 5) c.rank++; record(c.name + " fought it off beside your turrets.", {0.6f, 1, 0.7f}); } else { static Rng r(12); if (r.chance(0.5f)) { c.hurt = true; c.failed = true; c.state = CA_BACK; c.t = 0; c.span = capTravel(c, sys); record(c.name + " was hit in the raid and is limping home.", {1, 0.62f, 0.45f}); } } return; } }
int Game::adriftHere() const { for (size_t i = 0; i < caps.size(); i++) if (caps[i].state == CA_ADRIFT && caps[i].target == curSys) return (int)i; return -1; }
void Game::rescueCaptain(int i) { Captain& c = caps[(size_t)i]; c.state = CA_BACK; c.failed = true; c.t = 0; c.span = capTravel(c, c.target); if (c.rank < 5) c.rank++; toast(c.name + ": \"I owe you one.\"", {0.6f, 1, 0.75f}); }

// ---- where they are, in words and on the map -----------------------------------------------------------------------------------------------
std::string Game::capStatus(const Captain& c) const {
    std::string at = c.target >= 0 ? stars[(size_t)c.target].name : ""; float left = c.span - c.t; if (c.order == OR_TRADE && c.t < 0) return "Waiting for cargo at " + stars[(size_t)(c.state == CA_OUT ? c.home : c.target)].name; if (c.order == OR_TRADE && (c.state == CA_OUT || c.state == CA_BACK)) return (c.crates ? (c.state == CA_OUT ? "Taking " : "Bringing ") + std::to_string(c.crates) + " " + GOODS[c.good].name : std::string("Flying empty")) + (c.state == CA_OUT ? " to " + at : " home from " + at) + ", " + clock(left); if (c.order == OR_MOVE) return "Moving to " + at + ", " + clock(left); switch (c.state) { case CA_OUT: return "On the way to " + at + ", " + clock(left); case CA_WORK: return std::string(DOING[c.order]) + " " + at + ", " + clock(left); case CA_BACK: return "Coming home from " + at + ", " + clock(left); case CA_GUARD: return "On guard at " + at; case CA_REPAIR: return "Ship being mended, " + clock(left); case CA_ADRIFT: return "Adrift at " + at; default: return "Waiting at " + stars[(size_t)c.home].name; }
}
vec2 Game::capPos(const Captain& c, vec2& dir) const { // where on the map
    dir = {0, -1}; auto P = [&](int i) { return stars[(size_t)i].pos; }; if (c.state == CA_IDLE || c.state == CA_REPAIR || c.way.size() < 2) return P(c.target >= 0 && c.state != CA_IDLE && c.state != CA_REPAIR ? c.target : c.home); if (c.state != CA_OUT && c.state != CA_BACK) return P(c.target);
    float u = sat(c.t / std::max(0.1f, c.span)); if (c.state == CA_BACK) u = 1 - u; float all = 0; for (size_t i = 1; i < c.way.size(); i++) all += hypotf(P(c.way[i]).x - P(c.way[i - 1]).x, P(c.way[i]).y - P(c.way[i - 1]).y); float go = all * u; for (size_t i = 1; i < c.way.size(); i++) { vec2 a = P(c.way[i - 1]), b = P(c.way[i]); float l = hypotf(b.x - a.x, b.y - a.y); if (go <= l || i + 1 == c.way.size()) { float k = l > 0 ? sat(go / l) : 0, s = c.state == CA_BACK ? -1.0f : 1.0f; dir = {(b.x - a.x) / std::max(0.001f, l) * s, (b.y - a.y) / std::max(0.001f, l) * s}; return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k}; } go -= l; } return P(c.target);
}

// ---- hiring -------------------------------------------------------------------------------------------------------------------------------------
bool Game::capForHire(Captain& c) const { // each trading base has one pilot looking for work, a new one every twenty minutes
    if (!docked() || planet.station != 1) return false; static const char* A[24] = {"Ysolde", "Bram", "Odile", "Teodor", "Marit", "Kesh", "Ilya", "Nerys", "Corvin", "Sabe", "Juno", "Petra", "Osric", "Lien", "Dara", "Emrys", "Wren", "Tamsin", "Rook", "Halda", "Idris", "Mirel", "Soren", "Vesna"}, *B[24] = {"Renn", "Vale", "Quill", "Okoro", "Brandt", "Ashdown", "Tarrow", "Lark", "Voss", "Merrow", "Hale", "Pike", "Solari", "Thorne", "Dace", "Winter", "Marsh", "Calder", "Fenn", "Ostrow", "Grey", "Hollis", "Sparrow", "Kade"};
    c = Captain(); c.seed = hash3((int)planet.seed, (int)(playTime / 1200), 0xCA7, seed); for (auto& q : caps) if (q.seed == c.seed) return false; Rng r(c.seed); std::string first = A[r.i(0, 23)]; c.name = first + " " + B[r.i(0, 23)]; c.trait = r.i(0, TRAIT_N - 1); c.paint = r.i(1, PAINT_N - 1); c.home = curSys; for (auto& q : caps) if (q.trait == c.trait && r.chance(0.7f)) c.trait = (c.trait + 1) % TRAIT_N; return true;
}
int Game::capFee() const { return act2() ? 150 + 150 * (int)caps.size() : 60 + 30 * (int)caps.size(); }
bool Game::hireCaptain() {
    Captain c; if (!capForHire(c)) return false; if ((int)caps.size() >= capMax()) { toast(act2() ? capMax() < CAP_MOST ? "You lead as many as you can. When your house reaches rank " + std::to_string(capNext()) + ", you can lead one more." : std::string("Ten captains is as many as anybody can lead.") : capMax() < 6 ? std::string("You lead as many as you can. Light another star to lead one more.") : std::string("Six captains is as many as you can lead until the Heart is lit."), {1, 0.65f, 0.5f}); sfx(S_DENY); return false; } int fee = capFee(); if (lumen < fee && !creative) { toast(fmt("The fee is %d Lumen.", fee), {1, 0.65f, 0.5f}); sfx(S_DENY); return false; }
    if (!creative) lumen -= fee; caps.push_back(c); capSel = (int)caps.size() - 1; record(c.name + " flies for you now. Press M to send them out.", {1, 0.85f, 0.5f}); sfx(S_KINDLE, 0.6f); discover(c.seed, "Captain", c.name, std::string(TRAIT_NAME[c.trait]) + ". " + TRAIT_TEXT[c.trait], 0); seeCaptain(); save(); return true;
}
void Game::seeCaptain() { // dress the pilot, or take them off the floor once hired, so nobody walks around an empty spot
    Captain c; bool there = capForHire(c); for (auto& f : planet.folk) if ((f.look & 15) == 9) f.look = 9 + 16 * c.paint; for (size_t i = 0; i < planet.folk.size(); i++) if ((planet.folk[i].look & 15) == 9 && !there) { vec3 p = planet.folk[i].p; auto& P = planet.floor.posts; P.erase(std::remove_if(P.begin(), P.end(), [&](vec3 q) { return hypotf(q.x - p.x, q.z - p.z) < 0.1f; }), P.end()); planet.folk.erase(planet.folk.begin() + (long)i); break; }
}
void Game::uiCaptain() { // the hiring desk is wherever the pilot stands
    Captain c; if (!capForHire(c)) { screen = UI_NONE; return; } float w = std::min(640.0f, W - 40), h = 372, x = W / 2 - w / 2, y = H / 2 - h / 2; rect(0, 0, W, H, {0, 0, 0, 0.45f}); panel(x, y, w, h, c.name.c_str()); text(x + w - 24, y + 20, 18, moneyText(lumen) + " Lumen", CYA, 2);
    rect(x + 22, y + 64, 170, 214, {1, 1, 1, 0.045f}); ModelBatch b; addPerson(b, {}, 0, 9 + 16 * c.paint, 1); preview(b, x + 107, y + 262, 112, PI + 0.35f + 0.35f * sinf(time * 0.5f), 0.08f);
    float X = x + 214, yy = y + 68; text(X, yy, 15, "Pilot for hire", DIM); yy += 26; text(X, yy, 20, TRAIT_NAME[c.trait], AMB); yy = wrap(X, yy + 28, w - 240, 15.5f, TRAIT_TEXT[c.trait], INK); yy = wrap(X, yy + 12, w - 240, 15, "Captains light stars, haul ore, survey and stand guard while you do something else. They use supplies from your backpack and the Vault.", DIM); yy += 12; text(X, yy, 15, fmt("You lead %d of %d. ", (int)caps.size(), capMax()) + (act2() ? capMax() < CAP_MOST ? "Your house brings one more at rank " + std::to_string(capNext()) + "." : std::string() : std::string(capMax() < 6 ? "Every star you light adds one." : "")), CYA);
    int fee = capFee(); bool room = (int)caps.size() < capMax(), ok = room && (lumen >= fee || creative); if (button(x + 214, y + h - 64, 200, 42, room ? "Hire: " + moneyText(fee) + " Lumen" : "You have a full crew", ok, ok)) { if (hireCaptain()) { mapSel = -1; screen = UI_MAP; return; } } if (button(x + w - 134, y + h - 64, 112, 42, "Not now")) screen = UI_NONE;
}

// ---- in space, circling the base of the star they are at ----------------------------------------------------------------------------------------
vec3 Game::capShip(int i) const { vec3 c = spaceBases.empty() ? vec3(0, 0, 1500) : spaceBases[0].pos; float a = time * 0.16f + i * 2.1f, R = 190 + 26.0f * i; return c + vec3(cosf(a) * R, 34 + 14 * sinf(a * 2 + i), sinf(a) * R); }
void Game::drawCaptains(Scene& s) { for (size_t i = 0; i < caps.size(); i++) { const Captain& c = caps[i]; if (c.target != curSys || (c.state != CA_GUARD && c.state != CA_WORK)) continue; float a = time * 0.16f + (float)i * 2.1f; vec3 d(-sinf(a), 0, cosf(a)), q = capShip((int)i) - s.cam; if (length(q) > 2600) continue; addShipIn(s.models, translate(q) * rotY(-atan2f(d.x, -d.z)) * rotZ(0.35f) * scale(vec3(1.5f)), 1, 1, c.paint, (int)(c.seed % HULL_N)); bill(s.padd, q - d * 6.0f, 5, {0.55f, 0.8f, 1}, 0.9f); quadBeam(s.padd, q - d * 6.0f, q - d * 40.0f, 1.0f, {0.4f, 0.65f, 1}, 0.35f); } }
