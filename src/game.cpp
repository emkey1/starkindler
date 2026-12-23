#include "game.h"
#include "devlog.h"
#include <cstdio>
#include <cstdlib>

const Tech TECHS[TECH_N] = {
    {"Jet Weave", "Jetpack fuel lasts 70% longer.", 40, -1, 0}, {"Thermal Lining", "Hazards drain your suit 60% slower.", 60, TE_JET, 0}, {"Deep Scan", "Scans reach almost twice as far.", 50, -1, 0},
    {"Heartseed Theory", "Unlocks the Heartseed, which can kindle the galactic core.", 220, TE_JUMP, 0}, {"Long Jump", "Warp reaches 60% farther.", 110, TE_BOOST, 0}, {"Refining", "Unlocks the Refinery: Vault ferrite becomes alloy.", 60, TE_DRILL, 1},
    {"Hungry Drills", "Extractors work 60% faster.", 50, -1, 1}, {"Beam Focus", "Mine 80% faster.", 45, -1, 1}, {"Solar Weave", "Solar Arrays supply 5 power instead of 3.", 70, TE_REFINE, 1},
    {"Warding", "Unlocks the Ward Pylon.", 80, TE_LANCE, 2}, {"Overcharge", "Turrets hit 80% harder.", 90, TE_LANCE, 2}, {"Resonant Spires", "Spires take half damage, and lit stars resist raids.", 120, TE_WARD, 2},
    {"Beam Lance", "Your beam hits Shades twice as hard.", 50, -1, 2}, {"Pulse Drive", "Your ship flies 50% faster everywhere.", 70, TE_SCAN, 0},
};
static const char* LORE[] = {
    "We counted nine thousand stars. Then we counted again, and there were fewer.", "The Hush is not dark. Dark is only the shape it leaves.", "A Spire does not make light. It reminds the star how.",
    "They come up out of the ground at dusk. They hate walls less than they hate lamps.", "My sister lit three suns before she stopped writing home.", "Every world keeps one thing the others lost. Bring five to the Heart.",
    "Do not fear the empty worlds. Something ate there once and moved on.", "We built the first Spire out of a ship that could not fly. It worked better.", "When a star goes quiet, its neighbours lean away. Watch the lines on the map.",
    "The Heart was the first star anyone kindled. It was also the first to be forgotten.", "If you can read this, take the lamp. We will not need it.", "It does not hate us. It is only very tired of being looked at.",
    "Turrets sleep without sunlight stored. Count your panels twice.", "The monoliths point inward. All of them. We checked.", "Leave a light on. Someone is always further out than you.", "I planted the seed in glass, amber, ice, spore and pearl. It hummed all night."};

vec3 Game::sunDir() const { float a = tod * TAU; return normalize(vec3(cosf(a), sinf(a), 0.34f)); }
Game::Game() { viewDist = 12; prefs(false); }
void Game::prefs(bool write) { // settings live next to the save, so they survive a new journey
    std::string p = gPlat.saveDir + "/settings.txt"; if (FILE* f = fopen(p.c_str(), write ? "w" : "r")) { if (write) fprintf(f, "%d %d %.2f %.2f %.2f\n", foes, viewDist, volume, sens, gPlat.renderScale); else { int a, b; float c, d, e; if (fscanf(f, "%d %d %f %f %f", &a, &b, &c, &d, &e) == 5) { foes = std::min(2, std::max(0, a)); viewDist = std::min(20, std::max(6, b)); volume = sat(c); sens = clampf(d, 0.2f, 3); gPlat.renderScale = clampf(e, 0.5f, 1); } } fclose(f); }
}
void Game::setFoes(int v) { foes = (v + 3) % 3; if (!foes) { mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.kind != M_FAUNA; }), mobs.end()); for (auto& m : mobs) m.angry = false; raid = Raid(); } prefs(true); }
void Game::toast(const std::string& s, vec3 c) { if (!toasts.empty() && toasts.back().s == s && toasts.back().t < 1.5f) { toasts.back().t = 0; return; } toasts.push_back({s, c, 0}); if (toasts.size() > 6) toasts.erase(toasts.begin()); }

// ---- galaxy ---------------------------------------------------------------------------------
void Game::makeGalaxy() {
    stars.clear(); Rng r(seed * 2654435761u + 11); static const vec3 SC[] = {{1.0f, 0.95f, 0.86f}, {1.0f, 0.82f, 0.60f}, {1.0f, 0.62f, 0.44f}, {0.78f, 0.87f, 1.0f}, {0.94f, 0.96f, 1.0f}};
    StarSys core; core.name = "The Heart"; core.core = true; core.seed = seed ^ 0xC0DE; core.col = {1, 0.45f, 0.35f}; core.known = true; stars.push_back(core);
    int guard = 0; while (stars.size() < 34 && guard++ < 6000) { float a = r.f(0, TAU), d = sqrtf(r.f(0.03f, 1.0f)); vec2 p{cosf(a) * d, sinf(a) * d}; bool ok = true; for (auto& s : stars) if (hypotf(s.pos.x - p.x, s.pos.y - p.y) < 0.175f) ok = false; if (!ok) continue; StarSys s; s.pos = p; s.seed = r.u(); s.name = makeName(s.seed, 0); s.col = SC[r.i(0, 4)]; stars.push_back(s); }
    int n = (int)stars.size(), start = 1; for (int i = 1; i < n; i++) if (hypotf(stars[i].pos.x, stars[i].pos.y) > hypotf(stars[start].pos.x, stars[start].pos.y)) start = i;
    std::swap(stars[1], stars[start]);
    auto dist = [&](int a, int b) { return hypotf(stars[a].pos.x - stars[b].pos.x, stars[a].pos.y - stars[b].pos.y); };
    for (int i = 0; i < n; i++) { std::vector<int> o; for (int k = 0; k < n; k++) if (k != i) o.push_back(k); std::sort(o.begin(), o.end(), [&](int a, int b) { return dist(i, a) < dist(i, b); }); for (int k = 0; k < (int)o.size(); k++) if (k < 2 || (k < 5 && dist(i, o[k]) < 0.33f)) { if (std::find(stars[i].links.begin(), stars[i].links.end(), o[k]) == stars[i].links.end()) stars[i].links.push_back(o[k]); auto& L = stars[o[k]].links; if (std::find(L.begin(), L.end(), i) == L.end()) L.push_back(i); } }
    for (bool grown = true; grown;) { grown = false; std::vector<int> seen(n, 0), q{1}; seen[1] = 1; for (size_t h = 0; h < q.size(); h++) for (int k : stars[q[h]].links) if (!seen[k]) { seen[k] = 1; q.push_back(k); } int ba = -1, bb = -1; float bd = 9; for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (seen[a] && !seen[b] && dist(a, b) < bd) { bd = dist(a, b); ba = a; bb = b; } if (ba >= 0) { stars[ba].links.push_back(bb); stars[bb].links.push_back(ba); grown = true; } }
    std::vector<int> hop(n, 99), q{1}; hop[1] = 0; for (size_t h = 0; h < q.size(); h++) for (int k : stars[q[h]].links) if (hop[k] == 99) { hop[k] = hop[q[h]] + 1; q.push_back(k); }
    int bio = r.i(0, 7);
    for (int i = 0; i < n; i++) { StarSys& s = stars[i]; Rng p(s.seed); s.nPlanets = i == 0 ? 1 : i == 1 ? 3 : p.i(2, 5); for (int k = 0; k < s.nPlanets; k++) { s.pseed[k] = hash2(s.seed, k, seed) % 1000000 + 1; bio = (bio + p.i(1, 4)) % BIOME_COUNT; s.pbiome[k] = bio; }
        if (i == 0) { s.pbiome[0] = PRISMATIC; } if (i == 1) { s.pbiome[0] = LUSH; s.pbiome[1] = p.chance(0.5f) ? ARID : FROZEN; s.pbiome[2] = BARREN; s.known = s.visited = true; }
        for (int k = 0; k < s.nPlanets; k++) s.pname[k] = makeName(s.pseed[k], 1); }
    stars[0].source = true; stars[0].hush = 1; int src = 0; for (int i = 2; i < n && src < 2; i++) if (hop[i] >= 4 && hop[i] < 99 && !stars[i].source) { bool far = true; for (int k = 0; k < i; k++) if (stars[k].source && dist(i, k) < 0.4f) far = false; if (far || i > n - 4) { stars[i].source = true; stars[i].hush = 1; src++; } }
    for (int k : stars[1].links) stars[k].known = true;
}
float Game::jumpRange() const { return 0.36f * (tech[TE_JUMP] ? 1.6f : 1); }
bool Game::canReach(int a, int b) const { if (hypotf(stars[a].pos.x - stars[b].pos.x, stars[a].pos.y - stars[b].pos.y) <= jumpRange()) return true; for (int k : stars[a].links) if (k == b) return true; return false; }
int Game::litCount() const { int n = 0; for (auto& s : stars) n += s.lit; return n; }
int Game::darkCount() const { int n = 0; for (auto& s : stars) n += s.hush >= 1 && !s.lit; return n; }

// ---- lifecycle --------------------------------------------------------------------------------
void Game::newGame(uint32_t sd) {
    world.unload(); seed = sd; time = playTime = 0; tod = 0.03f; saved.clear(); discovered.clear(); codex.clear(); mobs.clear(); parts.clear(); beams.clear(); toasts.clear(); markers.clear(); posts.clear(); vault.fill(0); tech.fill(false); raid = Raid(); cycle = 0; cycleT = 0; lumen = 0; won = 0; questDone = 0; firstRaid = -1; everLit = false; endT = 0; storm = 0; stormOn = false; stormT = 200; memset(stat, 0, sizeof stat);
    pl = Player(); ship = Ship(); aboard = inSpace = false; mode = SH_PARKED; makeGalaxy(); curSys = 1; curPlanet = 0;
    planet = makePlanet(stars[1].pseed[0], (Biome)stars[1].pbiome[0]); planet.prepare(); // find open, level ground with ore and trees nearby
    Rng r(sd + 5); vec3 best(512, 0, 512); float bs = -1e9f; for (int i = 0; i < 500; i++) { float x = r.f(0, WSIZE), z = r.f(0, WSIZE), h = planet.hmAt(x, z); if (h < SEA + 4 || h > SEA + 22) continue; float s = 0; for (int k = 0; k < 8; k++) s -= fabsf(planet.hmAt(x + 9 * cosf(k * PI / 4), z + 9 * sinf(k * PI / 4)) - h) * 1.5f; float nd = 1e9f; for (auto& p : planet.pois) nd = std::min(nd, hypotf(wrapd(p.x - x), wrapd(p.z - z))); s -= fabsf(nd - 60) * 0.05f; if (nd < 25) s -= 50; if (s > bs) { bs = s; best = {x, h, z}; } }
    ship.sys = 1; ship.planet = 0; ship.ok = false; ship.pos = {best.x, (float)planet.topSolid((int)best.x, (int)best.z) + 1, best.z}; ship.yaw = r.f(0, TAU);
    vec3 at = ship.pos + vec3(3.9f, 0, 4.3f); enterPlanet(1, 0, at, false); pl.pos.y = world.groundY(at.x, at.z) + 0.1f; vec3 d = ship.pos - pl.pos; pl.yaw = atan2f(wrapd(d.x), -wrapd(d.z)) + 0.35f; pl.pitch = -0.08f;
    give(I_EMBER, 4, false); give(B_LAMP, 4, false); started = true; screen = UI_NONE; ship.pos.y = (float)world.groundY(ship.pos.x, ship.pos.z);
    crash(); tut = 0; tutT = tutOk = tutA = 0; tutHas = false; tips = 0; tipQ.clear(); introT = 0; wakeT = 0; black = 0; cardT = 99;
    pl.pos.y = (float)world.groundY(pl.pos.x, pl.pos.z, (int)ship.pos.y + 3) + 0.05f; pl.vel = {};
    if (skipIntro) { tut = TUT_N; toast("You are down, but alive.", {1, 0.8f, 0.5f}); } else { screen = UI_INTRO; toasts.clear(); }
}
void Game::endIntro() { if (screen != UI_INTRO) return; screen = UI_NONE; black = 1; wakeT = 3.4f; sfx(S_BREAK, 1.2f, 0.5f); sfx(S_LAND, 1.2f, 0.7f); placeCard(planet.name, std::string(BIOME_NAME[planet.biome]) + " world under the star " + stars[(size_t)curSys].name); cardT = -2.2f; }
void Game::tip(int id, const char* t, const char* b) { if (tips & (1u << id) || skipIntro) return; tips |= 1u << id; tipQ.push_back({t, b, 0}); }
// The first steps. Each one completes when the player actually does it.
void Game::stepTutorial(float dt, Input& in) {
    for (auto& c : tipQ) { c.t += dt; break; } if (!tipQ.empty() && tipQ.front().t > 11) tipQ.erase(tipQ.begin()); cardT += dt; black = std::max(0.0f, black - dt * 0.55f); wakeT = std::max(0.0f, wakeT - dt);
    if (tut >= TUT_N || wakeT > 0) return; if (aboard || inSpace) { tut = TUT_N; return; } tutT += dt; if (tutOk > 0) { tutOk -= dt; if (tutOk <= 0) { tut++; tutT = 0; tutA = 0; tutHas = false; } return; }
    bool ok = false; auto nearest = [&](auto pred) { if (fmodf(tutT, 0.7f) > dt && tutHas) return; float bd = 1e9f; tutHas = false; ivec3 c{(int)floorf(pl.pos.x), (int)floorf(pl.pos.y) + 1, (int)floorf(pl.pos.z)}; for (int y = -8; y <= 8; y++) for (int z = -30; z <= 30; z++) for (int x = -30; x <= 30; x++) { uint8_t b = world.get(c.x + x, c.y + y, c.z + z); if (!pred(b)) continue; bool open = false; static const int D[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}; for (auto& d : D) open |= !isOpaque(world.get(c.x + x + d[0], c.y + y + d[1], c.z + z + d[2])); if (!open) continue; float d = (float)(x * x + z * z) + y * y * 5.0f; if (d < bd) { bd = d; tutMark = vec3(c.x + x + 0.5f, c.y + y + 0.6f, c.z + z + 0.5f); tutHas = true; } } };
    switch (tut) {
        case TUT_LOOK: tutA += (fabsf(in.dx) + fabsf(in.dy)) * 0.0024f; ok = tutA > 2.2f; break; case TUT_MOVE: tutA += hypotf(pl.vel.x, pl.vel.z) * dt; ok = tutA > 9; break;
        case TUT_JET: if (pl.jetting) tutA += dt; ok = tutA > 0.7f; break; case TUT_SCAN: ok = scanT > 11; break;
        case TUT_MINE: nearest([](uint8_t b) { return b == B_FERRITE; }); tutA = (float)have(I_FERRITE); ok = tutA >= 3; break; case TUT_FIBER: nearest([](uint8_t b) { return b == B_TUFT || b == B_FERN || b == B_FLOWER; }); tutA = (float)have(I_FIBER); ok = tutA >= 4; break;
        case TUT_PACK: ok = screen == UI_INV; break; case TUT_CRAFT: ok = have(I_ALLOY) >= 1; break; case TUT_PLACE: ok = stat[1] > 0; break; case TUT_GOAL: ok = tutT > 12 || ship.ok; break;
    }
    if (ok) { tutOk = tut == TUT_GOAL || tut == TUT_PACK ? 0.05f : 1.1f; if (tut != TUT_GOAL) sfx(S_PICK, 0.9f, 1.2f); }
}
void Game::crash() { // scorch the landing site and scatter a little salvage
    int cx = (int)ship.pos.x, cz = (int)ship.pos.z; int y = (int)ship.pos.y;
    for (int dz = -8; dz <= 8; dz++) for (int dx = -8; dx <= 8; dx++) if (dx * dx + dz * dz <= 66) for (int k = -3; k < 26; k++) { uint8_t b = world.get(cx + dx, y + k, cz + dz); if (b == B_LOG || b == B_LEAF || b == B_LEAF2 || b == B_CAP || b == B_STALK || (b == B_CRYSTAL && k > 0)) world.set(cx + dx, y + k, cz + dz, B_AIR); } for (int dz = -6; dz <= 6; dz++) for (int dx = -6; dx <= 6; dx++) if (dx * dx + dz * dz <= 38) { bool in3 = abs(dx) <= 2 && abs(dz) <= 3; for (int k = 0; k < 7; k++) if (world.get(cx + dx, y + k, cz + dz) != B_AIR && (world.solid(cx + dx, y + k, cz + dz) || in3)) world.set(cx + dx, y + k, cz + dz, B_AIR); for (int k = 1; k <= 5; k++) { uint8_t b = world.get(cx + dx, y - k, cz + dz); if (!isSolid(b)) world.set(cx + dx, y - k, cz + dz, k == 1 ? B_TOP : B_SUB); else if (k == 1 && in3) world.set(cx + dx, y - 1, cz + dz, B_SUB); } }
    const int hx[5] = {-6, 5, 7, -4, 2}, hz[5] = {4, -6, 1, -7, 8}; for (int i = 0; i < 5; i++) { int gy = world.groundY((float)(cx + hx[i]), (float)(cz + hz[i])); if (abs(gy - y) < 5) world.set(cx + hx[i], gy, cz + hz[i], i < 3 ? B_HULL : B_SHARD); }
    Rng r(seed + 21); static const uint8_t ORE[9] = {B_FERRITE, B_COPPER, B_FERRITE, B_SHARD, B_COPPER, B_FERRITE, B_SHARD, B_COPPER, B_SHARD}; // enough ore in sight to get going
    for (int i = 0; i < 9; i++) for (int t = 0; t < 20; t++) { float a = r.f(0, TAU), d = r.f(11, 25); int X = (int)(cx + cosf(a) * d), Z = (int)(cz + sinf(a) * d), Y = planet.topSolid(X, Z) + 1; if (Y < SEA + 1 || Y > y + 9 || Y < y - 9 || !(world.get(X, Y - 1, Z) == B_TOP || world.get(X, Y - 1, Z) == B_STONE || world.get(X, Y - 1, Z) == B_SAND)) continue; int n = ORE[i] == B_SHARD ? 3 : 9; for (int k = 0; k < n; k++) { int bx = X + r.i(-1, 1), bz = Z + r.i(-1, 1), by = world.groundY((float)bx, (float)bz, Y + 3); if (abs(by - Y) > 2 || !world.solid(bx, by - 1, bz) || world.get(bx, by - 1, bz) == B_LEAF) continue; world.set(bx, by, bz, ORE[i]); } break; }
}
void Game::enterPlanet(int s, int p, vec3 at, bool flying) {
    if (world.planet) { saved[planet.seed] = world.edits; } world.unload(); curSys = s; curPlanet = p; planet = makePlanet(stars[s].pseed[p], (Biome)stars[s].pbiome[p]); planet.prepare(); ren.setPlanet(&planet);
    std::vector<uint8_t> ic; paintIcons(ren.tex, EXO_COL, ic); gfx::setUITex(1, ICON_W, ICON_H, ic.data());
    world.load(&planet, saved.count(planet.seed) ? saved[planet.seed] : Edits()); inSpace = false; mobs.clear(); beams.clear(); parts.clear(); markers.clear(); scanT = 0; storm = 0; stormOn = false; stormT = 90 + 60 * h01(hash32(planet.seed + (uint32_t)time));
    pl.pos = {wrapf(at.x), at.y, wrapf(at.z)}; pl.vel = {}; vec3 c = pl.pos; if (flying) { mode = SH_FLY; aboard = true; ship.sys = s; ship.planet = p; ship.pos = pl.pos; }
    world.finishAll(c, flying ? 3 : 4); // enough to stand on; the rest streams in
    stars[s].visited = stars[s].known = true; for (int k : stars[s].links) stars[k].known = true;
    discover(planet.seed, "World", planet.name, std::string(BIOME_NAME[planet.biome]) + " world in " + stars[s].name + ". " + (planet.hazard ? std::string(HAZARD_NAME[planet.hazard]) + "." : "Kind air."), 20);
    discover(0xB1000000u + planet.biome, "Biome", BIOME_NAME[planet.biome], std::string("Source of ") + itemName((uint8_t)planet.exotic) + ".", 15); if (raid.active && raid.outpost >= 0 && posts[raid.outpost].sys == s && posts[raid.outpost].planet == p) raid.live = true;
}
void Game::setupSpace() {
    spaceBodies.clear(); StarSys& s = stars[curSys]; Rng r(s.seed + 99); for (int i = 0; i < s.nPlanets; i++) { float a = r.f(0, TAU), d = 2600.0f + i * 1700 + r.f(-300, 300); Planet q = makePlanet(s.pseed[i], (Biome)s.pbiome[i]); spaceBodies.push_back({vec3(cosf(a) * d, r.f(-260, 260), sinf(a) * d), 250 * q.bodySize, i}); }
}
void Game::leaveToSpace() {
    saved[planet.seed] = world.edits; world.unload(); setupSpace(); inSpace = true; mode = SH_SPACE; fade = 1; float lon = (ship.pos.x / WSIZE - 0.5f) * TAU, lat = (ship.pos.z / WSIZE - 0.5f) * PI * 0.8f; vec3 d(cosf(lat) * cosf(lon), sinf(lat), cosf(lat) * sinf(lon)); BodySpace& b = spaceBodies[curPlanet];
    ship.pos = b.pos + d * (b.radius * 1.55f); ship.yaw = atan2f(d.x, -d.z); ship.pitch = asinf(clampf(d.y, -0.95f, 0.95f)); ship.speed = 60; mobs.clear(); parts.clear(); beams.clear(); markers.clear(); camPos = ship.pos - d * 12;
}
bool Game::warp(int s) {
    if (!inSpace) { toast("Warp only works in open space.", {1, 0.5f, 0.4f}); sfx(S_DENY); return false; } if (s == curSys || !canReach(curSys, s)) { toast("That star is out of range.", {1, 0.5f, 0.4f}); sfx(S_DENY); return false; }
    if (!take(I_WARP, 1)) { toast("You need a Warp Cell.", {1, 0.5f, 0.4f}); sfx(S_DENY); return false; }
    curSys = s; stars[s].visited = stars[s].known = true; for (int k : stars[s].links) stars[k].known = true; setupSpace(); BodySpace& b = spaceBodies[0]; vec3 d = normalize(vec3(b.pos.z, 0, -b.pos.x)); ship.pos = b.pos + d * 1500; vec3 f = normalize(b.pos - ship.pos); ship.yaw = atan2f(f.x, -f.z); ship.pitch = asinf(f.y); ship.speed = 80; ship.sys = s; curPlanet = 0; fade = 1.6f; stat[6]++; camPos = ship.pos - f * 12; placeCard(stars[s].name, stars[s].core ? "The first star, and the first to go out" : stars[s].lit ? "A lit star" : stars[s].hush >= 1 ? "A dark star" : std::to_string(stars[s].nPlanets) + " worlds"); sfx(S_WARP); toast("Arrived at " + stars[s].name + (stars[s].hush >= 1 && !stars[s].lit ? ". Its star is dark." : "."), {0.7f, 0.85f, 1}); return true;
}

// ---- inventory --------------------------------------------------------------------------------
bool Game::vaultLinked() const { return !inSpace && stars.size() && stars[curSys].lit; }
int Game::count(uint8_t it) const { int n = 0; for (auto& s : pl.inv) if (it == I_ANYEXO ? (s.item >= I_EXO0 && s.item < I_EXO0 + EXO_COUNT) : s.item == it) n += s.n; return n; }
int Game::have(uint8_t it) const { int n = count(it); if (vaultLinked()) { if (it == I_ANYEXO) for (int i = 0; i < EXO_COUNT; i++) n += vault[I_EXO0 + i]; else n += vault[it]; } return n; }
bool Game::give(uint8_t it, int n, bool t) {
    if (!it || n <= 0) return true; int want = n; for (int pass = 0; pass < 2; pass++) for (auto& s : pl.inv) { if (n <= 0) break; if (pass == 0 ? (s.item == it && s.n < STACK) : s.item == 0) { int k = std::min(n, STACK - (pass ? 0 : s.n)); s.item = it; s.n = (pass ? 0 : s.n) + k; n -= k; } }
    if (t && n < want) toast("+" + std::to_string(want - n) + "  " + itemName(it), {0.85f, 1, 0.85f}); if (n > 0) { if (vaultLinked()) { vault[it] += n; return true; } toast("Your pack is full.", {1, 0.6f, 0.4f}); return false; } return true;
}
bool Game::take(uint8_t it, int n) {
    if (have(it) < n) return false; for (int i = INV - 1; i >= 0 && n > 0; i--) { Slot& s = pl.inv[i]; bool m = it == I_ANYEXO ? (s.item >= I_EXO0 && s.item < I_EXO0 + EXO_COUNT) : s.item == it; if (!m) continue; int k = std::min(n, s.n); s.n -= k; n -= k; if (!s.n) s.item = 0; }
    if (n > 0) { if (it == I_ANYEXO) for (int i = 0; i < EXO_COUNT && n > 0; i++) { int k = std::min(n, vault[I_EXO0 + i]); vault[I_EXO0 + i] -= k; n -= k; } else vault[it] -= n; } return true;
}
bool Game::canCraft(const Recipe& r) const {
    if (r.tech >= 0 && !tech[r.tech]) return false; for (auto& i : r.in) if (have(i.item) < i.n) return false;
    if (r.out == I_HEART) { int kinds = 0; for (int i = 0; i < EXO_COUNT; i++) kinds += have((uint8_t)(I_EXO0 + i)) >= 5; if (kinds < 5) return false; } return true;
}
bool Game::craft(int ri, int times) {
    const Recipe& r = RECIPES[(size_t)ri]; bool any = false;
    for (int k = 0; k < times; k++) { if (!canCraft(r)) break; for (auto& i : r.in) take(i.item, i.n); if (r.out == I_HEART) { int used = 0; for (int i = 0; i < EXO_COUNT && used < 5; i++) if (have((uint8_t)(I_EXO0 + i)) >= 5) { take((uint8_t)(I_EXO0 + i), 5); used++; } } give(r.out, r.n, false); any = true; stat[7]++; }
    if (any) { toast(std::string("Crafted ") + itemName(r.out), {0.8f, 0.95f, 1}); sfx(S_CRAFT); } else sfx(S_DENY); return any;
}
bool Game::research(int t) { const Tech& T = TECHS[t]; if (tech[t] || lumen < T.cost || (T.pre >= 0 && !tech[T.pre])) { sfx(S_DENY); return false; } lumen -= T.cost; tech[t] = true; toast(std::string("Researched ") + T.name, {1, 0.85f, 0.5f}); sfx(S_DISCOVER); return true; }
void Game::discover(uint32_t id, const char* cat, const std::string& nm, const std::string& tx, int rw) { if (discovered.count(id)) return; discovered[id] = playTime; codex.push_back({cat, nm, tx}); lumen += rw; stat[3]++; toast(std::string("Discovered ") + nm + "   +" + std::to_string(rw) + " Lumen", {0.6f, 0.95f, 1}); sfx(S_DISCOVER, 0.7f); }

// ---- effects ------------------------------------------------------------------------------------
void Game::burst(vec3 p, vec3 c, int n, float sp, float life, float size, bool add, float grav) { static Rng r(77); if (parts.size() > 1500) return; for (int i = 0; i < n; i++) { vec3 d = normalize(vec3(r.f(-1, 1), r.f(-0.4f, 1), r.f(-1, 1))); parts.push_back({p + d * 0.15f, d * sp * r.f(0.3f, 1), c * r.f(0.8f, 1.15f), life * r.f(0.5f, 1), life, size * r.f(0.6f, 1.2f), grav, add}); parts.back().max = parts.back().life; } }
void Game::stepFx(float dt) {
    for (auto& p : parts) { p.life -= dt; p.v.y -= p.grav * dt; p.p += p.v * dt; if (p.grav > 4 && !inSpace && world.solid((int)floorf(p.p.x), (int)floorf(p.p.y), (int)floorf(p.p.z))) { p.v = p.v * 0.2f; p.p.y = floorf(p.p.y) + 1.02f; p.v.y = 0; } }
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end()); for (auto& b : beams) b.life -= dt; beams.erase(std::remove_if(beams.begin(), beams.end(), [](const Beam& b) { return b.life <= 0; }), beams.end());
    for (auto& t : toasts) t.t += dt; toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [](const Toast& t) { return t.t > 5; }), toasts.end()); for (auto& m : markers) m.t -= dt; markers.erase(std::remove_if(markers.begin(), markers.end(), [](const Marker& m) { return m.t <= 0; }), markers.end());
    fade = std::max(0.0f, fade - dt * 1.1f); shake = std::max(0.0f, shake - dt * 2.5f);
    static Rng r(5); if (!inSpace && planet.weather && (storm > 0.05f || planet.weather >= 2)) { dustT += dt * (planet.weather == 1 ? storm * 900 : 60 + storm * 700); int n = 0; while (dustT > 1 && n++ < 40) { dustT -= 1; if (parts.size() > 1400) { dustT = 0; break; } vec3 p = camPos + vec3(r.f(-16, 16), r.f(3, 13), r.f(-16, 16)); int ix = (int)floorf(p.x), iz = (int)floorf(p.z); if (!world.lightAt(ix, (int)p.y, iz)) continue; int w = planet.weather; vec3 c = w == 1 ? vec3(0.55f, 0.68f, 0.85f) : w == 2 ? vec3(0.95f, 0.97f, 1) : w == 3 ? vec3(0.35f, 0.25f, 0.22f) : w == 4 ? vec3(0.75f, 0.95f, 0.45f) : lerp(planet.pal.sand, vec3(1), 0.1f); vec3 v = w == 1 ? vec3(1, -20, 0) : w == 2 ? vec3(1.2f + storm * 9, -2.6f, 0.8f) : w == 5 ? vec3(5 + storm * 16, -0.6f, 2) : vec3(r.f(-1, 1) + storm * 6, w == 4 ? r.f(-0.6f, 0.5f) : -1.6f, r.f(-1, 1)); if (w >= 4 || w == 3) p.y -= 8; parts.push_back({p, v, c, w == 1 ? 0.7f : 3.6f, 3.6f, w == 1 ? 0.03f : w == 2 ? 0.05f : 0.045f, 0, w == 4}); } }
}

// ---- collision --------------------------------------------------------------------------------------
bool Game::collide(vec3 p, float hw, float h) const { int x0 = (int)floorf(p.x - hw), x1 = (int)floorf(p.x + hw), y0 = (int)floorf(p.y + 0.001f), y1 = (int)floorf(p.y + h), z0 = (int)floorf(p.z - hw), z1 = (int)floorf(p.z + hw); for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (world.solid(x, y, z)) return true; return false; }
void Game::moveBox(vec3& p, vec3& v, float hw, float h, float dt, bool& ground, bool step) const {
    float dist = length(v) * dt; int n = std::max(1, (int)ceilf(dist / 0.35f)); float s = dt / n; bool was = ground; ground = false;
    for (int i = 0; i < n; i++) {
        for (int a = 0; a < 3; a++) {
            int ax = a == 0 ? 1 : a == 1 ? 0 : 2; float* P = &p.x + ax; float* V = &v.x + ax; float d = *V * s; if (d == 0 && ax != 1) continue; vec3 q = p; (&q.x)[ax] += d; if (!collide(q, hw, h)) { p = q; continue; }
            if (ax == 1) { if (d <= 0) { ground = true; p.y = floorf(q.y + 0.001f) + 1.0f; if (collide(p, hw, h)) p.y = q.y - d; } *V = 0; }
            else if (step && (was || ground)) { vec3 u = q; u.y = floorf(p.y + 0.02f) + 1.01f; vec3 up = p; up.y = u.y; if (!collide(u, hw, h) && !collide(up, hw, h)) { p = u; ground = true; } else *V = 0; }
            else *V = 0; (void)P;
        }
    }
    p.x = wrapf(p.x); p.z = wrapf(p.z);
}

// ---- player ----------------------------------------------------------------------------------------------
void Game::hurtPlayer(float d, const char* why) { if (won || pl.hp <= 0 || pl.safe > 0) return; if (d >= 2 && pl.hurtT < 0.45f && pl.lastHit >= d) return; if (d >= 2) pl.lastHit = d; pl.hp -= d; if (d >= 2 || pl.hurtT > 0.45f) pl.hurtT = 0; shake = std::min(0.6f, shake + d * 0.02f); if (d > 1.5f) sfx(S_HURT); if (pl.hp <= 0) { sfx(S_DEATH); toast(std::string("You fell. ") + why, {1, 0.45f, 0.4f}); bool foe = pl.hitT < 0.5f && !killer.empty(); placeCard("You fell", foe ? "Killed by " + killer + ". Red arrows point at whatever is hunting you." : why); respawn(); } }
void Game::respawn() { // wake at the nearest spire on this world, or at the ship; loose materials are halved
    for (auto& s : pl.inv) if (s.item >= I_FIBER && s.item <= I_EMBER) { s.n -= s.n / 2; if (!s.n) s.item = 0; } vec3 at = ship.planet == curPlanet && ship.sys == curSys ? ship.pos + vec3(4, 1, 4) : pl.pos; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet && o.kindled) at = vec3(o.spire.x + 2.5f, o.spire.y + 1.0f, o.spire.z + 0.5f);
    pl.pos = {wrapf(at.x), at.y, wrapf(at.z)}; world.finishAll(pl.pos, 3); pl.pos.y = (float)world.groundY(pl.pos.x, pl.pos.z) + 0.05f; pl.vel = {}; pl.hp = 100; pl.suit = 100; pl.jet = 1; fade = 1.4f; pl.hurtT = 9; pl.safe = 6; for (auto& m : mobs) if (m.raid) { vec3 d(wrapd(m.pos.x - pl.pos.x), 0, wrapd(m.pos.z - pl.pos.z)); if (length(d) < 18) { m.vel = normalize(d + vec3(0.01f, 0, 0)) * 16 + vec3(0, 7, 0); m.hp -= 14; m.cd = 4; if (m.hp <= 0) m.dead = true; } }
    mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [&](const Mob& m) { return (m.kind != M_FAUNA && !m.raid) || (m.kind == M_FAUNA && hypotf(wrapd(m.pos.x - pl.pos.x), wrapd(m.pos.z - pl.pos.z)) < 16); }), mobs.end()); for (auto& m : mobs) m.angry = false;
}
void Game::stepPlayer(float dt, Input& in) {
    Player& p = pl; bool act = screen == UI_NONE && wakeT < 1.0f; float g = planet.gravity;
    if (act) { p.yaw += in.dx * 0.0024f * sens; p.pitch = clampf(p.pitch - in.dy * 0.0024f * sens, -1.54f, 1.54f); if (in.wheel != 0) { static float acc = 0; acc += in.wheel; while (acc >= 1) { p.sel = (p.sel + HOT - 1) % HOT; acc -= 1; p.mine = 0; } while (acc <= -1) { p.sel = (p.sel + 1) % HOT; acc += 1; p.mine = 0; } } for (int i = 0; i < 9; i++) if (in.pressed['1' + i]) { p.sel = i; p.mine = 0; } if (in.pressed['L']) { p.lamp = !p.lamp; lampAuto = false; sfx(S_CLICK); } }
    vec3 f(sinf(p.yaw), 0, -cosf(p.yaw)), r(cosf(p.yaw), 0, sinf(p.yaw)), w(0); if (act) { if (in.down['W']) w += f; if (in.down['S']) w -= f; if (in.down['D']) w += r; if (in.down['A']) w -= r; } if (dot(w, w) > 0) w = normalize(w); p.sprint = act && in.down[K_SHIFT];
    int bx = (int)floorf(p.pos.x), bz = (int)floorf(p.pos.z); p.water = world.get(bx, (int)floorf(p.pos.y + 0.7f), bz) == B_WATER; bool hw = world.get(bx, (int)floorf(p.pos.y + p.eye), bz) == B_WATER; if (hw != p.headWater) sfx(S_SPLASH, 0.7f); p.headWater = hw;
    float sp = p.water ? 3.4f : p.sprint ? 7.6f : 4.9f, ac = p.ground ? 14.0f : p.water ? 5.0f : 4.5f; vec3 want = w * sp; p.vel.x = damp(p.vel.x, want.x, ac, dt); p.vel.z = damp(p.vel.z, want.z, ac, dt); bool jump = act && in.down[K_SPACE]; p.jetting = false;
    if (p.water) { p.vel.y = damp(p.vel.y, jump ? 4.2f : (act && in.down['C'] ? -3.5f : -0.9f), 4, dt); if (planet.lava) { hurtPlayer(26 * dt, "Lava does that."); p.vel.y = std::max(p.vel.y, 2.0f); } p.jet = std::min(1.0f, p.jet + 0.3f * dt); }
    else {
        p.vel.y -= g * dt; static float held = 0; held = jump ? held + dt : 0; if (jump && p.ground && act) { p.vel.y = sqrtf(2 * g * 1.35f); p.ground = false; sfx(S_JUMP, 0.4f); held = 0; }
        else if (jump && !p.ground && held > 0.18f && p.jet > 0) { p.vel.y = std::min(p.vel.y + (g + 17) * dt, 7.0f); p.jet -= dt * (tech[TE_JET] ? 0.32f : 0.55f); p.jetting = true; static Rng q(3); if (q.chance(0.6f)) parts.push_back({p.pos + vec3(q.f(-0.2f, 0.2f), 0.2f, q.f(-0.2f, 0.2f)), vec3(q.f(-1, 1), -5, q.f(-1, 1)), {1, 0.7f, 0.35f}, 0.35f, 0.35f, 0.10f, 0, true}); }
        p.jet = clampf(p.jet + (p.ground ? 0.8f : p.jetting ? 0 : 0.10f) * dt, 0, 1);
    }
    p.vel.y = std::max(p.vel.y, -52.0f); float vy = p.vel.y, y0 = p.pos.y; bool was = p.ground; vec3 before = p.pos; moveBox(p.pos, p.vel, 0.3f, 1.78f, dt, p.ground, true); if (p.pos.y - y0 > 0.5f && was) p.step -= p.pos.y - y0; p.step = damp(p.step, 0, 13, dt);
    if (p.ground && !was) { if (vy < -17) hurtPlayer((-vy - 17) * 4.2f, "Gravity won."); if (vy < -5) sfx(S_LAND, 0.35f); }
    if (p.pos.y < 0.5f) { p.pos.y = (float)world.groundY(p.pos.x, p.pos.z) + 0.1f; p.vel = {}; }
    float hsp = hypotf(p.vel.x, p.vel.z); if (p.ground && hsp > 0.5f) { float o = p.walk; p.walk += hsp * dt; if ((int)(o / 2.1f) != (int)(p.walk / 2.1f)) sfx(S_STEP, 0.22f, 0.9f + 0.2f * h01(hash32((uint32_t)(p.walk * 10)))); } (void)before;
    // hazards: open sky drains the suit, shelter refills it
    bool roof = !world.lightAt(bx, (int)(p.pos.y + 1.8f), bz), safe = roof; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet && o.kindled && hypotf(wrapd(o.spire.x - p.pos.x), wrapd(o.spire.z - p.pos.z)) < 14) safe = true; if (ship.sys == curSys && ship.planet == curPlanet && !aboard && length(vec3(wrapd(ship.pos.x - p.pos.x), ship.pos.y - p.pos.y, wrapd(ship.pos.z - p.pos.z))) < 6) safe = true;
    float dr = 0; if (planet.hazard && !safe) dr = planet.hazardRate * (1 + storm * 1.3f) * 0.58f; else if (storm > 0.3f && !safe) dr = 0.5f; if (planet.hazard == HZ_HEAT && daylight() < 0.3f) dr *= 0.4f; if (planet.hazard == HZ_COLD && daylight() < 0.3f) dr *= 1.5f; if (tech[TE_SUIT]) dr *= 0.4f; if (p.headWater) dr += 3.2f; p.suit = clampf(p.suit - dr * dt + (dr == 0 ? 14 * dt : 0), 0, 100); if (p.suit <= 0) hurtPlayer(3.5f * dt, p.headWater ? "The water kept you." : "Your suit gave out.");
    if (lampAuto) p.lamp = daylight() < 0.22f || roof; // the lamp minds itself until you press L
    if (p.hurtT > 7 && p.hp < 100) p.hp = std::min(100.0f, p.hp + 2.2f * dt);
    // tool: beam against creatures first, then blocks
    p.cool = std::max(0.0f, p.cool - dt); vec3 e = eyePos(), d = look(); p.mining = false;
    if (act && in.mdown[0]) {
        RayHit h = world.raycast(e, d, 6); float bd = h.hit ? h.dist : 26; if (!h.hit) { RayHit h2 = world.raycast(e, d, 26, false); if (h2.hit) bd = h2.dist; } int best = -1; float bt = bd + 0.3f;
        for (size_t i = 0; i < mobs.size(); i++) { Mob& m = mobs[i]; vec3 c(wrapd(m.pos.x - e.x), m.pos.y + m.size * 0.5f - e.y, wrapd(m.pos.z - e.z)); float t = dot(c, d); if (t < 0 || t > bt) continue; vec3 q = c - d * t; if (length(q) < m.size * 0.7f + (m.kind == M_FAUNA ? 0.2f : 0.45f)) { bt = t; best = (int)i; } }
        p.swing += dt; static float lt = 0; lt -= dt; if (lt <= 0) { sfx(S_LASER, 0.25f, best >= 0 ? 1.3f : 1); lt = 0.11f; } vec3 end = e + d * (best >= 0 ? bt : bd); vec3 rt = normalize(cross(d, vec3(0, 1, 0))); beams.push_back({e + rt * 0.24f - vec3(0, 0.2f, 0) + d * 0.55f, end, tech[TE_LANCE] ? vec3(0.6f, 0.9f, 1) : vec3(1, 0.72f, 0.35f), 0.001f, 0.035f});
        if (best >= 0) { Mob& m = mobs[best]; float dm = (m.kind == M_FAUNA ? 16 : 30) * (tech[TE_LANCE] ? 2 : 1) * dt; m.hp -= dm; m.hurt = 0.12f; m.flee = m.kind == M_FAUNA && planet.fauna[m.species].temper < 2; m.angry = true; m.think = m.flee ? 3 : m.think; m.vel += d * dt * 5; if ((int)(p.swing * 14) % 2 == 0) burst(end, {1, 0.8f, 0.5f}, 1, 3, 0.3f, 0.06f, true); if (m.hp <= 0 && !m.dead) { m.dead = true; bool sh = m.kind != M_FAUNA; burst(m.pos + vec3(0, m.size * 0.5f, 0), sh ? vec3(0.5f, 0.3f, 0.8f) : planet.fauna[m.species].a, 26, 5, 0.9f, 0.14f, sh); sfx(S_BREAK, 0.8f, 0.7f); if (sh) { stat[2]++; lumen += m.kind == M_BRUTE ? 4 : 1; give(I_EMBER, m.kind == M_BRUTE ? 4 : 1); } else give(I_FIBER, 3 + (int)(m.size * 3)); } }
        else if (h.hit && h.dist < 5.5f) {
            p.mining = true; if (!(h.p == p.mineAt)) { p.mineAt = h.p; p.mine = 0; } float hard = BLOCKS[h.block].hard; if (hard < 1e6f) p.mine += dt * 1.75f * (tech[TE_BEAM] ? 1.8f : 1) / std::max(0.05f, hard); static float pt = 0; pt -= dt; if (pt <= 0) { pt = 0.07f; const uint8_t* tx = &ren.tex[(size_t)BLOCKS[h.block].side * TEXN * TEXN * 4 + (hash32((uint32_t)(time * 999)) % 256) * 4]; burst(e + d * (h.dist - 0.05f), vec3(tx[0] / 255.0f, tx[1] / 255.0f, tx[2] / 255.0f), 1, 2.2f, 0.5f, 0.07f, false); sfx(S_DIG, 0.18f, 1.3f - 0.25f * std::min(2.0f, hard)); }
            if (p.mine >= 1) { p.mine = 0; breakBlock(h.p, true); }
        } else p.mine = 0;
    } else { p.mine = 0; p.swing = damp(p.swing, 0, 8, dt); }
    if (act && in.mdown[1] && p.cool <= 0) { bool did = false; if (in.mpressed[1]) { RayHit h = world.raycast(e, d, 5.5f, false); if (h.hit && (isMachine(h.block) || h.block == B_CACHE || h.block == B_GLYPH || h.block == B_DEADSPIRE || h.block == B_MONOLITH) && !(isPlaceable(p.inv[p.sel].item) && in.down[K_SHIFT])) { use(); did = true; } } if (!did) place(); p.cool = 0.22f; }
    if (act && in.pressed['E']) use(); if (act && in.pressed['F']) scan(); if (act && in.pressed['H']) { if (p.hp >= 99) toast("You feel fine."); else if (take(I_MEDGEL, 1)) { p.hp = std::min(100.0f, p.hp + 50); sfx(S_PICK); toast("Better.", {0.7f, 1, 0.7f}); } else toast("No Medgel. Craft one from fiber and ember.", {1, 0.6f, 0.5f}); }
}
void Game::breakBlock(ivec3 q, bool drop) {
    uint8_t b = world.get(q.x, q.y, q.z); if (!b || b == B_BEDROCK || BLOCKS[b].hard > 1e6f) return; const BlockDef& B = BLOCKS[b]; vec3 c(q.x + 0.5f, q.y + 0.5f, q.z + 0.5f);
    const uint8_t* tx = &ren.tex[(size_t)B.side * TEXN * TEXN * 4 + 100 * 4]; burst(c, vec3(tx[0] / 255.0f, tx[1] / 255.0f, tx[2] / 255.0f), 10, 2.6f, 0.7f, 0.10f, false); sfx(S_BREAK, 0.5f, 1.25f - std::min(0.6f, B.hard * 0.2f)); world.set(q.x, q.y, q.z, B_AIR); if (isPlant(world.get(q.x, q.y + 1, q.z))) breakBlock({q.x, q.y + 1, q.z}, drop);
    if (drop) { uint8_t it = B.drop; if (b == B_EXOTIC) it = (uint8_t)planet.exotic; bool rare = b == B_LEAF || b == B_LEAF2; if (it && !(rare && h01(hash3(q.x, q.y, q.z, 9)) < 0.5f)) { give(it, B.dropN); sfx(S_PICK, 0.3f); } stat[0]++; if (b == B_FERRITE || b == B_COPPER || b == B_EMBER || b == B_SHARD) discover(0xA0000000u + (b == B_SHARD ? B_EMBER : b), "Mineral", itemName(it), itemTip(it), 8); if (b == B_EXOTIC) discover(0xA1000000u + planet.biome, "Mineral", itemName(it), itemTip(it), 15); }
    if (isMachine(b)) for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet) { o.m.erase(std::remove_if(o.m.begin(), o.m.end(), [&](const Mach& m) { return m.p == q; }), o.m.end()); refreshPost(o); }
    if (b == B_SPIRE) for (size_t i = 0; i < posts.size(); i++) { Outpost& o = posts[i]; if (o.sys == curSys && o.planet == curPlanet && o.spire == q) { bool was = o.kindled; int s = o.sys; posts.erase(posts.begin() + (long)i); if (raid.outpost == (int)i) raid = Raid(); else if (raid.outpost > (int)i) raid.outpost--; if (was) { bool other = false; for (auto& k : posts) other |= k.sys == s && k.kindled; if (!other) { stars[s].lit = false; toast(stars[s].name + " has gone out.", {1, 0.4f, 0.35f}); } } break; } }
}
bool Game::place() {
    Slot& s = pl.inv[pl.sel]; if (!s.item) return false; if (!isPlaceable(s.item)) { if (s.item == I_MEDGEL && pl.hp < 99) { take(I_MEDGEL, 1); pl.hp = std::min(100.0f, pl.hp + 50); sfx(S_PICK); } return false; }
    RayHit h = world.raycast(eyePos(), look(), 5.5f); if (!h.hit) return false; ivec3 q = isPlant(h.block) ? h.p : ivec3{h.p.x + h.n.x, h.p.y + h.n.y, h.p.z + h.n.z}; uint8_t cur = world.get(q.x, q.y, q.z); if (q.y >= WH - 1 || (cur != B_AIR && cur != B_WATER && !isPlant(cur))) return false;
    if (isSolid(s.item)) { vec3 c(q.x + 0.5f, (float)q.y, q.z + 0.5f); if (fabsf(wrapd(c.x - pl.pos.x)) < 0.8f && fabsf(wrapd(c.z - pl.pos.z)) < 0.8f && pl.pos.y < q.y + 1 && pl.pos.y + 1.78f > q.y) return false; }
    uint8_t b = s.item; if (b == B_SPIRE) { if (postNear(vec3((float)q.x, (float)q.y, (float)q.z), 40) >= 0) { toast("Too close to another Spire.", {1, 0.6f, 0.4f}); sfx(S_DENY); return false; } if (q.y > WH - 12) return false; }
    int post = -1; if (isMachine(b) && b != B_SPIRE && b != B_CRATE) { post = postNear(vec3((float)q.x, (float)q.y, (float)q.z), 26); if (post < 0) { toast("Machines need a Spire within 26 blocks.", {1, 0.6f, 0.4f}); sfx(S_DENY); return false; } }
    world.set(q.x, q.y, q.z, b); if (--s.n <= 0) s = Slot(); stat[1]++; sfx(S_PLACE, 0.5f); q.x = wrapi(q.x); q.z = wrapi(q.z);
    if (b == B_SPIRE) { Outpost o; o.sys = curSys; o.planet = curPlanet; o.spire = q; o.name = planet.name + " " + std::to_string(1 + (int)posts.size()); posts.push_back(o); toast("Outpost founded. Use the Spire to kindle it.", {1, 0.85f, 0.5f}); } else if (post >= 0) { posts[(size_t)post].m.push_back({b, q}); refreshPost(posts[(size_t)post]); } return true;
}
static bool interactive(uint8_t b) { return isMachine(b) || b == B_CACHE || b == B_GLYPH || b == B_DEADSPIRE || b == B_MONOLITH; }
RayHit Game::aimUse() const { // exact hit first, then the nearest usable block roughly ahead
    vec3 e = eyePos(), d = look(); RayHit h = world.raycast(e, d, 5.5f, false); if (h.hit && interactive(h.block)) return h; if (ship.sys == curSys && ship.planet == curPlanet && length(vec3(wrapd(ship.pos.x - pl.pos.x), ship.pos.y - pl.pos.y, wrapd(ship.pos.z - pl.pos.z))) < 6.5f) return h; // beside the ship, E means the ship
    float best = 0.80f; RayHit r = h;
    for (int y = -3; y <= 3; y++) for (int z = -4; z <= 4; z++) for (int x = -4; x <= 4; x++) { ivec3 q{(int)floorf(e.x) + x, (int)floorf(e.y) + y, (int)floorf(e.z) + z}; uint8_t b = world.get(q.x, q.y, q.z); if (!interactive(b)) continue; vec3 v(q.x + 0.5f - e.x, q.y + 0.5f - e.y, q.z + 0.5f - e.z); float l = length(v); if (l > 4.2f) continue; float k = dot(v / l, d); if (k > best) { RayHit t = world.raycast(e, v / l, l + 0.1f, false); if (!t.hit || !(t.p == q)) continue; best = k; r = t; } } return r;
}
void Game::use() {
    RayHit h = aimUse(); uint8_t b = h.hit ? h.block : 0; vec3 c(h.p.x + 0.5f, h.p.y + 0.5f, h.p.z + 0.5f); Rng r(hash3(wrapi(h.p.x), h.p.y, wrapi(h.p.z), planet.seed));
    if (b == B_CACHE) {
        world.set(h.p.x, h.p.y, h.p.z, B_CACHE_OPEN); sfx(S_CRAFT); burst(c, {1, 0.85f, 0.4f}, 20, 3, 0.8f, 0.08f, true); static const uint8_t L[][3] = {{I_ALLOY, 2, 5}, {I_CIRCUIT, 1, 3}, {I_EMBER, 5, 10}, {I_COPPER, 5, 12}, {I_MEDGEL, 1, 2}, {I_CELL, 1, 1}, {B_GLASS, 4, 8}, {B_LAMP, 3, 6}}; for (int k = 0; k < 2; k++) { auto& l = L[r.u() % 8]; give(l[0], r.i(l[1], l[2])); } if (r.chance(0.4f)) give((uint8_t)(I_EXO0 + r.i(0, 7)), r.i(1, 3)); return; }
    if (b == B_GLYPH) { world.set(h.p.x, h.p.y, h.p.z, B_GLYPH_OFF); uint32_t k = hash3(h.p.x, h.p.y, h.p.z, planet.seed); std::string t = LORE[k % 16]; discover(0xC0000000u ^ k, "Glyph", "Glyphs of " + planet.name, t, 25); return; }
    if (b == B_MONOLITH) { uint32_t id = 0xD0000000u ^ hash3(h.p.x / 8, 0, h.p.z / 8, planet.seed); if (discovered.count(id)) { toast("It has nothing more to say."); return; } int n = 0; for (int pass = 0; pass < 40 && n < 4; pass++) { int k = r.i(0, (int)stars.size() - 1); if (!stars[k].known) { stars[k].known = true; n++; } } discover(id, "Monolith", "Monolith of " + planet.name, "It showed you " + std::to_string(n) + " stars you had not seen.", 35); return; }
    if (b == B_DEADSPIRE) { if (have(I_ALLOY) >= 2 && have(I_CIRCUIT) >= 1) { if (postNear(c, 40) >= 0) { toast("Too close to another Spire."); return; } take(I_ALLOY, 2); take(I_CIRCUIT, 1); world.set(h.p.x, h.p.y, h.p.z, B_SPIRE); Outpost o; o.sys = curSys; o.planet = curPlanet; o.spire = {wrapi(h.p.x), h.p.y, wrapi(h.p.z)}; o.name = planet.name + " Relic"; posts.push_back(o); toast("The old Spire stands again. Use it to kindle.", {1, 0.85f, 0.5f}); sfx(S_CRAFT); } else { toast("Repairing it takes 2 Alloy and 1 Circuit.", {1, 0.7f, 0.5f}); sfx(S_DENY); } return; }
    if (b == B_CRATE) { if (vaultLinked()) { screen = UI_VAULT; sfx(S_CLICK); } else { toast("No signal. The Vault reaches worlds under a lit star.", {1, 0.6f, 0.5f}); sfx(S_DENY); } return; }
    if (isMachine(b)) for (size_t i = 0; i < posts.size(); i++) { Outpost& o = posts[i]; if (o.sys != curSys || o.planet != curPlanet) continue; if (o.spire == ivec3{wrapi(h.p.x), h.p.y, wrapi(h.p.z)}) { consolePost = (int)i; screen = UI_CONSOLE; sfx(S_CLICK); return; }
        for (auto& m : o.m) if (m.p == ivec3{wrapi(h.p.x), h.p.y, wrapi(h.p.z)}) { if (m.type == B_EXTRACTOR) { m.mode = (m.mode + 1) % 4; static const uint8_t R[3] = {I_FERRITE, I_COPPER, I_EMBER}; toast(std::string("Extracting ") + itemName(m.mode < 3 ? R[m.mode] : (uint8_t)planet.exotic), {0.7f, 0.95f, 1}); sfx(S_CLICK); } else { char s[96]; snprintf(s, 96, "%s: power %.0f of %.0f", BLOCKS[m.type].name, o.supply, o.demand); toast(s); } return; } }
    if (ship.sys == curSys && ship.planet == curPlanet && length(vec3(wrapd(ship.pos.x - pl.pos.x), ship.pos.y - pl.pos.y, wrapd(ship.pos.z - pl.pos.z))) < 6.5f) boardShip();
}
void Game::scan() {
    if (scanT > 0.2f && scanT < 11) { } scanT = 12; scanPos = pl.pos; sfx(S_SCAN); float R = tech[TE_SCAN] ? 420.0f : 210.0f; markers.clear(); vec3 e = eyePos(), d = look();
    for (auto& p : planet.pois) { float dd = hypotf(wrapd(p.x - pl.pos.x), wrapd(p.z - pl.pos.z)); if (dd < R) markers.push_back({vec3(p.x + 0.5f, p.y + 3.0f, p.z + 0.5f), POI_NAME[p.type], {0.55f, 0.9f, 1}, 40}); }
    struct Hit { float d; vec3 p; uint8_t it; }; std::vector<Hit> hits; int RR = tech[TE_SCAN] ? 28 : 16; ivec3 c{(int)floorf(pl.pos.x), (int)floorf(pl.pos.y) + 1, (int)floorf(pl.pos.z)};
    for (int y = -RR; y <= RR; y++) for (int z = -RR; z <= RR; z++) for (int x = -RR; x <= RR; x++) { int dd = x * x + y * y + z * z; if (dd > RR * RR) continue; uint8_t b = world.get(c.x + x, c.y + y, c.z + z); if (b != B_FERRITE && b != B_COPPER && b != B_EMBER && b != B_EXOTIC && b != B_SHARD) continue; hits.push_back({(float)dd, vec3(c.x + x + 0.5f, c.y + y + 0.5f, c.z + z + 0.5f), b == B_EXOTIC ? (uint8_t)planet.exotic : b == B_SHARD ? (uint8_t)I_EMBER : BLOCKS[b].drop}); }
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.d < b.d; }); std::unordered_map<int, int> per; std::vector<Hit> kept;
    for (auto& h : hits) { if (per[h.it] >= 3) continue; bool dup = false; for (auto& k : kept) if (k.it == h.it && fabsf(k.p.x - h.p.x) < 4 && fabsf(k.p.y - h.p.y) < 4 && fabsf(k.p.z - h.p.z) < 4) dup = true; if (dup) continue; per[h.it]++; kept.push_back(h); markers.push_back({h.p, itemName(h.it), h.it == I_FERRITE ? vec3(1, 0.6f, 0.45f) : h.it == I_COPPER ? vec3(0.45f, 0.95f, 0.8f) : h.it == I_EMBER ? vec3(1, 0.75f, 0.35f) : EXO_COL[planet.biome], 14}); }
    for (auto& m : mobs) if (m.kind == M_FAUNA) { vec3 q(wrapd(m.pos.x - e.x), m.pos.y + m.size * 0.5f - e.y, wrapd(m.pos.z - e.z)); float l = length(q); if (l < 45 && dot(q / l, d) > 0.75f) { const Species& s = planet.fauna[m.species]; static const char* T[3] = {"Shy.", "Calm.", "Keep your distance."}; static const char* P[5] = {"Walks on four legs.", "Hops.", "Drifts on gas sacs.", "Flies.", "Crawls on many legs."}; discover(hash2(planet.seed, m.species, 0xFA), "Creature", s.name, std::string(P[s.plan]) + " " + T[s.temper] + " Native to " + planet.name + ".", 15); } }
    static const uint8_t PL[4] = {B_TUFT, B_FLOWER, B_FERN, B_POD}; static const char* PN[4] = {"grass", "bloom", "fern", "glowpod"}; RayHit h = world.raycast(e, d, 14); if (h.hit) for (int i = 0; i < 4; i++) if (h.block == PL[i]) discover(hash2(planet.seed, i, 0xF1), "Plant", planet.name + " " + PN[i], "Grows wild on " + planet.name + ".", 6);
}

// ---- ship ------------------------------------------------------------------------------------------------------
void Game::boardShip() {
    if (!ship.ok) { if (have(I_ALLOY) >= 4 && have(I_CIRCUIT) >= 2) { take(I_ALLOY, 4); take(I_CIRCUIT, 2); ship.ok = true; toast("The ship hums. She will fly.", {0.7f, 1, 0.8f}); sfx(S_KINDLE, 0.6f); burst(ship.pos + vec3(0, 1.5f, 0), {1, 0.8f, 0.4f}, 30, 4, 1, 0.1f, true); } else { toast("Repairs need 4 Alloy and 2 Circuits.", {1, 0.75f, 0.5f}); sfx(S_DENY); } return; }
    if (!take(I_CELL, 1)) { toast("Launch needs a Launch Cell: 3 Ember and 3 Fiber.", {1, 0.75f, 0.5f}); sfx(S_DENY); return; }
    aboard = true; mode = SH_FLY; ship.landing = 0; ship.lift = 1.6f; ship.speed = 0; ship.throttle = 0.3f; ship.pitch = 0.05f; stat[5]++; sfx(S_LAUNCH); burst(ship.pos, {1, 0.7f, 0.4f}, 40, 7, 1, 0.2f, true, 2); camPos = eyePos();
}
void Game::leaveShip() { aboard = false; mode = SH_PARKED; vec3 r(cosf(ship.yaw), 0, sinf(ship.yaw)); pl.pos = ship.pos + r * 3.4f; pl.pos.x = wrapf(pl.pos.x); pl.pos.z = wrapf(pl.pos.z); pl.pos.y = (float)world.groundY(pl.pos.x, pl.pos.z, (int)ship.pos.y + 6) + 0.05f; pl.vel = {}; pl.yaw = ship.yaw; pl.pitch = 0; pl.ground = true; sfx(S_LAND); save(); }
void Game::beginLanding() {
    float gy = std::max((float)world.groundY(ship.pos.x, ship.pos.z), 1.0f); if (ship.pos.y - gy > 90) { toast("Too high to land. Get closer to the ground.", {1, 0.8f, 0.6f}); return; }
    for (int r = 0; r < 14; r++) for (int k = 0; k < std::max(1, r * 6); k++) { float a = k * TAU / std::max(1, r * 6), x = ship.pos.x + cosf(a) * r * 2, z = ship.pos.z + sinf(a) * r * 2; int y0 = world.groundY(x, z), mn = y0, mx = y0; for (int i = 0; i < 4; i++) { int y = world.groundY(x + (i & 1 ? 2 : -2), z + (i & 2 ? 2 : -2)); mn = std::min(mn, y); mx = std::max(mx, y); } if (mx - mn > 1 || world.get((int)floorf(x), y0, (int)floorf(z)) == B_WATER || y0 >= WH - 6) continue; bool wet = false; for (int y = y0; y < y0 + 3; y++) wet |= world.get((int)floorf(x), y, (int)floorf(z)) == B_WATER; if (wet) continue; ship.landing = 1; pl.pos = vec3(wrapf(x), (float)mx, wrapf(z)); return; } // pl.pos holds the target while landing
    toast("No level ground here.", {1, 0.8f, 0.6f}); sfx(S_DENY);
}
void Game::stepShip(float dt, Input& in) {
    bool act = screen == UI_NONE; Ship& s = ship; float mul = tech[TE_BOOST] ? 1.5f : 1;
    if (s.landing) { vec3 t = pl.pos, d(wrapd(t.x - s.pos.x), t.y - s.pos.y, wrapd(t.z - s.pos.z)); float hd = hypotf(d.x, d.z); s.pitch = damp(s.pitch, 0, 4, dt); s.roll = damp(s.roll, 0, 4, dt); s.speed = damp(s.speed, 0, 3, dt); s.pos.x = wrapf(s.pos.x + d.x * std::min(1.0f, 2.4f * dt)); s.pos.z = wrapf(s.pos.z + d.z * std::min(1.0f, 2.4f * dt)); if (hd < 6) { float v = std::max(3.0f, std::min(16.0f, -d.y * 1.4f)); s.pos.y = std::max(t.y, s.pos.y - v * dt); if (s.pos.y - t.y < 6) burst(vec3(s.pos.x, t.y, s.pos.z), planet.pal.sub, 1, 5, 0.6f, 0.2f, false, 1); } if (hd < 0.4f && s.pos.y <= t.y + 0.02f) { s.pos = t; s.landing = 0; leaveShip(); } return; }
    if (act) { s.yaw += in.dx * 0.0021f * sens; s.pitch = clampf(s.pitch - in.dy * 0.0021f * sens, -1.35f, 1.35f); s.roll = damp(s.roll, clampf(in.dx * 0.03f, -0.9f, 0.9f), 5, dt); if (in.down['W']) s.throttle = std::min(1.0f, s.throttle + dt * 0.9f); if (in.down['S']) s.throttle = std::max(0.0f, s.throttle - dt * 1.2f); s.boost = in.down[K_SHIFT]; if (in.pressed['E']) { beginLanding(); return; } if (in.pressed['F']) { pl.pos = s.pos; scan(); } }
    s.speed = damp(s.speed, (s.throttle * 40 + (s.boost ? 48 : 0)) * mul, 1.8f, dt); vec3 v = shipFwd() * s.speed; vec3 rt(cosf(s.yaw), 0, sinf(s.yaw)); if (act) { if (in.down['D']) v += rt * 14; if (in.down['A']) v -= rt * 14; if (in.down[K_SPACE]) v.y += 15; if (in.down['C'] || in.down[K_CTRL]) v.y -= 15; } if (s.lift > 0) { s.lift -= dt; v.y += 9; } s.vel = damp(s.vel, v, 3.5f, dt); s.pos += s.vel * dt; s.pos.x = wrapf(s.pos.x); s.pos.z = wrapf(s.pos.z);
    float gy = 0; vec3 ah = shipFwd() * std::max(2.0f, s.speed * 0.35f); for (int i = 0; i < 5; i++) { float x = s.pos.x + ah.x * (i / 4.0f), z = s.pos.z + ah.z * (i / 4.0f); float g = world.chunks[(size_t)((wrapi((int)floorf(z)) / CS) * NC + wrapi((int)floorf(x)) / CS)].data ? (float)world.groundY(x, z) : planet.hmAt(x, z) + 1; gy = std::max(gy, std::max(g, planet.biome == BARREN ? 0.0f : SEA + 1.0f) - i * 0.6f); }
    if (s.pos.y < gy + 1.4f) { s.pos.y = damp(s.pos.y, gy + 1.5f, 12, dt); if (s.vel.y < 0) s.vel.y = 0; if (s.pitch < 0) s.pitch = damp(s.pitch, 0.05f, 4, dt); if (s.pos.y < gy) { s.pos.y = gy; shake = std::max(shake, std::min(0.3f, s.speed * 0.008f)); s.speed *= 1 - 0.8f * dt; } }
    if (s.pos.y > 350) { leaveToSpace(); return; } pl.pos = s.pos; pl.hp = std::min(100.0f, pl.hp + 4 * dt); pl.suit = std::min(100.0f, pl.suit + 20 * dt); pl.yaw = s.yaw;
    static Rng r(9); if (s.speed > 5 || s.lift > 0) for (int k = -1; k <= 1; k += 2) parts.push_back({s.pos - shipFwd() * 3.2f + rt * (0.9f * k) + vec3(0, 0.9f, 0), s.vel * 0.3f - shipFwd() * 9 + vec3(r.f(-1, 1), r.f(-1, 1), r.f(-1, 1)) * 0.6f, s.boost ? vec3(0.55f, 0.8f, 1) : vec3(1, 0.65f, 0.35f), 0.35f, 0.35f, 0.32f, 0, true});
}
int Game::targetPlanet() const { int best = -1; float bd = 0.955f; for (size_t i = 0; i < spaceBodies.size(); i++) { vec3 d = spaceBodies[i].pos - ship.pos; float k = dot(normalize(d), shipFwd()); if (k > bd) { bd = k; best = (int)i; } } return best; }
void Game::stepSpace(float dt, Input& in) {
    bool act = screen == UI_NONE; Ship& s = ship; float mul = tech[TE_BOOST] ? 1.5f : 1; if (act) { s.yaw += in.dx * 0.0019f * sens; s.pitch = clampf(s.pitch - in.dy * 0.0019f * sens, -1.5f, 1.5f); s.roll = damp(s.roll, clampf(in.dx * 0.03f, -0.9f, 0.9f), 5, dt); if (in.down['W']) s.throttle = std::min(1.0f, s.throttle + dt); if (in.down['S']) s.throttle = std::max(0.0f, s.throttle - dt * 1.4f); s.boost = in.down[K_SHIFT]; }
    float near = 1e9f; int ni = -1; for (size_t i = 0; i < spaceBodies.size(); i++) { float d = length(spaceBodies[i].pos - s.pos) - spaceBodies[i].radius; if (d < near) { near = d; ni = (int)i; } } float sd = length(s.pos) - 430; near = std::min(near, sd);
    float cap = clampf(near * 1.1f, 110, 1500); float want = s.boost ? std::min(1300.0f * mul, cap) : s.throttle * 110 * mul; s.speed = damp(s.speed, want, s.boost ? 1.1f : 2.6f, dt); s.vel = shipFwd() * s.speed; s.pos += s.vel * dt; if (sd < 20) { s.pos = normalize(s.pos) * 452; toast("Too close to the star.", {1, 0.6f, 0.4f}); }
    pl.hp = std::min(100.0f, pl.hp + 4 * dt); pl.suit = 100; vec3 rt(cosf(s.yaw), 0, sinf(s.yaw)); static Rng r(9); parts.push_back({s.pos - shipFwd() * 3.0f + rt * (r.chance(0.5f) ? 0.9f : -0.9f), s.vel - shipFwd() * 14, s.boost ? vec3(0.55f, 0.8f, 1) : vec3(1, 0.65f, 0.35f), 0.3f, 0.3f, 0.3f, 0, true}); if (s.boost && s.speed > 300) for (int k = 0; k < 2; k++) { vec3 o = normalize(vec3(r.f(-1, 1), r.f(-1, 1), r.f(-1, 1))); parts.push_back({s.pos + shipFwd() * 60 + cross(o, shipFwd()) * r.f(8, 30), s.vel * 0.55f, {0.7f, 0.85f, 1}, 0.35f, 0.35f, 0.22f, 0, true}); }
    if (ni >= 0) { BodySpace& b = spaceBodies[(size_t)ni]; vec3 d = s.pos - b.pos; if (length(d) < b.radius * 1.3f) { vec3 n = normalize(d); float x = (atan2f(n.z, n.x) / TAU + 0.5f) * WSIZE, z = (asinf(clampf(n.y, -1, 1)) / (PI * 0.8f) + 0.5f) * WSIZE; fade = 1.2f; s.pitch = -0.62f; s.speed = 50; s.vel = {}; s.throttle = 0.7f; s.boost = false; enterPlanet(curSys, b.planet, {x, 285, z}, true); camFwd = shipFwd(); placeCard(planet.name, std::string(BIOME_NAME[planet.biome]) + " world" + (planet.hazard ? std::string(". ") + HAZARD_NAME[planet.hazard] : std::string())); camPos = s.pos - shipFwd() * 10; sfx(S_LAUNCH, 0.7f, 0.6f); } }
}

// ---- creatures ---------------------------------------------------------------------------------------------------
static float yawTo(vec3 toMob) { return atan2f(toMob.x, -toMob.z); }
void Game::spawnShade(vec3 near, float st, bool isRaid) {
    if (!foes) return; static Rng r(31); for (int t = 0; t < 14; t++) { float a = r.f(0, TAU), d = isRaid ? r.f(26, 38) : r.f(20, 36); vec3 p(wrapf(near.x + cosf(a) * d), 0, wrapf(near.z + sinf(a) * d)); int y = world.groundY(p.x, p.z); if (world.get((int)p.x, y, (int)p.z) == B_WATER || y >= WH - 4) continue; if (!isRaid) { bool lamp = false; for (int k = 0; k < 60 && !lamp; k++) lamp = world.get((int)p.x + k % 5 * 2 - 4, y + k / 20, (int)p.z + (k / 5) % 4 * 2 - 3) == B_LAMP; if (lamp) continue; }
        p.y = (float)y; Mob m; float q = r.f() * (1 + st * (foes == 1 ? 0.05f : 0.12f)); if (foes == 1 && playTime < 1500) q = std::min(q, 1.0f); /* no Brutes early on Gentle */ m.kind = q > 1.05f ? M_BRUTE : q > 0.70f ? M_WISP : M_CRAWLER; m.maxHp = m.hp = m.kind == M_BRUTE ? 90 : m.kind == M_WISP ? 22 : 26; if (foes == 1) m.maxHp = m.hp = m.hp * 0.5f; m.size = m.kind == M_BRUTE ? 2.3f : m.kind == M_WISP ? 0.8f : 1.0f; if (m.kind == M_WISP) p.y += 4; m.pos = p; m.raid = isRaid; m.cd = 1.5f; m.t = isRaid ? 0 : r.f(0, 9); mobs.push_back(m); burst(p + vec3(0, 0.6f, 0), {0.35f, 0.2f, 0.6f}, 14, 2.5f, 0.9f, 0.16f, true, -1); return; }
}
void Game::stepSpawns(float dt) {
    spawnT -= dt; if (spawnT > 0) return; spawnT = 1.4f; static Rng r(41); int fa = 0, sh = 0; for (auto& m : mobs) (m.kind == M_FAUNA ? fa : sh)++; vec3 c = pl.pos; if (aboard && ship.speed > 20) return;
    if (fa < 9 && !planet.fauna.empty()) { int s = r.i(0, (int)planet.fauna.size() - 1); const Species& S = planet.fauna[(size_t)s]; float a = r.f(0, TAU), d = r.f(26, 58); int n = S.plan == 2 || S.plan == 3 ? 1 : r.i(1, 3); for (int i = 0; i < n; i++) { vec3 p(wrapf(c.x + cosf(a) * d + i * 2), 0, wrapf(c.z + sinf(a) * d + i)); int y = world.groundY(p.x, p.z); if (y >= WH - 3 || world.get((int)p.x, y, (int)p.z) == B_WATER) continue; uint8_t g = world.get((int)p.x, y - 1, (int)p.z); if (!(BLOCKS[g].flags & BF_NATURAL) || g == B_LEAF || g == B_LEAF2) continue; Mob m; m.kind = M_FAUNA; m.species = s; m.size = S.size * r.f(0.8f, 1.15f); m.hp = m.maxHp = 14 + 16 * m.size; p.y = (float)y + (S.plan == 2 ? 3 : S.plan == 3 ? 9 : 0); m.pos = p; m.t = r.f(0, 9); m.yaw = r.f(0, TAU); mobs.push_back(m); } }
    float hs = stars[curSys].hush; bool lit = stars[curSys].lit, dark = hs >= 1 && !lit; bool night = daylight() < 0.25f; int cap = lit ? 0 : dark ? 4 + (int)(night ? 2 : 0) : night ? 2 + (int)(hs * 3) + std::min(1, cycle / 30) : 0; if (playTime < 600) cap = std::min(cap, 1); if (foes == 1) cap = std::min(2, (cap + 1) / 2); if (!foes) cap = 0; bool deep = pl.pos.y < world.groundY(pl.pos.x, pl.pos.z) - 7; // the surface hunt does not reach deep tunnels
    if (!aboard && !deep && sh < cap && r.chance(dark ? 0.24f : 0.15f)) spawnShade(c, 2 + hs * 8 + cycle * 0.05f, false);
    if (r.chance(0.12f) && fa) sfx(S_CHIRP, 0.25f, r.f(0.7f, 1.5f), r.f(-1, 1));
}
void Game::stepMobs(float dt) {
    static Rng r(55); bool day = daylight() > 0.45f, dark = stars[curSys].hush >= 1 && !stars[curSys].lit; int rp = raid.live ? raid.outpost : -1;
    for (auto& m : mobs) {
        m.t += dt; m.hurt = std::max(0.0f, m.hurt - dt); m.cd = std::max(0.0f, m.cd - dt); m.think -= dt; vec3 tp(wrapd(pl.pos.x - m.pos.x), pl.pos.y - m.pos.y, wrapd(pl.pos.z - m.pos.z)); float pd = length(tp);
        if (pd > (m.kind == M_FAUNA ? 95 : 64) && !m.raid) { m.dead = true; continue; } if (m.pos.y < -5) { m.dead = true; continue; }
        if (m.kind == M_FAUNA) {
            const Species& S = planet.fauna[(size_t)m.species]; bool fly = S.plan == 2 || S.plan == 3; float sp = S.plan == 3 ? 5 : S.plan == 2 ? 1.2f : 1.7f; if (S.temper == 0 && pd < 7 && !aboard) { m.flee = true; m.think = std::max(m.think, 2.0f); }
            if (m.think <= 0) { m.think = r.f(2, 6); m.flee = false; if (r.chance(0.35f) && S.plan != 3) m.target = {}; else { float a = r.f(0, TAU); m.target = vec3(cosf(a), 0, sinf(a)); } if (S.temper != 2) m.angry = false; }
            vec3 d = m.target; if (m.flee) { d = normalize(vec3(-tp.x, 0, -tp.z)); sp *= 3; } else if (m.angry && S.temper == 2 && pd < 26 && !aboard) { d = normalize(vec3(tp.x, 0, tp.z)); sp *= 2.8f; if (pd < 1.1f + m.size && m.cd <= 0) { pl.hitYaw = yawTo(tp * -1.0f); pl.hitT = 0; killer = S.name; hurtPlayer((4 + m.size * 3) * foeDmg(), "The wildlife objected."); m.cd = 1.3f; pl.vel += normalize(vec3(tp.x, 0.3f, tp.z)) * 5; } } else if (S.temper == 2 && pd < 5 && !aboard && foes == 2) m.angry = true; // only provoked animals fight back on Gentle
            if (dot(d, d) > 0.01f) { float want = atan2f(d.x, -d.z), df = fmodf(want - m.yaw + PI * 5, TAU) - PI; m.yaw += df * std::min(1.0f, 4 * dt); } vec3 f(sinf(m.yaw), 0, -cosf(m.yaw)); float mv = dot(d, d) > 0.01f ? sp : 0; m.vel.x = damp(m.vel.x, f.x * mv, 5, dt); m.vel.z = damp(m.vel.z, f.z * mv, 5, dt);
            if (fly) { float gy = (float)world.groundY(m.pos.x, m.pos.z), h = S.plan == 3 ? 10 + 3 * sinf(m.t * 0.4f) : 2.6f + sinf(m.t * 0.8f); if (gy < SEA + 1) gy = SEA + 1; m.vel.y = clampf((gy + h - m.pos.y) * 1.2f, -4, 4); } else { m.vel.y -= planet.gravity * dt; if (S.plan == 1 && m.ground && mv > 0) m.vel.y = 6.2f; if (world.get((int)floorf(m.pos.x), (int)floorf(m.pos.y + 0.4f), (int)floorf(m.pos.z)) == B_WATER) m.vel.y = 2.5f; }
            moveBox(m.pos, m.vel, 0.32f * m.size, 0.8f * m.size, dt, m.ground, true); continue;
        }
        // Shades
        if (day && !dark && !m.raid) { m.hp -= 9 * dt; if (r.chance(dt * 6)) burst(m.pos + vec3(0, m.size * 0.6f, 0), {0.8f, 0.6f, 1}, 2, 1.4f, 0.7f, 0.1f, true, -3); if (m.hp <= 0) { m.dead = true; continue; } }
        if (!m.flee && pd < 20 && !aboard) { m.flee = true; float side = sinf(atan2f(-tp.x, tp.z) - pl.yaw); sfx(S_GROWL, 0.9f, m.kind == M_BRUTE ? 0.6f : m.kind == M_WISP ? 1.7f : 1.1f, side); }
        vec3 goal = tp; bool onSpire = false, hunting = true; if (m.raid && rp >= 0) { ivec3 s = posts[(size_t)rp].spire; vec3 sd(wrapd(s.x + 0.5f - m.pos.x), s.y + 0.5f - m.pos.y, wrapd(s.z + 0.5f - m.pos.z)); if (aboard || pd > 9 || length(sd) < pd) { goal = sd; onSpire = true; } } else if (pd > (m.angry ? 40 : 26) || aboard) { goal = vec3(sinf(m.t * 0.3f), 0, cosf(m.t * 0.23f)) * 30.0f; hunting = false; } // wandering: this goal is a direction, never a target
        m.hunt = hunting && !onSpire; bool target = hunting || onSpire;
        float gl = length(goal); vec3 h = normalize(vec3(goal.x, 0, goal.z)); float slow = foes == 1 ? 0.78f : 1; for (auto& o : posts) if (o.sys == curSys && o.planet == curPlanet && o.kindled) for (auto& q : o.m) if (q.type == B_PYLON && hypotf(wrapd(q.p.x - m.pos.x), wrapd(q.p.z - m.pos.z)) < 12) slow = 0.45f;
        m.yaw = atan2f(h.x, -h.z);
        if (m.kind == M_WISP) { float keep = 9; vec3 v = h * ((gl > keep ? 3.6f : -1.5f) * slow); float gy = (float)world.groundY(m.pos.x, m.pos.z, (int)m.pos.y + 2); v.y = clampf(gy + 3.4f + sinf(m.t * 1.7f) - m.pos.y, -3, 3); m.vel = damp(m.vel, v, 3, dt); bool g = false; vec3 o = m.pos; moveBox(m.pos, m.vel, 0.3f, 0.7f, dt, g, false); if (hypotf(wrapd(o.x - m.pos.x), wrapd(o.z - m.pos.z)) < 0.2f * dt && gl > keep) m.pos.y += 3 * dt;
            if (target && gl < 16 && m.cd <= 0) m.think = std::max(0.0f, m.think) + 2 * dt; else m.think = 0; /* charges up, flashing, before it fires */
            if (m.think > 1.1f) { m.think = 0; vec3 from = m.pos + vec3(0, 0.4f, 0), to = goal + vec3(0, onSpire ? 0 : 0.9f, 0) - vec3(0, 0.4f, 0); float l = length(to); RayHit hit = world.raycast(from, to / l, l - 0.8f, false); m.cd = 2.1f; if (!hit.hit || onSpire) { beams.push_back({from, from + to, {0.65f, 0.35f, 1}, 0.18f, 0.03f}); sfx(S_LASER, 0.3f, 0.5f); if (onSpire) damageSpire(rp, 1.6f); else { pl.hitYaw = yawTo(tp * -1.0f); pl.hitT = 0; killer = "a Wisp"; hurtPlayer(6 * foeDmg(), "A Wisp found its mark."); } } } }
        else {
            float sp = (m.kind == M_BRUTE ? 2.5f : 4.3f) * slow; m.vel.x = damp(m.vel.x, h.x * sp, 7, dt); m.vel.z = damp(m.vel.z, h.z * sp, 7, dt); m.vel.y -= planet.gravity * dt; if (world.get((int)floorf(m.pos.x), (int)floorf(m.pos.y + 0.4f), (int)floorf(m.pos.z)) == B_WATER) m.vel.y = 3; vec3 o = m.pos; float hw = m.kind == M_BRUTE ? 0.62f : 0.36f, hh = m.kind == M_BRUTE ? 1.9f : 0.9f; moveBox(m.pos, m.vel, hw, hh, dt, m.ground, true);
            float moved = hypotf(wrapd(o.x - m.pos.x), wrapd(o.z - m.pos.z)); float reach = hw + 1.25f; if (moved < sp * dt * 0.3f && gl > reach) { m.stuck++; if (m.ground && m.stuck % 40 == 12) m.vel.y = sqrtf(2 * planet.gravity * 1.5f); if (m.stuck > 60 && m.cd <= 0) { m.cd = m.kind == M_BRUTE ? 0.7f : 1.3f; vec3 fr = m.pos + h * (hw + 0.5f); for (int y = 0; y <= (m.kind == M_BRUTE ? 2 : 1); y++) { ivec3 q{(int)floorf(fr.x), (int)floorf(m.pos.y + 0.2f) + y, (int)floorf(fr.z)}; uint8_t b = world.get(q.x, q.y, q.z); if (!isSolid(b) || b == B_SPIRE) continue; float power = m.kind == M_BRUTE ? 1.0f : 0.45f; if (BLOCKS[b].hard < 100 && r.chance(power / std::max(0.4f, BLOCKS[b].hard))) { breakBlock(q, false); break; } sfx(S_DIG, 0.3f, 0.6f); } } } else m.stuck = std::max(0, m.stuck - 2);
            bool in3 = target && gl < reach + (onSpire ? 0.6f : 0.35f) && fabsf(goal.y) < 2.6f; if (in3 && !onSpire) { vec3 from = m.pos + vec3(0, hh * 0.7f, 0), to = tp + vec3(0, 1.0f - hh * 0.7f, 0); float l = length(to); if (l > 0.3f && world.raycast(from, to / l, l, false).hit) in3 = false; } // no hitting through walls
            m.think = in3 ? std::max(0.0f, m.think) + 2 * dt : 0; // rears back for a moment before striking
            if (in3 && m.think > 0.45f && m.cd <= 0) { m.cd = m.kind == M_BRUTE ? 1.5f : 0.95f; if (onSpire) damageSpire(rp, m.kind == M_BRUTE ? 5.5f : 1.8f); else { pl.hitYaw = yawTo(tp * -1.0f); pl.hitT = 0; killer = m.kind == M_BRUTE ? "a Brute" : "a Crawler"; hurtPlayer((m.kind == M_BRUTE ? 16 : 6) * foeDmg(), "The Shades were faster."); pl.vel += h * (m.kind == M_BRUTE ? 9.0f : 4.0f) + vec3(0, 2, 0); } sfx(S_GROWL, 0.5f, m.kind == M_BRUTE ? 0.6f : 1.2f); }
        }
        if (r.chance(dt * 1.5f)) burst(m.pos + vec3(0, m.size * 0.4f, 0), {0.25f, 0.12f, 0.4f}, 1, 0.6f, 1.2f, 0.14f, true, -0.6f);
    }
    for (auto& m : mobs) if (m.dead && m.hp <= 0 && m.kind != M_FAUNA) {} mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.dead; }), mobs.end());
}

// ---- outposts and the Hush --------------------------------------------------------------------------------------------
int Game::postAt(int s, int p) const { for (size_t i = 0; i < posts.size(); i++) if (posts[i].sys == s && posts[i].planet == p) return (int)i; return -1; }
int Game::postNear(vec3 p, float R) const { int b = -1; for (size_t i = 0; i < posts.size(); i++) { auto& o = posts[i]; if (o.sys != curSys || o.planet != curPlanet) continue; float d = length(vec3(wrapd(o.spire.x - p.x), o.spire.y - p.y, wrapd(o.spire.z - p.z))); if (d < R) { R = d; b = (int)i; } } return b; }
void Game::refreshPost(Outpost& o) { o.supply = 2 + o.count(B_SOLAR) * (tech[TE_SOLAR] ? 5.0f : 3.0f); o.demand = o.count(B_EXTRACTOR) * 2.0f + o.count(B_REFINERY) * 2.0f + o.count(B_TURRET) * 1.0f + o.count(B_PYLON) * 2.0f; o.eff = o.demand > 0 ? std::min(1.0f, o.supply / o.demand) : 1; }
float Game::defence(const Outpost& o) const { return (o.count(B_TURRET) * 2.2f * (tech[TE_TURRET] ? 1.8f : 1) + o.count(B_PYLON) * 2.4f) * o.eff + 1.0f + (tech[TE_SPIRE] ? 4 : 0); }
bool Game::kindle(int i) {
    Outpost& o = posts[(size_t)i]; if (o.kindled) return false; StarSys& s = stars[o.sys]; int cost = s.core ? 0 : s.lit ? 4 : s.hush >= 1 ? 18 : 10; if (s.core) { if (!take(I_HEART, 1)) { toast("Only a Heartseed can kindle the Heart.", {1, 0.6f, 0.5f}); sfx(S_DENY); return false; } } else if (!take(I_EMBER, cost)) { toast("Kindling needs " + std::to_string(cost) + " Ember.", {1, 0.6f, 0.5f}); sfx(S_DENY); return false; }
    o.kindled = true; o.hp = o.maxHp; refreshPost(o); sfx(S_KINDLE); fade = 0.8f; shake = 0.4f; burst(vec3(o.spire.x + 0.5f, o.spire.y + 2.0f, o.spire.z + 0.5f), {1, 0.8f, 0.4f}, 80, 9, 1.6f, 0.16f, true, -1); if (s.core) { s.lit = true; won = 1; endT = 0; screen = UI_END; endText = "The Heart is lit. One by one, the dark stars remember."; return true; }
    if (!s.lit) { s.lit = true; s.hush = 0; stat[4]++; lumen += 50; toast(s.name + " is lit.  +50 Lumen", {1, 0.85f, 0.45f}); toast("The Vault now reaches every world here.", {0.75f, 0.92f, 1}); if (!everLit) { everLit = true; firstRaid = 600; } } else toast("Outpost linked to the Vault.", {1, 0.85f, 0.45f}); mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.kind != M_FAUNA; }), mobs.end()); return true;
}
void Game::damageSpire(int i, float d) { if (i < 0 || i >= (int)posts.size()) return; Outpost& o = posts[(size_t)i]; if (!o.kindled) return; bool there = !inSpace && o.sys == curSys && o.planet == curPlanet; if (there) d *= 0.4f; if (tech[TE_SPIRE]) d *= 0.5f; o.hp -= d; if (o.sys == curSys && o.planet == curPlanet) burst(vec3(o.spire.x + 0.5f, o.spire.y + 0.7f, o.spire.z + 0.5f), {1, 0.6f, 0.3f}, 3, 3, 0.5f, 0.08f, true); if (o.hp <= 0 && o.kindled) { o.kindled = false; o.hp = 0; bool other = false; for (auto& k : posts) other |= k.sys == o.sys && k.kindled; if (!other) { stars[o.sys].lit = false; stars[o.sys].hush = 0.45f; toast("The Hush took " + stars[o.sys].name + ". Rekindle its Spire.", {1, 0.4f, 0.35f}); } else toast(o.name + " has fallen.", {1, 0.4f, 0.35f}); sfx(S_DEATH); raid = Raid(); for (auto& m : mobs) m.raid = false; } }
void Game::startRaid(int i) { if (!foes) return; raid = Raid(); raid.active = true; raid.outpost = i; raid.eta = 95; raid.strength = (stat[4] <= 1 && stars[(size_t)posts[(size_t)i].sys].raids == 0 ? 1.8f : 3.0f) + cycle * 0.09f + litCount() * 0.35f; if (foes == 1) raid.strength *= 0.6f; raid.live = !inSpace && posts[(size_t)i].sys == curSys && posts[(size_t)i].planet == curPlanet; stars[posts[(size_t)i].sys].raids++; toast("The Hush is moving on " + stars[posts[(size_t)i].sys].name + ".", {1, 0.45f, 0.4f}); sfx(S_ALARM); }
void Game::resolveRaidAway() { Outpost& o = posts[(size_t)raid.outpost]; static Rng r(71); float def = defence(o), att = raid.strength * r.f(0.7f, 1.25f); if (def >= att) { lumen += 12; toast(o.name + " held.  +12 Lumen", {0.6f, 1, 0.7f}); raid = Raid(); } else { int i = raid.outpost; float d = 38 + 60 * (att - def) / std::max(1.0f, att); if (!o.m.empty() && r.chance(0.6f)) { size_t k = r.u() % o.m.size(); auto& e = saved[stars[o.sys].pseed[o.planet]][(o.m[k].p.z / CS) * NC + o.m[k].p.x / CS]; e[(uint16_t)Planet::idx(o.m[k].p.x % CS, o.m[k].p.y, o.m[k].p.z % CS)] = B_AIR; toast(o.name + " lost a " + BLOCKS[o.m[k].type].name + ".", {1, 0.6f, 0.45f}); o.m.erase(o.m.begin() + (long)k); refreshPost(o); } toast(o.name + " took damage in a raid.", {1, 0.6f, 0.45f}); raid = Raid(); damageSpire(i, d); } }
void Game::stepPosts(float dt) {
    for (size_t i = 0; i < posts.size(); i++) {
        Outpost& o = posts[i]; if (!o.kindled) continue; bool here = !inSpace && o.sys == curSys && o.planet == curPlanet; if (o.hp < o.maxHp && !(raid.active && raid.outpost == (int)i)) o.hp = std::min(o.maxHp, o.hp + 1.2f * dt); int biome = stars[o.sys].pbiome[o.planet]; float rate = dt * o.eff * (tech[TE_DRILL] ? 1.6f : 1);
        for (auto& m : o.m) {
            if (m.type == B_EXTRACTOR) { static const uint8_t R[3] = {I_FERRITE, I_COPPER, I_EMBER}; uint8_t it = m.mode < 3 ? R[m.mode] : (uint8_t)exoticOf(biome); m.cd += rate * (m.mode == 3 ? 0.022f : m.mode == 2 ? 0.10f : 0.16f); if (m.cd >= 1) { m.cd -= 1; vault[it] = std::min(9999, vault[it] + 1); if (here) burst(vec3(m.p.x + 0.5f, m.p.y + 1.1f, m.p.z + 0.5f), {1, 0.75f, 0.4f}, 3, 1.5f, 0.6f, 0.07f, true); } }
            else if (m.type == B_REFINERY) { m.cd += dt * o.eff * 0.12f; if (m.cd >= 1) { m.cd = 1; if (vault[I_FERRITE] >= 3) { vault[I_FERRITE] -= 3; vault[I_ALLOY]++; m.cd = 0; if (here) burst(vec3(m.p.x + 0.7f, m.p.y + 1.2f, m.p.z + 0.7f), {0.6f, 0.6f, 0.65f}, 4, 1, 1.4f, 0.16f, false, -2); } } }
            else if (m.type == B_PYLON && here && o.eff > 0.4f) { if (hypotf(wrapd(m.p.x - pl.pos.x), wrapd(m.p.z - pl.pos.z)) < 12) { pl.hp = std::min(100.0f, pl.hp + 5 * dt); pl.suit = std::min(100.0f, pl.suit + 14 * dt); } }
            else if (m.type == B_TURRET && here) { m.cd -= dt * std::max(0.25f, o.eff); vec3 c(m.p.x + 0.5f, m.p.y + 0.75f, m.p.z + 0.5f); int b = -1; float bd = 24; for (size_t k = 0; k < mobs.size(); k++) { Mob& q = mobs[k]; if (q.kind == M_FAUNA || q.dead) continue; vec3 d(wrapd(q.pos.x - c.x), q.pos.y + q.size * 0.5f - c.y, wrapd(q.pos.z - c.z)); float l = length(d); if (l < bd) { RayHit h = world.raycast(c + normalize(d) * 0.9f, normalize(d), std::max(0.1f, l - 1.6f), false); if (!h.hit) { bd = l; b = (int)k; } } } if (b >= 0) { Mob& q = mobs[(size_t)b]; vec3 d(wrapd(q.pos.x - c.x), q.pos.y + q.size * 0.5f - c.y, wrapd(q.pos.z - c.z)); m.yaw = atan2f(d.x, -d.z); m.pitch = asinf(d.y / length(d)); if (m.cd <= 0) { m.cd = 0.55f; q.hp -= 7 * (tech[TE_TURRET] ? 1.8f : 1); q.hurt = 0.1f; beams.push_back({c + normalize(d) * 0.8f, c + d, {1, 0.75f, 0.35f}, 0.09f, 0.05f}); sfx(S_TURRET, 0.3f); if (q.hp <= 0) { q.dead = true; stat[2]++; lumen++; burst(q.pos + vec3(0, 0.5f, 0), {0.5f, 0.3f, 0.8f}, 18, 4, 0.8f, 0.12f, true); } } } else m.yaw += dt * 0.5f; }
        }
    }
    if (raid.active) {
        if (raid.outpost >= (int)posts.size() || !posts[(size_t)raid.outpost].kindled) { raid = Raid(); return; } Outpost& o = posts[(size_t)raid.outpost]; bool here = !inSpace && o.sys == curSys && o.planet == curPlanet; raid.eta -= dt; if (raid.eta <= 0) {
            if (raid.wave == 0) { if (!here) { resolveRaidAway(); return; } raid.live = true; raid.wave = 1; raid.toSpawn = (int)(raid.strength + 1); sfx(S_ALARM); toast("They are here.", {1, 0.4f, 0.4f}); }
            if (!here) { resolveRaidAway(); return; } raid.spawnCd -= dt; int alive = 0; for (auto& m : mobs) alive += m.raid; if (raid.toSpawn > 0 && raid.spawnCd <= 0 && alive < 12) { raid.spawnCd = 1.3f; raid.toSpawn--; spawnShade(vec3((float)o.spire.x, (float)o.spire.y, (float)o.spire.z), raid.strength, true); } if (raid.toSpawn <= 0 && raid.eta < -150) for (auto& m : mobs) if (m.raid) { m.dead = true; alive = 0; } // whatever is left gives up
            for (auto& m : mobs) if (m.raid && !m.dead && m.t > 30 && hypotf(wrapd(m.pos.x - o.spire.x), wrapd(m.pos.z - o.spire.z)) > 24 && raid.eta > -140) { m.dead = true; raid.toSpawn++; } // lost ones come back closer
            if (raid.toSpawn <= 0 && alive == 0) { int rw = 20 + (int)raid.strength * 3; lumen += rw; toast("The raid is broken.  +" + std::to_string(rw) + " Lumen", {0.6f, 1, 0.7f}); sfx(S_KINDLE, 0.6f); raid = Raid(); for (auto& m : mobs) m.raid = false; } } }
}
void Game::stepHush(float dt) {
    cycleT += dt; if (firstRaid > 0) { bool armed = false; for (auto& o : posts) armed |= o.count(B_TURRET) > 0; firstRaid -= dt * (armed ? 1.6f : 1); if (firstRaid <= 0 && !raid.active) for (size_t i = 0; i < posts.size(); i++) if (posts[i].kindled) { startRaid((int)i); break; } } if (cycleT >= 60) { cycleT -= 60; hushStep(); }
}
void Game::hushStep() {
    cycle++; static Rng r(91); for (auto& s : stars) if (s.lit) lumen += 2; if (cycle < 14) return; std::vector<float> add(stars.size(), 0); for (size_t i = 0; i < stars.size(); i++) { StarSys& s = stars[i]; if (s.lit || s.source || s.hush >= 1) continue; float p = 0; for (int k : s.links) { if (stars[(size_t)k].hush >= 1 && !stars[(size_t)k].lit) p += 1; if (stars[(size_t)k].lit) p -= 0.35f; } add[i] = std::min(2.0f, std::max(0.0f, p)) * 0.030f; }
    for (size_t i = 0; i < stars.size(); i++) if (add[i] > 0) { float o = stars[i].hush; stars[i].hush = std::min(1.0f, o + add[i]); if (o < 1 && stars[i].hush >= 1 && stars[i].known) toast(stars[i].name + " has gone dark.", {0.8f, 0.55f, 0.9f}); }
    if (!raid.active && everLit && firstRaid <= 0) { std::vector<int> c; for (size_t i = 0; i < posts.size(); i++) if (posts[i].kindled) { bool edge = false; for (int k : stars[(size_t)posts[i].sys].links) edge |= stars[(size_t)k].hush >= 0.6f && !stars[(size_t)k].lit; if (edge || r.chance(0.25f)) c.push_back((int)i); } if (!c.empty() && r.chance(0.20f)) startRaid(c[r.u() % c.size()]); }
    if (everLit && litCount() == 0 && darkCount() >= (int)stars.size() * 8 / 10 && !won) { won = -1; screen = UI_END; endText = "The last light went out. Somewhere, someone will find your glyphs."; endT = 0; }
}

// ---- goals ------------------------------------------------------------------------------------------------------------------
Quest Game::quest() const {
    auto P = [](float a, float b) { return std::min(1.0f, a / b); }; bool post = !posts.empty(); int machines = 0, turrets = 0; for (auto& o : posts) { machines += o.count(B_EXTRACTOR); turrets += o.count(B_TURRET); } int kinds = 0; for (int i = 0; i < EXO_COUNT; i++) kinds += have((uint8_t)(I_EXO0 + i)) >= 5;
    if (won > 0) return {"The Heart is lit", "The galaxy is yours to wander.", -1};
    if (!ship.ok) { int al = have(I_ALLOY), ci = have(I_CIRCUIT); if (al < 4 && have(I_FERRITE) + al * 3 < 12) return {"Gather Ferrite", "Hold the left mouse button on rust-red ore. Press F to scan for it.", P(have(I_FERRITE) + al * 3.0f, 12)}; if (al < 4 && have(I_FIBER) + al * 2 < 8) return {"Gather Fiber", "Cut tufts, ferns and leaves.", P(have(I_FIBER) + al * 2.0f, 8)}; if (al < 4) return {"Make 4 Alloy", "Press Tab, then craft Alloy from ferrite and fiber.", P((float)al, 4)}; if (ci < 2 && have(I_COPPER) + ci * 2 < 4) return {"Gather Copper", "Green-streaked ore. It often sits near ferrite.", P(have(I_COPPER) + ci * 2.0f, 4)}; if (ci < 2) return {"Make 2 Circuits", "Press Tab. Each one takes 2 copper and 1 ember.", P((float)ci, 2)}; return {"Repair the ship", "Stand by your ship and press E.", -1}; }
    if (!everLit && !post) { if (count(B_SPIRE)) return {"Plant the Spire", "Pick open ground, then right-click to place it.", -1}; return {"Build a Spire", "Craft it from 4 Alloy, 2 Circuits and 6 Ember.", P((float)(std::min(4, have(I_ALLOY)) + std::min(2, have(I_CIRCUIT)) + std::min(6, have(I_EMBER))), 12)}; }
    if (!everLit) return {"Kindle this star", "Collect 10 Ember, then press E on the Spire.", P((float)have(I_EMBER), 10)};
    if (machines == 0 && stat[6] == 0) return {"Put the outpost to work", "Place an Extractor and a Solar Array near the Spire. Ore goes to the shared Vault.", -1};
    if (turrets == 0 && stat[6] == 0 && foes) return {"Prepare for a raid", "The Hush will come for this star. Build a Turret near the Spire.", -1};
    bool anyT = false; for (bool t : tech) anyT |= t; if (!anyT) return {"Spend your Lumen", "Press C to research. Scanning creatures and ruins earns more.", -1};
    if (stat[5] == 0) return {"Leave this world", "Craft a Launch Cell, board the ship with E, and climb.", -1};
    if (stat[6] == 0) { if (have(I_WARP)) return {"Jump to another star", "In open space, press M, pick a linked star and warp.", -1}; return {"Craft a Warp Cell", "2 Alloy, 2 Circuits and 3 of any exotic. Exotics hide deep underground.", P((float)std::min(3, have(I_ANYEXO)), 3)}; }
    if (litCount() < 3) return {"Hold the line", "Light 3 stars. Lit stars slow the Hush around them.", P((float)litCount(), 3)};
    if (!tech[TE_HEART]) return {"Learn the Heartseed", "Research Heartseed Theory in the Explorer branch.", P((float)lumen, (float)TECHS[TE_HEART].cost)};
    if (!have(I_HEART)) return {"Grow the Heartseed", "Bring 5 each of five different exotics. Each kind of world holds one.", P((float)kinds, 5)}; return {"Kindle the Heart", "Reach the core, plant a Spire there, and give it the Heartseed.", -1};
}

// ---- main step ----------------------------------------------------------------------------------------------------------------
void Game::tick(float dt, Input& in) {
    time += dt; if (!started) return; endT += dt; if (screen == UI_INTRO) { float p = introT; introT += dt; auto at = [&](float t) { return p < t && introT >= t; }; if (at(8.6f)) sfx(S_WARP, 0.8f, 0.6f); if (at(15.2f)) sfx(S_KINDLE, 0.8f); if (at(20.8f) || at(23.0f)) sfx(S_ALARM, 0.8f); if (at(23.4f)) sfx(S_LAUNCH, 1.3f, 0.7f); if (introT > 26.2f) endIntro(); world.update(pl.pos, viewDist); return; }
    if (screen == UI_PAUSE || screen == UI_TITLE || screen == UI_END || screen == UI_HELP) { if (!inSpace) world.update(aboard ? ship.pos : pl.pos, viewDist); return; } float was = tod; playTime += dt; pl.hurtT += dt; pl.hitT += dt; pl.safe = std::max(0.0f, pl.safe - dt); tod = fmodf(tod + dt / (tod < 0.5f ? 900.0f : 600.0f), 1.0f); // nights pass faster than days
    scanT = std::max(0.0f, scanT - dt);
    if (foes && !inSpace && !stars[(size_t)curSys].lit && planet.ready) { if (was < 0.49f && tod >= 0.49f) { toast("Night is falling. Shades wake under unlit stars.", {0.78f, 0.62f, 1}); sfx(S_GROWL, 0.35f, 0.7f); } if (was > 0.9f && tod < 0.1f) toast("Dawn. The Shades burn off.", {1, 0.88f, 0.6f}); }
    if (inSpace) stepSpace(dt, in); else if (aboard) stepShip(dt, in); else stepPlayer(dt, in);
    if (!inSpace) { world.update(aboard ? ship.pos : pl.pos, viewDist); stepSpawns(dt); stepMobs(dt); stormT -= dt; if (stormT <= 0) { stormOn = !stormOn && planet.weather; stormT = stormOn ? 45 : 170 + 90 * h01(hash32((uint32_t)playTime)); if (stormOn) { static const char* S[6] = {"", "Rain is coming in.", "A blizzard is coming in.", "Ash is falling.", "A spore bloom is drifting in.", "A sandstorm is coming in."}; toast(S[planet.weather], {0.8f, 0.85f, 1}); } } storm = approach(storm, stormOn ? 1.0f : 0.0f, dt * 0.12f);
        for (auto& p : planet.pois) if (fabsf(wrapd(p.x - pl.pos.x)) < 12 && fabsf(wrapd(p.z - pl.pos.z)) < 12 && fabsf(p.y - pl.pos.y) < 16 && !aboard) discover(hash3(p.x, p.type, p.z, planet.seed), "Place", std::string(POI_NAME[p.type]) + " on " + planet.name, p.type == POI_DEADSPIRE ? "A Spire someone else raised. It can be repaired." : p.type == POI_GROVE ? "Ember grows here like weeds." : p.type == POI_WRECK ? "They did not make it. Their cargo did." : p.type == POI_MONOLITH ? "It was here before the ground was." : "Glyphs, and a cache.", 20); }
    stepTutorial(dt, in);
    if (tut >= TUT_N) {
        if (foes && !inSpace && !aboard && !stars[(size_t)curSys].lit && tod > 0.5f && tod < 0.9f) tip(TIP_NIGHT, "Shades are awake", "Red arrows point at anything hunting you. Hold the left button on a Shade to burn it, or dig in until dawn.");
        if (!inSpace && planet.hazard && pl.suit < 80 && !aboard) tip(TIP_HAZARD, "This world drains your suit", "A roof, a cave, your ship or a kindled Spire gives it time to recover. When it runs out, your health goes next.");
        if (!posts.empty() && !everLit) tip(TIP_SPIRE, "You founded an outpost", "Machines within 26 blocks of the Spire join it. First, press E on the Spire and feed it 10 Ember.");
        if (everLit) tip(TIP_KINDLED, "The star is lit", "Shades stay away while it burns, and every world here now shares one Vault. Extractors fill it even when you leave.");
        if (raid.active) tip(TIP_RAID, "A raid is on its way", "Stand by the Spire and fight, or leave and let your turrets, pylons and power decide it.");
        if (aboard && !inSpace) tip(TIP_FLY, "You are flying", "The mouse steers and W sets the throttle. Hold Shift for speed. Press E to land, or climb past 350 m to reach space.");
        if (inSpace) tip(TIP_SPACE, "Open space", "Hold Shift to pulse. Fly straight at a planet to enter it. Press M for the star map, where a Warp Cell takes you to another star.");
        if (lumen >= 45 && everLit) tip(TIP_RESEARCH, "You have Lumen to spend", "Press C to research better tools, machines and defences.");
    }
    stepPosts(dt); stepHush(dt); stepFx(dt); autosave += dt; if (autosave > 90) { autosave = 0; save(); }
}
