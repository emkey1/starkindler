#include "render.h"
#include "platform.h"

void ModelBatch::begin(const mat4& m, float sky, float blk, float flash, float alpha, vec3 tint, bool shadow) { ModelDraw q; q.first = (int)v.size() / 4; q.count = 0; q.u.model = m; q.u.a = {sky, blk, gPlat.calm ? flash * 0.3f : flash, alpha}; q.u.b = {tint, gone}; q.shadow = shadow; q.ghost = alpha < 1; d.push_back(q); }
static const int8_t BN[6][3] = {{127, 0, 0}, {-127, 0, 0}, {0, 127, 0}, {0, -127, 0}, {0, 0, 127}, {0, 0, -127}};
static const uint8_t BC[6][4][3] = {{{1,0,1},{1,0,0},{1,1,0},{1,1,1}}, {{0,0,0},{0,0,1},{0,1,1},{0,1,0}}, {{0,1,1},{1,1,1},{1,1,0},{0,1,0}}, {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}, {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}, {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}};
void ModelBatch::box(vec3 a, vec3 b, vec3 c, float em, float al) {
    if (inflate > 0) { a -= vec3(inflate); b += vec3(inflate); c = shell; em = shellGlow; }
    for (int f = 0; f < 6; f++) for (int k = 0; k < 4; k++) { EVert e; e.x = BC[f][k][0] ? b.x : a.x; e.y = BC[f][k][1] ? b.y : a.y; e.z = BC[f][k][2] ? b.z : a.z; e.nx = BN[f][0]; e.ny = BN[f][1]; e.nz = BN[f][2]; e.emis = (uint8_t)(sat(em) * 127); e.r = (uint8_t)(sat(c.x) * 255); e.g = (uint8_t)(sat(c.y) * 255); e.b = (uint8_t)(sat(c.z) * 255); e.a = (uint8_t)(sat(al) * 255); v.push_back(e); }
    d.back().count += 6;
}
void ModelBatch::box(const mat4& m, vec3 a, vec3 b, vec3 c, float em, float al) {
    size_t s = v.size(); box(a, b, c, em, al);
    for (size_t i = s; i < v.size(); i++) { vec3 p = m.point({v[i].x, v[i].y, v[i].z}), n = normalize(m.dir({v[i].nx / 127.0f, v[i].ny / 127.0f, v[i].nz / 127.0f})); v[i].x = p.x; v[i].y = p.y; v[i].z = p.z; v[i].nx = (int8_t)(n.x * 127); v[i].ny = (int8_t)(n.y * 127); v[i].nz = (int8_t)(n.z * 127); }
}

void Renderer::setPlanet(const Planet* p) {
    paintTextures(p->pal, p->seed, tex); gfx::setTerrainTex(TEXN, TX_COUNT, tex.data()); if (p->station) { farOk = false; townN = 0; return; } setTown(p);
}
void Renderer::setTown(const Planet* p) { // the land as it looks from far off, and a box for every house on it
    std::vector<EVert> v; v.reserve(128 * 128 * 4);
    auto vert = [&](int x, int z, int bx, int bz) {
        float wx = x * 8.0f, wz = z * 8.0f, h = p->hmAt(wx, wz); EVert e; bool wet = h < SEA + 0.4f && p->biome != BARREN; vec3 c = p->mapColor(wx, wz, h);
        vec3 n = normalize(vec3(p->hmAt(wx - 6, wz) - p->hmAt(wx + 6, wz), 12, p->hmAt(wx, wz - 6) - p->hmAt(wx, wz + 6))); if (!wet && p->biome != BARREN && h < p->snowLine) c = lerp(c, h > SEA + 30 ? p->pal.stone * 0.8f : p->pal.sub * 0.85f, sat((0.985f - n.y) * 2.6f)); c = c * (0.93f + 0.10f * h01(hash2(x & 127, z & 127, 9)));
        e.x = wx - bx * 128.0f; e.y = wet ? SEA + 0.55f : h - 1.6f; e.z = wz - bz * 128.0f; e.nx = (int8_t)(n.x * 127); e.ny = (int8_t)(n.y * 127); e.nz = (int8_t)(n.z * 127); e.emis = wet && !p->frozenSea ? 127 : 0; e.r = (uint8_t)(sat(c.x) * 255); e.g = (uint8_t)(sat(c.y) * 255); e.b = (uint8_t)(sat(c.z) * 255); e.a = 255; return e; };
    for (int bz = 0; bz < 8; bz++) for (int bx = 0; bx < 8; bx++) for (int z = 0; z < 16; z++) for (int x = 0; x < 16; x++) { int X = bx * 16 + x, Z = bz * 16 + z; v.push_back(vert(X, Z + 1, bx, bz)); v.push_back(vert(X + 1, Z + 1, bx, bz)); v.push_back(vert(X + 1, Z, bx, bz)); v.push_back(vert(X, Z, bx, bz)); }
    gfx::freeBuf(farVb); farVb = gfx::newBuf(v.data(), v.size() * sizeof(EVert)); farOk = true;
    v.clear(); townN = 0; townAt = {(float)p->town.spec.x, 0, (float)p->town.spec.z}; if (p->town.on) for (auto& q : p->town.far) for (int f = 0; f < 6; f++) { if (f == 3) continue; vec3 c = f == 2 ? q.top : q.side; for (int k = 0; k < 4; k++) { EVert e; e.x = BC[f][k][0] ? q.b.x : q.a.x; e.y = BC[f][k][1] ? q.b.y : q.a.y; e.z = BC[f][k][2] ? q.b.z : q.a.z; e.nx = BN[f][0]; e.ny = BN[f][1]; e.nz = BN[f][2]; e.emis = f == 2 ? 0 : (uint8_t)(sat(q.lit) * 60); e.r = (uint8_t)(sat(c.x) * 255); e.g = (uint8_t)(sat(c.y) * 255); e.b = (uint8_t)(sat(c.z) * 255); e.a = 255; v.push_back(e); } townN++; }
    gfx::freeBuf(townVb); townVb = v.empty() ? 0 : gfx::newBuf(v.data(), v.size() * sizeof(EVert));
}
bool Renderer::project(vec3 r, float w, float h, float& x, float& y) const {
    r.y -= (r.x * r.x + r.z * r.z) * curv; vec4 c = vp.mul({r, 1}); if (c.w <= 0.05f) return false; x = (c.x / c.w * 0.5f + 0.5f) * w; y = (0.5f - c.y / c.w * 0.5f) * h; return true;
}

static vec3 lin(vec3 c) { return c * c; }
// What the pictures on blocks are made of, for the shaders: how much each shines, or -1 for what the sun shines through.
static void makeGloss(Frame& f) {
    static const struct { uint8_t t; float g; } G[] = {{TX_ICE, 0.9f}, {TX_GLASS, 0.9f}, {TX_PANE, 0.9f}, {TX_FIELD, 0.5f}, {TX_CRYSTAL, 0.9f}, {TX_GEODE, 0.8f}, {TX_EXOTIC, 0.4f}, {TX_COPPER, 0.25f}, {TX_FERRITE, 0.2f}, {TX_METAL, 0.7f}, {TX_METAL_DARK, 0.6f}, {TX_PANEL, 0.8f}, {TX_COIL, 0.5f}, {TX_GRILLE, 0.4f}, {TX_HULL, 0.7f}, {TX_PLATE, 0.6f}, {TX_WIREPLATE, 0.6f}, {TX_SHADEPLATE, 0.5f}, {TX_TILE, 0.55f}, {TX_CACHE, 0.5f}, {TX_MONOLITH, 0.6f}, {TX_DEEPSLAB, 0.45f}, {TX_DEEPWALL, 0.35f}, {TX_DEEPRUNE, 0.35f}, {TX_WINDOW, 0.6f}, {TX_WINDOW_OFF, 0.6f},
        {TX_LEAF, -1}, {TX_LEAF2, -1}, {TX_TUFT, -1}, {TX_FLOWER, -1}, {TX_FERN, -1}, {TX_CROP, -1}, {TX_CROP2, -1}};
    static_assert(TX_COUNT <= 24 * 4, "Frame::gloss is full"); for (auto& q : G) (&f.gloss[q.t / 4].x)[q.t % 4] = q.g;
}
// The mood of the picture. Quiet on purpose: what is dark stays as light as it was, so that whatever comes at you is as easy to see as before.
static void makeGrade(Frame& f, const Planet* P, float day, float low) {
    f.gradeA = {1, 1, 1, 1.10f}; f.gradeB = {1, 1, 1, 0}; if (!gPlat.grade || !P) return;
    static const struct { vec3 dark, bright; float rich, contrast; } M[BIOME_COUNT] = {{{0.97f, 1.00f, 1.04f}, {1.02f, 1.00f, 0.98f}, 1.20f, 0.10f}, {{1.04f, 0.98f, 0.99f}, {1.04f, 1.00f, 0.94f}, 1.16f, 0.12f}, {{0.93f, 1.00f, 1.09f}, {0.99f, 1.01f, 1.03f}, 1.06f, 0.08f}, {{1.08f, 0.97f, 0.95f}, {1.07f, 0.98f, 0.89f}, 1.18f, 0.10f},
        {{0.97f, 1.04f, 0.98f}, {1.02f, 1.02f, 0.96f}, 1.14f, 0.06f}, {{1.01f, 0.97f, 1.07f}, {1.03f, 0.99f, 1.04f}, 1.26f, 0.08f}, {{0.98f, 1.00f, 1.04f}, {1.02f, 1.01f, 0.98f}, 1.00f, 0.14f}, {{0.93f, 1.02f, 1.07f}, {1.00f, 1.01f, 1.00f}, 1.20f, 0.10f}};
    auto& m = M[P->biome]; const float dusk = low * P->air * day, night = 1 - day; vec3 a = m.dark, b = m.bright; float rich = m.rich, con = m.contrast;
    a = lerp(a, a * vec3(0.96f, 0.96f, 1.08f), dusk); b = lerp(b, b * vec3(1.04f, 1.00f, 0.95f), dusk); a = lerp(a, a * vec3(1.00f, 1.00f, 1.06f), night); rich = lerp(rich, 1.0f, night * 0.6f); con = lerp(con, 0.0f, night); // no contrast at night: it would swallow what little there is to see
    f.gradeA = {a * (1 / dot(a, vec3(0.3f, 0.6f, 0.1f))), rich}; f.gradeB = {b, con};
}
void Renderer::draw(Scene& s, const std::vector<UVert>& ui) {
    if (s.world) s.world->wantLight = gPlat.trace > 1 && gfx::traceWorks();
    const Planet* P = s.planet && s.planet->station ? nullptr : s.planet; bool orbit = s.planet && !P; Frame f{}; float asp = (float)gPlat.pxW / std::max(1, gPlat.pxH); bool space = !P;
    f.camPos = {s.cam, s.time}; float sy = s.sunDir.y, day = space ? 1 : smooth(-0.12f, 0.22f, sy), low = space ? 0 : sat(1 - fabsf(sy - 0.04f) / 0.30f), air = P ? P->air : 0;
    vec3 key = s.sunDir; vec3 sunC = lin(s.starCol) * 2.0f * smooth(-0.04f, 0.14f, sy); if (space) sunC = lin(s.starCol) * 3.0f; if (P) sunC = sunC * (P->biome == FROZEN ? 0.74f : P->biome == ARID ? 0.90f : P->biome == VOLCANIC ? 1.35f : P->biome == BARREN ? 1.15f : 1.0f);
    vec3 warm = lerp(vec3(1), vec3(1.0f, 0.52f, 0.26f), low * air); sunC = sunC * warm; float shadow = 1;
    if (!space && sy < -0.02f) { key = normalize(vec3(-s.sunDir.x, std::max(0.25f, -sy), -s.sunDir.z + 0.3f)); sunC = vec3(0.16f, 0.22f, 0.36f) * smooth(-0.02f, -0.16f, sy); }
    vec3 zen = P ? lin(P->zenith) : vec3(0.0015f, 0.002f, 0.005f), hor = P ? lin(P->horizon) : vec3(0.002f, 0.0025f, 0.006f); vec3 nz(0.004f, 0.006f, 0.016f), nh(0.012f, 0.018f, 0.036f);
    if (P) { zen = lerp(nz, zen, day); hor = lerp(nh, hor, day); hor = lerp(hor, lerp(hor, vec3(1.0f, 0.38f, 0.14f), 0.62f), low * air * smooth(-0.16f, 0.02f, sy)); zen = zen * (1 - 0.45f * s.storm); hor = lerp(hor, lin(P->fog) * (0.10f + 0.55f * day), s.storm * 0.8f); }
    float up = P ? smooth(110, 345, s.altitude) : 0; zen = lerp(zen, vec3(0.002f, 0.003f, 0.008f), up * 0.93f); hor = lerp(hor, hor * 0.55f + zen, up * 0.7f); float gloom = 1 - 0.35f * s.hush; zen = zen * gloom; hor = hor * gloom; sunC = sunC * gloom * (1 - 0.65f * s.storm);
    vec3 amb = orbit ? vec3(0.13f, 0.14f, 0.18f) : space ? vec3(0.10f, 0.11f, 0.14f) : lerp(vec3(0.028f, 0.040f, 0.075f), (zen * 0.50f + hor * 0.42f + vec3(0.09f)) * 0.90f, day); if (P && air < 0.5f) amb = lerp(vec3(0.03f, 0.035f, 0.05f), vec3(0.16f, 0.165f, 0.18f), day);
    if (P && P->biome == FROZEN) amb = amb * 0.72f; f.sunDir = {key, shadow}; f.sunCol = {sunC, day}; f.ambCol = {amb, 0.35f + 0.65f * day}; f.zenith = {zen, space ? 1.0f : std::max(std::max(1 - day * 1.15f, 1 - air) * (1 - s.storm), up)}; f.horizon = {hor, P ? P->clouds * (s.storm > 0 ? lerp(1, 1.5f, s.storm) : 1) : 0};
    float R = s.viewDist * 16.0f, farD = 470; float alt = std::max(0.0f, s.altitude); curv = P ? 1 / (2 * clampf(118000 / std::max(1.0f, alt), 340, 1900)) : 0; float hi = P ? smooth(35, 250, alt) : 0; float fd = P ? P->fogDensity : 0;
    f.fogP = {lerp(lerp(120, 24, std::max(fd, s.storm)), 330, hi), lerp(lerp(farD, 210, std::max(fd * 0.8f, s.storm)), 1150, hi), curv, P && P->air > 0 ? (0.10f + 0.5f * fd) * smooth(300, 60, alt) : 0}; if (P && P->air < 0.5f) f.fogP = {5000, 9000, curv, 0}; if (!P) f.fogP = {20000, 40000, 0, 0};
    f.water = P ? vec4(lin(P->water), P->waterAlpha) : orbit ? vec4(0.02f, 0.13f, 0.20f, 0.62f) : vec4(0, 0, 0, 1); if (P && P->lava) f.water = {P->water, 2}; f.fog = {hor, 0};
    if (s.underwater && P) { f.fogP = {0, P->lava ? 3.0f : 26.0f, curv, 0}; vec3 w = P->lava ? vec3(1.2f, 0.3f, 0.04f) : lin(P->water) * (0.9f + day) + amb * 0.05f; f.fog = {w, 0}; f.misc.x = 1; }
    f.trueSun = {s.sunDir, s.starSize}; f.starCol = {(s.starFace.x >= 0 ? lin(s.starFace) * s.starGlow : lin(s.starCol)) * (space || s.starFace.x >= 0 ? 1.0f : smooth(-0.10f, 0.05f, sy) * (1 - s.storm)), space ? 1.0f : air * (0.5f + 0.7f * low)};
    f.view = {(float)gPlat.pxW, (float)gPlat.pxH, 1.0f, s.flash > 0 && gPlat.calm ? s.flash * 0.2f : s.flash}; f.lamp = s.lamp ? vec4(1.15f, 1.05f, 0.85f, 28) : vec4(0.10f, 0.095f, 0.08f, 7);
    f.nebA = {s.nebA, space ? 1.0f : 0.0f}; f.nebB = {s.nebB, s.starDist}; f.misc.z = 1 - 0.7f * s.hush; f.misc.w = s.exposure;
    for (int i = 0; i < MAX_BODIES && i < (int)s.bodies.size(); i++) { Body& b = s.bodies[i]; f.bodyPos[i] = {b.pos, b.radius}; f.bodyA[i] = {lin(b.a), b.seed}; f.bodyB[i] = {lin(b.b), b.ring}; f.bodyC[i] = {lin(b.c), b.sea}; }
    mat4 view = viewDir(s.fwd, s.up), proj = perspective(s.fov, asp, 0.08f, space ? 60000.0f : 1600.0f); vp = proj * view; f.vp = vp; f.invVP = inverse(vp);
    mat4 L = viewDir(-key, fabsf(key.y) > 0.98f ? vec3(1, 0, 0) : vec3(0, 1, 0)); const bool fine = gPlat.nearShadows(), rays = gPlat.trace && (P || orbit) && feedRays(s, f);
    auto lightView = [&](float S, float front) { float tx = S / gfx::SHADOW_SIZE; vec3 c = L.point(s.cam), off(floorf(c.x / tx) * tx - c.x, floorf(c.y / tx) * tx - c.y, 0), ahead = L.point(vec3(s.fwd.x, 0, s.fwd.z) * front); off.x -= floorf(ahead.x / tx) * tx; off.y -= floorf(ahead.y / tx) * tx; return ortho(S, S, -220, 220) * translate(off) * L; };
    f.shadowVP = fine ? lightView(220, 56) : lightView(150, 34); f.shadowVP2 = rays ? lightView(90, 26) : lightView(56, 18); f.fog.w = fine;
    f.fx = {(float)gPlat.leafLight, (float)gPlat.shine, (float)gPlat.waterSky, (float)gPlat.softShadows}; f.relief.x = gPlat.relief; makeGloss(f); makeGrade(f, P, day, low);

    // visible chunks, front to back
    struct Vis { Chunk* c; vec3 o; float d; }; static std::vector<Vis> vis; vis.clear(); Frustum fr(vp), fs(f.shadowVP), fn(f.shadowVP2); static std::vector<Vis> shv, shn; shv.clear(); shn.clear(); float cut = R - (P ? 18 : 8); /* however you stand in your own chunk, all there is that near has been grown */
    if ((P || orbit) && s.world) { int ccx = (int)floorf(s.cam.x / CS), ccz = (int)floorf(s.cam.z / CS); int rr = s.viewDist + 1;
        for (int z = -rr; z <= rr; z++) for (int x = -rr; x <= rr; x++) { if (x * x + z * z > rr * rr) continue; int gx = (ccx + x) & (NC - 1), gz = (ccz + z) & (NC - 1); Chunk& ch = s.world->chunks[gz * NC + gx]; vec3 o((ccx + x) * 16.0f - s.cam.x, -s.cam.y, (ccz + z) * 16.0f - s.cam.z); float d = sqrtf((o.x + 8) * (o.x + 8) + (o.z + 8) * (o.z + 8)); if (!ch.hasMesh) { if (x * x + z * z <= s.viewDist * s.viewDist) cut = std::min(cut, std::max(0.0f, d - 12)); continue; } if (!ch.vb) continue;
            float drop = d * d * curv + 3; vec3 lo = o + vec3(0, ch.minY - drop, 0), hi = o + vec3(16, ch.maxY + 0.1f, 16); if (fr.box(lo, hi)) vis.push_back({&ch, o, d}); lo = o + vec3(0, ch.minY, 0); if (d < (fine ? 150 : 110) && fs.box(lo, hi)) shv.push_back({&ch, o, d}); if (fine && !rays && d < 110 && fn.box(lo, hi)) shn.push_back({&ch, o, d}); }
        std::sort(vis.begin(), vis.end(), [](const Vis& a, const Vis& b) { return a.d < b.d; }); }
    // The detailed land grows outwards bit by bit, never in jumps, and where it ends it dissolves into the land beyond (src/far.cpp)
    const float passed = clampf(s.time - lastT, 0, 0.1f); lastT = s.time; const bool beyond = P && s.world; if (beyond && s.world->fresh) { s.world->fresh = false; reach = cut; } reach = std::min(cut, reach + passed * 45); f.misc.y = beyond ? reach : cut; const float solid = std::max(reach - 28, reach * 0.5f) - 12;
    struct Tile { FarTile::Form* t; vec3 o; float d, has; bool fine; }; static std::vector<Tile> ft; ft.clear(); bool whole = beyond && s.world->farReady == FAR_N * FAR_N; const float ends = farFine(s.viewDist); f.relief.y = ends;
    if (beyond) { const float h = FAR_TILE * 0.5f; for (int i = 0; i < FAR_N * FAR_N; i++) { FarTile& T = s.world->tiles[(size_t)i]; if (T.coarse.ok) T.coarse.shown = std::min(1.0f, T.coarse.shown + passed * 1.2f); if (T.fine.ok) T.fine.shown = std::min(1.0f, T.fine.shown + passed * 1.2f); whole &= T.coarse.shown >= 1;
            const vec3 o(wrapd((float)(i % FAR_N * FAR_TILE) + h - s.cam.x) - h, -s.cam.y, wrapd((float)(i / FAR_N * FAR_TILE) + h - s.cam.z) - h); const float d = hypotf(o.x + h, o.z + h), most = d + h * 1.42f, least = d - h * 1.42f; if (most < solid + 12) continue;
            for (auto* t : {&T.fine, &T.coarse}) { const bool fine = t == &T.fine; if (!t->vb || (fine ? least > ends : T.fine.shown >= 1 && most < ends - 40)) continue; if (fr.box(o + vec3(0, t->minY - most * most * curv - 1, 0), o + vec3(FAR_TILE, t->maxY, FAR_TILE))) ft.push_back({t, o, d, T.fine.shown, fine}); } }
        std::sort(ft.begin(), ft.end(), [](const Tile& a, const Tile& b) { return a.d < b.d; }); vis.erase(std::remove_if(vis.begin(), vis.end(), [&](const Vis& q) { return q.d > reach + 12; }), vis.end()); } farDrawn = 0; for (auto& q : ft) farDrawn += q.t->quads();
    if (!gfx::begin(f)) return; drawn = (int)vis.size(); DrawU u; auto edge = [&](float d) { u.b = {}; u.b.y = beyond && d > solid ? 1.0f : 0.0f; }; auto tile = [&](const Tile& q) { u.a = {q.o, 0}; u.b = {0, q.fine ? 3.0f : 2.0f, q.has, q.fine ? 0.0f : 1 - q.t->shown}; };
    gfx::target(gfx::T_SHADOW); if (fine) gfx::shadowPart(0);
    for (auto& q : shv) { u.a = {q.o, 0}; gfx::quads(gfx::P_SH_TERRAIN, q.c->vb, 0, q.c->nOpaque, u); if (q.c->nCut && q.d < 70) gfx::quads(gfx::P_SH_TERRAIN, q.c->vb, q.c->nOpaque + q.c->nDeep, q.c->nCut, u); }
    for (auto& m : s.models.d) if (m.shadow && m.count && !m.mode && m.u.b.w < 0.5f) gfx::quadsTemp(gfx::P_SH_ENTITY, &s.models.v[m.first * 4], sizeof(EVert), m.count, m.u);
    if (fine) { // the same again for the ground close by, where leaves and plants keep their holes
        gfx::shadowPart(1); for (auto& q : shn) { u.a = {q.o, 0}; u.b.w = 1; gfx::quads(gfx::P_SH_TERRAIN, q.c->vb, 0, q.c->nOpaque, u); if (q.c->nCut) gfx::quads(gfx::P_SH_CUTOUT, q.c->vb, q.c->nOpaque + q.c->nDeep, q.c->nCut, u); } u.b.w = 0;
        for (auto& m : s.models.d) if (m.shadow && m.count && !m.mode && m.u.b.w < 0.5f) { DrawU k = m.u; k.b.w = 1; gfx::quadsTemp(gfx::P_SH_ENTITY, &s.models.v[m.first * 4], sizeof(EVert), m.count, k); } }
    const gfx::Target light = gathers & 1 ? gfx::T_GA : gfx::T_GB; const bool gather = rays && f.rt.z > 0.5f; if (gather) { gfx::target(light); gfx::fullscreen(gfx::P_BOUNCE, u, light == gfx::T_GA ? gfx::T_GB : gfx::T_GA, gfx::T_COUNT, gfx::T_COUNT); }
    gfx::target(gfx::T_SCENE); if (gather) gfx::gathered(light);
    float deepD = orbit ? 400.0f : P && s.world && !s.world->lightAt((int)floorf(s.cam.x), (int)floorf(s.cam.y), (int)floorf(s.cam.z)) ? 136.0f : 84.0f; // dark cave walls only matter up close, or when you are down there
    for (auto& q : vis) { u.a = {q.o, 0}; edge(q.d); gfx::quads(u.b.y > 0 ? gfx::P_FADE : gfx::P_TERRAIN, q.c->vb, 0, q.c->nOpaque + (q.d < deepD ? q.c->nDeep : 0), u); }
    for (auto& q : vis) { int n = q.c->nCut + (q.d < deepD * 0.6f ? q.c->nCutDeep : 0); if (!n) continue; u.a = {q.o, 0}; edge(q.d); gfx::quads(gfx::P_CUTOUT, q.c->vb, q.c->nOpaque + q.c->nDeep, n, u); }
    for (auto& q : ft) { tile(q); gfx::quads(gfx::P_FADE, q.t->vb, 0, q.t->nO, u); } for (auto& q : ft) if (q.t->nC) { tile(q); gfx::quads(gfx::P_CUTOUT, q.t->vb, q.t->nO, q.t->nC, u); } u.b = {};
    auto models = [&](bool late) { for (auto& m : s.models.d) if (!m.ghost && !m.mode && m.late == late && m.count) gfx::quadsTemp(gfx::P_ENTITY, &s.models.v[m.first * 4], sizeof(EVert), m.count, m.u); }; models(false);
    for (auto& m : s.models.d) if (m.mode == 2 && m.count) gfx::quadsTemp(gfx::P_XRAY, &s.models.v[m.first * 4], sizeof(EVert), m.count, m.u); // enemies show through everything drawn so far
    for (auto& m : s.models.d) if (m.mode == 1 && m.count) gfx::quadsTemp(gfx::P_OUTLINE, &s.models.v[m.first * 4], sizeof(EVert), m.count, m.u);
    models(true);
    if (P && farOk && !whole) for (int bz = 0; bz < 8; bz++) for (int bx = 0; bx < 8; bx++) { vec3 o(wrapd(bx * 128.0f + 64 - s.cam.x) - 64, -s.cam.y, wrapd(bz * 128.0f + 64 - s.cam.z) - 64); float far2 = sqrtf(std::max(fabsf(o.x), fabsf(o.x + 128)) * std::max(fabsf(o.x), fabsf(o.x + 128)) + std::max(fabsf(o.z), fabsf(o.z + 128)) * std::max(fabsf(o.z), fabsf(o.z + 128))); if (far2 < solid) continue; if (!fr.box(o + vec3(0, 6 - far2 * far2 * curv, 0), o + vec3(128, 116, 128))) continue; u.model = translate(o); gfx::quads(gfx::P_FAR, farVb, (bz * 8 + bx) * 256, 256, u); }
    if (P && farOk && !whole && townN) { u.model = translate({wrapd(townAt.x - s.cam.x), -s.cam.y, wrapd(townAt.z - s.cam.z)}); gfx::quads(gfx::P_FAR, townVb, 0, townN, u); }
    gfx::fullscreen(gfx::P_SKY, u, gfx::T_COUNT, gfx::T_COUNT, gfx::T_COUNT);
    for (size_t i = ft.size(); i-- > 0;) if (ft[i].t->nW) { tile(ft[i]); gfx::quads(gfx::P_WATER, ft[i].t->vb, ft[i].t->nO + ft[i].t->nC, ft[i].t->nW, u); }
    for (size_t i = vis.size(); i-- > 0;) if (vis[i].c->nWater) { u.a = {vis[i].o, 0}; edge(vis[i].d); gfx::quads(gfx::P_WATER, vis[i].c->vb, vis[i].c->nOpaque + vis[i].c->nDeep + vis[i].c->nCut + vis[i].c->nCutDeep, vis[i].c->nWater, u); } u.b = {};
    for (auto& m : s.models.d) if (m.ghost && m.count) gfx::quadsTemp(gfx::P_GHOST, &s.models.v[m.first * 4], sizeof(EVert), m.count, m.u);
    if (!s.shade.empty()) { u.a = {1, 1, 0, 0}; gfx::quadsTemp(gfx::P_PALPHA, s.shade.data(), sizeof(PVert), (int)s.shade.size() / 4, u); }
    if (!s.palpha.empty()) { u.a = {0, 1, 0, 0}; gfx::quadsTemp(gfx::P_PALPHA, s.palpha.data(), sizeof(PVert), (int)s.palpha.size() / 4, u); }
    if (!s.padd.empty()) { u.a = {1, 3, 0, 0}; gfx::quadsTemp(gfx::P_PADD, s.padd.data(), sizeof(PVert), (int)s.padd.size() / 4, u); }
    float w = (float)gPlat.pxW, h = (float)gPlat.pxH; auto post = [&](gfx::Pipe p, gfx::Target dst, gfx::Target src, vec4 a) { gfx::target(dst); u.a = a; gfx::fullscreen(p, u, src, gfx::T_COUNT, gfx::T_COUNT); };
    post(gfx::P_BRIGHT, gfx::T_B0A, gfx::T_SCENE, {1 / w, 1 / h, 1.15f, 0}); post(gfx::P_BLUR, gfx::T_B0B, gfx::T_B0A, {4 / w, 0, 0, 0}); post(gfx::P_BLUR, gfx::T_B0A, gfx::T_B0B, {0, 4 / h, 0, 0});
    post(gfx::P_BRIGHT, gfx::T_B1A, gfx::T_B0A, {4 / w, 4 / h, 0, 0}); post(gfx::P_BLUR, gfx::T_B1B, gfx::T_B1A, {16 / w, 0, 0, 0}); post(gfx::P_BLUR, gfx::T_B1A, gfx::T_B1B, {0, 16 / h, 0, 0});
    // rays of the sun, laid over the near glow. They need air, so there are none in space. Nothing to do either while the sun is behind you, under the ground, behind a storm or too faint
    gfx::Target glow = gfx::T_B0A; const vec4 at = vp.mul({s.sunDir, 0}); if (gPlat.rays && P && at.w > 0.05f && !s.underwater) {
        const float x = at.x / at.w * 0.5f + 0.5f, y = 0.5f - at.y / at.w * 0.5f, out = std::max(std::max(-x, x - 1), std::max(-y, y - 1)), k = (1 - smooth(-0.02f, 0.10f, out)) * smooth(-0.05f, 0.03f, sy) * (1 - s.storm) * air * std::min(1.0f, s.starGlow);
        if (k > 0.02f) { gfx::target(gfx::T_RA); u.a = {x, y, 1, 1}; u.b = {0, 0, 0, asp}; gfx::fullscreen(gfx::P_RAYS, u, gfx::T_SCENE, gfx::T_B0A, gfx::T_COUNT); gfx::target(gfx::T_RB); u.a = {x, y, 1 / 16.0f, 0}; u.b = {lerp(vec3(1), warm, 0.6f) * (0.55f * k), asp}; gfx::fullscreen(gfx::P_RAYS, u, gfx::T_RA, gfx::T_B0A, gfx::T_COUNT); glow = gfx::T_RB; } }
    gfx::target(gPlat.smooth ? gfx::T_LDR : gfx::T_BACK); u.b = {s.hurtCol, gPlat.calm ? s.hurt * 0.45f : s.hurt}; gfx::fullscreen(gfx::P_FINAL, u, gfx::T_SCENE, glow, gfx::T_B1A);
    if (gPlat.smooth) post(gfx::P_SMOOTH, gfx::T_BACK, gfx::T_LDR, {1 / w, 1 / h, 0, 0});
    if (!ui.empty()) { u.a = {2 / gPlat.w(), 2 / gPlat.h(), 0, 0}; gfx::quadsTemp(gfx::P_UI, ui.data(), sizeof(UVert), (int)ui.size() / 4, u); }
    gfx::end();
}
