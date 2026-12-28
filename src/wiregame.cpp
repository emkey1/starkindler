// The wire game: in the bay of every trading base, beside the arch, somebody has wired four levers to three Relays. Each Relay
// lights a lamp and sets something going: a door, a Pusher, a Lift. Light all three lamps at once and you win, once at every base.
// It is made of the same parts you build with, and it is set up afresh whenever you come in, so nothing of it has to be kept.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// Everything counts from the middle of the hangar floor, as in buildBase; the arch is at x -4 to 4, and the wall behind the game at z 3.
constexpr int GX0 = 5, GX1 = 16, GZ0 = -7, GZ1 = 2, GTOP = 7, LEVER_Z = -5; static const int LEVER_X[4] = {6, 9, 12, 15}, RELAY_X[3] = {7, 10, 13}; static const ivec3 DESK{5, 1, -5};
enum { EITHER, BOTH, NEITHER }; struct WireGame { uint8_t relay[3]; int start; }; // what each Relay is set to, and which levers are on when you come in, the one nearest the arch first
static const WireGame GAMES[5] = {{{NEITHER, EITHER, BOTH}, 0b0000}, {{BOTH, EITHER, NEITHER}, 0b1100}, {{EITHER, NEITHER, EITHER}, 0b0110}, {{NEITHER, NEITHER, EITHER}, 0b0111}, {{EITHER, NEITHER, NEITHER}, 0b1110}}; // each has one answer, and the first is for the star where you wake
struct Prize { int lumen; std::vector<Ingr> parts; }; static const Prize PRIZE = {10, {{B_WIRE, 8}, {B_LEVER, 1}, {B_RELAY, 1}}};
static ivec3 inBay(int x, int y, int z) { return {512 + x, 40 + y, 512 + z}; }
static bool lights(int how, bool a, bool b) { return how == EITHER ? a || b : how == BOTH ? a && b : !a && !b; }
int wireAnswer(int kind) { const WireGame& g = GAMES[kind]; int found = -1; for (int v = 0; v < 16; v++) { bool ok = true; for (int i = 0; i < 3; i++) ok &= lights(g.relay[i], v >> i & 1, v >> (i + 1) & 1); if (ok) { if (found >= 0) return -1; found = v; } } return found; } // a bit for every lever, or -1 without exactly one answer
int wireKinds() { return 5; }

static std::vector<RuinBit> gameParts(int kind) { // its gadgets, as they stand when you come in
    const WireGame& g = GAMES[kind]; std::vector<RuinBit> v; auto bit = [&](int x, int y, int z, uint8_t b, int dir = 2, int mode = 0, bool on = false) { v.push_back({inBay(x, y, z), b, (uint8_t)dir, (uint8_t)mode, on, 0}); };
    for (int i = 0; i < 4; i++) { bit(LEVER_X[i], 1, LEVER_Z, B_LEVER, 2, 0, g.start >> i & 1); for (int z = LEVER_Z + 1; z <= -2; z++) bit(LEVER_X[i], 1, z, B_WIRE); if (i) bit(LEVER_X[i] - 1, 1, -2, B_WIRE); }
    for (int i = 0; i < 3; i++) { const int x = RELAY_X[i]; bit(x, 1, -2, B_RELAY, 4, g.relay[i]); for (int z = -1; z <= 0; z++) bit(x, 1, z, B_WIRE); for (int y = 1; y <= 2; y++) bit(x + 1, y, 0, B_WIREPLATE); }
    bit(RELAY_X[1], 1, 1, B_PUSHER, 2); for (int x = 12; x <= 14; x++) for (int z = 1; z <= 2; z++) bit(x, 1, z, B_LIFT); return v;
}
void layWireGame(const std::function<void(int, int, int, uint8_t)>& set) { // its blocks, for the base they stand in
    auto box = [&](int x0, int y0, int z0, int x1, int y1, int z1, uint8_t b) { for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) set(x, y, z, b); };
    box(GX0 + 1, 1, GZ0, GX1, GTOP, GZ1, B_AIR); box(GX0, 0, LEVER_Z - 1, GX1, 0, GZ1, B_PLATE); set(DESK.x, DESK.y, DESK.z, B_TRADER);
    for (auto& q : gameParts(0)) set(q.p.x - 512, q.p.y - 40, q.p.z - 512, q.b); for (int x : RELAY_X) set(x + 1, 3, 0, B_LAMP);
    box(6, 1, 1, 8, 3, 2, B_PLATE); for (int y = 1; y <= 2; y++) set(7, y, 1, B_DOOR); set(7, 1, 2, B_GEODE); set(7, 2, 2, B_LAMP_B); // a cupboard with something bright in it
    for (int x : {9, 11}) for (int y = 1; y <= 4; y++) set(x, y, 1, B_PLATE); set(10, 2, 1, B_GEODE); // a block that goes up and down between two posts
}
bool inWireGame(int x, int z) { return x >= GX0 && x <= GX1 && z >= LEVER_Z - 1 && z <= GZ1; } // where the people of the base do not walk

bool Game::wireGame() const { return docked() && planet.station == 1; }
int Game::wireKind() const { return curSys == 1 ? 0 : 1 + (int)(hash32(planet.seed ^ 0x6A3E) % (uint32_t)(wireKinds() - 1)); }
static uint32_t wonKey(uint32_t base) { return hash2((int)base, 0x6A3E, 0x3177); } bool Game::wireWon() const { return discovered.count(wonKey(planet.seed)) > 0; }
bool Game::wireDesk(ivec3 q) const { return wireGame() && q == inBay(DESK.x, DESK.y, DESK.z); } vec3 Game::wireSign() const { ivec3 q = inBay(DESK.x, DESK.y, DESK.z); return {(float)q.x + 0.5f, (float)q.y + 1.5f, (float)q.z + 0.5f}; }
void Game::openWireGame() { deepHow = 0; screen = UI_DEEP; sfx(S_CLICK); }
void Game::clearWireGame(uint32_t base) { // whatever it was doing when you left. The bases of dark stars have none, and must not keep pieces of it
    rigs.erase(base); if (rigFor == base) { rigFor = 0; gadFresh = false; } auto e = saved.find(base); if (e == saved.end()) return; for (auto& c : e->second) std::erase_if(c.second, [&](const auto& b) { int i = b.first, x = c.first % NC * CS + i % CS - 512, z = c.first / NC * CS + i / CS % CS - 512, y = i / (CS * CS) - 40; return x >= GX0 && x <= GX1 && z >= GZ0 && z <= GZ1 && y >= 0 && y <= GTOP; });
}
void Game::setWireGame() { // its gadgets go into the list of this base
    auto& G = rigs[planet.seed].g; G.clear(); for (auto& b : gameParts(wireKind())) { Gadget a; a.p = b.p; a.b = b.b; a.dir = b.dir; a.mode = b.mode; a.on = b.on; G.push_back(a); } doorLit.clear(); boardT = 0; arriveGadgets();
}
int Game::wireLit() { int n = 0; for (int x : RELAY_X) if (Gadget* a = gadget(inBay(x, 1, -2))) n += a->on; return n; }
void Game::stepWireGame(float dt) {
    if (!wireGame() || aboard || wireWon()) return; if (wireLit() < 3) { boardT = 0; return; } const float was = boardT; boardT += dt; if (boardT < 0.5f) return;
    int empty = 0; for (auto& s : pl.inv) empty += !s.item; for (auto& g : PRIZE.parts) { bool fits = false; for (auto& s : pl.inv) fits |= s.item == g.item && s.n + g.n <= STACK; empty -= !fits; }
    if (empty < 0) { if (was < 0.5f) toast("All three are lit. Your pack is too full for the prize, so make some room and it is yours.", {1, 0.75f, 0.5f}, 9); return; } // nothing of it is ever lost
    discovered[wonKey(planet.seed)] = playTime; lumen += PRIZE.lumen; for (auto& g : PRIZE.parts) give(g.item, g.n, false); done(fmt("You won the wire game. +%d Lumen, and parts to build with: 8 Lightwire, a Lever and a Relay.", PRIZE.lumen), {1, 0.88f, 0.55f}); sfx(S_KINDLE, 0.8f, 1.2f); for (int x : RELAY_X) burst(vec3(513.5f + (float)x, 44.2f, 512.5f), {1, 0.8f, 0.45f}, 16, 4, 1.0f, 0.09f, true);
}

void Game::uiWireGame() { // what the desk says
    const float w = std::min(620.0f, W - 40), h = 420, x = W / 2 - w / 2, y = std::max(10.0f, H / 2 - h / 2), bw = w - 48, bx = x + 24; float yy = y + 62; const bool won2 = wireWon(); rect(0, 0, W, H, {0, 0, 0, 0.45f}); panel(x, y, w, h, "The wire game");
    yy = wrap(bx, yy, bw, 15.5f, "Four levers, three lamps. Get all three lamps lit at once, and you win. Every lamp also sets something going behind it: a door, a Pusher, a Lift. The Lift will carry you.", INK) + 8;
    yy = wrap(bx, yy, bw, 14, "It costs nothing, and you can try as often as you like. You can build all of this yourself: look under Gadgets when you craft. Pushers and Lifts take some research first.", DIM) + 10; const int n = wireLit(); text(bx, yy, 15, fmt("Lamps lit now: %d of 3", n), n == 3 ? GRN : AMB); yy += 28;
    text(bx, yy, 14, won2 ? "You won here, and this was the prize. Other bases have games of their own." : "The prize, once at every base", won2 ? GRN : DIM); yy += 22; { std::string t = fmt("%d Lumen", PRIZE.lumen); rect(bx, yy, bw, 34, {1, 1, 1, 0.045f}); float at = bx + 12; text(at, yy + 9, 15, t, won2 ? DIM : AMB); at += textW(t, 15) + 22; for (auto& g : PRIZE.parts) { std::string s = fmt("%d ", g.n) + itemName(g.item); icon(g.item, at, yy + 5, 24); text(at + 30, yy + 9, 15, s, won2 ? DIM : INK); at += 30 + textW(s, 15) + 20; } yy += 46; }
    if (deepHow == 1) wrap(bx, yy, bw, 15, "A Relay is the small box where two wires meet. Point at one, and it tells you what it is waiting for: both of its wires lit, either of them, or neither.", AMB);
    if (deepHow > 1) { const int a = wireAnswer(wireKind()); std::string s = "Counting from the arch: "; for (int i = 0; i < 4; i++) s += fmt("lever %d %s%s", i + 1, a >> i & 1 ? "on" : "off", i < 3 ? ", " : "."); wrap(bx, yy, bw, 15, s, AMB); }
    if (deepHow < 2 && button(bx, y + h - 50, 180, 36, deepHow ? "Tell me the answer" : "Give me a hint")) { deepHow++; sfx(S_CLICK); } if (button(x + w - 134, y + h - 50, 110, 36, "Close")) screen = UI_NONE;
}
