// Exploring and company: the planet map, waypoints, companions, waystations, gear, doors and bunks.
#include <algorithm>
#include "game.h"

const char* GEAR_NAME[GEAR_N] = {"Feather Boots", "Long Lens", "Quiet Cloak"};
const char* GEAR_TEXT[GEAR_N] = {"You never take fall damage again.", "Mine and build from half as far again.", "Shades notice you at half the distance."};
const int GEAR_COST[GEAR_N] = {40, 60, 70};

// ---- the planet map --------------------------------------------------------------------------------------------
void Game::reveal(vec3 at, float r) {
    auto& s = seen[planet.seed]; int cx = (int)(wrapf(at.x) / CS), cz = (int)(wrapf(at.z) / CS), R = (int)ceilf(r / CS);
    for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (x * x + z * z <= R * R) { int k = ((cz + z) & (NC - 1)) * NC + ((cx + x) & (NC - 1)); uint8_t bit = (uint8_t)(1 << (k & 7)); if (!(s[(size_t)k >> 3] & bit)) { s[(size_t)k >> 3] |= bit; mapDirty = true; } }
}
bool Game::isSeen(float x, float z) const { auto i = seen.find(planet.seed); if (i == seen.end()) return false; int k = (int)(wrapf(z) / CS) * NC + (int)(wrapf(x) / CS); return i->second[(size_t)k >> 3] >> (k & 7) & 1; }
void Game::paintMap() { // one pixel is 4 blocks; hills are lit from the north-west, unseen ground stays dark
    std::vector<uint8_t> px(256 * 256 * 4); auto hm = [&](int x, int z) { return planet.hm[(size_t)((z & 255) * 256 + (x & 255))]; };
    for (int z = 0; z < 256; z++) for (int x = 0; x < 256; x++) {
        float h = hm(x, z); vec3 c; if (isSeen(x * 4.0f, z * 4.0f)) { c = planet.mapColor(x * 4.0f, z * 4.0f, h); if (h > SEA) { float l = clampf(1 + ((h - hm(x - 1, z)) + (h - hm(x, z - 1))) * 0.07f, 0.55f, 1.45f); c = c * l; } int band = (int)(h / 8); if (h > SEA && (band != (int)(hm(x + 1, z) / 8) || band != (int)(hm(x, z + 1) / 8))) c = c * 0.86f; }
        else { bool edge = isSeen(x * 4.0f + 4, z * 4.0f) || isSeen(x * 4.0f - 4, z * 4.0f) || isSeen(x * 4.0f, z * 4.0f + 4) || isSeen(x * 4.0f, z * 4.0f - 4); c = edge ? vec3(0.20f, 0.24f, 0.34f) : vec3(0.050f, 0.060f, 0.095f) * (((x + z) & 7) < 2 ? 1.5f : 1.0f); }
        uint8_t* p = &px[(size_t)(z * 256 + x) * 4]; p[0] = (uint8_t)(sat(c.x) * 255); p[1] = (uint8_t)(sat(c.y) * 255); p[2] = (uint8_t)(sat(c.z) * 255); p[3] = 255;
    }
    gfx::setUITex(2, 256, 256, px.data()); mapFor = planet.seed; mapDirty = false;
}
void Game::stepExplore(float dt) {
    exploreT -= dt; vec3 me = aboard ? ship.pos : pl.pos; if (exploreT <= 0) { exploreT = 0.5f; reveal(me, aboard ? 170.0f : 96.0f); }
    if (wayOn && wayWorld == planet.seed && !aboard && hypotf(wrapd(way.x - me.x), wrapd(way.z - me.z)) < 7) { wayOn = false; toast("You reached your waypoint.", {1, 1, 1}); sfx(S_DISCOVER, 0.5f); }
    if (tut >= TUT_N && !aboard) for (auto& p : planet.pois) if (p.type == POI_POST && fabsf(wrapd(p.x - me.x)) < 55 && fabsf(wrapd(p.z - me.z)) < 55) tip(TIP_TRADER, "A waystation", "Look for the blue lamps. The Keeper trades ore for Lumen, exotics from other worlds, and gear. Press E at the counter.");
}

// ---- companions --------------------------------------------------------------------------------------------------
int Game::petTarget() const { // the creature in front of you, close enough to touch
    vec3 e = eyePos(), d = look(); int best = -1; float bk = 0.80f;
    for (size_t i = 0; i < mobs.size(); i++) { const Mob& m = mobs[i]; if (m.kind != M_FAUNA || m.dead || m.angry) continue; vec3 c(wrapd(m.pos.x - e.x), m.pos.y + m.size * 0.5f - e.y, wrapd(m.pos.z - e.z)); float l = length(c); if (l > 3.4f + m.size * 0.5f || l < 0.01f) continue; float k = dot(c / l, d); if (k > bk) { bk = k; best = (int)i; } } return best;
}
void Game::befriend(int i) {
    if (count(I_FIBER) < 3) { toast("It wants 3 Fiber.", {1, 0.75f, 0.5f}); sfx(S_DENY); return; } take(I_FIBER, 3); Mob& m = mobs[(size_t)i]; const Species S = planet.fauna[(size_t)m.species]; for (auto& o : mobs) if (o.pet) o.dead = true; // one companion at a time
    petHave = true; petSeed = planet.seed; petBiome = planet.biome; petKind = m.species; petSize = m.size; petSp = S; m.pet = true; m.flee = m.angry = false; m.hp = m.maxHp = 60; burst(m.pos + vec3(0, m.size, 0), {1, 0.55f, 0.65f}, 26, 2.6f, 1.2f, 0.12f, true, -1.5f); sfx(S_CHIRP, 1, 1.2f); sfx(S_DISCOVER, 0.7f);
    toast(S.name + " is your companion now. Press E on it to ride.", {1, 0.80f, 0.85f}); discover(0xE3000000u ^ hash2((int)planet.seed, m.species, 9), "Companion", S.name, "It chose to come with you.", 25);
}
void Game::stepPets(float dt) {
    int k = -1; for (size_t i = 0; i < mobs.size(); i++) if (mobs[i].pet && !mobs[i].dead) k = (int)i; if (!petHave || aboard || inSpace) { riding = false; rideY = 0; if (k >= 0) mobs.erase(mobs.begin() + k); return; } // it travels in the hold
    if (k < 0) { Mob m; m.kind = M_FAUNA; m.pet = true; m.size = petSize; m.hp = m.maxHp = 60; vec3 r(cosf(pl.yaw), 0, sinf(pl.yaw)), f(sinf(pl.yaw), 0, -cosf(pl.yaw)); vec3 p = pl.pos + r * 1.8f + f * 1.6f; m.pos = {wrapf(p.x), 0, wrapf(p.z)}; m.pos.y = (float)world.groundY(m.pos.x, m.pos.z, (int)pl.pos.y + 3); m.yaw = pl.yaw; mobs.push_back(m); }
    static const float TOP[5] = {1.05f, 0.95f, 1.12f, 0.45f, 0.56f}; float want = 0; if (riding) { want = std::max(0.25f, TOP[petSp.plan] * std::max(petSize, 1.45f) + 1.05f - pl.eye); RayHit h = world.raycast(pl.pos + vec3(0, pl.eye, 0), vec3(0, 1, 0), want + 0.3f, false); if (h.hit) want = std::max(0.0f, h.dist - 0.3f); } rideY = damp(rideY, want, 9, dt); if (!riding && rideY < 0.01f) rideY = 0;
}
void Game::stepPet(Mob& m, float dt) {
    const Species& S = petSp; bool fly = S.plan == 2 || S.plan == 3; m.hp = m.maxHp; m.flee = m.angry = false; m.t += 0;
    if (riding) { m.size = damp(m.size, std::max(petSize, 1.45f), 6, dt); m.pos = pl.pos; m.yaw = pl.yaw; m.vel = pl.vel; m.ground = pl.ground; return; } m.size = damp(m.size, petSize, 3, dt);
    vec3 tp(wrapd(pl.pos.x - m.pos.x), pl.pos.y - m.pos.y, wrapd(pl.pos.z - m.pos.z)); float pd = length(tp);
    if (pd > 40 || m.pos.y < 1 || m.stuck > 90) { vec3 r(cosf(pl.yaw), 0, sinf(pl.yaw)); vec3 p = pl.pos + r * 1.8f; m.pos = {wrapf(p.x), 0, wrapf(p.z)}; m.pos.y = (float)world.groundY(m.pos.x, m.pos.z, (int)pl.pos.y + 3); if (fabsf(m.pos.y - pl.pos.y) > 6) m.pos = pl.pos; m.vel = {}; m.stuck = 0; return; }
    Mob* foe = nullptr; float fd = 14; for (auto& o : mobs) if (o.kind != M_FAUNA && !o.dead) { float d = length(vec3(wrapd(o.pos.x - pl.pos.x), o.pos.y - pl.pos.y, wrapd(o.pos.z - pl.pos.z))); if (d < fd) { fd = d; foe = &o; } }
    vec3 goal = tp; float keep = 3.0f + m.size * 0.4f, sp = pd > 9 ? 9.0f : 4.6f;
    if (foe) { goal = vec3(wrapd(foe->pos.x - m.pos.x), foe->pos.y - m.pos.y, wrapd(foe->pos.z - m.pos.z)); keep = 0.8f + foe->size * 0.5f; sp = 7.5f; if (length(goal) < keep + 1.2f && m.cd <= 0) { m.cd = 0.7f; foe->hp -= 9; foe->hurt = 0.15f; foe->vel += normalize(vec3(goal.x, 0.3f, goal.z)) * 4; burst(foe->pos + vec3(0, foe->size * 0.5f, 0), {1, 0.8f, 0.5f}, 6, 3, 0.4f, 0.08f, true); sfx(S_CHIRP, 0.6f, 0.7f); if (foe->hp <= 0) { foe->dead = true; burst(foe->pos + vec3(0, foe->size * 0.5f, 0), {0.5f, 0.3f, 0.8f}, 26, 5, 0.9f, 0.14f, true); stat[2]++; lumen++; give(I_EMBER, 1); sfx(S_BREAK, 0.7f, 0.7f); } } }
    float gl = hypotf(goal.x, goal.z); vec3 h = gl > 0.05f ? vec3(goal.x / gl, 0, goal.z / gl) : vec3(0); float mv = gl > keep ? sp : 0; if (gl > 0.4f) { float df = fmodf(atan2f(h.x, -h.z) - m.yaw + PI * 5, TAU) - PI; m.yaw += df * std::min(1.0f, 7 * dt); }
    m.vel.x = damp(m.vel.x, h.x * mv, 7, dt); m.vel.z = damp(m.vel.z, h.z * mv, 7, dt);
    if (fly) { float up = (foe ? foe->pos.y + 0.4f : pl.pos.y + (S.plan == 3 ? 2.4f : 1.0f)) + 0.35f * sinf(m.t * 1.3f); m.vel.y = clampf((up - m.pos.y) * 2.2f, -7, 7); } else { m.vel.y -= planet.gravity * dt; if (S.plan == 1 && m.ground && mv > 0) m.vel.y = 6.0f; if (world.get((int)floorf(m.pos.x), (int)floorf(m.pos.y + 0.4f), (int)floorf(m.pos.z)) == B_WATER) m.vel.y = 3; }
    vec3 o = m.pos; float bs = std::min(m.size, 1.15f); moveBox(m.pos, m.vel, 0.30f * bs, 0.8f * bs, dt, m.ground, true); if (docked()) keepOut(m.pos, dt); if (mv > 0 && hypotf(wrapd(o.x - m.pos.x), wrapd(o.z - m.pos.z)) < mv * dt * 0.2f) { m.stuck++; if (m.ground && m.stuck % 25 == 10) m.vel.y = sqrtf(2 * planet.gravity * 2.4f); } else m.stuck = std::max(0, m.stuck - 2);
}

// ---- doors, bunks, counters and creatures: everything E does that is not a machine -------------------------------------
bool Game::useExtras(const RayHit& h) {
    uint8_t b = h.hit ? h.block : 0;
    if (isDoor(b)) { bool open = isOpenDoor(b); uint8_t to = b == B_DOOR ? B_DOOR_O : b == B_DOOR_O ? B_DOOR : b == B_DOORZ ? B_DOORZ_O : B_DOORZ; ivec3 q = h.p; for (int k = -1; k <= 1; k++) if (world.get(q.x, q.y + k, q.z) == b && (!open || fabsf(wrapd(q.x + 0.5f - pl.pos.x)) > 0.75f || fabsf(wrapd(q.z + 0.5f - pl.pos.z)) > 0.75f)) world.set(q.x, q.y + k, q.z, to); sfx(S_PLACE, 0.6f, open ? 0.7f : 0.9f); return true; }
    if (b == B_BUNK) { sleepAt(h.p); return true; }
    if (b == B_BAY) { OwnBase* o = hereBase(); int n = o ? o->bays : 0; toast(std::to_string(n) + (n == 1 ? " bay brings" : " bays bring") + " about " + std::to_string(std::min(n, 12) * 6) + " ore a minute to the Vault. Twelve bays is the most one base can run.", {0.7f, 0.95f, 1}); sfx(S_CLICK); return true; }
    if (b == B_TRADER && docked()) { for (auto& q : planet.spots) if (q.p == ivec3{wrapi(h.p.x), h.p.y, wrapi(h.p.z)}) { if (q.kind == SPOT_BAR) { if (mealT > 540) toast("You could not eat another thing."); else if (lumen < 6 && !creative) { toast("A hot meal is 6 Lumen.", {1, 0.7f, 0.5f}); sfx(S_DENY); } else { if (!creative) lumen -= 6; mealT = 600; pl.hp = 100; toast("Hot stew. For ten minutes you run faster and heal faster.", {1, 0.85f, 0.6f}); sfx(S_PICK, 1, 0.7f); } return true; } tradePoi = q.kind == SPOT_ERRANDS ? 1 : 0; screen = q.kind == SPOT_SHIPS ? UI_SHIP : UI_TRADE; sfx(S_CLICK); } return true; }
    if (b == B_TRADER) { tradePoi = -1; for (size_t i = 0; i < planet.pois.size(); i++) { auto& p = planet.pois[i]; if (p.type == POI_POST && fabsf(wrapd(p.x - pl.pos.x)) < 12 && fabsf(wrapd(p.z - pl.pos.z)) < 12) tradePoi = (int)i; } if (tradePoi >= 0) { screen = UI_TRADE; sfx(S_CLICK); } return true; }
    if (!isUsable(b)) { int who = personNear(); if (who >= 0) { talkTo(who); return true; } }
    if (isUsable(b)) return false; bool byShip = ship.sys == curSys && ship.planet == curPlanet && length(vec3(wrapd(ship.pos.x - pl.pos.x), ship.pos.y - pl.pos.y, wrapd(ship.pos.z - pl.pos.z))) < 6.5f;
    if (riding) { riding = false; vec3 r(cosf(pl.yaw), 0, sinf(pl.yaw)); (void)r; sfx(S_LAND, 0.3f); return !byShip; }
    int k = petTarget(); if (k < 0) return false; Mob& m = mobs[(size_t)k]; if (m.pet) { riding = true; sfx(S_CHIRP, 0.8f); toast("Riding. Press E to get down.", {1, 0.85f, 0.7f}); return true; } if (!luring()) return false; befriend(k); return true;
}
void Game::sleepAt(ivec3 p) {
    homeSet = true; homeSys = curSys; homePlanet = curPlanet; homePos = vec3(p.x + 0.5f, p.y + 1.0f, p.z + 0.5f); for (auto& m : mobs) if (m.kind != M_FAUNA && (m.hunt || m.raid) && length(vec3(wrapd(m.pos.x - pl.pos.x), m.pos.y - pl.pos.y, wrapd(m.pos.z - pl.pos.z))) < 24) { toast("Not with a Shade this close.", {1, 0.6f, 0.5f}); sfx(S_DENY); return; }
    if (docked()) { tod = 0.02f; fade = 1.4f; pl.hp = pl.suit = 100; toast("Rested. It is morning on the worlds below.", {1, 0.9f, 0.65f}); save(); return; }
    if (tod < 0.44f || tod > 0.96f) { toast("You will wake here if you fall. Come back after sunset to sleep.", {0.8f, 0.9f, 1}); sfx(S_CLICK); return; }
    tod = 0.02f; fade = 1.6f; pl.hp = pl.suit = 100; mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.kind != M_FAUNA && !m.raid; }), mobs.end()); toast("Morning. You slept well.", {1, 0.9f, 0.65f}); sfx(S_KINDLE, 0.3f); save();
}

// ---- waystations -----------------------------------------------------------------------------------------------------
std::string Game::postName(int poi) const { if (docked()) return planet.name + (poi ? ": contracts" : ": market"); return makeName(hash3((int)planet.seed, poi, 5, 0x57A), 1) + " Waystation"; }
std::vector<Offer> Game::offers(int poi) const { // new goods every fifteen minutes
    std::vector<Offer> v; Rng r(hash3((int)planet.seed, poi, (int)(playTime / 900), 0x7A)); uint8_t ex = (uint8_t)planet.exotic; auto other = [&] { uint8_t e = ex; while (e == ex) e = (uint8_t)(I_EXO0 + r.i(0, 7)); return e; }; auto sell = [&](uint8_t a, int n, int g) { Offer o; o.a = a; o.an = n; o.gain = g; v.push_back(o); }; auto swap = [&](uint8_t a, int n, uint8_t b, int m) { Offer o; o.a = a; o.an = n; o.b = b; o.bn = m; v.push_back(o); };
    static const int S[4][3] = {{I_FERRITE, 20, 10}, {I_COPPER, 16, 12}, {I_EMBER, 12, 14}, {I_FIBER, 24, 8}}; int s = r.i(0, 3), t = (s + 1 + r.i(0, 2)) % 4; Offer hot; if (docked() && !poi) { hot = wantedAt(curSys); v.push_back(hot); } if (S[s][0] != hot.a) sell((uint8_t)S[s][0], S[s][1], S[s][2]); if (S[t][0] != hot.a) sell((uint8_t)S[t][0], S[t][1], S[t][2]); sell(ex, 3, 24);
    uint8_t e1 = other(), e2 = other(); swap(ex, 2, e1, 1); if (e2 != e1) swap(ex, 4, e2, 3);
    static const int G[6][4] = {{I_COPPER, 8, I_CELL, 1}, {I_ALLOY, 8, I_WARP, 1}, {I_FIBER, 10, I_MEDGEL, 2}, {I_COPPER, 10, I_CIRCUIT, 3}, {I_FERRITE, 12, I_ALLOY, 4}, {I_FERRITE, 8, I_EMBER, 6}}; int g = r.i(0, 5), h = (g + 1 + r.i(0, 4)) % 6; swap((uint8_t)G[g][0], G[g][1], (uint8_t)G[g][2], G[g][3]); swap((uint8_t)G[h][0], G[h][1], (uint8_t)G[h][2], G[h][3]);
    int k = (int)(hash3((int)planet.seed, poi, 0, 0x6E) % GEAR_N); for (int i = 0; i < GEAR_N && owns(k); i++) k = (k + 1) % GEAR_N; if (!owns(k)) { Offer o; o.cost = GEAR_COST[k]; o.gear = k + 1; v.push_back(o); } if (docked() && poi == 1 && foes) { Offer o; o.cost = 60; o.gear = 10; v.push_back(o); } if (!docked() && !charted()) { Offer o; o.cost = 15; o.gear = 9; v.push_back(o); } return v;
}
bool Game::trade(int poi, int i) {
    auto v = offers(poi); if (i < 0 || i >= (int)v.size()) return false; const Offer o = v[(size_t)i]; uint32_t key = hash3((int)planet.seed, poi * 64 + i, (int)(playTime / 900), 0x50); if (o.cost && lumen < o.cost) { sfx(S_DENY); return false; } if (o.a && have(o.a) < o.an) { sfx(S_DENY); return false; } if (!o.gear && sold[key] >= 3) { sfx(S_DENY); return false; }
    if (o.a) take(o.a, o.an); lumen += o.gain - o.cost; if (o.b) give(o.b, o.bn); if (!o.gear) sold[key]++; if (o.gain) toast(std::to_string(o.gain) + " Lumen earned.", {0.55f, 0.9f, 1});
    if (o.gear == 10) { discovered[0xE8000000u] += 1; toast("A patrol is standing by. They will meet the next raid for you.", {0.8f, 0.95f, 1}); sfx(S_CRAFT, 0.8f); return true; }
    if (o.gear == 9) { discovered[hash2((int)planet.seed, 77, 0xC4A27)] = 1; toast("Every landmark on " + planet.name + " is on your map. Press N.", {0.8f, 0.95f, 1}); } else if (o.gear) { discovered[0xE2000000u + (uint32_t)(o.gear - 1)] = 1; toast(std::string(GEAR_NAME[o.gear - 1]) + ". " + GEAR_TEXT[o.gear - 1], {1, 0.85f, 0.5f}); sfx(S_KINDLE, 0.4f); } sfx(S_CRAFT, 0.8f); return true;
}

// ---- errands: the Keeper always has something that needs doing ---------------------------------------------------------
Errand Game::jobAt(int poi) const {
    Errand j; if (poi < 0 || poi >= (int)planet.pois.size()) return j; const Poi& me = planet.pois[(size_t)poi]; int day = (int)(playTime / 900); Rng r(hash3((int)planet.seed, poi, day, 0x10B)); j.poi = poi; j.world = planet.seed; j.gift = (uint8_t)(I_EXO0 + r.i(0, 7)); j.giftN = r.i(1, 2); int k = r.i(0, foes ? 9 : 7); if (docked() && poi == 1) { // contracts run between bases
        const StarSys& s = stars[(size_t)curSys]; int c = r.i(0, 3); j.giftN = r.i(2, 3); if (c == 0 && !s.links.empty()) { j.kind = 5; j.target = s.links[(size_t)r.i(0, (int)s.links.size() - 1)]; j.lumen = 90; return j; } if (c == 1) { std::vector<int> un; for (int i = 0; i < s.nPlanets; i++) if (!discovered.count(s.pseed[i])) un.push_back(i); if (!un.empty()) { j.kind = 7; j.target = un[(size_t)r.i(0, (int)un.size() - 1)]; j.n = curSys; j.world = s.pseed[j.target]; j.lumen = 45; return j; } } j.kind = 6; j.n = r.i(3, 6); j.lumen = 14 * j.n; return j; }
   
    if (k < 5) { float bd = 1e9f; for (size_t i = 0; i < planet.pois.size(); i++) { auto& p = planet.pois[i]; if (p.type == POI_POST || discovered.count(hash3(p.x, p.type, p.z, planet.seed))) continue; float d = hypotf(wrapd(p.x - me.x), wrapd(p.z - me.z)) * (0.7f + 0.6f * h01(hash3((int)i, day, poi, 5))); if (d < bd) { bd = d; j.target = (int)i; } } if (j.target >= 0) { auto& p = planet.pois[(size_t)j.target]; j.kind = 2; j.at = vec3(p.x + 0.5f, (float)p.y + 1, p.z + 0.5f); j.lumen = 14 + (int)(hypotf(wrapd(p.x - me.x), wrapd(p.z - me.z)) / 14); return j; } }
    if (k < 7) { j.kind = 3; j.n = 2; j.lumen = 22; return j; } if (k >= 8 && foes) { j.kind = 4; j.n = 3; j.lumen = 26; return j; } static const int B[4][3] = {{I_COPPER, 14, 18}, {I_FERRITE, 18, 18}, {I_EMBER, 12, 20}, {I_ALLOY, 5, 24}}; int b = r.i(0, 3); j.kind = 1; j.item = (uint8_t)B[b][0]; j.n = B[b][1]; j.lumen = B[b][2]; return j;
}
std::string Game::jobText(const Errand& j) const {
    switch (j.kind) { case 1: return "Deliver " + std::to_string(j.n) + " " + itemName(j.item); case 2: return "Visit the " + std::string(j.world == planet.seed && j.target >= 0 && j.target < (int)planet.pois.size() ? POI_NAME[planet.pois[(size_t)j.target].type] : "landmark") + (j.world == planet.seed && !inSpace ? ", " + std::to_string((int)hypotf(wrapd(j.at.x - (aboard ? ship.pos : pl.pos).x), wrapd(j.at.z - (aboard ? ship.pos : pl.pos).z))) + " m" : " you were sent to"); case 3: return "Scan " + std::to_string(j.n) + " new creatures (look at one, press F), " + std::to_string(std::max(0, std::min(j.n, creaturesKnown() - j.base))) + " done"; case 5: return "Carry a parcel to the base at " + stars[(size_t)j.target].name; case 6: return "Crack " + std::to_string(j.n) + " asteroids, " + std::to_string(std::max(0, std::min(j.n, cracked() - j.base))) + " done"; case 7: return "Set foot on " + stars[(size_t)j.n].pname[j.target]; case 4: return "Burn " + std::to_string(j.n) + " Shades, " + std::to_string(std::max(0, std::min(j.n, stat[2] - j.base))) + " done"; default: return ""; }
}
bool Game::jobReady() const { switch (job.kind) { case 1: return have(job.item) >= job.n; case 2: return !inSpace && !aboard && planet.seed == job.world && hypotf(wrapd(job.at.x - pl.pos.x), wrapd(job.at.z - pl.pos.z)) < 11; case 3: return creaturesKnown() - job.base >= job.n; case 4: return stat[2] - job.base >= job.n; case 5: return docked() && curSys == job.target; case 6: return cracked() - job.base >= job.n; case 7: return !inSpace && !aboard && discovered.count(job.world) > 0 && !docked(); default: return false; } }
void Game::finishJob() { if (!job.kind) return; if (job.kind == 1) take(job.item, job.n); Errand j = job; job = Errand(); lumen += j.lumen; toast("Errand done. " + std::to_string(j.lumen) + " Lumen earned.", {0.6f, 1, 0.75f}); give(j.gift, j.giftN); sfx(S_KINDLE, 0.45f); if (wayOn && j.kind == 2) wayOn = false; }
void Game::stepJob() { if (job.kind > 1 && jobReady()) finishJob(); }

// ---- fallen stars --------------------------------------------------------------------------------------------------------
void Game::stepFallen(float dt) {
    if (fallT > 0) {
        fallT -= dt; vec3 p = fallPos(); static Rng q(5); for (int i = 0; i < 3; i++) parts.push_back({p + vec3(q.f(-1, 1), q.f(-1, 1), q.f(-1, 1)), vec3(q.f(-2, 2), q.f(1, 5), q.f(-2, 2)), {0.75f, 0.90f, 1.0f}, 1.6f, 1.6f, 0.55f, 0, true}); if (fallT > 0) return;
        ivec3 c{(int)floorf(fallAt.x), (int)fallAt.y, (int)floorf(fallAt.z)}; for (int y = -3; y <= 3; y++) for (int z = -4; z <= 4; z++) for (int x = -4; x <= 4; x++) { float d = sqrtf((float)(x * x + z * z) + y * y * 1.7f); uint8_t b = world.get(c.x + x, c.y + y, c.z + z); if (d < 3.7f && b != B_AIR && b != B_BEDROCK && BLOCKS[b].hard < 100 && !isMachine(b)) world.set(c.x + x, c.y + y, c.z + z, B_AIR); }
        for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) { int gy = world.groundY((float)(c.x + x) + 0.5f, (float)(c.z + z) + 0.5f, c.y + 1); int h = x * x + z * z <= 1 ? 2 : x * x + z * z <= 4 && (hash3(x, z, c.x, 7) & 1) ? 1 : 0; for (int k = 0; k < h; k++) world.set(c.x + x, gy + k, c.z + z, x == 0 && z == 0 ? B_GEODE : (k + x + z) & 1 ? B_EMBER : B_GEODE); }
        burst(fallAt, {0.8f, 0.92f, 1}, 90, 13, 1.5f, 0.30f, true, 6); burst(fallAt, {0.45f, 0.36f, 0.28f}, 60, 10, 1.7f, 0.28f, false, 16); float d = hypotf(wrapd(fallAt.x - pl.pos.x), wrapd(fallAt.z - pl.pos.z)); shake = std::max(shake, 0.5f * sat(1.2f - d / 110)); sfx(S_LAUNCH, 1.2f, 0.45f); sfx(S_BREAK, 1.2f, 0.4f); fallenT = 260; toast("A star shard came down. Follow the marker.", {0.75f, 0.92f, 1}); return;
    }
    if (fallenT > 0) { fallenT -= dt; if (!aboard && hypotf(wrapd(fallAt.x - pl.pos.x), wrapd(fallAt.z - pl.pos.z)) < 6) { fallenT = 0; lumen += 12; toast("A piece of a dead star. 12 Lumen, and geodes to mine.", {0.75f, 0.92f, 1}); sfx(S_DISCOVER); } return; }
    if (aboard || tut < TUT_N || screen != UI_NONE || pl.pos.y < world.groundY(pl.pos.x, pl.pos.z) - 4) return; starT -= dt; if (starT > 0) return; starT = 60; Rng r(hash32((uint32_t)(playTime * 10)));
    for (int t = 0; t < 20; t++) { float a = r.f(0, TAU), d = r.f(38, 72); float x = wrapf(pl.pos.x + cosf(a) * d), z = wrapf(pl.pos.z + sinf(a) * d); if (!world.readyAround(x, z, 1)) continue; int y = world.groundY(x, z); if (y <= SEA + 1 || y > WH - 20 || world.get((int)x, y, (int)z) == B_WATER) continue; bool bad = false; for (auto& p : planet.pois) bad |= fabsf(wrapd(p.x - x)) < 18 && fabsf(wrapd(p.z - z)) < 18; for (auto& o : posts) bad |= o.sys == curSys && o.planet == curPlanet && fabsf(wrapd(o.spire.x - x)) < 32 && fabsf(wrapd(o.spire.z - z)) < 32; if (ship.sys == curSys && ship.planet == curPlanet) bad |= fabsf(wrapd(ship.pos.x - x)) < 18 && fabsf(wrapd(ship.pos.z - z)) < 18; if (homeSet && homeSys == curSys && homePlanet == curPlanet) bad |= fabsf(wrapd(homePos.x - x)) < 24 && fabsf(wrapd(homePos.z - z)) < 24; if (bad) continue; fallAt = vec3(x, (float)y, z); fallT = 4; starT = 400 + 260 * r.f(); toast("Something bright is falling.", {0.75f, 0.92f, 1}); sfx(S_WARP, 0.5f, 0.55f); return; }
}

// ---- kits: a building in one click ----------------------------------------------------------------------------------------------
void Game::kitCells(uint8_t kit, ivec3& o, int& dir, std::vector<std::pair<ivec3, uint8_t>>& out) const { // u to the right, v up, w away from you; the floor is at v = -1
    dir = ((int)floorf(pl.yaw / (PI / 2) + 0.5f) % 4 + 4) % 4; static const int F[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; int fx = F[dir][0], fz = F[dir][1], rx = -fz, rz = fx, gap = kit == I_BRIDGE ? 1 : 2; o = {(int)floorf(pl.pos.x) + fx * gap, (int)floorf(pl.pos.y + 0.02f), (int)floorf(pl.pos.z) + fz * gap}; ivec3 q = o; out.clear();
    auto set = [&](int u, int v, int w, uint8_t b) { out.push_back({{q.x + rx * u + fx * w, q.y + v, q.z + rz * u + fz * w}, b}); }; uint8_t door = dir & 1 ? B_DOORZ : B_DOOR;
    if (kit == I_CABIN) { for (int v = -1; v <= 4; v++) for (int w = -1; w <= 7; w++) for (int u = -4; u <= 4; u++) { bool in2 = abs(u) <= 3 && w >= 0 && w <= 6, wall = in2 && (abs(u) == 3 || w == 0 || w == 6), corner = abs(u) == 3 && (w == 0 || w == 6); if (v == -1) { if (in2) set(u, v, w, B_PLANK); } else if (v < 3) { if (u == 0 && w == 0 && v < 2) set(u, v, w, door); else if (u == 0 && w == 0) set(u, v, w, B_LAMP); else if (corner) set(u, v, w, B_LOG); else if (wall) set(u, v, w, v == 1 && ((abs(u) == 3 && w >= 2 && w <= 4) || (w == 6 && abs(u) <= 1)) ? B_PANE : B_PLANK); else if (in2) set(u, v, w, u == 2 && w == 5 && v == 0 ? B_BUNK : B_AIR); } else if (v == 3) set(u, v, w, u == 0 && w == 3 ? B_LAMP : B_TILE); else if (abs(u) <= 2 && w >= 1 && w <= 5) set(u, v, w, B_TILE); } }
    else if (kit == I_DOME) { for (int v = -1; v <= 6; v++) for (int w = 0; w <= 12; w++) for (int u = -6; u <= 6; u++) { int r2 = u * u + (w - 6) * (w - 6); float d = sqrtf((float)(r2 + v * v)); if (v == -1) { if (r2 <= 34) set(u, v, w, r2 <= 5 ? B_TOP : (abs(u) == 3 && abs(w - 6) == 3) ? B_LAMP : B_TILE); continue; } if (d > 5.85f) continue; if (d > 4.85f) set(u, v, w, u == 0 && w <= 2 && v < 2 ? (w == 1 ? door : (uint8_t)B_AIR) : (u == 0 || w == 6 || v == 0) ? B_PLATE : B_PANE); else set(u, v, w, v == 0 && r2 <= 5 && r2 > 0 ? (r2 & 1 ? B_FLOWER : B_FERN) : B_AIR); } }
    else if (kit == I_DECK) { for (int v = -1; v <= 3; v++) for (int w = 0; w <= 10; w++) for (int u = -5; u <= 5; u++) { bool edge = abs(u) == 5 || w == 0 || w == 10, corner = abs(u) == 5 && (w == 0 || w == 10); set(u, v, w, v == -1 ? (edge ? B_PLATE : B_TILE) : corner && v == 0 ? B_PLATE : corner && v == 1 ? B_LAMP_B : B_AIR); } }
    else for (int v = -1; v <= 2; v++) for (int w = 0; w < 18; w++) for (int u = -1; u <= 1; u++) set(u, v, w, v == -1 ? (u ? (w % 5 == 2 ? B_LAMP_B : B_PLATE) : B_TILE) : B_AIR);
}
bool Game::placeKit() {
    if (unfoldAt < unfold.size()) return false; Slot& s = pl.inv[(size_t)pl.sel]; ivec3 o; int dir; std::vector<std::pair<ivec3, uint8_t>> c; kitCells(s.item, o, dir, c); if (o.y > WH - 16) { toast("Too high up for that."); sfx(S_DENY); return false; } if (!creative && --s.n <= 0) s = Slot(); unfold.swap(c); unfoldAt = 0; std::stable_sort(unfold.begin(), unfold.end(), [](auto& a, auto& b) { return (a.second == B_AIR) != (b.second == B_AIR) ? a.second == B_AIR : a.first.y < b.first.y; }); sfx(S_LAUNCH, 0.5f, 1.4f); stat[1]++; return true;
}
void Game::stepUnfold() { // a few blocks at a time, from the ground up
    for (int n = 0; n < 9 && unfoldAt < unfold.size(); unfoldAt++) { auto& c = unfold[unfoldAt]; ivec3 q = c.first; uint8_t was = world.get(q.x, q.y, q.z); if (q.y < 1 || q.y >= WH - 1 || was == c.second || isMachine(was) || was == B_TRADER || BLOCKS[was].hard > 1e6f) { if (was != B_WATER) continue; } world.set(q.x, q.y, q.z, c.second); if (c.second == B_AIR) { if (unfoldAt % 3) continue; } n++; if (n == 1 && c.second) { burst(vec3(q.x + 0.5f, q.y + 0.5f, q.z + 0.5f), {0.8f, 0.9f, 1}, 3, 2, 0.5f, 0.08f, true); static int k = 0; if (++k % 4 == 0) sfx(S_PLACE, 0.35f, 0.8f + 0.5f * (float)unfoldAt / (float)unfold.size()); } }
    if (unfoldAt >= unfold.size() && !unfold.empty()) { unfold.clear(); unfoldAt = 0; sfx(S_CRAFT, 0.7f); }
}
