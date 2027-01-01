// The Lab: a fourth way to start, for building circuits. It is Creative on a wide, level floor high over the first world, with every
// gadget in the pack and three small circuits that work, each under its name. Here it stays day until you ask for night, no rain falls
// and no star goes dark. Pause, Step and Slow, for everything the light sets going, work in Creative too.
#include <algorithm>
#include "game.h"
#include "uikit.h"

constexpr int FLOOR = 64, TOP = 84; // how wide it is, and how high it may hang: there is always room to build upwards
struct Piece { int x, z; uint8_t b; int dir = 2, mode = 0; bool lit = false, heard = false; }; // where it lies, seen from the corner of its example; lit and heard: how it stands when all is at rest
struct Example { int x, z, w; const char *name, *how; std::vector<Piece> parts; };
enum { EAST = 0, WEST = 1, BOTH = 1, NOT = 2, FLIP = 3, WAIT = 4 }; // the settings of a Relay, as in gadgets.cpp
static const std::vector<Example>& examples() { // in the order you read them, from left to right
    static const std::vector<Example> E = [] {
        std::vector<Example> v(3); auto wires = [](Example& e, int x0, int z0, int x1, int z1, bool lit = false) { for (int x = x0, z = z0;;) { e.parts.push_back({x, z, B_WIRE, 2, 0, lit}); if (x == x1 && z == z1) break; x += (x1 > x) - (x1 < x); z += (z1 > z) - (z1 < z); } };
        { Example& e = v[0]; e.x = 14; e.z = 10; e.w = 8; e.name = "1. Both levers"; e.how = "Press E on each Lever. The lamp needs both."; e.parts = {{0, 0, B_LEVER}, {0, 2, B_LEVER}, {4, 1, B_RELAY, EAST, BOTH}, {7, 1, B_LAMP_G}}; wires(e, 1, 0, 4, 0); wires(e, 1, 2, 4, 2); wires(e, 5, 1, 6, 1); }
        { Example& e = v[1]; e.x = 24; e.z = 9; e.w = 7; e.name = "2. A clock that counts"; e.how = "It runs by itself. Its Lever stops it."; e.parts = {{1, 1, B_RELAY, EAST, NOT}, {3, 1, B_RELAY, EAST, WAIT}, {0, 0, B_LEVER}, {4, 0, B_LAMP}, {6, 1, B_NUMBER}}; wires(e, 2, 1, 2, 1); wires(e, 4, 1, 5, 1); wires(e, 4, 2, 4, 3); wires(e, 3, 3, 0, 3); wires(e, 0, 2, 0, 1); }
        { Example& e = v[2]; e.x = 33; e.z = 10; e.w = 12; e.name = "3. A memory that counts to 7"; e.how = "Press E on the Button. The lamps mean 4, 2 and 1."; e.parts = {{11, 1, B_BUTTON}, {9, 1, B_RELAY, WEST, FLIP}, {7, 1, B_RELAY, WEST, NOT, true}, {5, 1, B_RELAY, WEST, FLIP, false, true}, {3, 1, B_RELAY, WEST, NOT, true}, {1, 1, B_RELAY, WEST, FLIP, false, true}, {8, 0, B_LAMP_B}, {4, 0, B_LAMP_B}, {0, 0, B_LAMP_B}}; for (int x : {10, 8, 6, 4, 2, 0}) wires(e, x, 1, x, 1, x == 6 || x == 2); }
        return v; }();
    return E;
}
static ivec3 cell(ivec3 at, int x, int y, int z) { return {wrapi(at.x + x), at.y + y, wrapi(at.z + z)}; }

bool Game::labHere() const { return lab && labAt.y > 0 && curSys == 1 && curPlanet == 0 && !inSpace; }
void Game::layLab() { // the lowest open ground near where the ship would have come down, and the floor well over it
    const vec3 from = ship.pos; Rng r(planet.seed ^ 0x1AB); int best = 1000; ivec3 at{wrapi((int)from.x + 40), 0, wrapi((int)from.z + 40)}; auto highest = [&](ivec3 q, int by) { int h = SEA; for (int z = 0; z < FLOOR; z += by) for (int x = 0; x < FLOOR; x += by) h = std::max(h, planet.topSolid(wrapi(q.x + x), wrapi(q.z + z))); return h; };
    for (int i = 0; i < 60; i++) { const float a = r.f(0, TAU), d = r.f(50, 180); const ivec3 q{wrapi((int)(from.x + cosf(a) * d)), 0, wrapi((int)(from.z + sinf(a) * d))}; if (taken((float)wrapi(q.x + FLOOR / 2), (float)wrapi(q.z + FLOOR / 2), FLOOR / 2)) continue; if (int h = highest(q, 4); h < best) { best = h; at = q; } }
    best = highest(at, 1); /* every tree of it */ at.y = std::min(best + 10, TOP); labAt = at; labNight = false;
    for (int z = 0; z < FLOOR; z++) for (int x = 0; x < FLOOR; x++) { const bool edge = !x || !z || x == FLOOR - 1 || z == FLOOR - 1; const ivec3 q = cell(at, x, 0, z); world.set(q.x, q.y, q.z, edge ? B_PLATE : x % 8 == 0 || z % 8 == 0 ? B_PAVE : B_TILE); /* a line every eight blocks, to measure by */
        if (best >= at.y) for (int y = 1; y <= best + 4 - at.y; y++) { const ivec3 u = cell(at, x, y, z); world.set(u.x, u.y, u.z, B_AIR); } /* a mountain in the way */ if (!edge) continue; const bool post = (x % 9 == 0 && (!z || z == FLOOR - 1)) || (z % 9 == 0 && (!x || x == FLOOR - 1)); const ivec3 g = cell(at, x, 1, z), t = cell(at, x, 2, z); world.set(g.x, g.y, g.z, post ? B_PLATE : B_GLASS); world.set(t.x, t.y, t.z, post ? B_LAMP : B_GLASS); }
    for (int x = 27; x <= 31; x++) for (int z = 22; z <= 26; z++) for (int y = 1; y <= std::min(z - 21, 3); y++) { const ivec3 q = cell(at, x, y, z); world.set(q.x, q.y, q.z, B_PLANK); } // somewhere to look down from, with steps to the examples
    putExamples(false); labPack(); labStand(); for (int z = 0; z < FLOOR; z++) for (int x = 0; x < FLOOR; x++) for (int y = 1; y <= 24; y++) { const ivec3 q = cell(at, x, y, z); if (world.get(q.x, q.y, q.z) && !world.edited(q.x, q.y, q.z)) world.set(q.x, q.y, q.z, B_AIR); } // the crown of a tall tree
}
void Game::labPack() { // every gadget, those you need most in your hands
    for (auto& s : pl.inv) s = Slot(); for (uint8_t b : {B_WIRE, B_RELAY, B_LEVER, B_BUTTON, B_LAMP, B_SENSOR, B_NUMBER, B_FPLATE, B_TILE, /* and in the pack */ B_WIREPLATE, B_PUSHER, B_LIFT, B_PAD, B_BATTERY, B_WARD, B_DOOR, B_GREAT, B_LAMP_G, B_BELT, B_LOADER, B_HARVESTER, B_PRESS, B_STORE, B_EXTRACTOR, B_TURRET, B_LAMP_R, B_LAMP_B, B_SHADEPLATE, B_GLASS, B_BRICK}) give(b, STACK, false);
    pl.sel = 0;
}
int Game::putExamples(bool tell) { // as they were. What you have built in their place stays, and it says so
    int put = 0; std::string kept; for (auto& e : examples()) {
        bool free = true; for (int z = 0; z < 4; z++) for (int x = 0; x < e.w; x++) if (const ivec3 q = cell(labAt, e.x + x, 1, e.z + z); const uint8_t b = blockAt(q)) { bool its = false; for (auto& p : e.parts) its |= p.x == x && p.z == z && (p.b == b || (b == B_LAMP_OFF && isLamp(p.b))); free &= its; } if (!free) { kept += (kept.empty() ? "" : " and ") + std::string(1, e.name[0]); continue; }
        for (auto& p : e.parts) { const ivec3 q = cell(labAt, e.x + p.x, 1, e.z + p.z); world.set(q.x, q.y, q.z, p.b); if (!isGadget(p.b)) continue; gadgetPlaced(q, p.b, p.dir, p.mode); Gadget& g = rigs[planet.seed].g.back(); g.on = p.lit; g.out = p.heard; } put++; }
    gadFresh = false; if (tell) toast(kept.empty() ? "The three examples are as they were." : "You have built where example " + kept + " was, so that stays as it is.", kept.empty() ? vec3(0.7f, 0.95f, 1) : vec3(1, 0.8f, 0.5f)); return put;
}
void Game::labStand() { // on the floor, looking at the examples, with the ship in the corner
    const vec3 p((float)wrapi(labAt.x + 29) + 0.5f, (float)labAt.y + 4.02f, (float)wrapi(labAt.z + 24) + 0.5f); if (!labHere()) enterPlanet(1, 0, p, false); aboard = riding = flying = false; pl.pos = p; pl.vel = {}; pl.yaw = 0; pl.pitch = -0.34f; pl.hp = pl.suit = 100;
    ship.sys = 1; ship.planet = 0; ship.pos = vec3((float)wrapi(labAt.x + 55) + 0.5f, (float)labAt.y + 1, (float)wrapi(labAt.z + 9) + 0.5f); ship.vel = {}; ship.yaw = PI; ship.pitch = ship.roll = 0; mode = SH_PARKED; tod = labNight ? 0.72f : 0.16f; world.finishAll(p, 4); if (collide(pl.pos, 0.3f, 1.78f) || world.groundY(p.x, p.z, labAt.y + 4) < labAt.y + 4) pl.pos.y = (float)world.groundY(p.x, p.z) + 0.05f; /* you have built there, or taken it down */ fade = 0.6f;
}

// ---- Pause, Step and Slow --------------------------------------------------------------------------------------------------------
bool Game::circuitsHere() const { // whether the three keys do anything: in the Lab, or in Creative near a gadget, or while you have them stopped or slowed
    if (!creative || !started || inSpace || docked() || aboard) return false; if (labHere() || gadStop || gadSlow) return true; auto i = rigs.find(planet.seed); if (i == rigs.end()) return false; for (auto& a : i->second.g) if (isGadget(a.b) && fabsf(wrapd((float)a.p.x - pl.pos.x)) < 20 && fabsf(wrapd((float)a.p.z - pl.pos.z)) < 20 && fabsf((float)a.p.y - pl.pos.y) < 20) return true; return false;
}
void Game::circuitKeys(Input& in) {
    if (screen != UI_NONE || !circuitsHere()) return; if (in.pressed['P']) { gadStop = !gadStop; gadStep = 0; sfx(S_CLICK, 0.7f, gadStop ? 0.8f : 1.2f); }
    if (in.pressed['G']) { gadStop = true; gadStep = 1; sfx(S_CLICK, 0.6f, 1.4f); } if (in.pressed['R']) { gadSlow = !gadSlow; gadStop = false; sfx(S_CLICK, 0.7f, gadSlow ? 0.9f : 1.1f); }
}
float Game::gadgetTime(float dt) { // how much of this moment goes by for them. One step is a tenth of a second, the time a Relay takes
    if (!creative || docked()) return dt; if (gadStop) { if (!gadStep) return 0; gadStep = 0; gadT = 0; return 0.1001f; } return gadSlow ? dt * 0.2f : dt;
}
void Game::uiCircuits() { // under the goal, in the corner
    if (!circuitsHere()) return; const float x = 18, y = goalBox.w > 0 ? goalBox.w + 8 : 18, w = 340, h = 64; const vec4 c = gadStop ? AMB : gadSlow ? CYA : GRN; if (watch) panels.push_back({x, y, w, h}); rect(x, y, w, h, {0.03f, 0.04f, 0.06f, gadStop ? 0.78f : 0.55f}); rect(x, y, 3, h, c);
    if (gadStop) { rect(x + 15, y + 12, 4, 13, c); rect(x + 22, y + 12, 4, 13, c); } else tri(x + 15, y + 11, x + 15, y + 26, x + 27, y + 18.5f, c); text(x + 35, y + 9, 17, gadStop ? "Circuits are paused" : gadSlow ? "Circuits run slowly" : "Circuits are running", c); float at = x + 14; auto key = [&](const char* k, const char* what) { at = text(keyCap(at, y + 35, k, 13, {1, 1, 1, 0.94f}) + 3, y + 37, 15, what, INK) + 16; };
    key("P", gadStop ? "Run" : "Pause"); key("G", "One step"); key("R", gadSlow ? "Full speed" : "Slow"); goalBox = {x, 18, x + w, y + h};
}
void Game::uiLabSigns() { // the name of each example over it, for as long as it is there
    if (!labHere() || aboard || screen != UI_NONE) return; for (auto& e : examples()) { bool all = true; for (auto& p : e.parts) { const uint8_t b = blockAt(cell(labAt, e.x + p.x, 1, e.z + p.z)); all &= b == p.b || (b == B_LAMP_OFF && isLamp(p.b)); } if (!all) continue;
        const vec3 top((float)labAt.x + (float)e.x + (float)e.w / 2, (float)labAt.y + 3.6f, (float)labAt.z + (float)e.z + 1); vec3 d(wrapd(top.x - pl.pos.x), 0, wrapd(top.z - pl.pos.z)); const float far = length(d); if (far > 34) continue; float x, y; if (!ren.project(ren.camRel(top, scene.cam), W, H, x, y)) continue; const bool near = far < 9; const float a = sat((34 - far) / 6), tw = std::max(textW(e.name, 18), near ? textW(e.how, 15) : 0) + 24, th = near ? 52.0f : 30.0f; if (near) y = std::max(y, 64 + th); if (x - tw / 2 < goalBox.z + 6 && y - th < goalBox.w + 6 && y > goalBox.w - 40) y = goalBox.w + 6 + th; /* just under what is written in the corner */ if (x < tw / 2 || x > W - tw / 2 || y < 60 || y > H - 120 || (x - tw / 2 < goalBox.z + 6 && y - th < goalBox.w + 6)) continue;
        rect(x - tw / 2, y - th, tw, th, {0.03f, 0.04f, 0.06f, 0.72f * a}); rect(x - tw / 2, y - 2, tw, 2, al(AMB, a)); text(x, y - th + 6, 18, e.name, al(AMB, a), 1); if (near) text(x, y - 23, 15, e.how, al(INK, a), 1); }
}
Quest Game::labQuest() const { if (!labHere()) return {"The Lab is waiting", "Press Esc, then Back to the floor.", -1}; if (!stat[1]) return {"Try the three examples", "Walk up to one and do what its sign says. Then build your own on the free floor behind you.", -1}; return {"Build your own circuit", "Press Tab for more parts. Double-tap Space to fly, and look at it from above.", -1}; }
