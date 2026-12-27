// Factories: belts carry what Extractors, Harvesters and Loaders give, and a Press makes something out of it.
// The parts are gadgets, so they live in the list of their world, a wire can stop them and Shades can break them.
// Everything moves in the same tenths of a second as the light in the wires. Belts are gone through from the far end back,
// so a full line moves as one.
#include <algorithm>
#include "game.h"

static const ivec3 WAY[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}; static const char* WAY_NAME[6] = {"east", "west", "up", "down", "south", "north"}; static const int FLAT[4] = {0, 1, 4, 5};
static ivec3 step1(ivec3 p, int d, int up = 0) { return {wrapi(p.x + WAY[d].x), p.y + WAY[d].y + up, wrapi(p.z + WAY[d].z)}; }
constexpr float SPEED = 2, HARVEST = 0.2f, LOAD = 0.5f, FAR = 26; // blocks a second, things a second, things a second, and how far a Spire reaches
enum { FINE, HELD, NO_SPIRE, WEAK, NO_BELT, FULL, HUNGRY, EMPTY, TOO_MANY }; // why it stands still
struct Made { uint8_t out; float perMin; Ingr in[3]; const char* many; };
static const Made MAKES[] = {{I_CIRCUIT, 4, {{I_COPPER, 2}, {I_EMBER, 1}, {0, 0}}, "Circuits"}, {I_MEDGEL, 1.5f, {{I_FIBER, 8}, {I_EMBER, 1}, {0, 0}}, "Medgels"}, {I_CELL, 2, {{I_EMBER, 3}, {I_FIBER, 3}, {0, 0}}, "Launch Cells"}}; constexpr int MAKES_N = 3;
static const uint8_t LOADS[] = {I_FIBER, I_FERRITE, I_COPPER, I_EMBER, I_ALLOY, I_CIRCUIT, B_SAND, I_EXO0, I_EXO0 + 1, I_EXO0 + 2, I_EXO0 + 3, I_EXO0 + 4, I_EXO0 + 5, I_EXO0 + 6, I_EXO0 + 7}; constexpr int LOADS_N = 15;
static const Made& madeBy(const Gadget& a) { return MAKES[a.mode % MAKES_N]; } static uint8_t loadOf(const Gadget& a) { return LOADS[a.mode % LOADS_N]; }
static int powerOf(uint8_t b) { return b == B_PRESS ? 3 : b == B_HARVESTER ? 2 : b == B_LOADER ? 1 : 0; }
static float pathOf(const Gadget& a) { return a.rise && a.to == a.dir ? 1.5f : 1; } // up or down one takes half as long again
static uint8_t growsOn(const Planet& p) { return p.plantDens > 0.05f ? (uint8_t)I_FIBER : (uint8_t)B_SAND; }

int Game::spireFor(ivec3 p) const { // the nearest one that burns and reaches this far
    int best = -1; float bd = FAR; for (size_t i = 0; i < posts.size(); i++) { auto& o = posts[i]; if (o.sys != curSys || o.planet != curPlanet || !o.kindled) continue; float d = length(vec3(wrapd((float)(o.spire.x - p.x)), (float)(o.spire.y - p.y), wrapd((float)(o.spire.z - p.z)))); if (d < bd) { bd = d; best = (int)i; } } return best;
}
void Game::layBelts() { // where each belt leads, and in which order to go through them
    beltRun.clear(); auto& G = rigs[planet.seed].g; for (auto& a : G) if (a.b == B_BELT) {
        a.rise = 0; for (int d : FLAT) { a.go[d] = -1; if (d == (a.dir ^ 1)) continue; auto at = [&](int up) { auto i = gadAt.find(wrapi(a.p.x + WAY[d].x) + wrapi(a.p.z + WAY[d].z) * WSIZE + (a.p.y + up) * WSIZE * WSIZE); return i == gadAt.end() ? -1 : i->second; }; auto belt = [&](int i) { return i >= 0 && G[(size_t)i].b == B_BELT && G[(size_t)i].dir != (d ^ 1) && (d == a.dir || G[(size_t)i].dir == d); }; /* never into one that comes this way, and to the side only into one that leads away */
            int f = at(0); if (belt(f) || (d == a.dir && f >= 0 && G[(size_t)f].b == B_PRESS)) { a.go[d] = f; continue; } if (d != a.dir || (f >= 0 && isWorks(G[(size_t)f].b))) continue;
            if (int u = at(1); belt(u)) { a.go[d] = u; a.rise = 1; } else if (int w = at(-1); belt(w) && !isSolid(blockAt(step1(a.p, d)))) { a.go[d] = w; a.rise = -1; } } }
    std::vector<uint8_t> done(G.size(), 0); std::vector<int> trail; for (size_t i = 0; i < G.size(); i++) if (G[i].b == B_BELT && !done[i]) { // each after what it leads to
        trail.assign(1, (int)i); done[i] = 1; while (!trail.empty()) { int k = trail.back(), n = -1; for (int d : FLAT) if (int q = G[(size_t)k].go[d]; q >= 0 && G[(size_t)q].b == B_BELT && !done[(size_t)q]) n = q; if (n >= 0) { done[(size_t)n] = 1; trail.push_back(n); } else { beltRun.push_back(k); trail.pop_back(); } } }
}
bool Game::toVault(uint8_t item) { if (!creative && !vaultLinked()) return false; vault[item] = std::min(9999, vault[item] + 1); return true; }
bool Game::takes(int i, uint8_t item, bool put, int side) { // whether a belt or a Press has room for this, and in it goes
    Gadget& a = rigs[planet.seed].g[(size_t)i]; if (a.held) return false; if (a.b == B_BELT) { if (a.item) return false; if (put) { a.item = item; a.from = (uint8_t)side; a.to = a.dir; a.t = 0; } return true; }
    if (a.b != B_PRESS || (a.why >= HELD && a.why <= WEAK) || a.why == TOO_MANY) return false; const Made& m = madeBy(a); for (int k = 0; k < 3; k++) if (m.in[k].n && m.in[k].item == item && a.has[k] < 2 * m.in[k].n) { if (put) a.has[k]++; return true; } return put ? toVault(item) : creative || vaultLinked(); /* what it has no use for goes on to the Vault, so that nothing ever gets stuck in front of it */
}
bool Game::leads(ivec3 p, bool full) { // is there a belt beside it that leads away
    for (int d : FLAT) if (Gadget* a = gadget(step1(p, d)); a && a->b == B_BELT && a->dir != (d ^ 1) && (!full || (!a->item && !a->held))) return true; return false;
}
int Game::emit(ivec3 p, uint8_t item) { // onto a belt beside it: 0 there is none, 1 done, 2 no room now. Several belts take turns
    static int turn = 0; if (!leads(p)) return 0; turn++; for (int k = 0; k < 4; k++) { int d = FLAT[(k + turn) & 3]; if (Gadget* a = gadget(step1(p, d)); a && a->b == B_BELT && a->dir != (d ^ 1) && !a->item && !a->held) { a->item = item; a->from = (uint8_t)(d ^ 1); a->to = a->dir; a->t = 0; return 1; } } return 2;
}
void Game::emptyPress(Gadget& a) { // what is in it comes back to you
    if (a.b != B_PRESS) return; const Made& m = madeBy(a); for (int k = 0; k < 3; k++) { int n = a.has[k] + (a.work > 0 && a.work < 1 ? m.in[k].n : 0); if (n && m.in[k].item) give(m.in[k].item, n, false); a.has[k] = 0; } if (a.work >= 1) give(m.out, 1, false); a.work = 0;
}
void Game::tickFactory() { // a tenth of a second
    auto& G = rigs[planet.seed].g; static std::vector<int> use, presses; use.assign(posts.size(), 0); presses.assign(posts.size(), 0); static std::vector<int> at; at.assign(G.size(), -1); bool any = false;
    for (size_t i = 0; i < G.size(); i++) { Gadget& a = G[i]; if (!isWorks(a.b) || a.b == B_BELT) continue; any = true; int s = at[i] = spireFor(a.p); a.why = FINE; if (a.held) a.why = HELD; else if (s < 0) a.why = creative ? FINE : NO_SPIRE; else if (a.b == B_PRESS && ++presses[(size_t)s] > PRESS_MAX) a.why = TOO_MANY; else { use[(size_t)s] += powerOf(a.b); if (posts[(size_t)s].eff < 0.25f && !creative) a.why = WEAK; } }
    for (size_t i = 0; i < posts.size(); i++) if (auto& o = posts[i]; o.sys == curSys && o.planet == curPlanet && o.works != use[i]) { o.works = use[i]; refreshPost(o); }
    // the belts, from the far end back
    for (int i : beltRun) { Gadget& a = G[(size_t)i]; a.out = false; if (!a.item || a.held) continue;
        int front = a.go[a.dir]; if (front < 0 && a.t >= 0.5f && a.to == a.dir) { // nothing ahead that carries on. A Vault Crate or a Spire will do, or else a belt to the left or right, in turn
            uint8_t b = blockAt(step1(a.p, a.dir)); if (b != B_CRATE && b != B_SPIRE) { int l = a.dir < 2 ? 4 : 0, r = l + 1; if (a.turn) std::swap(l, r); int d = a.go[l] >= 0 && takes(a.go[l], a.item, false, 0) ? l : a.go[r] >= 0 && takes(a.go[r], a.item, false, 0) ? r : -1; if (d < 0) { a.t = 0.5f; continue; } a.to = (uint8_t)d; a.turn = d == l ? !a.turn : a.turn; } }
        float len = pathOf(a), t = a.t; a.t = std::min(len, t + SPEED * 0.1f); a.out = a.t > t; if (a.t < len - 0.001f) continue; int n = a.go[a.to]; if (n >= 0 ? takes(n, a.item, true, a.to ^ 1) : a.to == a.dir && (blockAt(step1(a.p, a.dir)) == B_CRATE || blockAt(step1(a.p, a.dir)) == B_SPIRE) && toVault(a.item)) { a.item = 0; a.t = 0; } }
    if (any) for (size_t i = 0; i < G.size(); i++) { Gadget& a = G[i]; if (!isWorks(a.b) || a.b == B_BELT) continue; a.on = false; if (a.why != FINE) continue; float eff = creative || at[i] < 0 ? 1 : posts[(size_t)at[i]].eff;
        if (a.b == B_PRESS) { const Made& m = madeBy(a);
            if (a.work <= 0) { bool all = true; for (int k = 0; k < 3; k++) all &= a.has[k] >= m.in[k].n; if (!all) { a.why = HUNGRY; continue; } for (int k = 0; k < 3; k++) a.has[k] = (uint8_t)(a.has[k] - m.in[k].n); a.work = 0.0001f; }
            a.work = std::min(1.0f, a.work + 0.1f * eff * m.perMin / 60); a.on = true; if (a.work < 1) continue; int e = emit(a.p, m.out); if (e == 2 || (!e && !toVault(m.out))) { a.why = FULL; a.on = false; continue; } a.work = 0; sfx(S_PLACE, nearby(a.p, 0.5f), 0.5f); if (!e) burst(vec3(a.p.x + 0.5f, a.p.y + 1.1f, a.p.z + 0.5f), {1, 0.75f, 0.4f}, 4, 1.5f, 0.6f, 0.07f, true); continue; }
        if (a.b == B_LOADER && !leads(a.p)) { a.why = NO_BELT; continue; } uint8_t it = a.b == B_LOADER ? loadOf(a) : growsOn(planet); if (a.b == B_LOADER && !creative && vault[it] < 1) { a.why = EMPTY; continue; }
        a.work = std::min(1.0f, a.work + 0.1f * eff * (a.b == B_LOADER ? LOAD : HARVEST)); a.on = true; if (a.work < 1) continue; int e = emit(a.p, it); if (e == 2 || (!e && !toVault(it))) { a.why = FULL; a.on = false; continue; } a.work = 0; if (a.b == B_LOADER && !creative) vault[it]--; }
}
void Game::rideBelts(float dt) { // whoever stands on one is carried along, slower than a walk
    if (beltRun.empty() || aboard || !pl.ground) return; Gadget* a = gadget({(int)floorf(pl.pos.x), (int)floorf(pl.pos.y + 0.05f), (int)floorf(pl.pos.z)}); if (!a || a->b != B_BELT || a->held) return; vec3 p = pl.pos + vec3((float)WAY[a->dir].x, 0, (float)WAY[a->dir].z) * (1.2f * dt); if (collide(p, 0.3f, 1.78f)) return; p.x = wrapf(p.x); p.z = wrapf(p.z); pl.pos = p;
}

// ---- you and the E key -----------------------------------------------------------------------------------------------------------
std::string Game::worksVerb(const Gadget& a) { return a.b == B_BELT ? "Turn it" : a.b == B_LOADER ? "Load something else" : a.b == B_PRESS ? "Make something else" : "Check its power"; }
void Game::useWorks(Gadget& a) {
    if (a.b == B_BELT) { static const uint8_t NEXT[6] = {4, 5, 0, 0, 1, 0}; a.dir = NEXT[a.dir]; a.to = a.dir; a.t = std::min(a.t, 0.5f); gadFresh = false; indexGadgets(); return; }
    if (a.b == B_PRESS) { emptyPress(a); a.mode = (uint8_t)((a.mode + 1) % MAKES_N); a.why = a.why == FULL ? (uint8_t)HUNGRY : a.why; }
    if (a.b == B_LOADER) { int n = a.mode % LOADS_N; for (int k = 1; k <= LOADS_N; k++) if (int q = (n + k) % LOADS_N; creative || vault[LOADS[q]] > 0) { a.mode = (uint8_t)q; return; } a.mode = (uint8_t)((n + 1) % LOADS_N); } // what the Vault has none of is passed over
}
std::string Game::worksState(ivec3 p) { // what it does, and what keeps it from doing it
    Gadget* q = gadget(p); if (!q) return ""; Gadget& a = *q; char s[200];
    if (a.b == B_BELT) { std::string way = std::string(a.item ? "Carries " + std::string(itemName(a.item)) + " " : "Runs ") + WAY_NAME[a.dir]; if (a.held) return "Stopped by its wire"; bool side = false; for (int d : FLAT) side |= d != a.dir && a.go[d] >= 0; uint8_t b = blockAt(step1(a.p, a.dir)); if (a.go[a.dir] < 0 && b != B_CRATE && b != B_SPIRE) return side ? way + ", then left or right" : way + " and ends here. It can lead to a belt, a Press, a Vault Crate or a Spire"; return a.item && !a.out && a.t >= 0.5f ? way + ". Waiting for room ahead" : way; }
    int at = spireFor(a.p); float eff = creative || at < 0 ? 1 : posts[(size_t)at].eff; std::string does, stop; const Made& m = madeBy(a); auto rate = [&](float perMin) { snprintf(s, 200, perMin * eff < 10 ? "%.1f a minute" : "%.0f a minute", perMin * eff); return std::string(s); };
    if (a.b == B_HARVESTER) does = std::string("Gathers ") + (growsOn(planet) == I_FIBER ? "Fiber" : "sand") + ", " + rate(HARVEST * 60) + (leads(a.p) ? ", onto the belt" : ", into the Vault");
    else if (a.b == B_LOADER) { does = std::string("Loads ") + itemName(loadOf(a)); if (!creative) does += ", " + std::to_string(vault[loadOf(a)]) + " in the Vault"; } else { does = std::string("Makes ") + m.many + ", " + rate(m.perMin); }
    switch (a.why) { case HELD: stop = "Switched off by its wire"; break; case NO_SPIRE: stop = "It needs a kindled Spire within 26 blocks"; break; case WEAK: stop = "Too little power here. Add a Solar Array"; break; case NO_BELT: stop = "It needs a belt beside it that leads away"; break; case FULL: stop = leads(a.p) ? "Waiting for room on the belt" : "The Vault is out of reach"; break; case EMPTY: stop = "The Vault has none left"; break; case TOO_MANY: stop = "This Spire runs four Presses already"; break;
        case HUNGRY: { for (int k = 0; k < 3; k++) if (m.in[k].n) stop += (stop.empty() ? "Belts have to bring it " : " and ") + std::to_string(m.in[k].n) + " " + itemName(m.in[k].item) + (a.has[k] ? " (" + std::to_string((int)a.has[k]) + " here)" : ""); break; }
        default: if (eff < 1) { snprintf(s, 200, "Slow: the Spire has %.0f%% of the power it needs", eff * 100); stop = s; } } return stop.empty() ? does : does + ". " + stop;
}

// ---- drawing ---------------------------------------------------------------------------------------------------------------------
static vec3 colourOf(uint8_t it) { static const vec3 EXO[8] = {{0.45f, 0.85f, 0.40f}, {0.98f, 0.72f, 0.25f}, {0.60f, 0.88f, 1.0f}, {1.0f, 0.42f, 0.22f}, {0.72f, 0.90f, 0.30f}, {0.86f, 0.52f, 0.98f}, {0.95f, 0.92f, 0.70f}, {0.42f, 0.70f, 0.95f}};
    if (it >= I_EXO0 && it < I_EXO0 + 8) return EXO[it - I_EXO0]; switch (it) { case I_FIBER: return {0.46f, 0.72f, 0.32f}; case I_FERRITE: return {0.74f, 0.36f, 0.25f}; case I_COPPER: return {0.26f, 0.66f, 0.56f}; case I_EMBER: return {1.0f, 0.55f, 0.18f}; case I_ALLOY: return {0.68f, 0.72f, 0.80f}; case I_CIRCUIT: return {0.20f, 0.56f, 0.34f}; case I_MEDGEL: return {0.92f, 0.35f, 0.42f}; case I_CELL: return {0.95f, 0.80f, 0.30f}; case B_SAND: return {0.86f, 0.76f, 0.54f}; default: return {0.62f, 0.52f, 0.42f}; } }
void Game::drawWorks(ModelBatch& b, const Gadget& a, const mat4& T, float far) {
    const vec3 metal(0.66f, 0.68f, 0.72f), dark(0.28f, 0.30f, 0.35f), coil(0.88f, 0.54f, 0.24f), lamp(1.0f, 0.76f, 0.36f), dim(0.36f, 0.27f, 0.21f); float t = time;
    if (a.b == B_BELT) { // its own z runs the way it goes
        b.box(T, {-0.44f, -0.5f, -0.5f}, {0.44f, -0.39f, 0.5f}, {0.17f, 0.18f, 0.21f}); if (far < 40) { b.box(T, {-0.5f, -0.5f, -0.5f}, {-0.44f, -0.30f, 0.5f}, metal); b.box(T, {0.44f, -0.5f, -0.5f}, {0.5f, -0.30f, 0.5f}, metal); float go = a.held ? 0 : t * SPEED - floorf(t * SPEED); for (int k = 0; k < 2; k++) { float z = (float)k * 0.5f + go * 0.5f - 0.5f; vec3 c = a.held ? dim : coil * 0.75f; for (int x = -1; x <= 1; x++) { /* an arrow, so that you see which way */ float n = std::max(-0.5f, z - 0.075f * (float)abs(x)), f = std::min(0.5f, n + 0.085f); b.box(T, {(float)x * 0.11f - 0.055f, -0.39f, n}, {(float)x * 0.11f + 0.055f, -0.375f, f}, c, a.held ? 0 : 0.15f); } } }
        if (a.rise) { float lo = a.rise > 0 ? -0.5f : -1.5f, hi = a.rise > 0 ? 0.62f : -0.38f; for (int k = -1; k <= 1; k += 2) b.box(T, {k > 0 ? 0.40f : -0.5f, lo, 0.40f}, {k > 0 ? 0.5f : -0.40f, hi, 0.5f}, dark); }
        if (!a.item || far > 56) return; float at = std::min(pathOf(a), a.t + (a.out ? gadT * SPEED : 0)); vec3 p; auto way = [](int d) { return vec3((float)WAY[d].x, 0, (float)WAY[d].z); }; if (at < 0.5f) p = way(a.from) * (0.5f - at); else p = way(a.to) * (std::min(at, 1.0f) - 0.5f); if (at > 1) p.y += (at - 1) * 2 * (float)a.rise; // it comes in from any side, and leaves at the front
        vec3 c = colourOf(a.item); float e = a.item == I_EMBER || a.item == I_CELL ? 0.7f : a.item >= I_EXO0 && a.item < I_EXO0 + 8 ? 0.35f : 0; mat4 I = T; { vec3 o = vec3(T.m[12], T.m[13], T.m[14]); I = translate(o + p); } b.box(I, {-0.15f, -0.385f, -0.15f}, {0.15f, -0.10f, 0.15f}, c, e); if (far < 24) b.box(I, {-0.10f, -0.10f, -0.10f}, {0.10f, -0.06f, 0.10f}, c * 0.8f, e); return; }
    vec3 light = a.on ? lamp : a.why == HELD ? dim : a.why == FINE || a.why == HUNGRY || a.why == FULL ? vec3(0.75f, 0.55f, 0.20f) : vec3(0.85f, 0.20f, 0.15f); float shine = a.on ? 1.0f : a.why == HELD ? 0 : 0.5f; // red when it cannot work, dull amber when it only waits
    if (a.b == B_HARVESTER) { b.box(T, {-0.44f, -0.5f, -0.44f}, {0.44f, -0.25f, 0.44f}, dark); b.box(T, {-0.19f, -0.25f, -0.19f}, {0.19f, 0.12f, 0.19f}, metal); mat4 R = T * rotY(a.on ? t * 2.4f : 0.4f); b.box(R, {-0.62f, 0.12f, -0.09f}, {0.62f, 0.22f, 0.09f}, coil); b.box(R, {-0.62f, -0.12f, -0.05f}, {-0.54f, 0.12f, 0.05f}, metal); b.box(R, {0.54f, -0.12f, -0.05f}, {0.62f, 0.12f, 0.05f}, metal); b.box(T, {-0.12f, 0.22f, -0.12f}, {0.12f, 0.38f, 0.12f}, light, shine); return; }
    if (a.b == B_LOADER) { vec3 c = colourOf(loadOf(a)); b.box(T, {-0.38f, -0.5f, -0.38f}, {0.38f, -0.25f, 0.38f}, dark); b.box(T, {-0.26f, -0.25f, -0.26f}, {0.26f, 0.06f, 0.26f}, metal); b.box(T, {-0.44f, 0.06f, -0.44f}, {0.44f, 0.25f, 0.44f}, dark); b.box(T, {-0.34f, 0.25f, -0.34f}, {0.34f, 0.30f, 0.34f}, c, 0.15f); float y = a.on ? 0.45f - 0.2f * a.work : 0.42f; b.box(T, {-0.13f, y - 0.11f, -0.13f}, {0.13f, y + 0.11f, 0.13f}, c, 0.3f); b.box(T, {-0.45f, 0.11f, -0.10f}, {0.45f, 0.19f, 0.10f}, light, shine); return; }
    // the Press, whose plate comes down while it works
    float k = a.on ? fabsf(sinf(t * 2.2f)) : 0, y = 0.12f - 0.24f * k * k; b.box(T, {-0.5f, -0.5f, -0.5f}, {0.5f, -0.25f, 0.5f}, dark); for (int x = -1; x <= 1; x += 2) for (int z = -1; z <= 1; z += 2) b.box(T, {x * 0.38f - 0.06f, -0.25f, z * 0.38f - 0.06f}, {x * 0.38f + 0.06f, 0.32f, z * 0.38f + 0.06f}, metal); b.box(T, {-0.5f, 0.32f, -0.5f}, {0.5f, 0.5f, 0.5f}, dark); b.box(T, {-0.30f, y - 0.08f, -0.30f}, {0.30f, y + 0.08f, 0.30f}, coil); b.box(T, {-0.07f, y, -0.07f}, {0.07f, 0.32f, 0.07f}, metal); b.box(T, {-0.25f, 0.5f, -0.25f}, {0.25f, 0.55f, 0.25f}, light, shine); if (a.work > 0 || a.on) b.box(T, {-0.14f, -0.25f, -0.14f}, {0.14f, -0.13f, 0.14f}, colourOf(madeBy(a).out), 0.3f);
}
