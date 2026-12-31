// The Deep Ruins: old places under the ground whose rooms are locked with the same wires, Pushers and Relays you build with.
// planRuin lays one out, block by block, for the ground and for the workers that grow it; the rest is what happens inside.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- how one is built ------------------------------------------------------------------------------------------------------------
// Everything counts from the middle of the first room's near wall, on its floor. The rooms follow one another to the south, the stair climbs to the north.
static const int LOCK[3] = {12, 24, 50}; constexpr int ENDS = 58; // the walls with a way through in them, and the one at the end
struct DeepRoom { const char *name, *text, *hint, *how; std::vector<Ingr> needs; };
static const DeepRoom ROOMS[3] = {
    {"The broken wire", "A lever stands at one end of the wire and the door at the other. Part of the wire is missing.", "Light goes only as far as the wire does. Follow it from the lever and see where it ends.", "Put Lightwire on the three empty spots, so that the line is whole. Then press E on the lever.", {{B_WIRE, 3}}},
    {"The cold wall", "Two stones stand in the doorway, and Pushers hold them there for as long as their wire is lit. The Ember Battery is cold and empty.", "A Pusher needs Ember to pull, as it does to push. And it pulls back only when it is told to let go.", "Press E on the Ember Battery to put Ember in. Then press E on the lever, so that it is off.", {{I_EMBER, 1}}},
    {"The quick door", "The button lights the wire for one second. The door is too far away to reach in that time. One spot of the wire is missing.", "Nobody runs that fast. But a part that remembers the light could hold on to one short flash. Mind which way it looks, and what it is set to.", "Stand by the button, look towards the door and put a Relay on the empty spot. Press E on the Relay until it says Flip. Now press the button once, and the door stays open.", {{B_RELAY, 1}}},
};
RuinPlan planRuin(const RuinSpec& s) {
    RuinPlan P; P.s = s; if (!s.here()) return P; const int n = s.n; P.x0 = wrapi(s.x - 6); P.w = 13; P.y0 = s.y; P.h = std::max(7, n + 8); P.z0 = wrapi(s.z - n - 5); P.l = n + 6 + ENDS; P.c.assign((size_t)(P.w * P.h * P.l), RuinPlan::WILD);
    auto put = [&](int x, int y, int z, uint8_t b) { int a = x + 6, d = z + n + 5; if (a >= 0 && a < P.w && y >= 0 && y < P.h && d >= 0 && d < P.l) P.c[(size_t)((y * P.l + d) * P.w + a)] = b; };
    auto box = [&](int x0, int y0, int z0, int x1, int y1, int z1, uint8_t b) { for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) put(x, y, z, b); };
    int room = 0; auto bit = [&](int x, int y, int z, uint8_t b, int dir = 2, bool on = false, int mode = 0) { put(x, y, z, b); P.bits.push_back({{wrapi(s.x + x), s.y + y, wrapi(s.z + z)}, b, (uint8_t)dir, (uint8_t)mode, on, room}); };
    // the way down: open ground before it, a small porch, and one step a block
    for (int k = 1; k <= n; k++) { box(-2, k - 1, -k, 2, k + 5, -k, B_DEEPWALL); box(-1, k + 1, -k, 1, k + 4, -k, B_AIR); if (k % 6 == 3) { put(-2, k + 3, -k, B_LAMP_B); put(2, k + 3, -k, B_LAMP_B); } }
    box(-3, n + 1, -n - 5, 3, n + 6, -n - 1, B_AIR); box(-3, n - 3, -n - 4, 3, n, -n - 1, B_DEEPWALL); for (int x : {-3, 3}) { box(x, n + 1, -n - 1, x, n + 3, -n - 1, B_DEEPWALL); put(x, n + 4, -n - 1, B_LAMP_B); } put(3, n + 2, -n - 1, B_DEEPRUNE);
    // four halls in a row
    box(-6, 0, 0, 6, 6, ENDS, B_DEEPWALL); int from = 0; for (int w : {LOCK[0], LOCK[1], LOCK[2], ENDS}) { box(-5, 1, from + 1, 5, 5, w - 1, B_AIR); for (int z = from + 4; z < w; z += 6) { for (int x : {-5, 5}) box(x, 1, z, x, 5, z, B_DEEPWALL); put(0, 6, z, B_LAMP_B); } from = w; } box(-1, 1, 0, 1, 4, 0, B_AIR);
    for (int i = 0; i < 3; i++) put(6, 2, (i ? LOCK[i - 1] : 0) + 2, B_DEEPRUNE);
    { const int w = LOCK[0]; bit(-3, 1, 3, B_LEVER); for (int z = 4; z < w; z++) if (z < 6 || z > 8) bit(-3, 1, z, B_WIRE); for (int x : {-2, -1}) bit(x, 1, w - 1, B_WIRE); bit(-1, 1, w, B_WIREPLATE); put(0, 1, w, B_DOOR); put(0, 2, w, B_DOOR); }
    { const int w = LOCK[1]; room = 1; bit(3, 1, w - 2, B_LEVER, 2, true); bit(3, 1, w - 1, B_WIRE, 2, true); bit(-3, 1, w - 3, B_BATTERY); for (int y : {1, 2}) { bit(3, y, w, B_WIREPLATE, 2, true); bit(2, y, w, B_PUSHER, 1, true); put(1, y, w, B_PUSHARM); put(0, y, w, B_DEEPSLAB); } }
    { const int w = LOCK[2]; room = 2; bit(-3, 1, LOCK[1] + 4, B_BUTTON); for (int z = LOCK[1] + 5; z < w; z++) if (z != LOCK[1] + 6) bit(-3, 1, z, B_WIRE); bit(-2, 1, w - 1, B_WIRE); bit(-2, 1, w, B_WIREPLATE); for (int y = 1; y <= 3; y++) for (int x = -1; x <= 1; x++) put(x, y, w, B_GREATPART); bit(0, 1, w, B_GREAT, 4); }
    for (int z = 6; z <= 8; z++) P.gaps.push_back({{wrapi(s.x - 3), s.y + 1, wrapi(s.z + z)}, B_WIRE, 2, 0, false, 0}); P.gaps.push_back({{wrapi(s.x - 3), s.y + 1, wrapi(s.z + LOCK[1] + 6)}, B_RELAY, 4, 0, false, 2});
    box(-2, 0, ENDS - 5, 2, 0, ENDS - 1, B_DEEPSLAB); put(0, 1, ENDS - 3, B_DEEPRUNE); for (int x : {-2, 2}) { put(x, 1, ENDS - 3, B_DEEPWALL); put(x, 2, ENDS - 3, B_LAMP_B); }
    return P;
}
RuinSpec Planet::ruinSite(int kind, const std::function<bool(int, int)>& taken) const {
    for (int pass = 0; pass < 3; pass++) { Rng r(hash2(kind, pass, seed ^ 0xDEE9)); for (int t = 0; t < 4000; t++) { // the first ground that will do. Later passes ask for less, but never for less than room beside what is yours
        const int x = r.i(0, WSIZE - 1), z = r.i(0, WSIZE - 1); float lo = 1e9f; for (int d = 0; d <= ENDS; d += 6) for (int a = -6; a <= 6; a += 6) lo = std::min(lo, hmAt((float)wrapi(x + a), (float)wrapi(z + d))); if (lo < (pass || biome == BARREN ? 18.0f : (float)SEA + 1)) continue;
        RuinSpec s; s.x = x; s.z = z; s.kind = kind; s.y = std::min((int)lo - 10, WH - 50); for (int n = 10; n <= 26 && !s.n; n++) if (fabsf(hmAt((float)x, (float)wrapi(z - n - 2)) - (float)(s.y + n)) < 4 && abs(topSolid(x, wrapi(z - n - 2)) - s.y - n) <= (pass > 1)) s.n = n; if (!s.n) continue; const int top = s.y + s.n; if (biome != BARREN && top < SEA + 2) continue;
        bool ok = true; for (int d = 0; d <= 9 && ok; d += 3) for (int a = -4; a <= 4; a += 4) ok &= abs(topSolid(wrapi(x + a), wrapi(z - s.n - d)) - top) <= 1 + pass; if (!ok) continue;
        for (auto& p : pois) { float a = wrapd((float)(p.x - x)), d = wrapd((float)(p.z - z)); ok &= fabsf(a) > 22 || d < (float)(-s.n - 24) || d > ENDS + 16; } if (town.on) for (int d = -s.n - 6; d <= ENDS + 6; d += 6) ok &= Town::norm(wrapd((float)(x - town.spec.x)), wrapd((float)(z + d - town.spec.z))) > (float)(town.RF + Town::BLEND + 10); if (!ok) continue;
        for (int d = -s.n - 8; d <= ENDS + 6 && ok; d += 6) ok &= !taken(x, wrapi(z + d)); if (!ok) continue; if (!pass) for (int k = 0; k < 9 && ok; k++) for (auto& q : trees[(size_t)(((wrapi(z - s.n) / CS + k / 3 - 1) & (NC - 1)) * NC + ((x / CS + k % 3 - 1) & (NC - 1)))]) ok &= fabsf(wrapd((float)(q.x - x))) > 9 || fabsf(wrapd((float)(q.z - z + s.n + 2))) > 9;
        for (int d = -2; d <= ENDS && ok; d++) for (int a = -6; a <= 6 && ok; a++) ok = topSolid(wrapi(x + a), wrapi(z + d)) >= s.y + 8; if (ok) return s; } } // never a roof in the open
    return {};
}

// ---- which there are, and where --------------------------------------------------------------------------------------------------
int Game::deepRooms(int) { return 3; }
std::string Game::deepName(const Deep& d) const { static const char* const N[4] = {"The Quiet Stair", "The Long Cellar", "The Patient Vault", "The Folded Hall"}; return std::string(N[hash32(seed ^ 0xDEE9 ^ (uint32_t)d.at.kind * 77) % 4]) + " under " + stars[(size_t)d.sys].pname[d.planet]; }
std::string Game::deepState(const Deep& d) const { int n = 0, all = deepRooms(d.at.kind); for (int i = 0; i < all; i++) n += d.open >> i & 1; return fmt("%d of %d rooms open", n, all) + (d.done ? ". Finished" : n == all ? ". Its prize is waiting" : ""); }
void Game::makeDeeps() { // the first of them lies within two jumps of where you woke, on a world where nobody lives, so that it is the same in every journey through this galaxy
    deeps.clear(); int n = (int)stars.size(), bs = -1, bp = 0; float best = -1e9f; std::vector<int> hop((size_t)n, 99), q{1}; if (n < 2) return; hop[1] = 0; for (size_t h = 0; h < q.size(); h++) for (int k : stars[(size_t)q[h]].links) if (hop[(size_t)k] == 99) { hop[(size_t)k] = hop[(size_t)q[h]] + 1; q.push_back(k); }
    for (int s = 2; s < n; s++) if (hop[(size_t)s] <= 2) for (int p = 0; p < stars[(size_t)s].nPlanets; p++) { const StarSys& S = stars[(size_t)s]; float v = h01(hash32(S.pseed[p] ^ 0xDEE9)); if (townCap(s, p)) v -= p ? 4 : 20; if (S.pbiome[p] == OCEAN) v -= 8; if (S.pbiome[p] == VOLCANIC || S.pbiome[p] == TOXIC) v -= 1; if (hop[(size_t)s] == 2) v -= 0.5f; if (campWorld(s) == p) v -= 2; /* captains land there */ if (v > best) { best = v; bs = s; bp = p; } }
    if (bs < 0) return; Deep d; d.sys = bs; d.planet = bp; deeps.push_back(d);
}
Game::Deep* Game::deepHere() { if (inSpace || docked()) return nullptr; for (auto& d : deeps) if (d.sys == curSys && d.planet == curPlanet && d.at.here()) return &d; return nullptr; }
void Game::digHere(int s, int p) { // the ground of this world is known now, so its ruin gets its place. Once it has one it keeps it
    deepTries = 0; if (tryTown) return; for (auto& d : deeps) if (d.sys == s && d.planet == p) {
        if (!d.at.here()) { const Edits none, &e = saved.count(planet.seed) ? saved[planet.seed] : none; auto near = [](float x, float z, float X, float Z, float R) { return fabsf(wrapd(x - X)) < R && fabsf(wrapd(z - Z)) < R; };
            RuinSpec r = planet.ruinSite(d.at.kind, [&](int x, int z) { float X = (float)x, Z = (float)z; for (auto& c : e) if (!c.second.empty() && near((float)(c.first % NC * CS + 8), (float)(c.first / NC * CS + 8), X, Z, 20)) return true; for (auto& o : posts) if (o.sys == s && o.planet == p) { if (near((float)o.spire.x, (float)o.spire.z, X, Z, 26)) return true; for (auto& m : o.m) if (near((float)m.p.x, (float)m.p.z, X, Z, 14)) return true; } if (near(pl.pos.x, pl.pos.z, X, Z, 18)) return true; if (ship.sys == s && ship.planet == p && near(ship.pos.x, ship.pos.z, X, Z, 22)) return true; return homeSet && homeSys == s && homePlanet == p && near(homePos.x, homePos.z, X, Z, 16); }); if (!r.here()) return; d.at = r; }
        planet.dig(d.at); }
}
void Game::seedRuin() { // its gadgets go into the list of this world, the first time and never again
    if (!planet.ruin.s.here()) return; auto& G = rigs[planet.seed].g; for (auto& b : planet.ruin.bits) { bool there = false; for (auto& a : G) there |= a.p == b.p; if (there || !deepOwn(b.p)) continue; Gadget a; a.p = b.p; a.b = b.b; a.dir = b.dir; a.mode = b.mode; a.on = a.out = b.on; a.move = b.b == B_PUSHER && b.on; G.push_back(a); } gadFresh = false;
}
int Game::glyphsRead() const { int n = 0; for (auto& l : codex) n += l.cat == "Glyph"; return n; }
void Game::markDeeps() { // the first glyph you read tells of one, and every third after it of another
    int due = (glyphsRead() + 2) / 3; for (auto& d : deeps) due -= d.marked; while (due-- > 0) { const std::vector<int> hops = hopsFrom(curSys); Deep* best = nullptr; for (auto& d : deeps) if (!d.marked && (!best || hops[(size_t)d.sys] < hops[(size_t)best->sys])) best = &d; if (!best) return; best->marked = true; stars[(size_t)best->sys].known = true;
        record("The glyphs tell of a Deep Ruin, " + deepName(*best) + ", at the star " + stars[(size_t)best->sys].name + ". Press O to be shown the way.", {1, 0.80f, 0.50f}); }
}

void Game::tryRuin() { // Starkindler Dev only: straight to the door of a ruin, in a galaxy of its own, with twice what its rooms ask for. No journey is touched
    if (tryWhich >= (int)deeps.size() && tryOut) { tryWhich = 0; trySeed++; } else if (!tryOut) tryWhich = 0; tryOut = true; shelfSays.clear(); newGame(trySeed); tut = TUT_N; tips = ~0u; wakeT = black = introT = 0; screen = UI_NONE; cardT = 99; toasts.clear(); tipQ.clear(); ship.ok = true; tech[TE_JET] = tech[TE_SUIT] = true; if (tryWhich >= (int)deeps.size()) return;
    for (auto& i : pl.inv) i = Slot(); std::vector<Ingr> all; for (auto& r : ROOMS) for (auto& g : r.needs) all.push_back(g); for (auto& g : all) give(g.item, g.n * 2, false); give(I_MEDGEL, 3, false); give(B_LAMP, 8, false);
    { Deep& d = deeps[(size_t)tryWhich]; d.marked = true; enterPlanet(d.sys, d.planet, {512, 120, 512}, false); } Deep& d = deeps[(size_t)tryWhich]; if (!d.at.here()) return; const vec3 e = deepDoor(d); auto down = [&](float x, float z) { vec3 p(wrapf(e.x + x), 0, wrapf(e.z + z)); p.y = (float)world.groundY(p.x, p.z, (int)e.y + 5) + 0.05f; return p; };
    pl.pos = e; world.finishAll(e, 4); pl.pos = down(0, -5); pl.vel = {}; pl.yaw = PI; pl.pitch = 0; ship.sys = curSys; ship.planet = curPlanet; ship.pos = down(-14, -14); ship.vel = {}; ship.yaw = PI; mode = SH_PARKED; tod = 0.1f; fade = 0; toast("A test. Nothing here is saved. Esc has Start it over and Another ruin.", {1, 0.85f, 0.6f}, 10);
}

// ---- whose block is it -----------------------------------------------------------------------------------------------------------
bool Game::deepOwn(ivec3 q) const { // whether what stands there now belongs to the ruin. What you brought is yours, wherever you put it
    uint8_t was = deepAt(q); if (was == RuinPlan::WILD || was == B_AIR) return false; uint8_t b = blockAt(q); if (b == was) return true; auto moves = [](uint8_t k) { return k == B_DEEPSLAB || k == B_PUSHARM; }; return (moves(was) && moves(b)) || (isDoor(was) && isDoor(b)) || (isGreat(was) && isGreat(b));
}
int Game::deepRoom(ivec3 q) const { int d = (int)wrapd((float)(q.z - planet.ruin.s.z)); return d <= LOCK[0] ? 0 : d <= LOCK[1] ? 1 : d <= LOCK[2] ? 2 : 3; }
int Game::deepRune(ivec3 q) const { if (deepAt(q) != B_DEEPRUNE) return -1; return wrapd((float)(q.z - planet.ruin.s.z)) < 0 ? 0 : deepRoom(q) + 1; }
bool Game::deepHeld(ivec3 q) const { const Deep* d = deepHere(); int r = deepRoom(q); return d && r < 3 && d->open >> r & 1; } // a lock that has been opened stays as it is, whatever its wires say
bool Game::deepIn(vec3 p) const { const RuinPlan& R = planet.ruin; if (!R.s.here()) return false; float x = wrapd(p.x - (float)R.s.x - 0.5f), z = wrapd(p.z - (float)R.s.z); return fabsf(x) < 6.5f && z > (float)-R.s.n && z < ENDS + 1 && p.y > (float)R.s.y - 1 && p.y < (float)(R.s.y + 7) + std::max(0.0f, -z); }
bool Game::deepNet(const Gadget& a) const { // whether a switch of yours touches a wire of the ruin, which does not listen to it
    if (!planet.ruin.s.here() || deepOwn(a.p)) return false; auto r = rigs.find(planet.seed); if (r == rigs.end()) return false; const auto& G = r->second.g; for (int d = 0; d < 6; d++) if (int n = a.by[d]; n >= 0 && n < (int)G.size() && G[(size_t)n].net >= 0 && G[(size_t)n].b != B_LIFT) for (auto& k : G) if (k.net == G[(size_t)n].net && k.b != B_LIFT && deepOwn(k.p)) return true; return false;
}

std::string Game::deepNext(ivec3 p) { // a hint at what keeps the lock from working that this part belongs to: what you could see happen, never what to do. Nothing if there is nothing to add
    if (!deepHere() || deepHeld(p)) return ""; p = {wrapi(p.x), p.y, wrapi(p.z)}; const RuinBit* gap = nullptr; for (auto& w : planet.ruin.gaps) if (w.p == p) gap = &w; const uint8_t me = blockAt(p); const int room = deepRoom(p);
    if (room == 0 && deepOwn(p) && me == B_LEVER) { for (auto& w : planet.ruin.gaps) if (w.room == 0) if (uint8_t b = blockAt(w.p); b != w.b && b != B_WIREPLATE) return "Its light stops somewhere along the wire"; return ""; }
    if (room == 1 && deepOwn(p) && (me == B_LEVER || me == B_BATTERY)) { const Gadget* lever = nullptr; for (auto& b : planet.ruin.bits) if (b.room == 1 && b.b == B_LEVER) lever = gadget(b.p); return !lever ? "" : powerAt(lever->p, 0.05f, false) % 3 == 0 ? "The Pushers do not stir. They have nothing to run on" : lever->on ? "The Pushers hum, but their light still tells them to hold on" : ""; }
    if (room != 2 || !(gap || (deepOwn(p) && me == B_BUTTON))) return ""; if (!gap) for (auto& w : planet.ruin.gaps) if (w.room == 2) gap = &w; if (!gap) return ""; const uint8_t in = blockAt(gap->p); const Gadget* r = in == B_RELAY ? gadget(gap->p) : nullptr;
    if (!in) return "Its light lasts one second, and it does not get past the empty spot"; if (!r) return "The light passes through, and a second later it is forgotten"; if (r->dir != gap->dir) return "The light goes into the Relay, but it does not come out towards the door"; return r->mode != 3 && r->mode != 2 && me == B_BUTTON ? "The light goes through the Relay, and is forgotten again" : "";
}
std::string Game::deepWhose(ivec3 p) const { // a part inside a ruin: yours, which comes out again, or its own
    return deepAt(p) == RuinPlan::WILD || wireGame() ? "" : !deepOwn(p) ? "You put this here. Hold the left mouse button to take it out" : deepYours(deepRoom(p)).empty() ? "Part of the ruin" : "Part of the ruin. What you put here has a blue frame"; }
void Game::deepTry(ivec3 p) { // the button of the quick door, pressed in vain: every third time you hear of the stone. It gives a hint, and the answer when asked again
    if (!deepHere() || !deepOwn(p) || deepRoom(p) != 2 || deepHeld(p)) return; if (deepNext(p).empty()) { deepTries = 0; return; } /* nothing is wrong with it now */ if (++deepTries % 3 == 0) toast("The stone in the wall of this room knows more.", {1, 0.85f, 0.6f}, 8);
}
std::vector<ivec3> Game::deepYours(int room) const {
    std::vector<ivec3> v; const RuinSpec& s = planet.ruin.s; if (!s.here() || docked() || inSpace || room < 0 || room > 3) return v; for (int y = 6; y >= 0; y--) for (int z = room ? LOCK[room - 1] + 1 : 0; z <= (room > 2 ? ENDS : LOCK[room]); z++) for (int x = -5; x <= 5; x++) { ivec3 q{wrapi(s.x + x), s.y + y, wrapi(s.z + z)}; if (uint8_t b = blockAt(q); b && b != B_WATER && b != deepAt(q) && !deepOwn(q)) v.push_back(q); } return v;
}
std::string Game::deepBack(const RayHit& h) const { // E on a wire or the like, which has no use of its own: everything you put into the room comes back at once
    if (!h.hit || !isGadget(h.block) || isUsable(h.block) || deepAt(h.p) == RuinPlan::WILD || deepRoom(h.p) > 2) return ""; const int n = (int)deepYours(deepRoom(h.p)).size(); return !n ? "" : n == 1 ? "Take back the one part you put in this room" : fmt("Take back all %d parts you put in this room", n);
}
RayHit Game::deepAim(RayHit h) const { // all wires look alike, and one starts where the other ends: close to the edge of yours means yours
    if (!h.hit || !isThin(h.block) || !deepOwn(h.p)) return h; const vec3 e = eyePos(), d = look(); if (d.y > -0.05f) return h; const float t = ((float)h.p.y + 0.05f - e.y) / d.y, x = e.x + d.x * t - (float)h.p.x, z = e.z + d.z * t - (float)h.p.z; float best = 0.4f; ivec3 at = h.p;
    for (ivec3 k : {ivec3{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}}) { const ivec3 q{h.p.x + k.x, h.p.y, h.p.z + k.z}; if (const uint8_t b = blockAt(q); !isGadget(b) || deepOwn(q)) continue; const float a = k.x > 0 ? 1 - x : k.x < 0 ? x : k.z > 0 ? 1 - z : z; if (a < best) { best = a; at = q; } } if (!(at == h.p)) { h.p = at; h.block = blockAt(at); } return h;
}
bool Game::deepSwap(ivec3& q) { // another part in hand, pointing at the wrong one that you put on a spot where one was missing: it comes out, and q is free for the new one
    const uint8_t it = pl.inv[(size_t)pl.sel].item; if (!planet.ruin.s.here() || !isGadget(it)) return false; RayHit h = deepAim(world.raycast(eyePos(), look(), reach())); if (!h.hit || !isGadget(h.block)) return false; const ivec3 at{wrapi(h.p.x), h.p.y, wrapi(h.p.z)};
    if (h.block == it) { Gadget* a = it == B_RELAY ? gadget(at) : nullptr; if (!a || a->dir == gadgetDir(it)) return false; } // the same again only turns a Relay round
    for (auto& w : planet.ruin.gaps) if (w.p == at && !deepOwn(at)) { if (it == B_GREAT || it == B_LIFT) return false; breakBlock(at, true); q = at; return !world.get(at.x, at.y, at.z); } return false;
}
std::string Game::deepGap() const { // pointing at a spot where a part is missing
    if (!planet.ruin.s.here()) return ""; RayHit h = world.raycast(eyePos(), look(), reach()); if (!h.hit) return ""; const ivec3 q{wrapi(h.p.x + h.n.x), h.p.y + h.n.y, wrapi(h.p.z + h.n.z)};
    for (auto& w : planet.ruin.gaps) if (w.p == q && !deepHeld(q) && !world.get(q.x, q.y, q.z)) return w.b == B_WIRE ? "The wire is broken here" : "Something is missing here"; return "";
}

// ---- a Great Door ----------------------------------------------------------------------------------------------------------------
bool Game::greatCells(ivec3 at, int dir, std::vector<ivec3>& out) const { out.clear(); if (at.y < 1 || at.y > WH - 4) return false; for (int y = 0; y < 3; y++) for (int k = -1; k <= 1; k++) out.push_back({wrapi(at.x + (dir > 3 ? k : 0)), at.y + y, wrapi(at.z + (dir > 3 ? 0 : k))}); return true; }
ivec3 Game::greatOf(ivec3 q) const { // the block it all hangs from, or one below the world
    q = {wrapi(q.x), q.y, wrapi(q.z)}; auto r = rigs.find(planet.seed); if (r != rigs.end()) for (auto& a : r->second.g) if (isGreat(a.b)) { int y = q.y - a.p.y, x = (int)fabsf(wrapd((float)(q.x - a.p.x))), z = (int)fabsf(wrapd((float)(q.z - a.p.z))); if (y >= 0 && y < 3 && (a.dir > 3 ? z == 0 && x < 2 : x == 0 && z < 2)) return a.p; } return {0, -1, 0};
}
bool Game::setGreat(ivec3 at, bool open) { // it does not close on anybody
    Gadget* a = gadget(at); std::vector<ivec3> v; if (!a || !isGreat(a->b) || !greatCells(at, a->dir, v)) return false; if ((a->b == B_GREAT_O) == open) return true; auto in = [&](vec3 p, float hw, float h) { for (auto& c : v) if (fabsf(wrapd((float)c.x + 0.5f - p.x)) < 0.5f + hw && fabsf(wrapd((float)c.z + 0.5f - p.z)) < 0.5f + hw && p.y < (float)c.y + 1 && p.y + h > (float)c.y) return true; return false; };
    if (!open) { if (!aboard && in(pl.pos, 0.3f, 1.78f)) return false; for (auto& m : mobs) if (in(m.pos, 0.3f * m.size, 0.8f * m.size)) return false; } a->b = open ? B_GREAT_O : B_GREAT; a->on = open; for (auto& c : v) world.set(c.x, c.y, c.z, c == a->p ? (open ? B_GREAT_O : B_GREAT) : open ? B_GREATPART_O : B_GREATPART); sfx(S_PLACE, nearby(at, 0.9f), open ? 0.55f : 0.45f); return true;
}

// ---- what happens inside ---------------------------------------------------------------------------------------------------------
void Game::stepDeep() {
    Deep* d = deepHere(); if (!d || aboard) return; const RuinSpec& s = d->at; vec3 door = deepDoor(*d); float dx = wrapd(pl.pos.x - door.x), dz = wrapd(pl.pos.z - door.z);
    if (!d->found && ((hypotf(dx, dz) < 24 && fabsf(pl.pos.y - door.y) < 14) || deepIn(pl.pos))) { d->found = d->marked = true; discover(0xEE800000u ^ hash2((int)planet.seed, s.kind, 0xDEE9), "Deep Ruin", deepName(*d), "Somebody locked it with wires and stone, and left the locks for whoever could read them.", 20); toast("The stone beside the stair says what you need. Press E on it.", {1, 0.85f, 0.6f}, 9); }
    float x = wrapd(pl.pos.x - (float)s.x - 0.5f), z = wrapd(pl.pos.z - (float)s.z); if (fabsf(x) > 5.6f || pl.pos.y < (float)s.y || pl.pos.y > (float)s.y + 6 || z > ENDS) return;
    for (int i = 0; i < 3; i++) if (z > (float)LOCK[i] + 1.32f && !(d->open >> i & 1)) { d->open |= 1 << i; holdOpen(i); int n = 0; for (int k = 0; k < 3; k++) n += d->open >> k & 1; record(std::string(ROOMS[i].name) + ": open, and it stays open. " + (n < 3 ? fmt("%d of 3 rooms.", n) : std::string("That was the last lock.")), {1, 0.85f, 0.5f}); sfx(S_KINDLE, 0.6f, 1.3f); }
}
void Game::holdOpen(int i) { // the way through room i, as it is from now on
    const RuinSpec& s = planet.ruin.s; const int w = s.z + LOCK[i]; auto set = [&](int x, int y, uint8_t b) { if (world.get(s.x + x, s.y + y, w) != b) world.set(s.x + x, s.y + y, w, b); };
    if (i == 0) for (int y : {1, 2}) set(0, y, B_DOOR_O); else if (i == 1) for (int y : {1, 2}) { set(0, y, B_AIR); set(1, y, B_DEEPSLAB); if (Gadget* a = gadget({wrapi(s.x + 2), s.y + y, wrapi(w)})) a->on = a->out = false; } else setGreat({wrapi(s.x), s.y + 1, wrapi(w)}, true);
}
int Game::restoreRoom(int i) { // gives back what you put into a room, and sets its lock as it was unless you have been through it
    const Deep* d = deepHere(); if (!d || i < 0 || i > 2) return 0; const RuinSpec& s = d->at; const bool open = d->open >> i & 1; int back = 0; std::vector<ivec3> v; for (int y = 6; y >= 0; y--) for (int z = i ? LOCK[i - 1] + 1 : 0; z <= LOCK[i]; z++) for (int x = -5; x <= 5; x++) v.push_back({wrapi(s.x + x), s.y + y, wrapi(s.z + z)});
    for (auto& q : v) if (uint8_t b = blockAt(q); b && b != deepAt(q) && !deepOwn(q)) { if (b == B_WATER) world.set(q.x, q.y, q.z, B_AIR); else { breakBlock(q, true); back += blockAt(q) != b; } }
    for (auto& b : planet.ruin.bits) if (b.room == i) if (Gadget* a = gadget(b.p)) { if (int e = (int)ceilf(a->charge); e > 0) { give(I_EMBER, e); a->charge = 0; back++; } if (open) continue; a->charge = 0; a->on = a->out = b.on; a->t = 0; a->mode = b.mode; a->dir = b.dir; a->b = b.b; a->move = b.b == B_PUSHER && b.on; }
    if (!open) for (auto& q : v) if (uint8_t b = deepAt(q); b != RuinPlan::WILD && blockAt(q) != b) world.set(q.x, q.y, q.z, b); doorLit.clear(); gadFresh = false; return back;
}
void Game::takePrize() {
    Deep* d = deepHere(); if (!d || d->done || (d->open & 7) != 7) return; d->done = true; discovered[0xEE000000u + B_GREAT] = playTime; lumen += 100; give(B_GREAT, 1, false); done("You know how to build a Great Door now. It is under Gadgets when you craft, and one is in your pack.", {1, 0.88f, 0.55f}); done(deepName(*d) + " is finished. +100 Lumen.", {0.6f, 0.95f, 1}); if (act2()) renownUp(FM_ERRAND); sfx(S_KINDLE, 0.9f); burst(pl.pos + vec3(0, 1.4f, 0), {1, 0.8f, 0.45f}, 40, 5, 1.2f, 0.1f, true); mapDirty = true;
}

// ---- its stones ------------------------------------------------------------------------------------------------------------------
void Game::uiDeep() { // 0 is the one at the top of the stair, then one for every room, and the last holds the prize
    if (wireGame()) { uiWireGame(); return; } Deep* d = deepHere(); if (!d) { screen = UI_NONE; return; } const int k = deepStone; const float w = std::min(620.0f, W - 40), h = k ? k > 3 ? 292.0f : deepHow ? 420.0f : 352.0f : 500.0f, x = W / 2 - w / 2, y = std::max(10.0f, H / 2 - h / 2), bw = w - 48, bx = x + 24; float yy = y + 62;
    rect(0, 0, W, H, {0, 0, 0, 0.45f}); std::string title = !k ? deepName(*d) : k > 3 ? std::string("What was kept here") : ROOMS[k - 1].name; panel(x, y, w, h, title.c_str());
    auto need = [&](const std::vector<Ingr>& v) { for (auto& g : v) { int hv = have(g.item); bool ok = hv >= g.n; rect(bx, yy, bw, 32, {1, 1, 1, 0.045f}); rect(bx, yy, 3, 32, ok ? GRN : RED); icon(g.item, bx + 10, yy + 3, 26); text(bx + 44, yy + 7, 16, fmt("%d ", g.n) + itemName(g.item), INK); text(bx + bw - 12, yy + 8, 15, creative ? std::string("plenty") : fmt("you have %d", hv), ok ? GRN : RED, 2); named(g.item, bx, yy, bw, 32); yy += 36; } };
    if (!k) {
        yy = wrap(bx, yy, bw, 15, "Three rooms, each with a lock made of wires. Here is all you need to open them. You can craft every part of it already.", INK) + 6; std::vector<Ingr> left; for (int i = 0; i < 3; i++) if (!(d->open >> i & 1)) for (auto& g : ROOMS[i].needs) left.push_back(g);
        for (int i = 0; i < 3; i++) { bool o = d->open >> i & 1; text(bx + 4, yy, 16, fmt("%d. ", i + 1) + ROOMS[i].name, o ? DIM : INK); text(bx + bw - 12, yy, 15, o ? "Open" : "Locked", o ? GRN : AMB, 2); yy += 23; } yy += 6; if (left.empty()) yy = wrap(bx, yy, bw, 15, d->done ? "All of it is open, and its prize is yours." : "All of it is open. The prize is at the far end.", GRN) + 8; else { text(bx, yy, 14, "Bring", DIM); yy += 20; need(left); yy += 4; }
        icon(B_GREAT, bx + 6, yy, 34); text(bx + 50, yy, 16, d->done ? "The prize was the Great Door" : "The prize: how to build a Great Door, and 100 Lumen", d->done ? DIM : AMB); text(bx + 50, yy + 20, 13.5f, "Three blocks wide and three high. It opens while its wire is lit.", DIM); yy += 48; wrap(bx, yy, bw - 130, 13.5f, "Nothing cuts these walls. You can leave at any time, and a room you got through stays open.", DIM);
    } else if (k > 3) {
        icon(B_GREAT, bx + 4, yy, 52); wrap(bx + 72, yy + 2, bw - 76, 15.5f, d->done ? "You know how to build a Great Door. It is under Gadgets when you craft." : "How to build a Great Door: three blocks wide, three high, and it opens while its wire is lit. Shades cannot break it. You get one now, and 100 Lumen.", INK); yy += 92; if (!d->done) { if (button(bx, yy, bw, 42, "Take it", true, true)) { takePrize(); screen = UI_NONE; return; } } else text(bx, yy + 10, 15, "It is open for good. The way out is the way you came.", DIM);
    } else {
        const DeepRoom& r = ROOMS[k - 1]; const bool o = d->open >> (k - 1) & 1; yy = wrap(bx, yy, bw, 15.5f, r.text, INK) + 8; if (o) { text(bx, yy, 15.5f, "This room is open, and stays open.", GRN); yy += 30; } else { text(bx, yy, 14, "It takes", DIM); yy += 20; need(r.needs); if (deepHow) yy = wrap(bx, yy + 6, bw, 15, deepHow > 1 ? r.how : r.hint, AMB) + 6; if (deepHow < 2 && button(bx, yy + 4, 180, 34, deepHow ? "Tell me the answer" : "Give me a hint")) { deepHow++; sfx(S_CLICK); } }
        yy = y + h - 104; wrap(bx, yy, bw, 13.5f, o ? "It can give you back what you put into this room." : "If you get stuck: this gives back all you put into the room and sets the lock as it was.", DIM); if (button(bx, y + h - 50, 220, 36, o ? "Give me my parts back" : "Put this room back")) { int n = restoreRoom(k - 1); toast(n ? "Your parts are back in your pack." : o ? "Nothing of yours is in here." : "The room is as it was.", {0.8f, 0.95f, 1}); sfx(S_CRAFT, 0.6f); screen = UI_NONE; return; }
    }
    if (button(x + w - 134, y + h - 50, 110, 36, "Close")) screen = UI_NONE;
}
