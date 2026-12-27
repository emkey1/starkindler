#include "planet.h"
const char* BIOME_NAME[BIOME_COUNT] = {"Lush", "Arid", "Frozen", "Volcanic", "Toxic", "Prismatic", "Barren", "Ocean"};
const char* HAZARD_NAME[6] = {"None", "Extreme heat", "Deep cold", "Toxic air", "Radiation", "Vacuum"};
const char* POI_NAME[POI_COUNT] = {"Ruin", "Crash Site", "Monolith", "Dead Spire", "Ember Grove", "Waystation"};
const vec3 EXO_COL[EXO_COUNT] = {{0.35f, 0.95f, 0.45f}, {1.0f, 0.72f, 0.20f}, {0.45f, 0.85f, 1.0f}, {1.0f, 0.28f, 0.16f}, {0.72f, 0.95f, 0.22f}, {0.90f, 0.42f, 1.0f}, {0.92f, 0.92f, 0.70f}, {0.30f, 0.95f, 0.88f}};

std::string makeName(uint32_t seed, int style) {
    Rng r(seed * 7919 + style * 31 + 5);
    static const char* A[] = {"ka", "ve", "or", "sel", "thu", "mi", "an", "dra", "ze", "lo", "qui", "ny", "ar", "bel", "cor", "ish", "um", "tal", "ei", "ros", "vy", "hal", "pho", "ix", "sa", "ther", "ul", "me", "jo", "kri"};
    static const char* E[] = {"n", "ra", "th", "dor", "mir", "s", "la", "vus", "nis", "x", "ria", "ton", "l", "ae", "rin", "ka", "os", "um", "ve", "ndi"};
    int n = style == 0 ? r.i(1, 2) : r.i(1, 2); std::string s; for (int i = 0; i < n; i++) s += A[r.u() % 30]; s += E[r.u() % 20];
    if (style == 2) { static const char* L[] = {"hopper", "back", "strider", "maw", "drifter", "horn", "tail", "wing"}; (void)L; s += A[r.u() % 30]; }
    s[0] = (char)toupper(s[0]);
    if (style == 1 && r.chance(0.35f)) { static const char* X[] = {" II", " III", " IV", " Prime", " Minor", " V", " Reach", " Deep"}; s += X[r.u() % 8]; }
    return s;
}

Planet makePlanet(uint32_t seed, Biome biome) {
    Planet p; p.seed = seed; p.biome = biome; p.name = makeName(seed, 1); Rng r(seed ^ 0xA5A5);
    Palette& P = p.pal; float hue = r.f();
    P.stone = hsv(r.f(), 0.10f, r.f(0.50f, 0.64f)); P.rock2 = hsv(r.f(), 0.16f, r.f(0.34f, 0.46f)); P.sub = {0.50f, 0.36f, 0.25f}; P.sand = {0.90f, 0.82f, 0.60f}; P.wood = {0.46f, 0.33f, 0.22f}; P.ice = {0.66f, 0.84f, 0.96f};
    P.flower = hsv(r.f(), 0.75f, 1.0f); p.exotic = I_EXO0 + biome; P.exo = EXO_COL[biome]; P.cap = hsv(r.f(), 0.6f, 0.85f);
    p.gravity = r.f(18, 25); p.ring = r.chance(0.28f) ? r.f(1.9f, 2.6f) : 0; p.bodySize = r.f(0.85f, 1.25f); p.clouds = r.f(0.25f, 0.6f);
    switch (biome) {
    case LUSH: {
        float g = r.f(0.20f, 0.42f), o = (r.chance(0.5f) ? 1 : -1) * r.f(0.05f, 0.12f); P.top = hsv(g, r.f(0.48f, 0.62f), r.f(0.62f, 0.74f)); P.leaf = hsv(g + o, 0.62f, 0.60f); P.leaf2 = r.chance(0.65f) ? hsv(r.f(0.88f, 1.13f), 0.58f, 0.90f) : hsv(g - o, 0.5f, 0.76f); P.plant = hsv(g + o * 0.4f, 0.55f, 0.75f);
        p.zenith = hsv(r.f(0.55f, 0.62f), 0.68f, 0.70f); p.horizon = hsv(r.f(0.50f, 0.58f), 0.28f, 0.95f); p.water = {0.05f, 0.26f, 0.36f}; p.hillAmp = r.f(6, 11); p.contAmp = r.f(12, 18); p.mtnAmp = r.f(16, 42); p.over = r.chance(0.4f) ? r.f(5, 9) : 0;
        p.treeKind = r.chance(0.5f) ? 0 : 6; p.treeKind2 = r.chance(0.5f) ? 7 : 1; p.treeDens = r.f(1.4f, 2.6f); p.plantDens = 0.20f; p.weather = 1; break; }
    case ARID: {
        float s = r.f(0.03f, 0.12f); P.sand = hsv(s, r.f(0.40f, 0.55f), r.f(0.88f, 0.96f)); P.top = hsv(s - 0.01f, 0.52f, 0.86f); P.sub = hsv(s - 0.03f, 0.56f, 0.68f); P.stone = hsv(s - 0.02f, r.f(0.42f, 0.55f), r.f(0.62f, 0.74f)); P.rock2 = hsv(s - 0.04f, 0.60f, 0.50f); P.leaf = hsv(0.27f, 0.45f, 0.55f); P.leaf2 = hsv(0.13f, 0.6f, 0.75f); P.plant = hsv(0.18f, 0.45f, 0.66f);
        p.zenith = hsv(r.f(0.54f, 0.60f), 0.50f, 0.68f); p.horizon = hsv(s, 0.34f, 0.98f); p.water = {0.05f, 0.34f, 0.36f}; p.base = 14; p.contAmp = 9; p.hillAmp = 4; p.dune = r.f(4, 8); p.mesa = r.chance(0.7f) ? r.f(9, 15) : 0; p.mtnAmp = r.f(14, 34); p.canyon = r.chance(0.5f) ? r.f(10, 20) : 0;
        p.treeKind = 2; p.treeKind2 = 5; p.treeDens = 0.35f; p.plantDens = 0.03f; p.hazard = HZ_HEAT; p.hazardRate = 0.8f; p.weather = 5; p.clouds = 0.12f; p.fogDensity = 0.18f; break; }
    case FROZEN: {
        P.top = {0.80f, 0.88f, 0.95f}; P.sub = {0.52f, 0.52f, 0.58f}; P.stone = hsv(r.f(0.55f, 0.66f), 0.16f, 0.60f); P.rock2 = hsv(0.62f, 0.24f, 0.42f); P.sand = {0.80f, 0.84f, 0.88f}; P.leaf = hsv(r.f(0.38f, 0.50f), 0.40f, 0.46f); P.leaf2 = {0.84f, 0.92f, 0.97f}; P.plant = {0.62f, 0.78f, 0.80f}; P.wood = {0.36f, 0.30f, 0.30f};
        p.zenith = hsv(r.f(0.56f, 0.64f), 0.48f, 0.62f); p.horizon = {0.82f, 0.90f, 0.97f}; p.water = {0.06f, 0.22f, 0.34f}; p.frozenSea = true; p.hillAmp = r.f(6, 10); p.mtnAmp = r.f(30, 58); p.snowLine = -1; p.over = r.chance(0.5f) ? 7 : 0;
        p.treeKind = 1; p.treeKind2 = 4; p.treeDens = r.f(0.6f, 1.6f); p.plantDens = 0.03f; p.hazard = HZ_COLD; p.hazardRate = 0.9f; p.weather = 2; p.clouds = 0.6f; p.fogDensity = 0.3f; break; }
    case VOLCANIC: {
        P.stone = hsv(r.f(0.0f, 0.08f), 0.10f, 0.32f); P.rock2 = {0.20f, 0.17f, 0.18f}; P.top = hsv(r.f(0.0f, 0.06f), 0.16f, 0.30f); P.sub = {0.34f, 0.20f, 0.16f}; P.sand = {0.26f, 0.23f, 0.23f}; P.leaf = hsv(0.02f, 0.7f, 0.6f); P.leaf2 = hsv(0.07f, 0.8f, 0.7f); P.plant = hsv(0.03f, 0.62f, 0.62f); P.wood = {0.22f, 0.18f, 0.18f};
        p.zenith = {0.30f, 0.14f, 0.13f}; p.horizon = {0.86f, 0.42f, 0.20f}; p.water = {1.0f, 0.24f, 0.03f}; p.waterAlpha = 2; p.lava = true; p.hillAmp = 7; p.mtnAmp = r.f(40, 66); p.canyon = r.f(8, 18); p.over = r.f(4, 9);
        p.treeKind = 5; p.treeKind2 = 5; p.treeDens = 0.5f; p.plantDens = 0.02f; p.podDens = 0.004f; p.hazard = HZ_HEAT; p.hazardRate = 1.4f; p.weather = 3; p.clouds = 0.7f; p.fogDensity = 0.45f; break; }
    case TOXIC: {
        float t = r.chance(0.5f) ? r.f(0.70f, 0.86f) : r.f(0.14f, 0.22f); P.top = hsv(t, 0.42f, 0.56f); P.sub = hsv(t + 0.06f, 0.4f, 0.40f); P.stone = hsv(t + 0.1f, 0.16f, 0.48f); P.cap = hsv(t + r.f(0.35f, 0.6f), 0.65f, 0.88f); P.leaf = P.cap; P.leaf2 = hsv(t + 0.3f, 0.5f, 0.7f); P.plant = hsv(t + 0.12f, 0.5f, 0.72f); P.sand = hsv(t + 0.05f, 0.25f, 0.62f);
        p.zenith = hsv(t + 0.45f, 0.42f, 0.44f); p.horizon = hsv(r.f(0.16f, 0.24f), 0.45f, 0.80f); p.water = {0.20f, 0.34f, 0.04f}; p.waterAlpha = 0.86f; p.hillAmp = 8; p.contAmp = 12; p.mtnAmp = r.f(10, 26); p.over = r.f(6, 12);
        p.treeKind = 3; p.treeKind2 = 3; p.treeDens = r.f(1.2f, 2.2f); p.plantDens = 0.12f; p.podDens = 0.02f; p.hazard = HZ_TOXIC; p.hazardRate = 1.0f; p.weather = 4; p.clouds = 0.8f; p.fogDensity = 0.55f; break; }
    case PRISMATIC: {
        P.top = hsv(hue, 0.42f, 0.80f); P.sub = hsv(hue + 0.12f, 0.40f, 0.52f); P.stone = hsv(hue + 0.5f, 0.28f, 0.62f); P.rock2 = hsv(hue + 0.62f, 0.36f, 0.46f); P.leaf = hsv(hue + 0.33f, 0.45f, 0.90f); P.leaf2 = hsv(hue + 0.66f, 0.45f, 0.92f); P.plant = hsv(hue + 0.25f, 0.45f, 0.90f); P.sand = hsv(hue + 0.08f, 0.22f, 0.92f);
        p.zenith = hsv(hue + 0.55f, 0.55f, 0.42f); p.horizon = hsv(hue + 0.38f, 0.34f, 0.92f); p.water = hsv(hue + 0.5f, 0.7f, 0.32f); p.island = r.f(0.8f, 1.0f); p.hillAmp = 7; p.mtnAmp = r.f(8, 22); p.mesa = r.chance(0.5f) ? 7 : 0;
        p.treeKind = 4; p.treeKind2 = 7; p.treeDens = 1.0f; p.plantDens = 0.10f; p.podDens = 0.02f; p.hazard = HZ_RAD; p.hazardRate = 0.8f; p.gravity = r.f(12, 16); p.clouds = 0.35f; break; }
    case BARREN: {
        P.top = hsv(hue, 0.07f, r.f(0.52f, 0.66f)); P.sub = P.top * 0.82f; P.stone = P.top * 0.76f; P.rock2 = P.top * 0.55f; P.sand = P.top * 1.08f; P.leaf = P.leaf2 = P.plant = P.top;
        p.zenith = {0.012f, 0.014f, 0.022f}; p.horizon = {0.045f, 0.05f, 0.06f}; p.air = 0; p.base = 18; p.contAmp = 8; p.hillAmp = 4; p.crater = 1; p.gravity = r.f(7, 10); p.treeDens = 0; p.plantDens = 0; p.hazard = HZ_VACUUM; p.hazardRate = 1.0f; p.clouds = 0; p.fogDensity = 0; p.bodySize = r.f(0.45f, 0.65f); p.ring = 0; break; }
    default: {
        P.top = hsv(r.f(0.26f, 0.42f), 0.5f, 0.68f); P.leaf = hsv(r.f(0.28f, 0.40f), 0.6f, 0.6f); P.leaf2 = hsv(r.f(), 0.55f, 0.85f); P.plant = hsv(0.35f, 0.5f, 0.72f); P.sand = {0.95f, 0.90f, 0.74f}; P.cap = hsv(r.f(0.9f, 1.1f), 0.5f, 0.92f);
        p.zenith = hsv(r.f(0.54f, 0.60f), 0.72f, 0.72f); p.horizon = {0.72f, 0.90f, 0.97f}; p.water = {0.02f, 0.30f, 0.40f}; p.waterAlpha = 0.62f; p.base = -9; p.contAmp = 15; p.hillAmp = 6; p.mtnAmp = r.f(10, 24);
        p.treeKind = 2; p.treeKind2 = 8; p.treeDens = 1.6f; p.plantDens = 0.14f; p.weather = 1; p.clouds = 0.5f; break; }
    }
    p.fog = p.horizon; p.air = biome == BARREN ? 0 : 1;
    if (biome != BARREN) {
        int n = r.i(2, 4);
        for (int i = 0; i < n; i++) {
            Species s; s.name = makeName(seed * 13 + i, 2); s.plan = i == 0 ? 0 : r.i(0, 4); s.size = r.f(0.55f, 1.5f) * (s.plan == 3 ? 0.7f : 1); float h2 = r.f();
            s.a = hsv(h2, r.f(0.25f, 0.6f), r.f(0.55f, 0.9f)); s.b = hsv(h2 + r.f(0.3f, 0.6f), r.f(0.3f, 0.6f), r.f(0.5f, 0.95f)); s.neck = r.f(0, 1); s.tail = r.f(0, 1); s.horn = r.chance(0.5f) ? r.f(0.3f, 1) : 0; s.ears = r.chance(0.5f) ? r.f(0.3f, 1) : 0;
            s.temper = r.chance(biome == VOLCANIC || biome == TOXIC ? 0.45f : 0.15f) ? 2 : r.i(0, 1); s.count = r.i(3, 7); p.fauna.push_back(s);
        }
    }
    townColours(p); return p;
}

// ---- terrain -------------------------------------------------------------------------------
float Planet::surf(float x, float z) const {
    if (town.on) { float dx = wrapd(x - (float)town.spec.x), dz = wrapd(z - (float)town.spec.z), far = (float)town.RF + Town::BLEND; if (fabsf(dx) < far && fabsf(dz) < far) { float nn = Town::norm(dx, dz); if (nn <= (float)town.RF) return (float)town.level(dx, dz) + 0.5f; if (nn < far) return town.shape(dx, dz, wild(x, z)); } }
    return wild(x, z);
}
float Planet::wild(float x, float z) const {
    auto n = [&](int per, uint32_t s) { float k = (float)per / WSIZE; return gnoise2(x * k, z * k, per, seed + s * 7717); };
    float c = n(4, 1) * 0.7f + n(8, 2) * 0.45f, h = SEA + base + c * contAmp;
    h += (n(16, 3) * 0.6f + n(32, 4) * 0.3f + n(64, 5) * 0.12f) * hillAmp;
    if (mtnAmp > 0) { float m = smooth(0.02f, 0.45f, n(8, 6) + 0.12f); if (m > 0) { float r1 = 1 - fabsf(n(16, 7)), r2 = 1 - fabsf(n(32, 8)); h += m * mtnAmp * (r1 * r1 * 0.75f + r2 * r2 * 0.28f - 0.18f); } }
    if (dune > 0) { float w = n(16, 9) * 1.4f, d = 1 - fabsf(sinf((x * 0.8f + z * 0.6f) * TAU / 64 * 1.25f + w * 2)); (void)d; float d2 = 1 - fabsf(gnoise2(x * 32 / WSIZE + w * 0.3f, z * 16 / WSIZE, 32, seed + 99)); h += d2 * d2 * dune; }
    if (canyon > 0) { float v = fabsf(n(8, 10) + 0.25f * n(32, 11)); h -= canyon * (1 - smooth(0.03f, 0.13f, v)); }
    if (mesa > 0) { float t = (h - SEA) / mesa, f = floorf(t), q = smooth(0.62f, 0.95f, t - f); if (h > SEA + 3) h = lerp(h, SEA + (f + q) * mesa + 2, 0.86f); }
    if (crater > 0) {
        for (int pass = 0; pass < 2; pass++) { int cell = pass ? 32 : 128, nc = WSIZE / cell; int ix = (int)floorf(x / cell), iz = (int)floorf(z / cell);
            for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { uint32_t q = hash2((ix + a) & (nc - 1), (iz + b) & (nc - 1), seed + pass * 5); if (h01(q) > 0.72f) continue; float px = (ix + a + 0.2f + 0.6f * h01(hash32(q + 1))) * cell, pz = (iz + b + 0.2f + 0.6f * h01(hash32(q + 2))) * cell, R = cell * (0.20f + 0.26f * h01(hash32(q + 3)));
                float d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)) / R; if (d < 1.6f) { float bowl = d < 1 ? -(1 - d * d) * R * 0.34f : 0, rim = expf(-(d - 1) * (d - 1) * 22) * R * 0.14f; h += bowl + rim; } } }
    }
    return clampf(h, 6, WH - 14.0f);
}
float Planet::lattice(int kind, int gx, int gy, int gz) const { // lattice points are 4 blocks apart
    float x = gx * 4.0f, y = gy * 4.0f, z = gz * 4.0f;
    switch (kind) {
        case 0: return gnoise3(x / 32, y / 20, z / 32, 32, seed + 501) + 0.45f * gnoise3(x / 16, y / 12, z / 16, 64, seed + 502);
        case 1: return gnoise3(x / 32, y / 18, z / 32, 32, seed + 511) + 0.35f * gnoise3(x / 16, y / 10, z / 16, 64, seed + 512);
        case 2: return gnoise3(x / 32, y / 18, z / 32, 32, seed + 521) + 0.35f * gnoise3(x / 16, y / 10, z / 16, 64, seed + 522);
        default: return gnoise3(x / 64, y / 26, z / 64, 16, seed + 531) + 0.4f * gnoise3(x / 16, y / 12, z / 16, 64, seed + 532);
    }
}
bool Planet::solidAt(float h, int x, int y, int z, const float* g) const { // g: overhang, cave1, cave2, island
    if (town.on) { float dx = wrapd((float)(x - town.spec.x)), dz = wrapd((float)(z - town.spec.z)), k = (float)town.RF + 6; if (fabsf(dx) < k && fabsf(dz) < k && Town::norm(dx, dz) < k) return h > y || y == 0; } // no caves, overhangs or floating rocks where people live
    float d = h - y; if (over > 0) d += g[0] * over * smooth(SEA - 2, SEA + 8, (float)y);
    bool s = d > 0;
    if (s && y > 3) {
        bool wet = h < SEA + 3; float cover = h - y; float th = 0.055f + 0.05f * smooth(40, 14, (float)y);
        if ((!wet || cover > 8) && y < 90) { float c = g[1] * g[1] + g[2] * g[2]; if (cover < 5) th *= 0.75f; if (c < th * 0.55f) s = false; }
    }
    if (!s && island > 0 && y > SEA + 24 && y < SEA + 56) { float m = (float)(y - (SEA + 40)); float k = g[3] - 0.42f - (m > 0 ? m * 0.085f : -m * 0.030f); if (k > 0) s = true; }
    return s || y == 0;
}
int Planet::topSolid(int x, int z) const {
    x = wrapi(x); z = wrapi(z); float h = surf((float)x, (float)z); int gx = x >> 2, gz = z >> 2; float fx = (x & 3) / 4.0f, fz = (z & 3) / 4.0f;
    int y0 = std::min(WH - 1, (int)(h + over * 1.5f + 2)); if (island > 0) y0 = std::max(y0, SEA + 56);
    int lastG = -1; float lo[4], hi[4];
    for (int y = y0; y > 0; y--) {
        int gy = y >> 2; if (gy != lastG) { for (int k = 0; k < 4; k++) { if ((k == 0 && over <= 0) || (k == 3 && island <= 0)) { lo[k] = hi[k] = 0; continue; } for (int e = 0; e < 2; e++) (e ? hi : lo)[k] = lerp(lerp(lattice(k, gx, gy + e, gz), lattice(k, gx + 1, gy + e, gz), fx), lerp(lattice(k, gx, gy + e, gz + 1), lattice(k, gx + 1, gy + e, gz + 1), fx), fz); } lastG = gy; }
        float t = (y & 3) / 4.0f, g[4]; for (int k = 0; k < 4; k++) g[k] = lerp(lo[k], hi[k], t);
        if (solidAt(h, x, y, z, g)) return y;
    }
    return 0;
}
float Planet::hmAt(float x, float z) const { x = wrapf(x) / 4; z = wrapf(z) / 4; int ix = (int)x, iz = (int)z; float fx = x - ix, fz = z - iz; auto g = [&](int a, int b) { return hm[(b & 255) * 256 + (a & 255)]; }; return lerp(lerp(g(ix, iz), g(ix + 1, iz), fx), lerp(g(ix, iz + 1), g(ix + 1, iz + 1), fx), fz); }
vec3 Planet::mapColor(float x, float z, float h) const {
    if (town.on) switch (town.cell((int)floorf(wrapd(x - (float)town.spec.x) + 0.5f), (int)floorf(wrapd(z - (float)town.spec.z) + 0.5f))) { case TC_STREET: case TC_PLAZA: case TC_PATH: case TC_PAD: case TC_BRIDGE: case TC_THING: return lerp(pal.pave, vec3(1), 0.12f); case TC_HOUSE: return pal.roof; case TC_FIELD: return lerp(pal.sub, vec3(0.80f, 0.70f, 0.30f), 0.5f); case TC_WALL: return pal.stone * 0.62f; case TC_CANAL: return lerp(water * 1.7f + vec3(0.05f), water, 0.3f); default: break; }
    if (h < SEA + 0.5f) return biome == BARREN ? pal.sand : lava ? vec3(1, 0.4f, 0.1f) : frozenSea ? pal.ice : lerp(water * 1.7f + vec3(0.05f), water, sat((SEA - h) / 14));
    if (h < SEA + 2.5f) return pal.sand; if (h > snowLine) return {0.92f, 0.95f, 1}; if (biome == ARID) return lerp(pal.sand, pal.stone, smooth(SEA + 16, SEA + 34, h));
    vec3 c = lerp(pal.top, pal.stone, smooth(SEA + 26, SEA + 46, h)); if (treeDens > 0.9f && h < SEA + 34) c = lerp(c, pal.leaf * 0.85f, 0.35f * sat(gnoise2(x / 32, z / 32, 32, seed + 77) + 0.4f)); return c;
}

void Planet::prepare() {
    if (ready) return; if (station) { hm.assign(256 * 256, 2.0f); pois.clear(); stamps.clear(); spots.clear(); folk.clear(); hulls.clear(); floor = FloorMap(); trees.assign(NC * NC, {}); buildBase(); ready = true; return; } hm.resize(256 * 256); for (int z = 0; z < 256; z++) for (int x = 0; x < 256; x++) hm[z * 256 + x] = surf(x * 4.0f, z * 4.0f);
    Rng r(seed ^ 0x51ED); pois.clear();
    for (int gz = 0; gz < 5; gz++) for (int gx = 0; gx < 5; gx++) { // one point of interest per 205 m cell
        for (int tries = 0; tries < 12; tries++) {
            int x = (int)((gx + r.f(0.15f, 0.85f)) * WSIZE / 5), z = (int)((gz + r.f(0.15f, 0.85f)) * WSIZE / 5); float h = hmAt((float)x, (float)z); if (biome != BARREN && h < SEA + 2.5f && tries < 11) continue;
            float s = fabsf(hmAt(x + 6.f, (float)z) - h) + fabsf(hmAt((float)x, z + 6.f) - h) + fabsf(hmAt(x - 6.f, (float)z) - h); if (s > 6 && tries < 9) continue;
            float q = r.f(); int t = q < 0.34f ? POI_RUIN : q < 0.56f ? POI_WRECK : q < 0.72f ? POI_MONOLITH : q < 0.84f ? POI_DEADSPIRE : POI_GROVE;
            pois.push_back({t, x, std::max(topSolid(x, z), biome == BARREN ? 0 : SEA), z}); break;
        }
    }
    Rng q(seed ^ 0x7A57); for (int gz = 0; gz < 3; gz++) for (int gx = 0; gx < 3; gx++) for (int tries = 0; tries < 30; tries++) { // friendly waystations, one per third of the world
        int x = (int)((gx + q.f(0.12f, 0.88f)) * WSIZE / 3), z = (int)((gz + q.f(0.12f, 0.88f)) * WSIZE / 3); float h = hmAt((float)x, (float)z); if ((biome != BARREN && h < SEA + 3 && tries < 28) || h > WH - 34) continue;
        float s = 0; for (int k = 0; k < 8; k++) s = std::max(s, fabsf(hmAt(x + 8 * cosf(k * PI / 4), z + 8 * sinf(k * PI / 4)) - h)); if (s > 3 + tries * 0.25f) continue;
        bool close = false; for (auto& p : pois) close |= fabsf(wrapd((float)(p.x - x))) < 28 && fabsf(wrapd((float)(p.z - z))) < 28; if (close) continue;
        pois.push_back({POI_POST, x, std::max(topSolid(x, z), biome == BARREN ? 0 : SEA), z}); break;
    }
    if (town.spec.here()) layTown(); stamps.clear(); for (size_t i = 0; i < pois.size(); i++) buildPoi(pois[i], hash32(seed + 17 * (uint32_t)i));
    if (town.on) buildTown(); trees.assign(NC * NC, {}); for (int cz = 0; cz < NC; cz++) for (int cx = 0; cx < NC; cx++) plantTrees(cx, cz);
    ready = true;
}
void Planet::plantTrees(int cx, int cz) {
    trees[(size_t)(cz * NC + cx)].clear(); if (treeDens > 0) {
        Rng q(hash2(cx, cz, seed + 900)); float f = gnoise2(cx / 8.0f, cz / 8.0f, 8, seed + 77) * 0.9f + 0.55f; int n = (int)(treeDens * sat(f) * 2.2f + q.f());
        for (int i = 0; i < n; i++) {
            int x = cx * CS + q.i(0, 15), z = cz * CS + q.i(0, 15); uint32_t s = q.u(); float h = hmAt((float)x, (float)z); if (h < SEA + (biome == OCEAN || biome == ARID ? 0.8f : 2.2f)) continue;
            float sl = fabsf(hmAt(x + 4.f, (float)z) - h) + fabsf(hmAt((float)x, z + 4.f) - h); if (sl > 7) continue;
            bool nearPoi = false; for (auto& p : pois) if (fabsf(wrapd((float)(p.x - x))) < 13 && fabsf(wrapd((float)(p.z - z))) < 13) nearPoi = true; if (nearPoi) continue;
            if (town.on) { int dx = (int)wrapd((float)(x - town.spec.x)), dz = (int)wrapd((float)(z - town.spec.z)); bool built = false; for (int k = 0; k < 9 && !built; k++) built = town.cell(dx + (k % 3 - 1) * 4, dz + (k / 3 - 1) * 4) != TC_WILD; if (built) continue; }
            trees[cz * NC + cx].push_back({x, topSolid(x, z), z, (s >> 9) % 100 < 72 ? treeKind : treeKind2, s});
        }
    }
    if (town.on) for (auto& t : town.trees) if (t.x / CS == cx && t.z / CS == cz) trees[(size_t)(cz * NC + cx)].push_back(t); // those somebody planted
}

void Planet::stampTree(const Tree& t, int cx, int cz, uint8_t* b) const {
    int ox = cx * CS, oz = cz * CS; Rng r(t.seed);
    auto put = [&](int x, int y, int z, uint8_t v, bool force = false) { int lx = wrapi(x - ox), lz = wrapi(z - oz); if (lx >= CS || lz >= CS || y < 1 || y >= WH) return; uint8_t& q = b[idx(lx, y, lz)]; if (force || q == B_AIR || isPlant(q)) q = v; };
    auto blob = [&](int x, int y, int z, float rx, float ry, uint8_t v, float rough = 0.25f) { int R = (int)ceilf(rx), Y = (int)ceilf(ry); for (int dy = -Y; dy <= Y; dy++) for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) { float d = (dx * dx + dz * dz) / (rx * rx) + dy * dy / (ry * ry); if (d < 1 - rough * h01(hash3(x + dx, y + dy, z + dz, t.seed))) put(x + dx, y + dy, z + dz, v); } };
    int x = t.x, y = t.y + 1, z = t.z; uint8_t L = r.chance(0.8f) ? B_LEAF : B_LEAF2;
    switch (t.kind) {
    case 0: { int h = r.i(4, 7); for (int i = 0; i < h; i++) put(x, y + i, z, B_LOG, true); blob(x, y + h, z, r.f(2.3f, 3.4f), r.f(1.9f, 2.7f), L); if (r.chance(0.5f)) blob(x + r.i(-2, 2), y + h - 1, z + r.i(-2, 2), 2.0f, 1.6f, L); break; }
    case 1: { int h = r.i(7, 13); for (int i = 0; i < h; i++) put(x, y + i, z, B_LOG, true); for (int i = 2; i <= h + 1; i++) { float k = 1 - (float)(i - 2) / h; float R = (0.6f + 2.9f * k) * ((i & 1) ? 0.72f : 1); for (int dz = -4; dz <= 4; dz++) for (int dx = -4; dx <= 4; dx++) if (dx * dx + dz * dz <= R * R + 0.3f) put(x + dx, y + i, z + dz, (biome == FROZEN && (i & 1) == 0) ? B_LEAF2 : B_LEAF); } break; }
    case 2: { int h = r.i(5, 9); float lx = r.f(-0.35f, 0.35f), lz = r.f(-0.35f, 0.35f); int tx = x, tz = z; for (int i = 0; i < h; i++) { tx = x + (int)roundf(lx * i * i / h); tz = z + (int)roundf(lz * i * i / h); put(tx, y + i, tz, B_LOG, true); } for (int a = 0; a < 8; a++) { float an = a * TAU / 8; for (int k = 1; k <= 4; k++) put(tx + (int)roundf(cosf(an) * k), y + h - (k > 2 ? k - 2 : 0), tz + (int)roundf(sinf(an) * k), B_LEAF); } put(tx, y + h, tz, B_LEAF); break; }
    case 3: { int h = r.i(5, 14); bool big = h > 9; for (int i = 0; i < h; i++) { put(x, y + i, z, B_STALK, true); if (big) { put(x + 1, y + i, z, B_STALK, true); put(x, y + i, z + 1, B_STALK, true); put(x + 1, y + i, z + 1, B_STALK, true); } } float R = big ? r.f(4.2f, 6.0f) : r.f(2.2f, 3.4f), Y = R * r.f(0.45f, 0.75f); int I = (int)ceilf(R); for (int dy = 0; dy <= (int)Y; dy++) for (int dz = -I; dz <= I; dz++) for (int dx = -I; dx <= I; dx++) { float d = (dx * dx + dz * dz) / (R * R) + dy * dy / (Y * Y); if (d < 1 && (dy > 0 || d > 0.45f)) put(x + dx, y + h + dy - 1, z + dz, B_CAP); } break; }
    case 4: { int n = r.i(1, 3); for (int s = 0; s < n; s++) { int h = r.i(4, 13); float lx = r.f(-0.5f, 0.5f), lz = r.f(-0.5f, 0.5f); float w = h > 8 ? 1.6f : 1.0f; for (int i = -1; i < h; i++) { float R = w * (1 - (float)i / h) + 0.3f; int px = x + (int)(lx * i), pz = z + (int)(lz * i); for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) if (abs(dx) + abs(dz) <= R) put(px + dx, y + i, pz + dz, B_CRYSTAL); } } break; }
    case 5: { int h = r.i(3, 8); for (int i = 0; i < h; i++) put(x, y + i, z, B_LOG, true); for (int k = 0; k < 3; k++) { int hh = r.i(h / 2, h - 1), dx = r.i(-1, 1), dz = dx ? 0 : (r.chance(0.5f) ? 1 : -1); for (int i = 1; i <= 2; i++) put(x + dx * i, y + hh + i - 1, z + dz * i, B_LOG, true); } break; }
    case 6: { int h = r.i(6, 11); for (int i = 0; i < h; i++) put(x, y + i, z, B_LOG, true); for (int l = 0; l < 2 + (h > 8); l++) { float R = r.f(3.0f, 4.6f) - l * 0.7f; int ly = y + h - l * 3; for (int dz = -5; dz <= 5; dz++) for (int dx = -5; dx <= 5; dx++) { float d = sqrtf((float)(dx * dx + dz * dz)); if (d < R - 0.6f * h01(hash3(dx, ly, dz, t.seed))) { put(x + dx, ly, z + dz, L); if (d < R * 0.55f) put(x + dx, ly + 1, z + dz, L); } } } break; }
    case 7: { int h = r.i(5, 9); for (int i = 0; i < h; i++) put(x, y + i, z, B_LOG, true); float R = r.f(2.0f, 3.2f); blob(x, y + h + (int)R - 1, z, R, R, B_LEAF2, 0.05f); break; }
    case 8: { std::vector<vec3> tips = {vec3((float)x, (float)y, (float)z)}; int h = r.i(5, 9); for (int i = 0; i < h; i++) { size_t n = tips.size(); for (size_t k = 0; k < n; k++) { put((int)tips[k].x, y + i, (int)tips[k].z, B_CAP, true); if (r.chance(0.35f) && tips.size() < 5) tips.push_back(tips[k] + vec3((float)r.i(-1, 1), 0, (float)r.i(-1, 1))); else if (r.chance(0.35f)) { tips[k].x += r.i(-1, 1); tips[k].z += r.i(-1, 1); } } } break; }
    }
}

void Planet::buildPoi(const Poi& p, uint32_t s) {
    Rng r(s); auto put = [&](int dx, int dy, int dz, uint8_t v) { int x = wrapi(p.x + dx), z = wrapi(p.z + dz), y = p.y + dy; if (y < 1 || y >= WH) return; stamps[(z / CS) * NC + x / CS].push_back({(uint16_t)idx(x % CS, y, z % CS), v}); };
    auto clearBox = [&](int R, int h) { for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) for (int dy = 1; dy <= h; dy++) put(dx, dy, dz, B_AIR); };
    auto pad = [&](int R, uint8_t v) { for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) for (int dy = -4; dy <= 0; dy++) if (dx * dx + dz * dz <= R * R + 2) put(dx, dy, dz, dy == 0 ? v : (uint8_t)B_RUIN); };
    switch (p.type) {
    case POI_RUIN: {
        int R = r.i(5, 7); clearBox(R, 7); pad(R, B_RUIN);
        for (int k = 0; k < 8; k++) { float a = k * TAU / 8; int cx = (int)roundf(cosf(a) * (R - 1)), cz = (int)roundf(sinf(a) * (R - 1)), h = r.chance(0.3f) ? r.i(1, 3) : r.i(4, 6); for (int y = 1; y <= h; y++) put(cx, y, cz, B_RUIN); if (h > 3 && r.chance(0.6f)) { int nx = (int)roundf(cosf(a + TAU / 8) * (R - 1)), nz = (int)roundf(sinf(a + TAU / 8) * (R - 1)); for (int i = 0; i <= 6; i++) put(cx + (nx - cx) * i / 6, 5, cz + (nz - cz) * i / 6, B_RUIN); } }
        put(0, 1, 0, B_RUIN); put(0, 2, 0, B_GLYPH); put(2, 1, 0, B_CACHE); if (r.chance(0.5f)) put(-2, 1, 1, B_CACHE); put(0, 1, 2, B_LAMP); break; }
    case POI_WRECK: {
        clearBox(6, 6); float a = r.f(0, TAU); for (int i = -6; i <= 6; i++) for (int w = -2; w <= 2; w++) for (int h = 0; h <= 3; h++) { bool shell = abs(w) == 2 || h == 0 || h == 3 || i == -6; if (!shell || (abs(w) == 2 && h == 3) || r.chance(0.25f + 0.03f * i)) continue; put((int)roundf(cosf(a) * i - sinf(a) * w), h, (int)roundf(sinf(a) * i + cosf(a) * w), B_HULL); }
        put(0, 1, 0, B_CACHE); put((int)roundf(cosf(a) * -4), 1, (int)roundf(sinf(a) * -4), B_CACHE); for (int k = 0; k < 6; k++) put(r.i(-6, 6), 1, r.i(-6, 6), B_SHARD); break; }
    case POI_MONOLITH: { clearBox(4, 14); pad(4, B_RUIN); for (int y = 1; y <= 12; y++) for (int dz = -1; dz <= 0; dz++) for (int dx = -1; dx <= 1; dx++) if (y < 12 || dx == 0) put(dx, y, dz, B_MONOLITH); for (int k = 0; k < 4; k++) put(k & 1 ? 3 : -3, 1, k & 2 ? 3 : -3, B_LAMP); break; }
    case POI_POST: { clearBox(8, 11); pad(8, B_TILE); // an open pavilion with a counter, under blue lamps
        for (int k = 0; k < 4; k++) { int sx = k & 1 ? 1 : -1, sz = k & 2 ? 1 : -1; for (int y = 1; y <= 4; y++) put(sx * 3, y, sz * 3, B_BRICK); for (int y = 1; y <= 3; y++) put(sx * 6, y, sz * 5, B_PLATE); put(sx * 6, 4, sz * 5, B_LAMP_B); put(k & 1 ? 0 : (k & 2 ? 7 : -7), 0, k & 1 ? (k & 2 ? 7 : -7) : 0, B_LAMP_B); }
        for (int l = 0; l < 4; l++) for (int dz = -(4 - l); dz <= 4 - l; dz++) for (int dx = -(4 - l); dx <= 4 - l; dx++) put(dx, 5 + l, dz, l == 3 ? B_TILE : B_PLANK); put(0, 9, 0, B_LAMP); put(-2, 4, -2, B_LAMP); put(2, 4, -2, B_LAMP);
        for (int dx = -2; dx <= 2; dx++) { put(dx, 1, 0, dx ? B_PLATE : B_TRADER); for (int y = 1; y <= 3; y++) put(dx, y, -3, y == 2 && dx ? B_GLASS : B_PLANK); } put(-2, 1, -2, B_LOG); put(2, 1, -2, B_LOG); put(2, 2, -2, B_LOG); break; }
    case POI_DEADSPIRE: { clearBox(4, 6); pad(4, B_BRICK); put(0, 1, 0, B_DEADSPIRE); for (int k = 0; k < 4; k++) { int sx = k & 1 ? 3 : -3, sz = k & 2 ? 3 : -3, h = r.i(1, 4); for (int y = 1; y <= h; y++) put(sx, y, sz, B_BRICK); } put(2, 1, 0, B_CACHE); break; }
    default: { for (int k = 0; k < 26; k++) { int dx = r.i(-7, 7), dz = r.i(-7, 7); int y = topSolid(p.x + dx, p.z + dz) - p.y; put(dx, y + 1, dz, B_SHARD); if (r.chance(0.3f)) put(dx, y, dz, B_EMBER); } for (int s2 = 0; s2 < 4; s2++) { int dx = r.i(-5, 5), dz = r.i(-5, 5), h = r.i(3, 7), y = topSolid(p.x + dx, p.z + dz) - p.y; for (int i = 0; i <= h; i++) { put(dx, y + i, dz, B_EMBER); if (i < h / 2) { put(dx + 1, y + i, dz, B_EMBER); put(dx, y + i, dz + 1, B_EMBER); } } } break; }
    }
}

void Planet::genChunk(int cx, int cz, uint8_t* b) const {
    memset(b, 0, CS * CS * WH); if (station) { auto it = stamps.find(cz * NC + cx); if (it != stamps.end()) for (auto& s : it->second) b[s.first] = s.second; return; } int ox = cx * CS, oz = cz * CS; float hh[CS][CS], mx = 0;
    for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { hh[z][x] = surf((float)(ox + x), (float)(oz + z)); mx = std::max(mx, hh[z][x]); }
    int top = std::min(WH - 1, (int)(mx + over * 1.5f + 2)); if (island > 0) top = std::max(top, SEA + 56); if (biome != BARREN) top = std::max(top, SEA); /* the sea stands at one height, however deep the ground under it lies */ int gyN = top / 4 + 2;
    static thread_local float G[4][34][5][5];
    for (int k = 0; k < 4; k++) { if ((k == 0 && over <= 0) || (k == 3 && island <= 0)) { memset(G[k], 0, sizeof G[k]); continue; } for (int gy = 0; gy < gyN; gy++) for (int gz = 0; gz < 5; gz++) for (int gx = 0; gx < 5; gx++) G[k][gy][gz][gx] = lattice(k, cx * 4 + gx, gy, cz * 4 + gz); }
    Rng r(hash2(cx, cz, seed + 333));
    for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) {
        float h = hh[z][x], fx = (x & 3) / 4.0f, fz = (z & 3) / 4.0f; int gx = x >> 2, gz = z >> 2, depth = 0; bool sky = true;
        float sl = std::max(fabsf(h - hh[z][x ? x - 1 : x + 1]), fabsf(h - hh[z ? z - 1 : z + 1][x])); bool steep = sl > 1.7f;
        for (int y = top; y >= 0; y--) {
            int gy = y >> 2; float t = (y & 3) / 4.0f, g[4];
            for (int k = 0; k < 4; k++) { auto& Q = G[k]; g[k] = lerp(lerp(lerp(Q[gy][gz][gx], Q[gy][gz][gx + 1], fx), lerp(Q[gy][gz + 1][gx], Q[gy][gz + 1][gx + 1], fx), fz), lerp(lerp(Q[gy + 1][gz][gx], Q[gy + 1][gz][gx + 1], fx), lerp(Q[gy + 1][gz + 1][gx], Q[gy + 1][gz + 1][gx + 1], fx), fz), t); }
            uint8_t& q = b[idx(x, y, z)];
            if (y == 0) { q = B_BEDROCK; continue; }
            // A ravine that opens a cave to the sky is dry like the rest of the cave: water in it would stand there like a wall. Under the sea no cave comes near the top, so nothing leaks. And the sea goes on under floating islands
            if (!solidAt(h, ox + x, y, oz + z, g)) { depth = 0; if (y <= SEA && h < SEA + 3 && (sky || (float)y > h - 4) && biome != BARREN) q = (frozenSea && y == SEA) ? B_ICE : B_WATER; continue; }
            sky = false; depth++;
            bool beach = h < SEA + 2.4f && biome != BARREN; float band = gnoise2((ox + x) / 32.0f, (oz + z) / 32.0f, 32, seed + 41) * 3 + y;
            if (depth == 1) q = beach ? B_SAND : (steep && y > SEA + 3 && biome != BARREN) ? B_STONE : (biome == ARID && h < SEA + 20) ? B_SAND : y > snowLine ? B_SNOW : B_TOP;
            else if (depth <= 4 && y > SEA - 14) q = beach ? B_SAND : steep ? B_STONE : (biome == ARID && h < SEA + 20) ? B_SAND : B_SUB;
            else q = ((int)floorf(band / 5) % 4 == 0) ? B_ROCK2 : B_STONE;
        }
    }
    auto vein = [&](uint8_t v, int n, int y0, int y1, int size) { for (int i = 0; i < n; i++) { int x = r.i(1, 14), y = r.i(y0, y1), z = r.i(1, 14); for (int k = 0; k < size; k++) { if (x >= 0 && x < CS && z >= 0 && z < CS && y > 0 && y < WH) { uint8_t& q = b[idx(x, y, z)]; if (q == B_STONE || q == B_ROCK2) q = v; } switch (r.u() % 6) { case 0: x++; break; case 1: x--; break; case 2: y++; break; case 3: y--; break; case 4: z++; break; default: z--; } } } };
    vein(B_FERRITE, 12, 6, 72, 9); vein(B_COPPER, 9, 6, 60, 8); vein(B_EMBER, 6, 4, 38, 7); vein(B_EXOTIC, 4, 3, 30, 6); if (r.chance(0.35f)) vein(B_EXOTIC, 2, 34, 60, 5);
    if (treeDens > 0) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) for (auto& t : trees[((cz + dz) & (NC - 1)) * NC + ((cx + dx) & (NC - 1))]) stampTree(t, cx, cz, b);
    for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { // ground plants, ember shards and loose boulders
        float q = r.f(), q2 = r.f(); int y = -1; for (int k = top; k > 0; k--) { uint8_t v = b[idx(x, k, z)]; if (v == B_WATER || v == B_LEAF || v == B_LEAF2 || v == B_CAP) break; if (isSolid(v)) { y = k; break; } }
        if (y < 0 || y + 1 >= WH || b[idx(x, y + 1, z)] != B_AIR) continue; uint8_t g = b[idx(x, y, z)]; uint8_t& a = b[idx(x, y + 1, z)]; bool soil = g == B_TOP || g == B_SNOW;
        float patch = gnoise2((ox + x) / 16.0f, (oz + z) / 16.0f, 64, seed + 61) + 0.5f;
        if (soil && q < plantDens * sat(patch * 1.4f) * 1.5f) a = q2 < 0.72f ? B_TUFT : q2 < 0.86f ? B_FERN : B_FLOWER; else if (soil && q < plantDens + podDens && q >= plantDens) a = B_POD;
        else if (q > 0.9982f && (soil || g == B_SAND || g == B_STONE)) a = B_SHARD; else if (q > 0.9968f && soil && x > 0 && z > 0) { a = q2 < 0.6f ? B_FERRITE : B_COPPER; b[idx(x - 1, y + 1, z)] = b[idx(x - 1, y + 1, z)] == B_AIR && isSolid(b[idx(x - 1, y, z)]) ? a : b[idx(x - 1, y + 1, z)]; }
    }
    auto it = stamps.find(cz * NC + cx); if (it != stamps.end()) for (auto& s : it->second) b[s.first] = s.second;
    if (!townStamps.empty()) for (auto& s : townStamps[(size_t)(cz * NC + cx)]) b[s.first] = s.second;
    // living caves: groves of glowcaps on the floor, geodes in the ceiling
    Rng cv(hash2(cx, cz, seed + 4711)); for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { float grove = smooth(0.02f, 0.22f, gnoise2((ox + x) / 16.0f, (oz + z) / 16.0f, 64, seed + 951)); int lim = std::min(SEA - 4, (int)hh[z][x] - 6);
        for (int y = 3; y < lim; y++) { if (b[idx(x, y, z)] != B_AIR) continue; uint8_t lo = b[idx(x, y - 1, z)], hi = b[idx(x, y + 1, z)]; if ((lo == B_STONE || lo == B_ROCK2 || lo == B_TOP || lo == B_SUB || lo == B_SNOW || lo == B_SAND) && cv.f() < 0.02f + 0.22f * grove) b[idx(x, y, z)] = B_SHROOM; if ((hi == B_STONE || hi == B_ROCK2) && cv.f() < 0.010f + 0.03f * grove) b[idx(x, y + 1, z)] = B_GEODE; } }
    if (ruin.s.here()) for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) if (wrapi(ox + x - ruin.x0) < ruin.w && wrapi(oz + z - ruin.z0) < ruin.l) for (int y = std::max(1, ruin.y0); y < std::min(WH, ruin.y0 + ruin.h); y++) if (uint8_t q = ruin.at(ox + x, y, oz + z); q != RuinPlan::WILD) b[idx(x, y, z)] = q;
}
