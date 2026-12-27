// Factories: belts carry what Extractors, Harvesters and Loaders give, and a Press makes something out of it.
// The parts are gadgets, so they live in the list of their world, a wire can stop them and Shades can break them.
// Everything moves in the same tenths of a second as the light in the wires. Belts are gone through from the far end back,
// so a full line moves as one.
#include <algorithm>
#include "game.h"
#include "uikit.h"

static const ivec3 WAY[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}; static const char* WAY_NAME[6] = {"east", "west", "up", "down", "south", "north"}; static const int FLAT[4] = {0, 1, 4, 5};
static ivec3 step1(ivec3 p, int d, int up = 0) { return {wrapi(p.x + WAY[d].x), p.y + WAY[d].y + up, wrapi(p.z + WAY[d].z)}; }
constexpr float SPEED = 2, HARVEST = 0.2f, LOAD = 0.5f, FAR = 26; // blocks a second, things a second, things a second, and how far a Spire reaches
enum { FINE, HELD, NO_SPIRE, WEAK, NO_BELT, FULL, HUNGRY, EMPTY, TOO_MANY, NO_STORE }; // why it stands still
struct Made { uint8_t out; float perMin; Ingr in[3]; const char* many; };
static const Made MAKES[] = {{I_CIRCUIT, 4, {{I_COPPER, 2}, {I_EMBER, 1}, {0, 0}}, "Circuits"}, {I_MEDGEL, 1.5f, {{I_FIBER, 8}, {I_EMBER, 1}, {0, 0}}, "Medgels"}, {I_CELL, 2, {{I_EMBER, 3}, {I_FIBER, 3}, {0, 0}}, "Launch Cells"},
    {I_CRATE0 + GD_FOOD, 1, {{I_FIBER, 6}, {0, 0}, {0, 0}}, "Provisions"}, {I_CRATE0 + GD_METAL, 0.75f, {{I_FERRITE, 8}, {I_EMBER, 1}, {0, 0}}, "Ingots"}, {I_CRATE0 + GD_GLASS, 0.55f, {{B_SAND, 6}, {I_EMBER, 2}, {0, 0}}, "Emberglass"}, {I_CRATE0 + GD_MEDS, 0.40f, {{I_FIBER, 8}, {I_EMBER, 1}, {I_ANYEXO, 1}}, "Medicine"}, {I_CRATE0 + GD_MACHINE, 0.33f, {{I_ALLOY, 3}, {I_CIRCUIT, 2}, {0, 0}}, "Machinery"}, {I_CRATE0 + GD_CURIO, 0.25f, {{I_ANYEXO, 1}, {I_ANYEXO, 1}, {I_CIRCUIT, 1}}, "Curios"}}; constexpr int PARTS_N = 3, MAKES_N = PARTS_N + GOOD_N; /* the crates come once the Heart burns */
static_assert(GOOD_N == CRATE_COUNT); static bool wild(const Made& m, int k) { return m.in[k].item == I_ANYEXO; } static int kindOf(const Made& m, int k) { return k == 0 || !wild(m, 0) ? 0 : 1; } // any exotic will do, and where it takes two they have to differ
static std::string takesText(const Made& m) { std::string t; int any = 0; for (int k = 0; k < 3; k++) any += wild(m, k); for (int k = 0; k < 3; k++) if (m.in[k].n) { if (wild(m, k) && any > 1) { if (!k) t = "2 different exotics"; continue; } t += (t.empty() ? "" : ", ") + std::to_string(m.in[k].n) + " " + (wild(m, k) ? "exotic" : m.in[k].item == B_SAND ? "sand" : itemName(m.in[k].item)) + (m.in[k].item == I_CIRCUIT && m.in[k].n > 1 ? "s" : ""); } return t; }
static const uint8_t LOADS[] = {I_FIBER, I_FERRITE, I_COPPER, I_EMBER, I_ALLOY, I_CIRCUIT, B_SAND, I_EXO0, I_EXO0 + 1, I_EXO0 + 2, I_EXO0 + 3, I_EXO0 + 4, I_EXO0 + 5, I_EXO0 + 6, I_EXO0 + 7}; constexpr int LOADS_N = 15;
static const Made& madeBy(const Gadget& a) { return MAKES[a.mode % MAKES_N]; } static uint8_t loadOf(const Gadget& a) { return LOADS[a.mode % LOADS_N]; }
static int powerOf(uint8_t b) { return b == B_PRESS ? 3 : b == B_HARVESTER ? 2 : b == B_LOADER ? 1 : 0; }
static float pathOf(const Gadget& a) { return a.rise && a.to == a.dir ? 1.5f : 1; } // up or down one takes half as long again
static uint8_t growsOn(int biome) { return biome == LUSH || biome == TOXIC || biome == PRISMATIC || biome == OCEAN ? (uint8_t)I_FIBER : (uint8_t)B_SAND; }

int Game::spireOn(int sys, int on, ivec3 p) const { // the nearest one on that world that burns and reaches this far
    int best = -1; float bd = FAR; for (size_t i = 0; i < posts.size(); i++) { auto& o = posts[i]; if (o.sys != sys || o.planet != on || !o.kindled) continue; float d = length(vec3(wrapd((float)(o.spire.x - p.x)), (float)(o.spire.y - p.y), wrapd((float)(o.spire.z - p.z)))); if (d < bd) { bd = d; best = (int)i; } } return best;
}
int Game::spireFor(ivec3 p) const { return spireOn(curSys, curPlanet, p); }
void Game::layBelts() { // where each belt leads, and in which order to go through them
    beltRun.clear(); auto& G = rigs[planet.seed].g; for (auto& a : G) if (a.b == B_BELT) {
        a.rise = 0; for (int d : FLAT) { a.go[d] = -1; if (d == (a.dir ^ 1)) continue; auto at = [&](int up) { auto i = gadAt.find(wrapi(a.p.x + WAY[d].x) + wrapi(a.p.z + WAY[d].z) * WSIZE + (a.p.y + up) * WSIZE * WSIZE); return i == gadAt.end() ? -1 : i->second; }; auto belt = [&](int i) { return i >= 0 && G[(size_t)i].b == B_BELT && G[(size_t)i].dir != (d ^ 1) && (d == a.dir || G[(size_t)i].dir == d); }; /* never into one that comes this way, and to the side only into one that leads away */
            int f = at(0); if (belt(f) || (d == a.dir && f >= 0 && (G[(size_t)f].b == B_PRESS || G[(size_t)f].b == B_STORE))) { a.go[d] = f; continue; } if (d != a.dir || (f >= 0 && isWorks(G[(size_t)f].b))) continue;
            if (int u = at(1); belt(u)) { a.go[d] = u; a.rise = 1; } else if (int w = at(-1); belt(w) && !isSolid(blockAt(step1(a.p, d)))) { a.go[d] = w; a.rise = -1; } } }
    std::vector<uint8_t> done(G.size(), 0); std::vector<int> trail; for (size_t i = 0; i < G.size(); i++) if (G[i].b == B_BELT && !done[i]) { // each after what it leads to
        trail.assign(1, (int)i); done[i] = 1; while (!trail.empty()) { int k = trail.back(), n = -1; for (int d : FLAT) if (int q = G[(size_t)k].go[d]; q >= 0 && G[(size_t)q].b == B_BELT && !done[(size_t)q]) n = q; if (n >= 0) { done[(size_t)n] = 1; trail.push_back(n); } else { beltRun.push_back(k); trail.pop_back(); } } }
}
bool Game::toVault(uint8_t item) { if (isCargo(item)) return false; if (!creative && !vaultLinked()) return false; vault[item] = std::min(9999, vault[item] + 1); return true; }
bool Game::takes(int i, uint8_t item, bool put, int side) { // whether a belt or a Press has room for this, and in it goes
    Gadget& a = rigs[planet.seed].g[(size_t)i]; if (a.held) return false; if (a.b == B_BELT) { if (a.item) return false; if (put) { a.item = item; a.from = (uint8_t)side; a.to = a.dir; a.t = 0; } return true; }
    if (a.b == B_STORE) { if (!isCargo(item) || a.why == NO_SPIRE || a.why == TOO_MANY || inStore(a) >= STORE_MAX) return false; if (put) a.crate[item - I_CRATE0]++; return true; }
    if (a.b != B_PRESS || isCargo(item) || (a.why >= HELD && a.why <= WEAK) || a.why == TOO_MANY) return false; const Made& m = madeBy(a); for (int k = 0; k < 3; k++) { if (!m.in[k].n || a.has[k] >= 2 * m.in[k].n) continue; if (wild(m, k)) { if (item < I_EXO0 || item >= I_EXO0 + EXO_COUNT) continue; int j = kindOf(m, k); if (a.has[k] ? a.kind[j] != item : j && a.has[0] && a.kind[0] == item) continue; if (!j && wild(m, 1) && a.has[1] && a.kind[1] == item) continue; if (put) a.kind[j] = item; } else if (m.in[k].item != item) continue; if (put) a.has[k]++; return true; }
    return put ? toVault(item) : creative || vaultLinked(); /* what it has no use for goes on to the Vault, so that nothing ever gets stuck in front of it */
}
bool Game::leads(ivec3 p, bool full) { // is there a belt beside it that leads away
    for (int d : FLAT) if (Gadget* a = gadget(step1(p, d)); a && a->b == B_BELT && a->dir != (d ^ 1) && (!full || (!a->item && !a->held))) return true; return false;
}
int Game::emit(ivec3 p, uint8_t item) { // onto a belt beside it: 0 there is none, 1 done, 2 no room now. Several belts take turns
    static int turn = 0; if (!leads(p)) return 0; turn++; for (int k = 0; k < 4; k++) { int d = FLAT[(k + turn) & 3]; if (Gadget* a = gadget(step1(p, d)); a && a->b == B_BELT && a->dir != (d ^ 1) && !a->item && !a->held) { a->item = item; a->from = (uint8_t)(d ^ 1); a->to = a->dir; a->t = 0; return 1; } } return 2;
}
void Game::emptyPress(Gadget& a) { // what is in it comes back to you
    if (a.b != B_PRESS) return; const Made& m = madeBy(a); for (int k = 0; k < 3; k++) { int n = a.has[k] + (a.work > 0 && a.work < 1 ? m.in[k].n : 0); if (n && m.in[k].n) give(wild(m, k) ? a.kind[kindOf(m, k)] : m.in[k].item, n, false); a.has[k] = 0; } if (a.work >= 1) give(m.out, 1, false); a.work = 0;
}
// ---- the Store ----------------------------------------------------------------------------------------------------------------------
int Game::storeFor(int post) const { auto r = rigs.find(planet.seed); if (r == rigs.end()) return -1; auto& G = r->second.g; for (size_t i = 0; i < G.size(); i++) if (G[i].b == B_STORE && spireFor(G[i].p) == post) return (int)i; return -1; }
bool Game::shipBy(ivec3 p) const { return ship.ok && !inSpace && ship.sys == curSys && ship.planet == curPlanet && length(vec3(wrapd(ship.pos.x - (float)p.x), ship.pos.y - (float)p.y, wrapd(ship.pos.z - (float)p.z))) < FAR; }
bool Game::stow(uint8_t item) { // a crate from a belt or a Press that is taken down: into the Store, or your ship
    int g = item - I_CRATE0; ivec3 me{(int)floorf(pl.pos.x), (int)floorf(pl.pos.y), (int)floorf(pl.pos.z)}; if (int s = spireFor(me); s >= 0) if (int i = storeFor(s); i >= 0) if (Gadget& a = rigs[planet.seed].g[(size_t)i]; inStore(a) < STORE_MAX) { a.crate[g]++; return true; } if (shipBy(me) && holdUsed() < holdMax()) { hold[(size_t)g]++; return true; } return false;
}
int Game::loadShip(Gadget& a) { // the dearest first, since the hold may not take them all
    int all = 0; std::string t; for (int g = GOOD_N; g-- > 0;) { int n = std::min<int>(a.crate[g], holdMax() - holdUsed()); if (n <= 0) continue; a.crate[g] = (uint8_t)(a.crate[g] - n); hold[(size_t)g] += n; claim(g, n); all += n; t += (t.empty() ? "" : ", ") + std::to_string(n) + " " + GOODS[g].name; }
    if (!all) return 0; int left = inStore(a); done("Loaded " + t + "." + (left ? " Your hold is full, so " + std::to_string(left) + (left > 1 ? " crates stay here." : " crate stays here.") : ""), {0.62f, 1, 0.72f}); sfx(S_PICK, 0.8f, 0.8f); if (act2()) { if (tripAuto || trip < 0) { tripAuto = true; pointAt(); } refreshAdvice(); } return all;
}
int Game::storeWorth(const Gadget& a, int& at) const { // at the star that pays best for most of it, before the broker's fee
    if (!act2()) return 0; float best = 0; at = -1; float sum = 0; for (int g = 0; g < GOOD_N; g++) if (a.crate[g]) { Lead l = bestPort(g, curSys, 99); if (l.star < 0) continue; float v = l.unit * (float)a.crate[g]; sum += v; if (v > best) { best = v; at = l.star; } } return (int)sum;
}
std::string Game::storeText(const Gadget& a, bool brief) const {
    int n = inStore(a), at = -1; if (!n) return "Empty. It holds 64 crates of trade goods"; std::string t; for (int g = GOOD_N; g-- > 0;) if (a.crate[g] && !brief) t += (t.empty() ? "" : ", ") + std::to_string((int)a.crate[g]) + " " + GOODS[g].name; t += (brief ? "" : ". ") + std::to_string(n) + (brief ? " of 64 crates" : " of 64"); int v = storeWorth(a, at); if (v > 0) t += ", worth about " + moneyText(v) + " Lumen"; return t;
}
float Game::perMinute(int make, int biome) const { const Made& m = MAKES[make % MAKES_N]; return m.perMin * (isCargo(m.out) && goodFor(biome < 0 ? (int)planet.biome : biome) == m.out - I_CRATE0 ? 1.5f : 1); } // a world makes half as many again of what it is good for
std::string Game::makesText(const Outpost& o) const { // what the Presses of an outpost make, for its Spire
    if (o.sys != curSys || o.planet != curPlanet) return ""; auto r = rigs.find(planet.seed); if (r == rigs.end()) return ""; float n[MAKES_N] = {}; int all = 0, idle = 0; for (auto& a : r->second.g) if (a.b == B_PRESS) if (int s = spireFor(a.p); s >= 0 && &posts[(size_t)s] == &o) { all++; if (a.on) n[a.mode % MAKES_N] += perMinute(a.mode) * o.eff; else idle++; }
    if (!all) return ""; std::string t; for (int k = 0; k < MAKES_N; k++) if (n[k] > 0) t += (t.empty() ? "" : ", ") + fmt("%.1f ", n[k]) + MAKES[k].many; if (!t.empty()) t += " a minute"; if (idle) t += (t.empty() ? "" : ". ") + std::to_string(idle) + (idle > 1 ? " Presses wait" : " Press waits"); return t;
}

void Game::tickFactory() { // a tenth of a second
    auto& G = rigs[planet.seed].g; static std::vector<int> use, presses, stores; use.assign(posts.size(), 0); presses.assign(posts.size(), 0); stores.assign(posts.size(), 0); static std::vector<int> at; at.assign(G.size(), -1); bool any = false;
    for (size_t i = 0; i < G.size(); i++) { Gadget& a = G[i]; if (!isWorks(a.b) || a.b == B_BELT) continue; any = true; int s = at[i] = spireFor(a.p); a.why = FINE; if (a.held) a.why = HELD; else if (s < 0) a.why = creative ? FINE : NO_SPIRE; else if (a.b == B_PRESS && ++presses[(size_t)s] > PRESS_MAX) a.why = TOO_MANY; else if (a.b == B_STORE && ++stores[(size_t)s] > 1) a.why = TOO_MANY; else { use[(size_t)s] += powerOf(a.b); if (posts[(size_t)s].eff < 0.25f && !creative) a.why = WEAK; } }
    for (size_t i = 0; i < posts.size(); i++) if (auto& o = posts[i]; o.sys == curSys && o.planet == curPlanet && o.works != use[i]) { o.works = use[i]; refreshPost(o); }
    // the belts, from the far end back
    for (int i : beltRun) { Gadget& a = G[(size_t)i]; a.out = false; if (!a.item || a.held) continue;
        int front = a.go[a.dir]; if (front < 0 && a.t >= 0.5f && a.to == a.dir) { // nothing ahead that carries on. A Vault Crate or a Spire will do, or else a belt to the left or right, in turn
            uint8_t b = blockAt(step1(a.p, a.dir)); if (b != B_CRATE && b != B_SPIRE) { int l = a.dir < 2 ? 4 : 0, r = l + 1; if (a.turn) std::swap(l, r); int d = a.go[l] >= 0 && takes(a.go[l], a.item, false, 0) ? l : a.go[r] >= 0 && takes(a.go[r], a.item, false, 0) ? r : -1; if (d < 0) { a.t = 0.5f; continue; } a.to = (uint8_t)d; a.turn = d == l ? !a.turn : a.turn; } }
        float len = pathOf(a), t = a.t; a.t = std::min(len, t + SPEED * 0.1f); a.out = a.t > t; if (a.t < len - 0.001f) continue; int n = a.go[a.to]; if (n >= 0 ? takes(n, a.item, true, a.to ^ 1) : a.to == a.dir && (blockAt(step1(a.p, a.dir)) == B_CRATE || blockAt(step1(a.p, a.dir)) == B_SPIRE) && toVault(a.item)) { a.item = 0; a.t = 0; } }
    if (any) for (size_t i = 0; i < G.size(); i++) { Gadget& a = G[i]; if (!isWorks(a.b) || a.b == B_BELT || a.b == B_STORE) continue; a.on = false; if (a.why != FINE) continue; float eff = creative || at[i] < 0 ? 1 : posts[(size_t)at[i]].eff;
        if (a.b == B_PRESS) { const Made& m = madeBy(a);
            if (a.work <= 0) { bool all = true; for (int k = 0; k < 3; k++) all &= a.has[k] >= m.in[k].n; if (!all) { a.why = HUNGRY; continue; } for (int k = 0; k < 3; k++) a.has[k] = (uint8_t)(a.has[k] - m.in[k].n); a.work = 0.0001f; }
            a.work = std::min(1.0f, a.work + 0.1f * eff * perMinute(a.mode) / 60); a.on = true; if (a.work < 1) continue; int e = emit(a.p, m.out); if (!e && isCargo(m.out)) { bool by = false; for (int d = 0; d < 6 && !e; d++) if (int n = a.by[d]; n >= 0 && G[(size_t)n].b == B_STORE) { by = true; if (takes(n, m.out, true, d ^ 1)) e = 1; } if (!e) { a.why = by ? FULL : NO_STORE; a.on = false; continue; } } if (e == 2 || (!e && !toVault(m.out))) { a.why = FULL; a.on = false; continue; } a.work = 0; sfx(S_PLACE, nearby(a.p, 0.5f), 0.5f); if (!e) burst(vec3(a.p.x + 0.5f, a.p.y + 1.1f, a.p.z + 0.5f), {1, 0.75f, 0.4f}, 4, 1.5f, 0.6f, 0.07f, true); continue; }
        if (a.b == B_LOADER && !leads(a.p)) { a.why = NO_BELT; continue; } uint8_t it = a.b == B_LOADER ? loadOf(a) : growsOn(planet.biome); if (a.b == B_LOADER && !creative && vault[it] < 1) { a.why = EMPTY; continue; }
        a.work = std::min(1.0f, a.work + 0.1f * eff * (a.b == B_LOADER ? LOAD : HARVEST)); a.on = true; if (a.work < 1) continue; int e = emit(a.p, it); if (e == 2 || (!e && !toVault(it))) { a.why = FULL; a.on = false; continue; } a.work = 0; if (a.b == B_LOADER && !creative) vault[it]--; }
    if (any) for (size_t i = 0; i < G.size(); i++) if (Gadget& a = G[i]; a.b == B_PRESS || a.b == B_HARVESTER) { /* how much of the last minute or so it has worked, which is what it keeps up while you are away. Waiting for a full Store does not count against it, since that may be emptied */
        if (a.why == HELD || a.why == NO_SPIRE || a.why == TOO_MANY || a.why == NO_STORE) { a.charge = 0; continue; } if (a.why == FULL && a.b == B_PRESS && isCargo(madeBy(a).out)) if (int st = at[i] < 0 ? -1 : storeFor(at[i]); st >= 0 && inStore(G[(size_t)st]) >= STORE_MAX) continue; a.charge = clampf(a.charge + ((a.on ? 1.0f : 0.0f) - a.charge) / 600, 0, 1); }
}

// ---- while you are away ----------------------------------------------------------------------------------------------------------------
// Belts stand still then. Extractors and Harvesters bring what they bring straight to the Vault, and each Press takes from there what it
// needs, as fast as it worked while you were there and no faster. Since a Press sends on to the Vault whatever is too much for it, that
// comes to the same as if you had stayed.
int Game::worksOf(int post) const { // the power its factory takes, for a world you are not on
    const Outpost& o = posts[(size_t)post]; if (o.sys < 0 || o.sys >= (int)stars.size() || o.planet < 0 || o.planet >= 5) return 0; auto r = rigs.find(stars[(size_t)o.sys].pseed[o.planet]); if (r == rigs.end()) return 0; int n = 0, presses = 0; for (auto& a : r->second.g) if (isWorks(a.b) && powerOf(a.b) && !a.held && spireOn(o.sys, o.planet, a.p) == post && (a.b != B_PRESS || ++presses <= PRESS_MAX)) n += powerOf(a.b); return n;
}
bool Game::fromVault(Gadget& a) { // what one of its things takes, if the Vault has all of it
    const Made& m = madeBy(a); uint8_t it[3] = {}; for (int k = 0; k < 3; k++) if (m.in[k].n) { it[k] = m.in[k].item; if (wild(m, k)) { int b = -1; for (int e = I_EXO0; e < I_EXO0 + EXO_COUNT; e++) if (!(k && wild(m, 0) && e == it[0]) && (b < 0 || vault[(size_t)e] > vault[(size_t)b])) b = e; it[k] = (uint8_t)b; } if (vault[it[k]] < m.in[k].n && !creative) return false; }
    for (int k = 0; k < 3; k++) if (m.in[k].n) { if (!creative) vault[it[k]] -= m.in[k].n; if (wild(m, k)) a.kind[kindOf(m, k)] = it[k]; } return true;
}
void Game::stepAway(float dt) {
    awayT += dt; if (awayT < 1) return; float d = std::min(awayT, 5.0f); awayT = 0;
    for (size_t i = 0; i < posts.size(); i++) { const Outpost& o = posts[i]; if (!o.kindled || (!inSpace && o.sys == curSys && o.planet == curPlanet) || o.sys < 0 || o.sys >= (int)stars.size() || o.planet < 0 || o.planet >= 5) continue; auto r = rigs.find(stars[(size_t)o.sys].pseed[o.planet]); if (r == rigs.end()) continue; const int biome = stars[(size_t)o.sys].pbiome[o.planet]; Gadget* store = nullptr;
        for (auto& a : r->second.g) if (a.b == B_STORE && !store && spireOn(o.sys, o.planet, a.p) == (int)i) store = &a;
        for (auto& a : r->second.g) { if ((a.b != B_PRESS && a.b != B_HARVESTER) || a.held || a.charge <= 0.01f || spireOn(o.sys, o.planet, a.p) != (int)i) continue; float pace = o.eff * a.charge * d;
            if (a.b == B_HARVESTER) { a.work += HARVEST * pace; while (a.work >= 1) { a.work -= 1; vault[growsOn(biome)] = std::min(9999, vault[growsOn(biome)] + 1); } continue; }
            const Made& m = madeBy(a); if (a.work < 1) { if (a.work <= 0) { bool all = true; for (int k = 0; k < 3; k++) all &= a.has[k] >= m.in[k].n; if (all) for (int k = 0; k < 3; k++) a.has[k] = (uint8_t)(a.has[k] - m.in[k].n); else if (!fromVault(a)) continue; a.work = 0.0001f; } a.work = std::min(1.0f, a.work + pace * perMinute(a.mode, biome) / 60); }
            if (a.work < 1) continue; if (!isCargo(m.out)) { vault[m.out] = std::min(9999, vault[m.out] + 1); a.work = 0; continue; } if (!store || inStore(*store) >= STORE_MAX) continue; store->crate[m.out - I_CRATE0]++; a.work = 0;
            if (inStore(*store) >= STORE_MAX) record("The Store on " + stars[(size_t)o.sys].pname[o.planet] + " is full. Its Presses wait until somebody collects.", {1, 0.85f, 0.5f}); } }
}
int Game::inStores(int sys, int g) const { // on all the worlds of a star
    int n = 0; if (sys < 0 || sys >= (int)stars.size() || rigs.empty()) return 0; const StarSys& s = stars[(size_t)sys]; for (int p = 0; p < s.nPlanets; p++) if (auto r = rigs.find(s.pseed[p]); r != rigs.end()) for (auto& a : r->second.g) if (a.b == B_STORE) n += a.crate[g]; return n;
}
void Game::fromStores(int sys, int g, int n) { const StarSys& s = stars[(size_t)sys]; for (int p = 0; p < s.nPlanets; p++) if (auto r = rigs.find(s.pseed[p]); r != rigs.end()) for (auto& a : r->second.g) if (a.b == B_STORE) { int k = std::min<int>(n, a.crate[g]); a.crate[g] = (uint8_t)(a.crate[g] - k); n -= k; } }

void Game::rideBelts(float dt) { // whoever stands on one is carried along, slower than a walk
    if (beltRun.empty() || aboard || !pl.ground) return; Gadget* a = gadget({(int)floorf(pl.pos.x), (int)floorf(pl.pos.y + 0.05f), (int)floorf(pl.pos.z)}); if (!a || a->b != B_BELT || a->held) return; vec3 p = pl.pos + vec3((float)WAY[a->dir].x, 0, (float)WAY[a->dir].z) * (1.2f * dt); if (collide(p, 0.3f, 1.78f)) return; p.x = wrapf(p.x); p.z = wrapf(p.z); pl.pos = p;
}

// ---- you and the E key -----------------------------------------------------------------------------------------------------------
std::string Game::worksVerb(const Gadget& a) { return a.b == B_BELT ? "Turn it" : a.b == B_LOADER ? "Choose what it loads" : a.b == B_PRESS ? "Choose what it makes" : a.b == B_STORE ? shipBy(a.p) ? inStore(a) ? "Load your ship" : "Look inside" : "Look inside" : "Check its power"; }
bool Game::useWorks(Gadget& a) { // whether there is something to say about it afterwards
    if (a.b == B_BELT) { static const uint8_t NEXT[6] = {4, 5, 0, 0, 1, 0}; a.dir = NEXT[a.dir]; a.to = a.dir; a.t = std::min(a.t, 0.5f); gadFresh = false; indexGadgets(); return true; }
    if (a.b == B_PRESS || a.b == B_LOADER) { pickAt = a.p; screen = UI_PICK; sfx(S_CLICK); return false; }
    if (a.b != B_STORE || !inStore(a)) return true; if (!shipBy(a.p)) { toast(storeText(a) + ". Park your ship within 26 blocks to load it.", {0.7f, 0.95f, 1}, 8); sfx(S_CLICK); return false; }
    if (!loadShip(a)) { toast("Your hold is full. Sell something first.", {1, 0.7f, 0.5f}); sfx(S_DENY); } return false;
}
void Game::pick(int mode) { // what a Press makes from now on, or a Loader loads
    Gadget* q = gadget(pickAt); if (!q || (q->b != B_PRESS && q->b != B_LOADER)) return; Gadget& a = *q; if (a.b == B_LOADER) { a.mode = (uint8_t)(mode % LOADS_N); return; } if (mode < 0 || mode >= MAKES_N || (mode >= PARTS_N && !act2()) || mode == a.mode) return; emptyPress(a); a.mode = (uint8_t)mode; a.charge = 0; a.kind[0] = a.kind[1] = 0; if (a.why == FULL || a.why == NO_STORE) a.why = HUNGRY;
}
void Game::uiPick() { // every choice at once, and what each one takes
    Gadget* q = gadget(pickAt); if (!q || (q->b != B_PRESS && q->b != B_LOADER)) { screen = UI_NONE; return; } const Gadget a = *q; const bool press = a.b == B_PRESS; const int n = press ? act2() ? MAKES_N : PARTS_N : LOADS_N, best = goodFor(planet.biome); float rh = press ? 38.0f : 34.0f, w = press ? 640.0f : 420.0f, h = 66 + (press ? 24.0f : 0.0f) + rh * (float)n + (press ? 92.0f : 58.0f); h = std::min(h, H - 20); rh = (h - (press ? 182.0f : 124.0f)) / (float)n; float x = W / 2 - w / 2, y = H / 2 - h / 2, yy = y + 62;
    rect(0, 0, W, H, {0, 0, 0, 0.45f}); panel(x, y, w, h, press ? "What should this Press make?" : "What should this Loader load?"); float c1 = x + 34, c2 = x + 172, c3 = x + w - 170, c4 = x + w - 34; if (press) { text(c2, yy, 13, "Each takes", DIM); text(c3, yy, 13, "A minute", DIM, 2); if (act2()) text(c4, yy, 13, "Lumen a minute", DIM, 2); yy += 24; }
    for (int k = 0; k < n; k++, yy += rh) { bool on = a.mode % (press ? MAKES_N : LOADS_N) == k, ov = over(x + 22, yy, w - 44, rh - 4); rect(x + 22, yy, w - 44, rh - 4, on ? al(AMB, 0.22f) : vec4(1, 1, 1, ov ? 0.12f : 0.045f)); if (on) frameBox(x + 22, yy, w - 44, rh - 4, al(AMB, 0.7f)); float ty = yy + rh / 2 - 11;
        if (press) { const Made& m = MAKES[k]; bool good = isCargo(m.out), fast = good && m.out - I_CRATE0 == best; float per = perMinute(k); text(c1, ty, 17, m.many, INK); text(c2, ty + 1, 15, takesText(m), al(INK, 0.85f)); text(c3, ty, 16, fmt(per < 1 ? "%.2f" : "%.1f", per), fast ? GRN : INK, 2); if (act2() && good) text(c4, ty, 16, fmt("%.0f", per * (float)GOODS[m.out - I_CRATE0].price), CYA, 2); }
        else { uint8_t it = LOADS[k]; int v = creative ? 1 : vault[it]; icon(it, c1 - 4, yy + (rh - 4) / 2 - 12, 24, v ? 1 : 0.4f); text(c1 + 28, ty, 16, it == B_SAND ? "Sand" : itemName(it), v ? INK : DIM); text(c4, ty, 15, creative ? std::string() : moneyText(vault[it]) + " in the Vault", v ? GRN : DIM, 2); }
        if (ov && in->mpressed[0]) { pick(k); screen = UI_NONE; sfx(S_CLICK); toast(worksState(pickAt) + ".", {0.7f, 0.95f, 1}); return; } }
    if (press) wrap(x + 24, yy + 6, w - 170, 14, act2() ? std::string("With full power, at ordinary prices. This world is good for ") + GOODS[best].name + ", so a Press packs half as many again here. Crates need a Store." : std::string("With full power. Once the Heart burns, a Press can pack trade goods as well."), DIM); if (button(x + w - 134, y + h - 50, 110, 36, "Close")) screen = UI_NONE;
}
std::string Game::worksState(ivec3 p) { // what it does, and what keeps it from doing it
    Gadget* q = gadget(p); if (!q) return ""; Gadget& a = *q; char s[200];
    if (a.b == B_BELT) { std::string way = std::string(a.item ? "Carries " + std::string(itemName(a.item)) + " " : "Runs ") + WAY_NAME[a.dir]; if (a.held) return "Stopped by its wire"; if (isCargo(a.item) && a.item && a.t >= 0.5f && !a.out) { uint8_t f = blockAt(step1(a.p, a.dir)); if (f == B_CRATE || f == B_SPIRE || f == B_PRESS) return way + ". Crates of trade goods have to go to a Store"; } if (a.item && !isCargo(a.item) && a.t >= 0.5f && !a.out && blockAt(step1(a.p, a.dir)) == B_STORE) return way + ". A Store takes only crates of trade goods"; bool side = false; for (int d : FLAT) side |= d != a.dir && a.go[d] >= 0; uint8_t b = blockAt(step1(a.p, a.dir)); if (a.go[a.dir] < 0 && b != B_CRATE && b != B_SPIRE) return side ? way + ", then left or right" : way + " and ends here. It can lead to a belt, a Press, a Store, a Vault Crate or a Spire"; return a.item && !a.out && a.t >= 0.5f ? way + ". Waiting for room ahead" : way; }
    if (a.b == B_STORE) return a.why == NO_SPIRE ? "It needs a kindled Spire within 26 blocks" : a.why == TOO_MANY ? "This Spire has another Store already" : storeText(a) + (!inStore(a) && !act2() ? ". A Press packs those once the Heart burns" : "");
    int at = spireFor(a.p); float eff = creative || at < 0 ? 1 : posts[(size_t)at].eff; std::string does, stop; const Made& m = madeBy(a); auto rate = [&](float perMin) { snprintf(s, 200, perMin * eff < 10 ? "%.1f a minute" : "%.0f a minute", perMin * eff); return std::string(s); };
    if (a.b == B_HARVESTER) does = std::string("Gathers ") + (growsOn(planet.biome) == I_FIBER ? "Fiber" : "sand") + ", " + rate(HARVEST * 60) + (leads(a.p) ? ", onto the belt" : ", into the Vault");
    else if (a.b == B_LOADER) { does = std::string("Loads ") + itemName(loadOf(a)); if (!creative) does += ", " + std::to_string(vault[loadOf(a)]) + " in the Vault"; } else { float per = perMinute(a.mode); snprintf(s, 200, per * eff < 1 ? "%.2f a minute" : "%.1f a minute", per * eff); does = std::string("Makes ") + m.many + ", " + s; }
    switch (a.why) { case HELD: stop = "Switched off by its wire"; break; case NO_SPIRE: stop = "It needs a kindled Spire within 26 blocks"; break; case WEAK: stop = "Too little power here. Add a Solar Array"; break; case NO_BELT: stop = "It needs a belt beside it that leads away"; break; case FULL: stop = leads(a.p) ? "Waiting for room on the belt" : isCargo(m.out) && a.b == B_PRESS ? "The Store is full" : "The Vault is out of reach"; break; case EMPTY: stop = "The Vault has none left"; break; case TOO_MANY: stop = "This Spire runs four Presses already"; break; case NO_STORE: stop = "It needs a Store beside it, or a belt that leads to one"; break;
        case HUNGRY: { stop = "Belts have to bring it " + takesText(m) + ". Here now:"; int any = 0; for (int k = 0; k < 3; k++) if (a.has[k]) stop += (any++ ? ", " : " ") + std::to_string((int)a.has[k]) + " " + (wild(m, k) ? itemName(a.kind[kindOf(m, k)]) : itemName(m.in[k].item)); if (!any) stop += " nothing"; break; }
        default: if (eff < 1) { snprintf(s, 200, "Slow: the Spire has %.0f%% of the power it needs", eff * 100); stop = s; } } return stop.empty() ? does : does + ". " + stop;
}

// ---- drawing ---------------------------------------------------------------------------------------------------------------------
static vec3 colourOf(uint8_t it) { static const vec3 EXO[8] = {{0.45f, 0.85f, 0.40f}, {0.98f, 0.72f, 0.25f}, {0.60f, 0.88f, 1.0f}, {1.0f, 0.42f, 0.22f}, {0.72f, 0.90f, 0.30f}, {0.86f, 0.52f, 0.98f}, {0.95f, 0.92f, 0.70f}, {0.42f, 0.70f, 0.95f}};
    if (it >= I_EXO0 && it < I_EXO0 + 8) return EXO[it - I_EXO0]; if (isCargo(it)) return GOODS[it - I_CRATE0].col; switch (it) { case I_FIBER: return {0.46f, 0.72f, 0.32f}; case I_FERRITE: return {0.74f, 0.36f, 0.25f}; case I_COPPER: return {0.26f, 0.66f, 0.56f}; case I_EMBER: return {1.0f, 0.55f, 0.18f}; case I_ALLOY: return {0.68f, 0.72f, 0.80f}; case I_CIRCUIT: return {0.20f, 0.56f, 0.34f}; case I_MEDGEL: return {0.92f, 0.35f, 0.42f}; case I_CELL: return {0.95f, 0.80f, 0.30f}; case B_SAND: return {0.86f, 0.76f, 0.54f}; default: return {0.62f, 0.52f, 0.42f}; } }
void Game::drawWorks(ModelBatch& b, const Gadget& a, const mat4& T, float far) {
    const vec3 metal(0.66f, 0.68f, 0.72f), dark(0.28f, 0.30f, 0.35f), coil(0.88f, 0.54f, 0.24f), lamp(1.0f, 0.76f, 0.36f), dim(0.36f, 0.27f, 0.21f); float t = time;
    if (a.b == B_BELT) { // its own z runs the way it goes
        b.box(T, {-0.44f, -0.5f, -0.5f}, {0.44f, -0.39f, 0.5f}, {0.17f, 0.18f, 0.21f}); if (far < 40) { b.box(T, {-0.5f, -0.5f, -0.5f}, {-0.44f, -0.30f, 0.5f}, metal); b.box(T, {0.44f, -0.5f, -0.5f}, {0.5f, -0.30f, 0.5f}, metal); float go = a.held ? 0 : t * SPEED - floorf(t * SPEED); for (int k = 0; k < 2; k++) { float z = (float)k * 0.5f + go * 0.5f - 0.5f; vec3 c = a.held ? dim : coil * 0.75f; for (int x = -1; x <= 1; x++) { /* an arrow, so that you see which way */ float n = std::max(-0.5f, z - 0.075f * (float)abs(x)), f = std::min(0.5f, n + 0.085f); b.box(T, {(float)x * 0.11f - 0.055f, -0.39f, n}, {(float)x * 0.11f + 0.055f, -0.375f, f}, c, a.held ? 0 : 0.15f); } } }
        if (a.rise) { float lo = a.rise > 0 ? -0.5f : -1.5f, hi = a.rise > 0 ? 0.62f : -0.38f; for (int k = -1; k <= 1; k += 2) b.box(T, {k > 0 ? 0.40f : -0.5f, lo, 0.40f}, {k > 0 ? 0.5f : -0.40f, hi, 0.5f}, dark); }
        if (!a.item || far > 56) return; float at = std::min(pathOf(a), a.t + (a.out ? gadT * SPEED : 0)); vec3 p; auto way = [](int d) { return vec3((float)WAY[d].x, 0, (float)WAY[d].z); }; if (at < 0.5f) p = way(a.from) * (0.5f - at); else p = way(a.to) * (std::min(at, 1.0f) - 0.5f); if (at > 1) p.y += (at - 1) * 2 * (float)a.rise; // it comes in from any side, and leaves at the front
        vec3 c = colourOf(a.item); float e = a.item == I_EMBER || a.item == I_CELL ? 0.7f : a.item >= I_EXO0 && a.item < I_EXO0 + 8 ? 0.35f : 0; mat4 I = T; { vec3 o = vec3(T.m[12], T.m[13], T.m[14]); I = translate(o + p); } b.box(I, {-0.15f, -0.385f, -0.15f}, {0.15f, -0.10f, 0.15f}, c, e); if (far < 24) b.box(I, {-0.10f, -0.10f, -0.10f}, {0.10f, -0.06f, 0.10f}, c * 0.8f, e); return; }
    if (a.b == B_STORE) { // the more is in it, the higher it is stacked
        b.box(T, {-0.5f, -0.5f, -0.5f}, {0.5f, -0.38f, 0.5f}, dark); for (int x = -1; x <= 1; x += 2) for (int z = -1; z <= 1; z += 2) b.box(T, {(float)x * 0.44f - 0.06f, -0.38f, (float)z * 0.44f - 0.06f}, {(float)x * 0.44f + 0.06f, 0.38f, (float)z * 0.44f + 0.06f}, metal); b.box(T, {-0.5f, 0.38f, -0.5f}, {0.5f, 0.5f, 0.5f}, coil * 0.8f); int n = 0, all = inStore(a); for (int g = 0; g < GOOD_N; g++) for (int k = 0; k < a.crate[g]; k++, n++) if (n % 8 == 0) { int q = n / 8; float x = q & 1 ? 0.19f : -0.19f, z = q & 2 ? 0.19f : -0.19f, y = q & 4 ? -0.01f : -0.37f; b.box(T, {x - 0.17f, y, z - 0.17f}, {x + 0.17f, y + 0.34f, z + 0.17f}, GOODS[g].col * 0.85f); if (far < 24) b.box(T, {x - 0.175f, y + 0.14f, z - 0.175f}, {x + 0.175f, y + 0.20f, z + 0.175f}, dark); }
        b.box(T, {-0.12f, 0.5f, -0.12f}, {0.12f, 0.54f, 0.12f}, all >= STORE_MAX ? vec3(0.85f, 0.20f, 0.15f) : all ? lamp : dim, all ? 0.8f : 0); return; }
    vec3 light = a.on ? lamp : a.why == HELD ? dim : a.why == FINE || a.why == HUNGRY || a.why == FULL ? vec3(0.75f, 0.55f, 0.20f) : vec3(0.85f, 0.20f, 0.15f); float shine = a.on ? 1.0f : a.why == HELD ? 0 : 0.5f; // red when it cannot work, dull amber when it only waits
    if (a.b == B_HARVESTER) { b.box(T, {-0.44f, -0.5f, -0.44f}, {0.44f, -0.25f, 0.44f}, dark); b.box(T, {-0.19f, -0.25f, -0.19f}, {0.19f, 0.12f, 0.19f}, metal); mat4 R = T * rotY(a.on ? t * 2.4f : 0.4f); b.box(R, {-0.62f, 0.12f, -0.09f}, {0.62f, 0.22f, 0.09f}, coil); b.box(R, {-0.62f, -0.12f, -0.05f}, {-0.54f, 0.12f, 0.05f}, metal); b.box(R, {0.54f, -0.12f, -0.05f}, {0.62f, 0.12f, 0.05f}, metal); b.box(T, {-0.12f, 0.22f, -0.12f}, {0.12f, 0.38f, 0.12f}, light, shine); return; }
    if (a.b == B_LOADER) { vec3 c = colourOf(loadOf(a)); b.box(T, {-0.38f, -0.5f, -0.38f}, {0.38f, -0.25f, 0.38f}, dark); b.box(T, {-0.26f, -0.25f, -0.26f}, {0.26f, 0.06f, 0.26f}, metal); b.box(T, {-0.44f, 0.06f, -0.44f}, {0.44f, 0.25f, 0.44f}, dark); b.box(T, {-0.34f, 0.25f, -0.34f}, {0.34f, 0.30f, 0.34f}, c, 0.15f); float y = a.on ? 0.45f - 0.2f * a.work : 0.42f; b.box(T, {-0.13f, y - 0.11f, -0.13f}, {0.13f, y + 0.11f, 0.13f}, c, 0.3f); b.box(T, {-0.45f, 0.11f, -0.10f}, {0.45f, 0.19f, 0.10f}, light, shine); return; }
    // the Press, whose plate comes down while it works
    float k = a.on ? fabsf(sinf(t * 2.2f)) : 0, y = 0.12f - 0.24f * k * k; b.box(T, {-0.5f, -0.5f, -0.5f}, {0.5f, -0.25f, 0.5f}, dark); for (int x = -1; x <= 1; x += 2) for (int z = -1; z <= 1; z += 2) b.box(T, {x * 0.38f - 0.06f, -0.25f, z * 0.38f - 0.06f}, {x * 0.38f + 0.06f, 0.32f, z * 0.38f + 0.06f}, metal); b.box(T, {-0.5f, 0.32f, -0.5f}, {0.5f, 0.5f, 0.5f}, dark); b.box(T, {-0.30f, y - 0.08f, -0.30f}, {0.30f, y + 0.08f, 0.30f}, coil); b.box(T, {-0.07f, y, -0.07f}, {0.07f, 0.32f, 0.07f}, metal); b.box(T, {-0.25f, 0.5f, -0.25f}, {0.25f, 0.55f, 0.25f}, light, shine); if (a.work > 0 || a.on) b.box(T, {-0.14f, -0.25f, -0.14f}, {0.14f, -0.13f, 0.14f}, colourOf(madeBy(a).out), 0.3f);
}
