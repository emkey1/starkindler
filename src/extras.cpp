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
    vec3 o = m.pos; float bs = std::min(m.size, 1.15f); moveBox(m.pos, m.vel, 0.30f * bs, 0.8f * bs, dt, m.ground, true); if (mv > 0 && hypotf(wrapd(o.x - m.pos.x), wrapd(o.z - m.pos.z)) < mv * dt * 0.2f) { m.stuck++; if (m.ground && m.stuck % 25 == 10) m.vel.y = sqrtf(2 * planet.gravity * 2.4f); } else m.stuck = std::max(0, m.stuck - 2);
}

// ---- doors, bunks, counters and creatures: everything E does that is not a machine -------------------------------------
bool Game::useExtras(const RayHit& h) {
    uint8_t b = h.hit ? h.block : 0;
    if (isDoor(b)) { bool open = isOpenDoor(b); uint8_t to = b == B_DOOR ? B_DOOR_O : b == B_DOOR_O ? B_DOOR : b == B_DOORZ ? B_DOORZ_O : B_DOORZ; ivec3 q = h.p; for (int k = -1; k <= 1; k++) if (world.get(q.x, q.y + k, q.z) == b && (!open || fabsf(wrapd(q.x + 0.5f - pl.pos.x)) > 0.75f || fabsf(wrapd(q.z + 0.5f - pl.pos.z)) > 0.75f)) world.set(q.x, q.y + k, q.z, to); sfx(S_PLACE, 0.6f, open ? 0.7f : 0.9f); return true; }
    if (b == B_BUNK) { sleepAt(h.p); return true; }
    if (b == B_TRADER) { tradePoi = -1; for (size_t i = 0; i < planet.pois.size(); i++) { auto& p = planet.pois[i]; if (p.type == POI_POST && fabsf(wrapd(p.x - pl.pos.x)) < 12 && fabsf(wrapd(p.z - pl.pos.z)) < 12) tradePoi = (int)i; } if (tradePoi >= 0) { screen = UI_TRADE; sfx(S_CLICK); } return true; }
    if (isUsable(b)) return false; bool byShip = ship.sys == curSys && ship.planet == curPlanet && length(vec3(wrapd(ship.pos.x - pl.pos.x), ship.pos.y - pl.pos.y, wrapd(ship.pos.z - pl.pos.z))) < 6.5f;
    if (riding) { riding = false; vec3 r(cosf(pl.yaw), 0, sinf(pl.yaw)); (void)r; sfx(S_LAND, 0.3f); return !byShip; }
    int k = petTarget(); if (k < 0) return false; Mob& m = mobs[(size_t)k]; if (m.pet) { riding = true; sfx(S_CHIRP, 0.8f); toast("Riding. Press E to get down.", {1, 0.85f, 0.7f}); return true; } if (!luring()) return false; befriend(k); return true;
}
void Game::sleepAt(ivec3 p) {
    homeSet = true; homeSys = curSys; homePlanet = curPlanet; homePos = vec3(p.x + 0.5f, p.y + 1.0f, p.z + 0.5f); for (auto& m : mobs) if (m.kind != M_FAUNA && (m.hunt || m.raid) && length(vec3(wrapd(m.pos.x - pl.pos.x), m.pos.y - pl.pos.y, wrapd(m.pos.z - pl.pos.z))) < 24) { toast("Not with a Shade this close.", {1, 0.6f, 0.5f}); sfx(S_DENY); return; }
    if (tod < 0.44f || tod > 0.96f) { toast("You will wake here if you fall. Come back after sunset to sleep.", {0.8f, 0.9f, 1}); sfx(S_CLICK); return; }
    tod = 0.02f; fade = 1.6f; pl.hp = pl.suit = 100; mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.kind != M_FAUNA && !m.raid; }), mobs.end()); toast("Morning. You slept well.", {1, 0.9f, 0.65f}); sfx(S_KINDLE, 0.3f); save();
}

// ---- waystations -----------------------------------------------------------------------------------------------------
std::string Game::postName(int poi) const { return makeName(hash3((int)planet.seed, poi, 5, 0x57A), 1) + " Waystation"; }
std::vector<Offer> Game::offers(int poi) const { // new goods every fifteen minutes
    std::vector<Offer> v; Rng r(hash3((int)planet.seed, poi, (int)(playTime / 900), 0x7A)); uint8_t ex = (uint8_t)planet.exotic; auto other = [&] { uint8_t e = ex; while (e == ex) e = (uint8_t)(I_EXO0 + r.i(0, 7)); return e; }; auto sell = [&](uint8_t a, int n, int g) { Offer o; o.a = a; o.an = n; o.gain = g; v.push_back(o); }; auto swap = [&](uint8_t a, int n, uint8_t b, int m) { Offer o; o.a = a; o.an = n; o.b = b; o.bn = m; v.push_back(o); };
    static const int S[4][3] = {{I_FERRITE, 20, 10}, {I_COPPER, 16, 12}, {I_EMBER, 12, 14}, {I_FIBER, 24, 8}}; int s = r.i(0, 3), t = (s + 1 + r.i(0, 2)) % 4; sell((uint8_t)S[s][0], S[s][1], S[s][2]); sell((uint8_t)S[t][0], S[t][1], S[t][2]); sell(ex, 3, 24);
    uint8_t e1 = other(), e2 = other(); swap(ex, 2, e1, 1); if (e2 != e1) swap(ex, 4, e2, 3);
    static const int G[6][4] = {{I_COPPER, 8, I_CELL, 1}, {I_ALLOY, 8, I_WARP, 1}, {I_FIBER, 10, I_MEDGEL, 2}, {I_COPPER, 10, I_CIRCUIT, 3}, {I_FERRITE, 12, I_ALLOY, 4}, {I_FERRITE, 8, I_EMBER, 6}}; int g = r.i(0, 5), h = (g + 1 + r.i(0, 4)) % 6; swap((uint8_t)G[g][0], G[g][1], (uint8_t)G[g][2], G[g][3]); swap((uint8_t)G[h][0], G[h][1], (uint8_t)G[h][2], G[h][3]);
    int k = (int)(hash3((int)planet.seed, poi, 0, 0x6E) % GEAR_N); for (int i = 0; i < GEAR_N && owns(k); i++) k = (k + 1) % GEAR_N; if (!owns(k)) { Offer o; o.cost = GEAR_COST[k]; o.gear = k + 1; v.push_back(o); } if (!charted()) { Offer o; o.cost = 15; o.gear = 9; v.push_back(o); } return v;
}
bool Game::trade(int poi, int i) {
    auto v = offers(poi); if (i < 0 || i >= (int)v.size()) return false; const Offer o = v[(size_t)i]; uint32_t key = hash3((int)planet.seed, poi * 64 + i, (int)(playTime / 900), 0x50); if (o.cost && lumen < o.cost) { sfx(S_DENY); return false; } if (o.a && have(o.a) < o.an) { sfx(S_DENY); return false; } if (!o.gear && sold[key] >= 3) { sfx(S_DENY); return false; }
    if (o.a) take(o.a, o.an); lumen += o.gain - o.cost; if (o.b) give(o.b, o.bn); if (!o.gear) sold[key]++; if (o.gain) toast(std::to_string(o.gain) + " Lumen earned.", {0.55f, 0.9f, 1});
    if (o.gear == 9) { discovered[hash2((int)planet.seed, 77, 0xC4A27)] = 1; toast("Every landmark on " + planet.name + " is on your map. Press N.", {0.8f, 0.95f, 1}); } else if (o.gear) { discovered[0xE2000000u + (uint32_t)(o.gear - 1)] = 1; toast(std::string(GEAR_NAME[o.gear - 1]) + ". " + GEAR_TEXT[o.gear - 1], {1, 0.85f, 0.5f}); sfx(S_KINDLE, 0.4f); } sfx(S_CRAFT, 0.8f); return true;
}
