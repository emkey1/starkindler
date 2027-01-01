// Three things to come across that show what the gadgets do, before anything asks you to build with them: a wreck on the first world,
// sealed but for a lever at the far end of its wire; a Launch Pad that somebody left beside a waystation there; and the fountain in
// the square of every great town, which runs while somebody stands on a plate. The first two are real blocks, set down once in every
// journey on ground that nothing of yours stands on, and they are yours to take apart. The fountain belongs to its town: see square() in towns.cpp.
#include <algorithm>
#include "game.h"

enum { AT_XZ, AT_Y, WRECK_OPEN, PAD_SET, PAD_USED, FOUNTAIN }; static uint32_t findKey(uint32_t world, int k) { return hash3((int)world, k, 0xF1D5, 0x3177); } // where it stands and what came of it are kept with what you have discovered
static ivec3 turned(ivec3 at, int way, int x, int y, int z) { const int X = way == 0 ? x : way == 1 ? -z : way == 2 ? -x : z, Z = way == 0 ? z : way == 1 ? x : way == 2 ? -z : -x; return {wrapi(at.x + X), at.y + y, wrapi(at.z + Z)}; } // way 0: the door looks to +z
constexpr int WX0 = -6, WX1 = 7, WZ0 = -9, WZ1 = 5; static const ivec3 LEVER_AT{1, 1, -7}; // the ground it takes

bool Game::firstWorld() const { return curSys == 1 && curPlanet == 0 && !inSpace && !docked() && !tryTown && !tryOut && !lab; }
bool Game::wreckSite(ivec3& at, int& way) const { // whether there is one here, and where
    if (!firstWorld()) return false; auto a = discovered.find(findKey(planet.seed, AT_XZ)), b = discovered.find(findKey(planet.seed, AT_Y)); if (a == discovered.end() || b == discovered.end()) return false;
    const int xz = (int)a->second, y = (int)b->second; at = {xz % WSIZE, y / 4, xz / WSIZE % WSIZE}; way = y & 3; return xz >= 0 && at.y > 0 && at.y < WH - 8;
}
bool Game::wreckOpen() const { return discovered.count(findKey(planet.seed, WRECK_OPEN)) > 0; }
bool Game::wreckDoor(ivec3 q) const { ivec3 at; int way; if (!wreckSite(at, way) || wreckOpen()) return false; q = {wrapi(q.x), q.y, wrapi(q.z)}; return q == turned(at, way, 0, 1, 2) || q == turned(at, way, 0, 2, 2); }

bool Game::taken(float X, float Z, float R) const { // whether something of yours, a town or a place of note is that near
    auto near = [&](float x, float z, float r) { return fabsf(wrapd(x - X)) < r && fabsf(wrapd(z - Z)) < r; }; if (planet.town.on && townDist({X, 0, Z}) <= (float)planet.town.RF + R * 1.5f) return true; for (auto& p : planet.pois) if (near((float)p.x, (float)p.z, R + 10)) return true;
    for (auto& c : world.edits) if (!c.second.empty() && near((float)(c.first % NC * CS + 8), (float)(c.first / NC * CS + 8), R + 8)) return true; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet) { if (near((float)o.spire.x, (float)o.spire.z, R + 16)) return true; for (auto& m : o.m) if (near((float)m.p.x, (float)m.p.z, R + 4)) return true; }
    return near(pl.pos.x, pl.pos.z, R + 4) || (homeSet && homeSys == curSys && homePlanet == curPlanet && near(homePos.x, homePos.z, R + 6));
}
void Game::layWreck() {
    const vec3 from = ship.sys == curSys && ship.planet == curPlanet ? ship.pos : pl.pos; Rng r(planet.seed ^ 0xF1D5); ivec3 at{0, -1, 0}; int way = 0; float best = 1e9f;
    for (int i = 0; i < 700 && best > 1; i++) { // the flattest ground a short walk from the ship
        const float a = r.f(0, TAU), d = r.f(42, 62 + (float)i * 0.08f); const int x = wrapi((int)floorf(from.x + cosf(a) * d)), z = wrapi((int)floorf(from.z + sinf(a) * d)); const float dx = wrapd(from.x - (float)x), dz = wrapd(from.z - (float)z); const int w = fabsf(dx) > fabsf(dz) ? dx > 0 ? 3 : 1 : dz > 0 ? 0 : 2; // its door looks your way
        const float h = planet.hmAt((float)x, (float)z); if (h < SEA + 2) continue; bool rough = false; for (int k = 0; k < 8; k++) rough |= fabsf(planet.hmAt((float)x + 9 * cosf((float)k * PI / 4), (float)z + 9 * sinf((float)k * PI / 4)) - h) > 3; if (rough || taken((float)x, (float)z, 12)) continue;
        const ivec3 o{x, 0, z}; const int y = planet.topSolid(x, z); int low = y, high = y, off = 0; for (int n = 0, all = (WZ1 - WZ0 + 1) * (WX1 - WX0 + 1); n < all && high - y <= 2 && y - low <= 2; n++) { const int k = n * 37 % all, v = WZ0 + k / (WX1 - WX0 + 1), u = WX0 + k % (WX1 - WX0 + 1); /* all over the place, so that rough ground is told soon */ ivec3 q = turned(o, w, u, 0, v); int t = planet.topSolid(q.x, q.z); low = std::min(low, t); high = std::max(high, t); off += t != y; } // a tree in the way counts as high ground
        if (low <= SEA || y > WH - 14 || y - low > 2 || high - y > 2) continue; const float cost = (float)off / 60 + (float)(high - low); if (cost < best) { best = cost; at = {x, y, z}; way = w; }
    }
    if (at.y < 0) return; auto put = [&](int x, int y, int z, uint8_t b) { ivec3 q = turned(at, way, x, y, z); world.set(q.x, q.y, q.z, b); if (isGadget(b)) gadgetPlaced(q, b, 2, 0); };
    for (int z = WZ0; z <= WZ1; z++) for (int x = WX0; x <= WX1; x++) { const bool hull = abs(x) <= 5 && abs(z) <= 2; for (int y = 1; y <= (hull ? 7 : 3); y++) put(x, y, z, B_AIR); if (hull) for (int y = -2; y < 0; y++) put(x, y, z, B_HULL); }
    for (int x = -4; x <= 4; x++) { const int w = x == 4 ? 1 : 2; for (int z = -w; z <= w; z++) for (int y = 0; y <= 4; y++) { const bool end = x == -4 || x == 3 || x == 4, side = abs(z) == w; if (y == 4 ? side || x == 4 : !(end || side || y == 0)) continue; put(x, y, z, B_HULL); } }
    for (int y = 1; y <= 2; y++) put(5, y, 0, B_HULL); for (int x = -5; x <= -4; x++) for (int y = 5; y <= 7 + x + 4; y++) put(x, y, 0, B_HULL); for (int z = -1; z <= 1; z += 2) for (int y = 1; y <= 2; y++) put(-5, y, z, B_LAMP_OFF); // a nose, a fin, and two dead engines
    for (int x : {-2, 2}) put(x, 2, 2, B_GLASS); put(4, 2, 0, B_GLASS); put(-3, 3, 0, B_LAMP_B); put(-3, 1, 0, B_CACHE); put(2, 1, -1, B_CACHE); put(2, 1, 1, B_BUNK); for (int y = 1; y <= 2; y++) put(0, y, 2, B_DOOR);
    auto wire = [&](int x, int z) { put(x, 0, z, B_HULL); put(x, 1, z, B_WIRE); }; for (int x = 0; x <= 6; x++) wire(x, 3); for (int z = 2; z >= -7; z--) wire(6, z); for (int x = 5; x >= 2; x--) wire(x, -7); // from the door, past the nose, to the far side
    put(LEVER_AT.x, 0, LEVER_AT.z, B_HULL); put(LEVER_AT.x, LEVER_AT.y, LEVER_AT.z, B_LEVER); for (int y = 1; y <= 2; y++) put(0, y, -7, B_HULL); put(1, 1, -8, B_HULL); // under a piece that came off
    discovered[findKey(planet.seed, AT_XZ)] = (float)(at.x + at.z * WSIZE); discovered[findKey(planet.seed, AT_Y)] = (float)(at.y * 4 + way);
}
void Game::layPad() { // on the open tiles of the nearest waystation, clear of its roof
    const vec3 from = ship.sys == curSys && ship.planet == curPlanet ? ship.pos : pl.pos; const Poi* p = nullptr; float best = 1e9f; for (auto& q : planet.pois) if (q.type == POI_POST) if (float d = hypotf(wrapd((float)q.x - from.x), wrapd((float)q.z - from.z)); d < best) { best = d; p = &q; }
    if (!p) return; const ivec3 pad{wrapi(p->x + 6), p->y + 1, wrapi(p->z + 2)}, cell{pad.x, pad.y, wrapi(p->z)}; for (int y = 0; y <= 18; y++) if (pad.y + y >= WH || world.edited(pad.x, pad.y + y, pad.z)) return; if (world.edited(cell.x, cell.y, cell.z)) return; // you have built there
    world.set(pad.x, pad.y, pad.z, B_PAD); gadgetPlaced(pad, B_PAD, 2, 1); world.set(cell.x, cell.y, cell.z, B_BATTERY); gadgetPlaced(cell, B_BATTERY, 2, 0, 10); discovered[findKey(planet.seed, PAD_SET)] = (float)(pad.x + pad.z * WSIZE);
}
uint8_t Game::townBit(ivec3 p) const { // the gadget of the town that stands there, or 0
    const Town& T = planet.town; if (!T.on || T.spout.y < 0 || fabsf(wrapd((float)(p.x - T.spout.x))) > 4 || fabsf(wrapd((float)(p.z - T.spout.z))) > 4) return 0; p = {wrapi(p.x), p.y, wrapi(p.z)}; for (auto& b : T.bits) if (b.p == p) return b.b; return 0;
}
bool Game::leftAlone(ivec3 p) const { // the Launch Pad and its battery, for as long as you have not tried it: Shades let them be
    if (!firstWorld() || discovered.count(findKey(0, PAD_USED))) return false; auto i = discovered.find(findKey(planet.seed, PAD_SET)); if (i == discovered.end()) return false; const int xz = (int)i->second; return fabsf(wrapd((float)(p.x - xz % WSIZE))) < 0.5f && fabsf(wrapd((float)(p.z - xz / WSIZE))) < 2.5f;
}
bool Game::fountainLit() { const Town& T = planet.town; if (!T.on || T.spout.y < 0 || docked()) return false; Gadget* a = gadget({T.spout.x, T.spout.y - 1, T.spout.z}); return a && a->on; }

void Game::stepFinds(float dt) {
    if (inSpace || docked()) return; const Town& T = planet.town;
    if (findsFor != planet.seed && !(firstWorld() && aboard)) { // the first moment on a world, once you stand on it
        findsFor = planet.seed; if (T.on) { auto& G = rigs[planet.seed].g; for (auto& b : T.bits) { bool there = false; for (auto& a : G) there |= a.p == b.p; if (there || blockAt(b.p) != b.b) continue; Gadget a; a.p = b.p; a.b = b.b; G.push_back(a); } gadFresh = false; }
        if (firstWorld()) { if (!discovered.count(findKey(planet.seed, AT_XZ))) layWreck(); if (!discovered.count(findKey(planet.seed, PAD_SET))) layPad(); }
    }
    static Rng r(41); findT += dt; const bool now = findT > 0.2f; if (now) findT = 0; auto far = [&](vec3 p) { return hypotf(wrapd(p.x - pl.pos.x), wrapd(p.z - pl.pos.z)); };
    if (T.on && T.spout.y >= 0) { const vec3 top((float)T.spout.x + 0.5f, (float)T.spout.y + 1.02f, (float)T.spout.z + 0.5f); if (const float d = far(top); d < 70) { const bool lit = fountainLit();
        if (lit) for (float n = dt * 150; n > 0 && parts.size() < 1200; n -= 1) if (n >= 1 || r.chance(n)) { const float a = r.f(0, TAU), out = r.f(0.7f, 1.25f); parts.push_back({top, {cosf(a) * out, r.f(5.4f, 7.2f), sinf(a) * out}, vec3(0.62f, 0.86f, 1) * r.f(0.7f, 1.1f), 1.25f, 1.25f, r.f(0.05f, 0.10f), 11, false}); }
        if (lit && !fountainOn) sfx(S_PLACE, 0.5f * sat(1.2f - d / 40), 1.6f); fountainOn = lit;
        if (lit && now && !aboard) for (auto& b : T.bits) if (b.b == B_FPLATE && far(vec3((float)b.p.x + 0.5f, 0, (float)b.p.z + 0.5f)) < 0.8f && fabsf(pl.pos.y - (float)b.p.y) < 0.6f) discover(findKey(0, FOUNTAIN), "Place", "Fountain with a floor plate", "It runs while somebody stands on a plate. The plate lights the wire, and the wire starts whatever it touches.", 15); } }
    if (!now || !firstWorld()) return; ivec3 at; int way;
    if (wreckSite(at, way) && !wreckOpen()) { const ivec3 d = turned(at, way, 0, 1, 2), in = turned(at, way, 0, 1, 0); const uint8_t b = blockAt(d); const vec3 mid((float)in.x + 0.5f, (float)in.y, (float)in.z + 0.5f); const float away = far(mid);
        if (away < 140) { const ivec3 e = turned(at, way, -3, 5, 1); parts.push_back({{(float)e.x + 0.5f, (float)e.y, (float)e.z + 0.5f}, {r.f(-0.1f, 0.6f), r.f(2.2f, 2.9f), r.f(-0.3f, 0.3f)}, vec3(0.20f, 0.20f, 0.22f) * r.f(0.8f, 1.3f), 12, 12, r.f(0.6f, 1.2f), -0.03f, false}); } // smoke, so that it is easy to see from afar
        if (away < 12 && !aboard && (!isDoor(b) || isOpenDoor(b) || (away < 2.2f && fabsf(pl.pos.y - mid.y) < 1.5f))) { discovered[findKey(planet.seed, WRECK_OPEN)] = playTime; discover(findKey(0, WRECK_OPEN), "Place", "Sealed wreck on " + planet.name, "Whoever left it shut the door behind them, and ran a wire from it to a lever on the far side. The door, the wire and the lever are ordinary parts, and yours to take.", 25); } }
    if (auto p = discovered.find(findKey(planet.seed, PAD_SET)); p != discovered.end() && flung > 0 && !aboard) { const int xz = (int)p->second; if (far(vec3((float)(xz % WSIZE) + 0.5f, 0, (float)(xz / WSIZE) + 0.5f)) < 1.5f) discover(findKey(0, PAD_USED), "Place", "Launch Pad at a waystation", "It throws whoever steps on it, and you land softly. It burns a little Ember from the battery beside it. Somebody left both here, so take them if you like.", 15); }
}
