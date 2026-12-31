// Gadgets: lightwire, switches, sensors and relays, and what they set going: doors, lamps, machines, Pushers, Lifts, Launch Pads and Ward Lamps.
// Every gadget has an entry in the list of the world it stands on. Ten times a second the light in the wires is worked out from
// what the switches and relays gave a moment ago, so a wire that leads back to its own relay blinks and never hangs.
#include <algorithm>
#include "game.h"

static const ivec3 WAY[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}; static const char* WAY_NAME[6] = {"east", "west", "up", "down", "south", "north"};
static ivec3 step1(ivec3 p, int dir, int n = 1) { return {wrapi(p.x + WAY[dir].x * n), p.y + WAY[dir].y * n, wrapi(p.z + WAY[dir].z * n)}; }
static int keyOf(ivec3 p) { return wrapi(p.x) + wrapi(p.z) * WSIZE + p.y * WSIZE * WSIZE; } static int opposite(int d) { return d ^ 1; }
static vec3 middle(ivec3 p) { return {p.x + 0.5f, p.y + 0.5f, p.z + 0.5f}; }
static bool carries(uint8_t b) { return b == B_WIRE || b == B_WIREPLATE; }
static bool gives(uint8_t b) { return b == B_LEVER || b == B_BUTTON || b == B_FPLATE || b == B_SENSOR || b == B_RELAY; }
static bool shines(uint8_t b) { return isLamp(b) || b == B_LANTERN; }
static bool overlaps(vec3 pos, float hw, float h, ivec3 c) { return fabsf(wrapd(c.x + 0.5f - pos.x)) < 0.5f + hw && fabsf(wrapd(c.z + 0.5f - pos.z)) < 0.5f + hw && pos.y < c.y + 1 - 0.002f && pos.y + h > c.y + 0.002f; }
static bool obeys(uint8_t b) { return isDoor(b) || isGreat(b) || shines(b) || b == B_TURRET || b == B_EXTRACTOR || b == B_REFINERY || b == B_PYLON || b == B_PUSHER || b == B_LIFT || b == B_PAD || b == B_WARD || b == B_WARD_ON || isWorks(b); }

// what E chooses from, for each kind
enum { SE_NIGHT, SE_SHADES, SE_PEOPLE, SE_ANIMALS, SE_DANGER, SENSE_N }; static const char* SENSE[SENSE_N] = {"at night", "when Shades come within 14 blocks", "when somebody is within 6 blocks", "when an animal is within 6 blocks", "when this star has gone dark or a raid is coming"};
enum { RE_EITHER, RE_BOTH, RE_NOT, RE_FLIP, RE_WAIT }; static const float WAITS[5] = {1, 2, 5, 10, 30}; constexpr int RELAY_N = RE_WAIT + 5; static const char* RELAY[4] = {"Either: on when any light comes in", "Both: on when every wire that comes in is lit", "Not: on when no light comes in", "Flip: each new light turns it on or off"};
static const int RISE[8] = {3, 4, 5, 6, 8, 12, 16, 24}; enum { PAD_N = 5 }; static const int FAR[PAD_N] = {8, 16, 12, 24, 40}; // the first two go straight up
static int choices(uint8_t b) { return b == B_SENSOR ? SENSE_N : b == B_RELAY ? RELAY_N : b == B_LIFT ? 8 : b == B_PAD ? PAD_N : b == B_FPLATE ? 2 : 1; }
constexpr float PUSH_COST = 0.05f, PAD_COST = 0.1f, LIFT_COST = 0.02f, WARD_COST = 1 / 60.0f, WARD_FAR = 9, SPIRE_FAR = 26, BATTERY_FAR = 12; constexpr int BATTERY_MAX = 99; // costs in Ember: a push, a throw, one platform block by one block, a second of warding

uint8_t Game::blockAt(ivec3 p) const { // also where the ground has not been streamed in
    int c = (wrapi(p.z) / CS) * NC + wrapi(p.x) / CS; if (world.chunks[(size_t)c].data) return world.get(p.x, p.y, p.z); auto old = [&] { uint8_t b = deepAt(p); return b == RuinPlan::WILD ? townBit(p) : b; }; auto e = world.edits.find(c); if (e == world.edits.end()) return old(); auto q = e->second.find((uint16_t)Planet::idx(wrapi(p.x) % CS, p.y, wrapi(p.z) % CS)); return q == e->second.end() ? old() : q->second;
}
Gadget* Game::gadget(ivec3 p) { if (!gadFresh || rigFor != planet.seed) indexGadgets(); if (gadAt.empty()) return nullptr; auto i = gadAt.find(keyOf(p)); return i == gadAt.end() ? nullptr : &rigs[planet.seed].g[(size_t)i->second]; }
bool Game::switchedOff(uint32_t world, ivec3 p) const { auto r = rigs.find(world); if (r == rigs.end()) return false; for (auto& q : r->second.off) if (q == p) return true; return false; }
bool Game::barred(ivec3 q) const { return q.y < 1 || q.y >= WH - 1 || (!creative && townLand((float)q.x, (float)q.z) && !mine(q)); }

void Game::indexGadgets() { // who is where, who touches whom, and which wires and lifts are one
    gadFresh = true; gadAt.clear(); rigFor = planet.seed; auto& G = rigs[planet.seed].g; for (size_t i = 0; i < G.size(); i++) gadAt[keyOf(G[i].p)] = (int)i;
    batteries.clear(); wards.clear(); lifts.clear(); nets = 0; for (size_t i = 0; i < G.size(); i++) { Gadget& a = G[i]; a.net = -1; if (a.b == B_BATTERY) batteries.push_back((int)i); if (a.b == B_WARD || a.b == B_WARD_ON) wards.push_back((int)i); for (int d = 0; d < 6; d++) { auto n = gadAt.find(keyOf(step1(a.p, d))); a.by[d] = n == gadAt.end() ? -1 : n->second; } }
    std::vector<int> q; for (size_t i = 0; i < G.size(); i++) if (G[i].net < 0 && (carries(G[i].b) || G[i].b == B_LIFT)) {
        bool lift = G[i].b == B_LIFT; int id = lift ? (int)lifts.size() : nets++; if (lift) lifts.push_back({}); q.assign(1, (int)i); G[i].net = id; float low = 1e9f; int m = G[i].mode; bool up = false;
        for (size_t h = 0; h < q.size(); h++) { Gadget& a = G[(size_t)q[h]]; low = std::min(low, a.h); up |= a.on; for (int d = 0; d < 6; d++) if (int n = a.by[d]; n >= 0 && G[(size_t)n].net < 0 && (lift ? G[(size_t)n].b == B_LIFT && WAY[d].y == 0 : carries(G[(size_t)n].b))) { G[(size_t)n].net = id; q.push_back(n); } }
        if (lift) { lifts.back().of = q; for (int k : q) { G[(size_t)k].h = low; G[(size_t)k].mode = (uint8_t)m; G[(size_t)k].on = up; } } } // one platform, one height
    layLifts(); layBelts();
}
void Game::layLifts() { auto& G = rigs[planet.seed].g; slabs.clear(); for (auto& l : lifts) for (int k : l.of) if (const Gadget& a = G[(size_t)k]; a.h > 0.001f) slabs.push_back({a.p.x + 0.5f, a.p.z + 0.5f, a.p.y + 0.75f + a.h, a.p.y + 1.0f + a.h}); }

void Game::arriveGadgets() { // a world has just been loaded
    for (auto& o : posts) if (o.warding) { o.warding = 0; refreshPost(o); } doorLit.clear(); gadT = 0; tidyGadgets(); indexGadgets(); }
void Game::tidyGadgets() { // entries whose block has gone, however it went
    auto it = rigs.find(planet.seed); if (it == rigs.end()) return; auto& G = it->second.g; size_t n = G.size(); std::erase_if(G, [&](const Gadget& a) { return blockAt(a.p) != a.b; }); if (G.size() != n) gadFresh = false;
}
void Game::gadgetPlaced(ivec3 q, uint8_t b, int dir, int mode, float charge) { q = {wrapi(q.x), q.y, wrapi(q.z)}; auto& G = rigs[planet.seed].g; std::erase_if(G, [&](const Gadget& a) { return a.p == q; }); Gadget a; a.p = q; a.b = b; a.dir = (uint8_t)dir; a.mode = (uint8_t)mode; a.charge = charge; G.push_back(a); gadFresh = false; }
void Game::gadgetGone(ivec3 q, uint8_t b, bool drop) { // called once its block is no longer there
    q = {wrapi(q.x), q.y, wrapi(q.z)}; if (rigFor != planet.seed || !gadFresh) indexGadgets(); Gadget* a = gadget(q); if (!a) return; Gadget was = *a; auto& G = rigs[planet.seed].g; std::erase_if(G, [&](const Gadget& k) { return k.p == q; }); gadFresh = false;
    if (b == B_PUSHER && was.on) { ivec3 arm = step1(q, was.dir); if (blockAt(arm) == B_PUSHARM) world.set(arm.x, arm.y, arm.z, B_AIR); } if (b == B_BATTERY && drop && was.charge >= 1) give(I_EMBER, (int)was.charge); if (isWorks(b) && drop) { if (was.item) give(was.item, 1, false); emptyPress(was); }
}
bool Game::pusherOf(ivec3 arm, ivec3& at) { if (rigFor != planet.seed || !gadFresh) indexGadgets(); for (int d = 0; d < 6; d++) { ivec3 q = step1(arm, d); if (Gadget* a = gadget(q); a && a->b == B_PUSHER && a->on && a->dir == opposite(d)) { at = q; return true; } } return false; }

int Game::gadgetDir(uint8_t b) const { // which way one would point if you placed it now
    vec3 d = look(); if (b == B_LEVER || b == B_BUTTON) { RayHit h = world.raycast(eyePos(), d, reach()); if (h.hit) for (int k = 0; k < 6; k++) if (WAY[k] == h.n) return k; return 2; }
    if (b == B_PUSHER && fabsf(d.y) > 0.72f) return d.y > 0 ? 2 : 3; if (b != B_PUSHER && b != B_RELAY && b != B_PAD && b != B_BELT && b != B_GREAT) return 2; return fabsf(d.x) > fabsf(d.z) ? (d.x > 0 ? 0 : 1) : (d.z > 0 ? 4 : 5);
}
std::string Game::gadgetNo(uint8_t b, ivec3 q) { // why it cannot go there, if it cannot
    if (rigFor != planet.seed || !gadFresh) indexGadgets(); if ((int)rigs[planet.seed].g.size() >= GADGET_MAX) return "This world has " + std::to_string(GADGET_MAX) + " gadget parts, which is all it can hold.";
    if (b == B_BELT) { int n = 0; for (auto& a : rigs[planet.seed].g) n += a.b == B_BELT; if (n >= BELT_MAX) return "This world has " + std::to_string(BELT_MAX) + " belts, which is all it can hold."; }
    if (b == B_GREAT) { std::vector<ivec3> v; bool ok = greatCells(q, gadgetDir(b), v); for (auto& c : v) { uint8_t k = world.get(c.x, c.y, c.z); ok &= (k == B_AIR || isPlant(k)) && !barred(c); } if (!ok) return "A Great Door needs a gap three wide and three high."; for (auto& c : v) if (overlaps(pl.pos, 0.3f, 1.78f, c)) return "You are standing in the way. Step back to place the Great Door there."; }
    if (b == B_STORE) if (int s = spireFor(q); s >= 0 && storeFor(s) >= 0) return "This Spire has a Store already, and one is all it can have.";
    if (b == B_PRESS) if (int s = spireFor(q); s >= 0) { int n = 0; for (auto& a : rigs[planet.seed].g) n += a.b == B_PRESS && spireFor(a.p) == s; if (n >= PRESS_MAX) return "This Spire runs four Presses already, which is all it can."; }
    if (b == B_LIFT) { int x0 = 0, x1 = 0, z0 = 0, z1 = 0; auto& G = rigs[planet.seed].g; for (int d : {0, 1, 4, 5}) if (Gadget* a = gadget(step1(q, d)); a && a->b == B_LIFT) for (int k : lifts[(size_t)a->net].of) { int x = (int)wrapd((float)(G[(size_t)k].p.x - q.x)), z = (int)wrapd((float)(G[(size_t)k].p.z - q.z)); x0 = std::min(x0, x); x1 = std::max(x1, x); z0 = std::min(z0, z); z1 = std::max(z1, z); } if (x1 - x0 >= 5 || z1 - z0 >= 5) return "A lift can be five blocks wide at most."; }
    return "";
}

// ---- power ----------------------------------------------------------------------------------------------------------------------
int Game::powerAt(ivec3 p, float ember, bool spend) { // 0 none, 1 a Spire, 2 a battery, 3 a Spire with too much on it already, 4 the base you are in
    if (creative) return 1; if (wireGame()) return 4; int weak = 0; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet && o.kindled && length(vec3(wrapd((float)(o.spire.x - p.x)), (float)(o.spire.y - p.y), wrapd((float)(o.spire.z - p.z)))) < SPIRE_FAR) { if (o.eff >= 0.5f) return 1; weak = 3; }
    auto& G = rigs[planet.seed].g; int best = -1; float bd = BATTERY_FAR + 0.01f; for (int i : batteries) { Gadget& a = G[(size_t)i]; float d = length(vec3(wrapd((float)(a.p.x - p.x)), (float)(a.p.y - p.y), wrapd((float)(a.p.z - p.z)))); if (a.charge >= ember && a.charge > 0 && d < bd) { bd = d; best = i; } }
    if (best < 0) return weak; if (spend) G[(size_t)best].charge = std::max(0.0f, G[(size_t)best].charge - ember); return 2;
}
static const char* const DEAF = "The ruin's wire takes light only from its own switches, or through a Relay";
static std::string powerText(int p) { return p == 1 ? "Powered by the Spire" : p == 2 ? "Powered by an Ember Battery" : p == 3 ? "The Spire here is overloaded. Add a Solar Array." : p == 4 ? "Powered by the base" : "No power. It needs a kindled Spire within 26 blocks, or an Ember Battery within 12."; }

// ---- what moves -----------------------------------------------------------------------------------------------------------------
float Game::nearby(ivec3 p, float v) const { return v * sat(1.2f - length(vec3(wrapd(p.x - pl.pos.x), p.y - pl.pos.y, wrapd(p.z - pl.pos.z))) / 30); }
bool Game::pushable(ivec3 p, uint8_t b) { if (b == B_DEEPSLAB) return true; if (!isSolid(b) || isGreat(b) || BLOCKS[b].hard > 50 || isMachine(b) || b == B_PUSHARM || b == B_LIFT || barred(p)) return false; if (b == B_PUSHER) { Gadget* a = gadget(p); return !a || !a->on; } return isGadget(b) || !isUsable(b); }
void Game::shift(ivec3 from, int dir) { ivec3 to = step1(from, dir); uint8_t b = blockAt(from); world.set(to.x, to.y, to.z, b); world.set(from.x, from.y, from.z, B_AIR); if (Gadget* a = gadget(from)) { a->p = to; gadFresh = false; } }
bool Game::push(int i) {
    Gadget a = rigs[planet.seed].g[(size_t)i]; std::vector<ivec3> row; ivec3 q = step1(a.p, a.dir); while (true) { if (barred(q)) return false; uint8_t b = blockAt(q); if (!b || b == B_WATER || isPlant(b)) break; if ((int)row.size() == 8 || !pushable(q, b) || (deepOwn(q) && !deepOwn(a.p))) return false; row.push_back(q); q = step1(q, a.dir); }
    if (!world.chunks[(size_t)((q.z / CS) * NC + q.x / CS)].data) return false; vec3 by((float)WAY[a.dir].x, (float)WAY[a.dir].y, (float)WAY[a.dir].z); std::vector<ivec3> full = row; full.push_back(q); // the cells that will be full
    auto hit = [&](vec3 p, float hw, float h) { for (auto& c : full) if (overlaps(p, hw, h, c)) return true; return false; }; bool me = !aboard && hit(pl.pos, 0.3f, 1.78f); if (me && collide(pl.pos + by, 0.3f, 1.78f)) return false; if (powerAt(a.p, PUSH_COST, true) % 3 == 0) return false;
    if (isPlant(blockAt(q))) breakBlock(q, false); for (size_t k = row.size(); k-- > 0;) shift(row[k], a.dir); ivec3 f = step1(a.p, a.dir); world.set(f.x, f.y, f.z, B_PUSHARM); if (me) { pl.pos = pl.pos + by; pl.pos.x = wrapf(pl.pos.x); pl.pos.z = wrapf(pl.pos.z); if (a.dir == 2) pl.vel.y = std::max(0.0f, pl.vel.y); }
    for (auto& m : mobs) if (hit(m.pos, 0.3f * m.size, 0.8f * m.size) && !collide(m.pos + by, 0.3f * m.size, 0.8f * m.size)) { m.pos = m.pos + by; m.pos.x = wrapf(m.pos.x); m.pos.z = wrapf(m.pos.z); } sfx(S_PLACE, nearby(a.p, 0.6f), 0.7f); return true;
}
bool Game::pull(int i) {
    Gadget a = rigs[planet.seed].g[(size_t)i]; if (powerAt(a.p, PUSH_COST, true) % 3 == 0) return false; ivec3 f = step1(a.p, a.dir), n = step1(f, a.dir); if (blockAt(f) == B_PUSHARM) world.set(f.x, f.y, f.z, B_AIR); if (uint8_t b = blockAt(n); b && !barred(n) && pushable(n, b) && (!deepOwn(n) || deepOwn(a.p))) shift(n, opposite(a.dir)); sfx(S_PLACE, nearby(a.p, 0.5f), 0.55f); return true;
}
bool Game::hitsSlab(vec3 p, float hw, float h, float* top) const { bool any = false; for (auto& s : slabs) if (fabsf(wrapd(p.x - s.x)) < hw + 0.5f && fabsf(wrapd(p.z - s.z)) < hw + 0.5f && p.y < s.y1 - 0.002f && p.y + h > s.y0) { any = true; if (top) *top = std::max(*top, s.y1); } return any; }
void Game::stepLifts(float dt) {
    if (lifts.empty()) return; auto& G = rigs[planet.seed].g; bool moved = false;
    for (auto& l : lifts) {
        Gadget& a = G[(size_t)l.of[0]]; float goal = a.on ? (float)RISE[a.mode & 7] : 0, was = a.h; l.why = 0; if (fabsf(goal - was) < 0.001f) continue; float h = approach(was, goal, 2.6f * dt), d = h - was, old = a.p.y + 1 + was, top = a.p.y + 1 + h;
        auto over = [&](vec3 p, float hw) { for (int k : l.of) if (fabsf(wrapd(p.x - G[(size_t)k].p.x - 0.5f)) < hw + 0.5f && fabsf(wrapd(p.z - G[(size_t)k].p.z - 0.5f)) < hw + 0.5f) return true; return false; };
        int cell = d > 0 ? (int)floorf(top - 0.004f) : (int)floorf(top - 0.246f); bool stop = cell >= WH - 1; if (cell > a.p.y) for (int k : l.of) { ivec3 c{G[(size_t)k].p.x, cell, G[(size_t)k].p.z}; if (isSolid(world.get(c.x, c.y, c.z)) || (d > 0 && barred(c))) stop = true; } if (stop) { l.why = 1; continue; }
        bool rides = !aboard && over(pl.pos, 0.3f) && pl.pos.y > old - (d > 0 ? 0.30f : 0.02f) && pl.pos.y < std::max(old, top) + 0.05f && pl.vel.y < 0.5f; vec3 up = pl.pos; up.y = top; auto rock = [&](vec3 p) { std::vector<Slab> keep; keep.swap(slabs); bool c = collide(p, 0.3f, 1.78f); slabs.swap(keep); return c; };
        if (d < 0 && !aboard && over(pl.pos, 0.3f) && pl.pos.y < top - 0.25f && pl.pos.y + 1.80f > top - 0.25f && pl.pos.y >= a.p.y + 0.9f) { l.why = 2; continue; } if (rides && d > 0 && rock(up)) { l.why = 1; continue; } // never onto your head, and never into the ceiling with you on it
        if (powerAt(a.p, LIFT_COST * fabsf(d) * (float)l.of.size(), true) % 3 == 0) { l.why = 3; continue; }
        for (int k : l.of) G[(size_t)k].h = h; moved = true; if (rides) { pl.pos.y = top; pl.vel.y = 0; pl.ground = true; } for (auto& m : mobs) if (over(m.pos, 0.3f * m.size) && fabsf(m.pos.y - old) < 0.3f) { m.pos.y = top; m.vel.y = std::max(0.0f, m.vel.y); }
        if ((int)(h * 1.5f) != (int)(was * 1.5f)) sfx(S_STEP, nearby(a.p, 0.35f), 0.5f); if (h == goal) sfx(S_PLACE, nearby(a.p, 0.5f), 0.6f);
    }
    if (moved) layLifts();
}
void Game::stepPads(float dt) { // whoever stands on one is thrown
    auto& G = rigs[planet.seed].g; for (auto& a : G) if (a.b == B_PAD) {
        a.t = std::max(0.0f, a.t - dt); if (!a.out || a.t > 0) continue; auto on = [&](vec3 p) { return fabsf(wrapd(p.x - a.p.x - 0.5f)) < 0.5f && fabsf(wrapd(p.z - a.p.z - 0.5f)) < 0.5f && p.y > a.p.y - 0.05f && p.y < a.p.y + 0.3f; };
        int k = a.mode % PAD_N; float d = (float)FAR[k], g = planet.gravity; vec3 v = k < 2 ? vec3(0, sqrtf(2 * g * (d + 0.6f)), 0) : vec3(WAY[a.dir].x * sqrtf(g * d * 0.5f), sqrtf(g * d * 0.5f), WAY[a.dir].z * sqrtf(g * d * 0.5f)); auto pay = [&] { if (powerAt(a.p, PAD_COST, true) % 3 == 0) return false; a.t = 0.5f; sfx(S_LAUNCH, nearby(a.p, 0.8f), 1.5f); burst(middle(a.p), {1, 0.75f, 0.35f}, 14, 4, 0.6f, 0.09f, true); return true; };
        if (!aboard && !flying && pl.vel.y < 2 && on(pl.pos) && pay()) { pl.vel = v; pl.pos.y += 0.06f; pl.ground = false; flung = 14; continue; } for (auto& m : mobs) if (m.kind != M_WISP && m.vel.y < 2 && on(m.pos) && !(m.pet && riding) && pay()) { m.vel = v; m.pos.y += 0.06f; m.ground = false; break; }
    }
}

// ---- the light in the wires ------------------------------------------------------------------------------------------------------
bool Game::sensed(const Gadget& a) const {
    vec3 c = middle(a.p); auto far = [&](vec3 p) { return length(vec3(wrapd(p.x - c.x), p.y + 0.6f - c.y, wrapd(p.z - c.z))); };
    if (a.b == B_FPLATE) { auto on = [&](vec3 p, float hw) { return fabsf(wrapd(p.x - c.x)) < 0.5f + hw && fabsf(wrapd(p.z - c.z)) < 0.5f + hw && p.y > a.p.y - 0.1f && p.y < a.p.y + 0.5f; }; if (!aboard && on(pl.pos, 0.15f)) return true; for (auto& m : mobs) if ((m.pet || !a.mode) && m.kind != M_WISP && on(m.pos, 0.2f * m.size)) return true; for (auto& s : souls) if (!s.in && on(s.p, 0.15f)) return true; return false; }
    switch (a.mode) { case SE_NIGHT: return daylight() < 0.25f; case SE_DANGER: return (stars[(size_t)curSys].hush >= 1 && !stars[(size_t)curSys].lit) || (raid.active && raid.outpost >= 0 && raid.outpost < (int)posts.size() && posts[(size_t)raid.outpost].sys == curSys);
        case SE_PEOPLE: if (!aboard && far(pl.pos) < 6) return true; for (auto& s : souls) if (!s.in && far(s.p) < 6) return true; return false; default: for (auto& m : mobs) if (!m.dead && (m.kind == M_FAUNA) == (a.mode == SE_ANIMALS) && far(m.pos) < (a.mode == SE_SHADES ? 14 : 6)) return true; return false; }
}
void Game::tickGadgets() { // a tenth of a second
    tidyGadgets(); if (!gadFresh || rigFor != planet.seed) indexGadgets(); auto& R = rigs[planet.seed]; auto& G = R.g; if (G.empty()) { if (!R.off.empty()) { R.off.clear(); for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet) refreshPost(o); } return; } gadTick++; size_t N = G.size();
    // what goes out: first from every switch, sensor and relay, by the light there was a moment ago
    auto into = [&](const Gadget& a, int d) { return a.b != B_RELAY || a.dir == d; }; static std::vector<uint8_t> out; out.assign(N, 0);
    for (size_t i = 0; i < N; i++) { Gadget& a = G[i];
        if (a.b == B_LEVER) out[i] = a.on; else if (a.b == B_BUTTON) { a.t = std::max(0.0f, a.t - 0.1f); out[i] = a.t > 0; } else if (a.b == B_FPLATE || a.b == B_SENSOR) out[i] = (gadTick + (int)i) % 2 ? a.on : sensed(a);
        else if (a.b == B_RELAY) {
            int in = 0, lit = 0; for (int d = 0; d < 6; d++) if (d != a.dir && a.by[d] >= 0) { const Gadget& n = G[(size_t)a.by[d]]; if (carries(n.b) || (gives(n.b) && into(n, opposite(d)))) { in++; lit += n.on; } } bool any = lit > 0, fresh = any && !a.out; a.out = any;
            if (a.mode < RE_FLIP) out[i] = a.mode == RE_EITHER ? any : a.mode == RE_BOTH ? in > 0 && lit == in : !any; else if (a.mode == RE_FLIP) out[i] = fresh ? !a.on : a.on; else { float T = WAITS[clampi(a.mode - RE_WAIT, 0, 4)]; if (fresh && a.t <= 0) a.t = 0.001f; else if (a.t > 0) a.t += 0.1f; out[i] = a.t >= T; if (a.t >= T + 0.95f && !any) { a.t = 0; out[i] = 0; } } } }
    for (size_t i = 0; i < N; i++) if (gives(G[i].b)) { if (G[i].b != B_RELAY && G[i].b != B_LEVER && out[i] != (uint8_t)G[i].on) sfx(S_CLICK, nearby(G[i].p, 0.4f), out[i] ? 1.2f : 0.9f); G[i].on = out[i]; }
    // then along the wires
    static std::vector<uint8_t> lit, fed; lit.assign((size_t)nets, 0); fed.assign((size_t)nets, 0); /* the wires of a ruin take light only from its own switches, or through a Relay */ const bool ruin = planet.ruin.s.here() && !docked(); static std::vector<uint8_t> old; old.assign((size_t)nets, 0); if (ruin) for (auto& a : G) if (carries(a.b) && deepOwn(a.p)) old[(size_t)a.net] = 1; for (size_t i = 0; i < N; i++) if (const Gadget& a = G[i]; gives(a.b)) for (int d = 0; d < 6; d++) if (a.by[d] >= 0 && carries(G[(size_t)a.by[d]].b) && into(a, d)) { size_t n = (size_t)G[(size_t)a.by[d]].net; if (old[n] && a.b != B_RELAY && !deepOwn(a.p)) continue; fed[n] = 1; lit[n] |= a.on; }
    for (auto& a : G) if (carries(a.b)) a.on = lit[(size_t)a.net];
    // and into whatever they touch
    static std::unordered_map<int, uint8_t> told; told.clear(); static std::vector<std::pair<ivec3, uint8_t>> who; who.clear();
    for (auto& a : G) if ((carries(a.b) && fed[(size_t)a.net]) || gives(a.b)) for (int d = 0; d < 6; d++) if (into(a, d)) { ivec3 q = step1(a.p, d); uint8_t b = a.by[d] >= 0 ? G[(size_t)a.by[d]].b : blockAt(q); if (ruin && deepOwn(q) && (!deepOwn(a.p) || deepHeld(q))) continue; if (isGreat(b)) { q = greatOf(q); if (q.y < 0) continue; b = B_GREAT; } if (!obeys(b) && !(a.by[d] >= 0 && G[(size_t)a.by[d]].was)) continue; auto r = told.insert({keyOf(q), 0}); if (r.second) who.push_back({q, b}); r.first->second |= a.on ? 2 : 1; }
    auto word = [&](ivec3 q) { auto i = told.find(keyOf(q)); return i == told.end() ? 0 : i->second & 2 ? 2 : 1; }; // 0 nobody says anything, 1 off, 2 on
    // gadgets that move or shine
    for (size_t i = 0; i < G.size(); i++) { int w = word(G[i].p); switch (G[i].b) {
        case B_PUSHER: { if (ruin && deepOwn(G[i].p) && deepHeld(G[i].p)) break; G[i].out = w == 2; if (G[i].t > 0) { G[i].t = std::max(0.0f, G[i].t - 0.1f); break; } if (G[i].out != G[i].on) { bool on = !G[i].on; ivec3 at = G[i].p; bool ok = on ? push((int)i) : pull((int)i); if (!gadFresh) indexGadgets(); if (Gadget* a = gadget(at)) { a->t = ok ? 0.15f : 0.4f; if (ok) a->on = on; } } break; }
        case B_PAD: G[i].out = w != 1; G[i].on = G[i].out && powerAt(G[i].p, PAD_COST, false) % 3; break;
        case B_WARD: case B_WARD_ON: { bool on = w != 1 && powerAt(G[i].p, WARD_COST * 0.1f, true) % 3; G[i].out = w != 1; if (on != (G[i].b == B_WARD_ON)) { G[i].b = on ? B_WARD_ON : B_WARD; G[i].on = on; world.set(G[i].p.x, G[i].p.y, G[i].p.z, G[i].b); sfx(S_KINDLE, nearby(G[i].p, 0.35f), on ? 1.4f : 0.8f); } break; }
        case B_BATTERY: G[i].on = G[i].charge > 0; break; case B_BELT: case B_HARVESTER: case B_LOADER: case B_PRESS: case B_STORE: G[i].held = w == 1; break; } }
    for (auto& l : lifts) { int w = 0; for (int k : l.of) w = std::max(w, word(G[(size_t)k].p)); if (w) for (int k : l.of) G[(size_t)k].on = w == 2; }
    // lamps go dark, and come back as they were
    std::vector<Gadget> more; for (auto& w : who) if (shines(w.second) && word(w.first) == 1 && (!barred(w.first) || w.first == planet.town.spout)) { Gadget a; a.p = w.first; a.was = w.second; a.b = B_LAMP_OFF; world.set(a.p.x, a.p.y, a.p.z, B_LAMP_OFF); more.push_back(a); } for (auto& a : G) if (a.was && word(a.p) != 1) { world.set(a.p.x, a.p.y, a.p.z, a.was); a.b = 255; } if (std::erase_if(G, [](const Gadget& a) { return a.b == 255; })) gadFresh = false; if (!more.empty()) { G.insert(G.end(), more.begin(), more.end()); gadFresh = false; }
    // doors follow the wire whenever it changes, and are yours to use in between
    for (auto& w : who) if (isDoor(w.second)) { bool on = word(w.first) == 2, open = isOpenDoor(w.second); ivec3 q = w.first; if (isDoor(blockAt({q.x, q.y - 1, q.z}))) q.y--; auto r = doorLit.insert({keyOf(q), false}); if (r.first->second == on || barred(q)) continue; /* the wire at its other half says the same */
        if (int up = word({q.x, q.y + 1, q.z}), low = word(q); !on && (up == 2 || low == 2)) continue; if (open != on) { if (!on && !aboard && (overlaps(pl.pos, 0.3f, 1.78f, q) || overlaps(pl.pos, 0.3f, 1.78f, {q.x, q.y + 1, q.z}))) continue; for (int k = 0; k < 2; k++) if (uint8_t b = blockAt({q.x, q.y + k, q.z}); isDoor(b) && isOpenDoor(b) != on) world.set(q.x, q.y + k, q.z, (uint8_t)(on ? b + 1 : b - 1)); sfx(S_PLACE, nearby(q, 0.5f), on ? 0.9f : 0.7f); } r.first->second = on; }
    for (auto& w : who) if (isGreat(w.second)) { bool on = word(w.first) == 2; auto r = doorLit.insert({keyOf(w.first), false}); if (r.first->second != on && !barred(w.first) && setGreat(w.first, on)) r.first->second = on; }
    // machines rest while their wire is dark
    if (!gadFresh) indexGadgets(); std::vector<ivec3> off; for (auto& w : who) if (isMachine(w.second) && word(w.first) == 1) off.push_back(w.first); int glow = 0; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet) { int n = 0; if (o.kindled) for (int i : wards) if (i < (int)G.size() && G[(size_t)i].b == B_WARD_ON && length(vec3(wrapd((float)(o.spire.x - G[(size_t)i].p.x)), (float)(o.spire.y - G[(size_t)i].p.y), wrapd((float)(o.spire.z - G[(size_t)i].p.z)))) < SPIRE_FAR) n++; glow += n != o.warding; o.warding = n; }
    if (off != R.off || glow) { R.off = off; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet) refreshPost(o); }
    if (!gadFresh) indexGadgets(); tickFactory(); shadesAtGadgets();
}
void Game::stepGadgets(float dt) {
    flung = std::max(0.0f, flung - dt); if (rigFor != planet.seed) arriveGadgets(); if (rigs[planet.seed].g.empty()) { if (!gadAt.empty()) indexGadgets(); gadT = 0; if (!rigs[planet.seed].off.empty()) tickGadgets(); return; }
    for (gadT += dt; gadT >= 0.1f; gadT -= 0.1f) tickGadgets(); for (auto& a : rigs[planet.seed].g) if (a.b == B_PUSHER) a.move = approach(a.move, a.on ? 1.0f : 0.0f, dt * 9); else if (isGreat(a.b)) a.move = approach(a.move, a.b == B_GREAT_O ? 1.0f : 0.0f, dt * 2.5f); if (!gadFresh) indexGadgets(); stepLifts(dt); stepPads(dt); rideBelts(dt);
}

// ---- Shades ----------------------------------------------------------------------------------------------------------------------
bool Game::warded(vec3 p, vec3& away) const { // in the light of a Ward Lamp, and which way is out of it
    if (wards.empty() || rigFor != planet.seed) return false; auto& G = rigs.at(planet.seed).g; float bd = WARD_FAR; bool in = false; for (int i : wards) if (i < (int)G.size() && G[(size_t)i].b == B_WARD_ON) { vec3 c = middle(G[(size_t)i].p), d(wrapd(p.x - c.x), 0, wrapd(p.z - c.z)); float l = length(vec3(d.x, p.y - c.y, d.z)); if (l < bd) { bd = l; in = true; away = length(d) > 0.05f ? normalize(d) : vec3(1, 0, 0); } } return in;
}
void Game::shadesAtGadgets() { // light that does something draws them, and what they can reach they claw at. On Gentle they leave it alone, except in a raid
    if (mobs.empty()) return; static Rng r(77); auto& G = rigs[planet.seed].g; std::vector<ivec3> gone;
    for (auto& m : mobs) { if (m.kind == M_FAUNA || m.dead) continue; m.target = {}; if (foes < 2 && !m.raid) continue; vec3 away; if (warded(m.pos, away) && !m.raid) continue; int best = -1; float bd = 14, reach = m.kind == M_BRUTE ? 2.4f : 1.9f; int at = -1; float ad = reach;
        for (size_t i = 0; i < G.size(); i++) { const Gadget& a = G[i]; if (!isGadget(a.b) || shadeProof(a.b) || deepOwn(a.p) || townBit(a.p) || leftAlone(a.p)) continue; vec3 d(wrapd(a.p.x + 0.5f - m.pos.x), a.p.y + 0.5f - m.pos.y - 0.6f, wrapd(a.p.z + 0.5f - m.pos.z)); float l = length(d); if (a.on && l < bd && fabsf(d.y) < 5) { bd = l; best = (int)i; } if (l < ad && fabsf(d.y) < 2.2f) { vec3 from = m.pos + vec3(0, 0.6f, 0); RayHit h = world.raycast(from, d / std::max(0.01f, l), l, false); if (!h.hit || ivec3{wrapi(h.p.x), h.p.y, wrapi(h.p.z)} == a.p) { ad = l; at = (int)i; } } }
        if (best >= 0) m.target = middle(G[(size_t)best].p); if (at < 0 || m.kind == M_WISP || m.cd > 0) continue; m.cd = m.kind == M_BRUTE ? 0.7f : 1.3f; const Gadget& a = G[(size_t)at]; sfx(S_DIG, nearby(a.p, 0.5f), 0.6f); burst(middle(a.p), {0.55f, 0.30f, 0.85f}, 4, 2, 0.4f, 0.08f, true); if (r.chance((m.kind == M_BRUTE ? 1.0f : 0.45f) / std::max(0.4f, BLOCKS[a.b].hard))) gone.push_back(a.p); }
    for (auto& q : gone) if (uint8_t b = blockAt(q); isGadget(b)) { breakBlock(q, false); if (blockAt(q) != b && playTime - clawT > 4) { clawT = playTime; record(std::string("The Shades broke your ") + BLOCKS[b].name + ".", {1, 0.5f, 0.42f}); } }
}

// ---- you and the E key -----------------------------------------------------------------------------------------------------------
std::string Game::gadgetVerb(ivec3 p) { // what E does to it
    if (isGreat(blockAt(p))) p = greatOf(p); Gadget* a = gadget(p); if (!a) return "Look at it"; if (isGreat(a->b)) return deepOwn(p) ? "Try the door" : a->b == B_GREAT_O ? "Close the Great Door" : "Open the Great Door"; if (isWorks(a->b)) return worksVerb(*a); switch (a->b) { case B_LEVER: return a->on ? "Switch it off" : "Switch it on"; case B_BUTTON: return "Press it"; case B_FPLATE: return "Change who counts"; case B_SENSOR: return "Change what it looks for"; case B_RELAY: return "Change what it does (" + std::to_string(a->mode + 1) + " of " + std::to_string(RELAY_N) + ")"; case B_PUSHER: return "Turn it"; case B_LIFT: return "Change how high it goes"; case B_PAD: return "Change where it throws you";
        case B_BATTERY: { int n = std::min({10, BATTERY_MAX - (int)a->charge, creative ? 10 : have(I_EMBER)}); return n > 0 ? "Put in " + std::to_string(n) + " Ember" : a->charge >= BATTERY_MAX - 1 ? "It is full" : "You have no Ember to put in"; } default: return "Check its power"; }
}
std::string Game::gadgetState(ivec3 p) { // how it is set, and what it is doing or what keeps it from doing it
    if (isGreat(blockAt(p))) p = greatOf(p); Gadget* a = gadget(p); if (!a) return ""; if (isWorks(a->b)) return worksState(p); const std::string lit = a->on ? ". It is on" : ". It is off"; if (isGreat(a->b)) return deepOwn(p) ? deepHeld(p) ? "It stays open now" : "It obeys only the ruin's wire" : "Opens while its wire is lit"; if ((a->b == B_LEVER || a->b == B_BUTTON || a->b == B_FPLATE || a->b == B_SENSOR) && deepNet(*a)) return DEAF; if (std::string next = deepNext(p); !next.empty()) return next; auto wire = [&] { for (int d = 0; d < 6; d++) if (a->by[d] >= 0) { const Gadget& n = rigs[planet.seed].g[(size_t)a->by[d]]; if (carries(n.b) || (gives(n.b) && (n.b != B_RELAY || n.dir == opposite(d)))) return true; } return false; };
    switch (a->b) { case B_WIRE: case B_WIREPLATE: return a->on ? "Lit" : "Dark"; case B_LEVER: return a->on ? "On" : "Off"; case B_BUTTON: return "On for one second"; case B_FPLATE: return std::string(a->mode ? "Only you, your companion and townspeople" : "Anyone counts, Shades and animals too") + lit; case B_SENSOR: return std::string("On ") + SENSE[a->mode % SENSE_N] + lit;
        case B_RELAY: return (a->mode < RE_WAIT ? std::string(RELAY[a->mode]) : "Wait: passes light on after " + std::to_string((int)WAITS[clampi(a->mode - RE_WAIT, 0, 4)]) + (a->mode == RE_WAIT ? " second" : " seconds")) + lit + ". Its light goes out " + (a->dir == 2 ? "upwards" : a->dir == 3 ? "downwards" : std::string("to the ") + WAY_NAME[a->dir]);
        case B_PUSHER: { std::string s = std::string("Pushes ") + WAY_NAME[a->dir]; int w = powerAt(a->p, PUSH_COST, false); return !wire() ? s + ". It needs a wire or a switch beside it" : w % 3 == 0 ? powerText(w) : a->out != a->on ? s + ". Something is in the way" : s + ". " + powerText(w); }
        case B_LIFT: { const Lift& l = lifts[(size_t)a->net]; int w = powerAt(a->p, LIFT_COST, false); bool any = false; for (int k : l.of) { a = &rigs[planet.seed].g[(size_t)k]; any |= wire(); } std::string s = "Goes up " + std::to_string(RISE[a->mode & 7]) + " blocks"; return !any ? s + ". It needs a wire or a switch beside it" : w % 3 == 0 ? powerText(w) : l.why == 1 ? s + ". Something is in the way" : l.why == 2 ? s + ". You are under it" : s + ". " + powerText(w); }
        case B_PAD: { int k = a->mode % PAD_N, w = powerAt(a->p, PAD_COST, false); return w % 3 == 0 ? powerText(w) : "Throws you " + std::to_string(FAR[k]) + " blocks " + (k < 2 ? "up" : WAY_NAME[a->dir]) + (a->out ? "" : ". Switched off by its wire"); }
        case B_BATTERY: { char s[96]; snprintf(s, 96, "%.1f of %d Ember left. Powers gadgets within 12 blocks", a->charge, BATTERY_MAX); return s; }
        case B_WARD: case B_WARD_ON: { int w = powerAt(a->p, WARD_COST, false); return !a->out ? "Switched off by its wire" : w % 3 == 0 ? powerText(w) : "Keeps Shades 9 blocks away. " + (w == 2 ? std::string("Burns 1 Ember a minute from the battery") : powerText(w)); } }
    return "";
}
void Game::useGadget(ivec3 p) {
    p = {wrapi(p.x), p.y, wrapi(p.z)}; if (rigFor != planet.seed || !gadFresh) indexGadgets(); if (isGreat(blockAt(p))) p = greatOf(p); Gadget* a = gadget(p); if (!a) return; if (barred(p)) { toast("It belongs to the town, and does what its wire tells it.", {1, 0.85f, 0.6f}); sfx(S_DENY, 0.6f); return; } vec3 blue(0.7f, 0.95f, 1); if (wireGame() && a->b != B_LEVER) { toast("It is part of the wire game, and does what its wire tells it.", {1, 0.85f, 0.6f}); sfx(S_DENY, 0.6f); return; }
    if (deepOwn(p) && a->b != B_LEVER && a->b != B_BUTTON && a->b != B_BATTERY) { toast(a->b == B_GREAT_O ? "It stays as it is." : "It is part of the ruin, and does what its wire tells it.", {1, 0.85f, 0.6f}); sfx(S_DENY, 0.6f); return; } if (isGreat(a->b)) { if (!setGreat(p, a->b == B_GREAT)) { toast("Something is in the way.", {1, 0.7f, 0.5f}); sfx(S_DENY); } return; } if (isWorks(a->b)) { if (!useWorks(*a)) return; sfx(S_CLICK); toast(worksState(p) + ".", blue); return; }
    if (a->b == B_LEVER || a->b == B_BUTTON) { if (a->b == B_BUTTON) a->t = 1.05f, deepTry(p); else a->on = !a->on; sfx(S_CLICK, 0.8f, a->b == B_BUTTON ? 1.3f : a->on ? 1.2f : 0.9f); if (deepNet(*a)) toast(DEAF + std::string("."), {1, 0.85f, 0.6f}); else if (std::string next = deepOwn(p) ? deepNext(p) : ""; !next.empty()) toast(next + ".", {1, 0.85f, 0.6f}); return; }
    if (a->b == B_BATTERY) { int n = std::min({10, BATTERY_MAX - (int)a->charge, creative ? 10 : have(I_EMBER)}); if (n <= 0 || !take(I_EMBER, n)) { toast(gadgetVerb(p) + ".", {1, 0.7f, 0.5f}); sfx(S_DENY); return; } a->charge += (float)n; sfx(S_PICK, 0.8f, 0.8f); toast(gadgetState(p) + ".", {1, 0.85f, 0.5f}); return; }
    if (a->b == B_PUSHER) { if (a->on) { toast("It has to pull back first.", {1, 0.7f, 0.5f}); sfx(S_DENY); return; } static const uint8_t NEXT[6] = {4, 5, 3, 0, 1, 2}; a->dir = NEXT[a->dir]; sfx(S_CLICK); toast(gadgetState(p) + ".", blue); return; }
    if (int n = choices(a->b); n > 1) { a->mode = (uint8_t)((a->mode + 1) % n); a->t = 0; if (a->b == B_RELAY && a->mode == RE_FLIP) a->on = false; /* it starts dark, whatever it was before */ if (a->b == B_LIFT) for (int k : lifts[(size_t)a->net].of) rigs[planet.seed].g[(size_t)k].mode = a->mode; }
    sfx(S_CLICK); toast(gadgetState(p) + ".", blue);
}

// ---- drawing ---------------------------------------------------------------------------------------------------------------------
static mat4 turned(uint8_t b, int dir) { // the models stand up from the floor, and what points sideways points along z
    mat4 r; if (b == B_RELAY || b == B_PAD || b == B_BELT) r = rotY(dir == 0 ? PI / 2 : dir == 1 ? -PI / 2 : dir == 5 ? PI : 0); else if (dir == 3) r = rotX(PI); else if (dir == 0 || dir == 1) r = rotZ(dir ? PI / 2 : -PI / 2); else if (dir == 4 || dir == 5) r = rotX(dir == 4 ? PI / 2 : -PI / 2); return r;
}
static vec3 paintOf(uint8_t tex) { return tex == TX_METAL ? vec3(0.66f, 0.68f, 0.72f) : tex == TX_METAL_DARK ? vec3(0.28f, 0.30f, 0.35f) : tex == TX_COIL ? vec3(0.88f, 0.54f, 0.24f) : tex == TX_LAMP_B ? vec3(0.45f, 0.80f, 1.0f) : vec3(1.0f, 0.78f, 0.40f); }
static void addModel(ModelBatch& b, const mat4& M, uint8_t kind, bool on, float alpha = 1) { for (auto& m : blockModel(kind)) { bool glow = m.tex == TX_GLOW || m.tex == TX_LAMP_B; vec3 c = paintOf(m.tex); if (glow && !on) c = c * 0.38f; b.box(M, vec3(m.a[0] / 16.0f - 0.5f, m.a[1] / 16.0f - 0.5f, m.a[2] / 16.0f - 0.5f), vec3(m.b[0] / 16.0f - 0.5f, m.b[1] / 16.0f - 0.5f, m.b[2] / 16.0f - 0.5f), c, glow && on ? 0.95f : 0, alpha); } }
void Game::drawGadgets(Scene& s) {
    auto rel = [&](ivec3 p) { return vec3(wrapd(p.x + 0.5f - s.cam.x), p.y + 0.5f - s.cam.y, wrapd(p.z + 0.5f - s.cam.z)); }; ModelBatch& b = s.models;
    if (rigFor == planet.seed && !gadFresh) indexGadgets(); if (rigFor == planet.seed && !gadAt.empty()) for (int pass = 0; pass < 2; pass++) { // under the sky, and out of it
        auto& G = rigs[planet.seed].g; b.begin(mat4(), pass ? 0.35f : 1.0f, pass ? 0.35f : 0.1f); vec3 lamp(1.0f, 0.76f, 0.36f), dark(0.36f, 0.27f, 0.21f);
        for (auto& a : G) { if (a.was || (a.b != B_WIREPLATE && !isGadget(a.b))) continue; vec3 q = rel(a.p); float l = length(q); if (l > 80 || (l > 3 && dot(q, s.fwd) < l * 0.35f - 1) || (carries(a.b) && l > 56) || (world.lightAt(a.p.x, a.p.y, a.p.z) > 0) == (pass == 1)) continue; mat4 T = translate(q);
            if (a.b == B_WIREPLATE) { if (a.on) for (int f = 0; f < 3; f++) { vec3 e(0.505f), w(0.505f); (&e.x)[f] = 0.07f; (&w.x)[(f + 1) % 3] = 0.07f; (&w.x)[f] = 0.44f; if (f == 0) { b.box(T, {-0.07f, -0.44f, -0.505f}, {0.07f, 0.44f, 0.505f}, lamp, 0.95f); b.box(T, {-0.505f, -0.44f, -0.07f}, {0.505f, 0.44f, 0.07f}, lamp, 0.95f); } if (f == 1) b.box(T, {-0.07f, -0.505f, -0.44f}, {0.07f, 0.505f, 0.44f}, lamp, 0.95f); } continue; }
            if (a.b == B_WIRE) { vec3 c = a.on ? lamp : dark; float e = a.on ? 1.0f : 0; b.box(T, {-0.11f, -0.5f, -0.11f}, {0.11f, -0.37f, 0.11f}, c, e); for (int d = 0; d < 6; d++) { if (d == 3) continue; bool to = a.by[d] >= 0 && (carries(G[(size_t)a.by[d]].b) || G[(size_t)a.by[d]].was || obeys(G[(size_t)a.by[d]].b) || (gives(G[(size_t)a.by[d]].b))); if (!to && a.by[d] < 0) to = l < 24 && obeys(blockAt(step1(a.p, d))); if (!to) continue; if (d == 2) b.box(T, {-0.06f, -0.37f, -0.06f}, {0.06f, 0.5f, 0.06f}, c, e); else { vec3 lo(-0.06f, -0.49f, -0.06f), hi(0.06f, -0.40f, 0.06f); if (WAY[d].x > 0) { lo.x = 0.11f; hi.x = 0.5f; } else if (WAY[d].x < 0) { lo.x = -0.5f; hi.x = -0.11f; } else if (WAY[d].z > 0) { lo.z = 0.11f; hi.z = 0.5f; } else { lo.z = -0.5f; hi.z = -0.11f; } b.box(T, lo, hi, c, e); } } continue; }
            mat4 M = T * turned(a.b, a.dir); if (isWorks(a.b)) { drawWorks(b, a, a.b == B_BELT ? M : T, l); continue; }
            if (a.b == B_LEVER) { b.box(M, {-0.25f, -0.5f, -0.25f}, {0.25f, -0.31f, 0.25f}, paintOf(TX_METAL_DARK)); mat4 S = M * translate({0, -0.36f, 0}) * rotX(a.on ? 0.65f : -0.65f); b.box(S, {-0.05f, 0, -0.05f}, {0.05f, 0.5f, 0.05f}, paintOf(TX_METAL)); b.box(S, {-0.11f, 0.46f, -0.11f}, {0.11f, 0.68f, 0.11f}, a.on ? lamp : dark, a.on ? 1.0f : 0); continue; }
            if (a.b == B_BUTTON) { b.box(M, {-0.31f, -0.5f, -0.31f}, {0.31f, -0.38f, 0.31f}, paintOf(TX_METAL_DARK)); b.box(M, {-0.19f, -0.38f, -0.19f}, {0.19f, a.on ? -0.33f : -0.19f, 0.19f}, a.on ? lamp : vec3(0.80f, 0.50f, 0.22f), a.on ? 1.0f : 0.1f); continue; }
            if (a.b == B_PUSHER || a.b == B_PUSHARM) { if (a.b == B_PUSHARM) continue; vec3 c = paintOf(TX_COIL); b.box(M, {-0.44f, -0.5f, -0.44f}, {0.44f, 0.25f, 0.44f}, paintOf(TX_METAL_DARK)); b.box(M, {-0.5f, -0.38f, -0.5f}, {0.5f, -0.19f, 0.5f}, paintOf(TX_METAL)); mat4 H = M * translate({0, a.move, 0}); b.box(H, {-0.5f, 0.25f, -0.5f}, {0.5f, 0.5f, 0.5f}, c); b.box(H, {-0.18f, 0.5f, -0.18f}, {0.18f, 0.505f, 0.18f}, a.out ? lamp : dark, a.out ? 1.0f : 0); if (a.move > 0.01f) b.box(M, {-0.13f, 0.25f, -0.13f}, {0.13f, 0.25f + a.move, 0.13f}, paintOf(TX_METAL)); continue; }
            if (isGreat(a.b)) { mat4 D = T * rotY(a.dir > 3 ? 0 : PI / 2); vec3 dm = paintOf(TX_METAL_DARK), me = paintOf(TX_METAL); float m = a.move * a.move * (3 - 2 * a.move), wide = 1.5f - 1.34f * m; for (int k = -1; k <= 1; k += 2) { float x0 = 1.5f * (float)k, x1 = x0 - wide * (float)k, lo = std::min(x0, x1), hi = std::max(x0, x1), in = std::min(0.12f, wide * 0.3f); b.box(D, {lo, -0.5f, -0.12f}, {hi, 2.5f, 0.12f}, me * 0.72f); b.box(D, {lo, -0.5f, -0.17f}, {hi, -0.34f, 0.17f}, dm); b.box(D, {lo, 2.34f, -0.17f}, {hi, 2.5f, 0.17f}, dm); b.box(D, {lo, 0.92f, -0.17f}, {hi, 1.08f, 0.17f}, dm); float e = x1 + in * 0.5f * (float)k; b.box(D, {e - in * 0.5f, -0.34f, -0.15f}, {e + in * 0.5f, 2.34f, 0.15f}, a.on ? lamp : dark, a.on ? 0.9f : 0); if (m < 0.5f) for (int f = 0; f < 2; f++) { float c = 0.5f * (lo + hi), y = 0.29f + 1.42f * (float)f; b.box(D, {c - 0.3f, y - 0.3f, -0.15f}, {c + 0.3f, y + 0.3f, 0.15f}, paintOf(TX_COIL) * 0.7f); } } continue; }
            if (a.b == B_LIFT) { b.box(T, {-0.5f, -0.5f, -0.5f}, {0.5f, 0.12f, 0.5f}, paintOf(TX_METAL_DARK)); b.box(T, {-0.42f, 0.12f, -0.42f}, {0.42f, 0.25f, 0.42f}, a.on ? lamp : dark, a.on ? 0.9f : 0); mat4 P = T * translate({0, a.h, 0}); b.box(P, {-0.5f, 0.25f, -0.5f}, {0.5f, 0.5f, 0.5f}, {0.66f, 0.68f, 0.72f}); b.box(P, {-0.36f, 0.5f, -0.36f}, {0.36f, 0.504f, 0.36f}, {0.42f, 0.45f, 0.52f}); if (a.h > 0.01f) b.box(T, {-0.09f, 0.12f, -0.09f}, {0.09f, 0.25f + a.h, 0.09f}, paintOf(TX_METAL)); continue; }
            if (a.b == B_WARD_ON) bill(s.padd, q + vec3(0, 0.15f, 0), 1.5f + 0.1f * sinf(time * 2 + (float)a.p.x), {0.4f, 0.8f, 1.0f}, 0.45f); addModel(b, M, a.b, a.b == B_WARD_ON || a.on);
        } }
    uint8_t it = pl.inv[(size_t)pl.sel].item; ivec3 at; if (aboard || muteHints || screen != UI_NONE || !(isGadget(it) || it == B_WIREPLATE) || sealed() || !aimCell(at)) return; int dir = gadgetDir(it); vec3 q = rel(at); vec3 k(0.35f, 0.85f, 1.0f); // where it would go, and which way it would point
    b.begin(translate(q), 1, 0.6f, 0, 0.55f, vec3(1), false); if (it == B_GREAT) { mat4 D = rotY(dir > 3 ? 0 : PI / 2); b.box(D, {-1.5f, -0.5f, -0.12f}, {1.5f, 2.5f, 0.12f}, {0.46f, 0.49f, 0.56f}); } else if (it != B_WIREPLATE) addModel(b, turned(it, dir), it, true); else b.box({-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}, {0.46f, 0.49f, 0.56f});
    if (it == B_PUSHER || it == B_RELAY || it == B_PAD || it == B_BELT) { mat4 A = it == B_PUSHER ? turned(it, dir) : turned(it, dir) * rotX(PI / 2); b.begin(translate(q), 1, 1, 0, 0.75f, vec3(1), false); b.box(A, {-0.05f, 0.55f, -0.05f}, {0.05f, 1.05f, 0.05f}, k, 0.7f); for (int i = 0; i < 4; i++) { float w = 0.20f - 0.05f * (float)i, y = 1.05f + 0.08f * (float)i; b.box(A, {-w, y, -w}, {w, y + 0.08f, w}, k, 0.7f); } }
}
