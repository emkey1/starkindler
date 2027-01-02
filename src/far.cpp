// The land beyond the detailed blocks. The whole world is there at all times, made from the same blocks as the land round you, so that a
// tree, a house or a floating rock is in sight long before you get to it. Each tile of 32 by 32 m is built on a worker thread from cells of
// 2 by 2 by 2 blocks: one box round whatever is in the cell, with the pictures of the blocks and the light that falls on them. What no
// daylight reaches is left out. Every tile is there in a coarse form, in which two by two by two blocks have become one, and those within
// FAR_FINE or so in a fine one. The renderer lets all three dissolve into one another: see Renderer::draw, and gone() in shaders.h.
#include "world.h"

float farFine(int R) { return std::max(288.0f, (float)(R * CS) + 48); }

static const int FN[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
static const uint8_t FC[6][4][3] = {{{1,0,1},{1,0,0},{1,1,0},{1,1,1}}, {{0,0,0},{0,0,1},{0,1,1},{0,1,0}}, {{0,1,1},{1,1,1},{1,1,0},{0,1,0}}, {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}, {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}, {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}};

void World::far(const Job& j, Done& d) {
    static thread_local std::vector<uint8_t> reg, sky, blk; static thread_local std::vector<int> q; static thread_local std::vector<TVert> vo, vc, vw; vo.clear(); vc.clear(); vw.clear(); q.clear();
    constexpr int W = FAR_TILE; const int S = j.fine ? 1 : 2, N = W / S, NZ = N * N; reg.assign((size_t)W * W * WH, 0); auto c = std::make_shared<ChunkData>(); size_t ed = 0;
    for (int k = 0; k < FAR_CHUNKS * FAR_CHUNKS; k++) { const int kx = k % FAR_CHUNKS, kz = k / FAR_CHUNKS; j.planet->genChunk(j.cx + kx, j.cz + kz, c->b); for (; ed < (size_t)j.upTo[k]; ed++) c->b[j.ed[ed].first] = j.ed[ed].second;
        for (int y = 0; y < WH; y++) for (int z = 0; z < CS; z++) memcpy(&reg[(size_t)((y * W + kz * CS + z) * W + kx * CS)], c->b + (y * CS + z) * CS, CS); }
    for (auto& b : reg) if (isPlant(b) || isGadget(b) || isOpenDoor(b) || ((BLOCKS[b].flags & BF_MODEL) && !BLOCKS[b].light)) b = B_AIR; // too small to see from here
    if (S == 2) for (int y = 0; y < WH / 2; y++) for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) { // whatever most of the eight are, the upper ones first. What is thin stays, or trees would lose their trunks
        uint8_t up = 0; int n = 0, thin = 0, wet = 0; for (int k = 7; k >= 0; k--) { const uint8_t b = reg[(size_t)(((y * 2 + (k >> 2)) * W + z * 2 + (k >> 1 & 1)) * W + x * 2 + (k & 1))]; if (!b) continue; if (b == B_WATER) { wet++; continue; } n++; if (b == B_LOG || b == B_STALK || b == B_CRYSTAL) { thin++; if (!up) up = b; } else if (!up || up == B_LOG) up = b; }
        reg[(size_t)((y * N + z) * N + x)] = n + wet < (thin ? 2 : 4) ? (uint8_t)B_AIR : wet > n ? (uint8_t)B_WATER : up; } // in place: what is written lies before all that is still to be read
    const int WHS = WH / S;
    int H = WHS; while (H > 1) { const uint8_t* r = &reg[(size_t)(H - 1) * NZ]; bool any = false; for (int i = 0; i < NZ && !any; i++) any = r[i] != 0; if (any) break; H--; } H = std::min(WHS, H + 1); H += H & 1;
    auto I = [&](int x, int y, int z) { return y * NZ + z * N + x; };
    // a single block that sticks up out of level ground would lift its whole cell
    for (int y = 0; y + 2 < H; y += 2) for (int z = 0; z < N; z += 2) for (int x = 0; x < N; x += 2) { int low = 0, up = 0, at = 0; for (int k = 0; k < 4; k++) { const int i = I(x + (k & 1), y, z + (k >> 1)); low += isOpaque(reg[(size_t)i]); if (reg[(size_t)(i + NZ)]) { up++; at = i + NZ; } } if (low == 4 && up == 1 && (BLOCKS[reg[(size_t)at]].flags & BF_NATURAL) && reg[(size_t)at] != B_LOG && !reg[(size_t)(at + NZ)]) reg[(size_t)at] = B_AIR; }
    // light, as World::mesh does it, but without what comes in from the tiles next to this one
    const size_t all = (size_t)H * NZ; sky.assign(all, 0); blk.assign(all, 0); int top[FAR_TILE * FAR_TILE];
    for (int k = 0; k < NZ; k++) { int l = 15, y = H - 1; for (; y >= 0 && l > 0; y--) { const uint8_t b = reg[(size_t)(y * NZ + k)]; if (isOpaque(b)) break; if (b == B_WATER) l = std::max(0, l - 2); else if (b == B_LEAF || b == B_LEAF2) l--; sky[(size_t)(y * NZ + k)] = (uint8_t)l; } top[k] = y + 1; }
    for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) { const int k = z * N + x; int m = top[k] + 1; if (x) m = std::max(m, top[k - 1]); if (x < N - 1) m = std::max(m, top[k + 1]); if (z) m = std::max(m, top[k - N]); if (z < N - 1) m = std::max(m, top[k + N]); for (int y = top[k]; y < std::min(H, m); y++) q.push_back(y * NZ + k); }
    auto flood = [&](std::vector<uint8_t>& L) { for (size_t h = 0; h < q.size(); h++) { const int i = q[h], l = L[(size_t)i]; if (l < 2) continue; const int x = i % N, z = i / N % N, y = i / NZ; for (int f = 0; f < 6; f++) { const int a = x + FN[f][0], b = y + FN[f][1], e = z + FN[f][2]; if (a < 0 || b < 0 || e < 0 || a >= N || b >= H || e >= N) continue; const size_t k = (size_t)I(a, b, e); if (isOpaque(reg[k])) continue; const int n = l - (reg[k] == B_WATER ? 2 : 1); if (n > L[k]) { L[k] = (uint8_t)n; q.push_back((int)k); } } } q.clear(); };
    flood(sky); for (size_t i = 0; i < all; i++) if (sky[i] < 7 && !isOpaque(reg[i]) && reg[i] != B_WATER && !BLOCKS[reg[i]].light) reg[i] = B_STONE; // the dark inside of caves and houses: closed off, so that a dark wall stands in the opening
    for (size_t i = 0; i < all; i++) if (const uint8_t l = BLOCKS[reg[i]].light) { blk[i] = l; q.push_back((int)i); } flood(blk);
    float mn = WH, mx = 0; const bool lava = j.planet->lava;
    // The faces, which are put together where they look the same and lie side by side before they become corners of triangles
    struct Flat { uint8_t to, f; int8_t u0, v0, u1, v1; int16_t at; uint32_t look; uint8_t t, l, r, g, b; }; static thread_local std::vector<Flat> flats; flats.clear();
    auto face = [&](int to, int f, const int* a, const int* b, uint8_t t, int l) { // one side of a box from a to b, in blocks, with the picture of block t on it
        const BlockDef& B = BLOCKS[t]; const int ax = f / 2, ua = ax == 0 ? 2 : 0, va = ax == 1 ? 2 : 1; int R = 246, G = 246, U = 246; // 0.965, what single blocks are tinted on average
        if (t == B_TOP || t == B_LEAF || t == B_LEAF2 || t == B_SAND || t == B_SNOW) { const float wx = (float)(j.cx * CS + (a[0] & ~3) * S), wz = (float)(j.cz * CS + (a[2] & ~3) * S), n = floorf((gnoise2(wx / 16, wz / 16, 64, 4242) * 0.5f + gnoise2(wx / 64, wz / 64, 16, 4243) * 0.6f) * 5 + 0.5f) / 5, k = t == B_TOP ? 0.10f : 0.05f; R = (int)(246 * sat(1 - k * 0.6f + n * k)); G = (int)(246 * (1 - k * 0.5f)); U = (int)(246 * sat(1 - k * 0.6f - n * k)); }
        const int s = l >> 4, e = l & 15; l = (s > 13 ? 15 : std::max(1, s / 3 * 3)) << 4 | (e > 1 ? std::min(15, e / 3 * 3 + 1) : 0); const int pic = f == 2 ? B.top : f == 3 ? B.bottom : B.side;
        flats.push_back({(uint8_t)to, (uint8_t)f, (int8_t)a[ua], (int8_t)a[va], (int8_t)b[ua], (int8_t)b[va], (int16_t)(f & 1 ? a[ax] : b[ax]), (uint32_t)pic << 24 | (uint32_t)l << 16 | (uint32_t)R << 8 | (uint32_t)U, t, (uint8_t)l, (uint8_t)R, (uint8_t)G, (uint8_t)U}); mn = std::min(mn, (float)(a[1] * S)); mx = std::max(mx, (float)(b[1] * S)); };
    auto join = [&](bool along) { // along u, then along v; never longer than 8 m, as the land bends with the distance
        std::sort(flats.begin(), flats.end(), [&](const Flat& p, const Flat& q) { const int P[6] = {p.to, p.f, p.at, along ? p.v0 : p.u0, along ? p.v1 : p.u1, 0}, Q[6] = {q.to, q.f, q.at, along ? q.v0 : q.u0, along ? q.v1 : q.u1, 0}; for (int k = 0; k < 5; k++) if (P[k] != Q[k]) return P[k] < Q[k]; if (p.look != q.look) return p.look < q.look; return along ? p.u0 < q.u0 : p.v0 < q.v0; });
        size_t n = 0; for (auto& q : flats) { if (n) { Flat& p = flats[n - 1]; if (p.to == q.to && p.f == q.f && p.at == q.at && p.look == q.look && (along ? p.v0 == q.v0 && p.v1 == q.v1 && p.u1 == q.u0 && q.u1 - p.u0 <= 8 / S : p.u0 == q.u0 && p.u1 == q.u1 && p.v1 == q.v0 && q.v1 - p.v0 <= 8 / S)) { (along ? p.u1 : p.v1) = along ? q.u1 : q.v1; continue; } } flats[n++] = q; } flats.resize(n); };
    for (int y = 0; y < H; y += 2) for (int z = 0; z < N; z += 2) for (int x = 0; x < N; x += 2) for (int kind = 0; kind < 2; kind++) { // first what is solid all through, then leaves and glass
        int a[3] = {9, 9, 9}, b[3] = {-1, -1, -1}, n = 0; for (int k = 0; k < 8; k++) { const int dx = k & 1, dy = k >> 2, dz = k >> 1 & 1; const uint8_t t = reg[(size_t)I(x + dx, y + dy, z + dz)]; if (!t || t == B_WATER || isOpaque(t) == (kind == 1)) continue; n++; const int p[3] = {dx, dy, dz}; for (int e = 0; e < 3; e++) { a[e] = std::min(a[e], p[e]); b[e] = std::max(b[e], p[e] + 1); } }
        if (!n) continue; const int at[3] = {x, y, z}; for (int e = 0; e < 3; e++) { a[e] += at[e]; b[e] += at[e]; }
        for (int f = 0; f < 6; f++) {
            if (f == 3 && y == 0) continue; const int ax = f / 2, ua = ax == 0 ? 2 : 0, va = ax == 1 ? 2 : 1, out = f & 1 ? a[ax] - 1 : b[ax], in = f & 1 ? a[ax] : b[ax] - 1; bool open = false; int ls = -1, lb = 0; uint8_t t[2][2] = {};
            for (int v = a[va]; v < b[va]; v++) for (int u = a[ua]; u < b[ua]; u++) { int p[3]; p[ax] = out; p[ua] = u; p[va] = v; int s = 15, l = 0; bool cover = false;
                if (p[0] < 0 || p[2] < 0 || p[0] >= N || p[2] >= N) { p[ax] = in; if (top[p[2] * N + p[0]] - p[1] > 4 / S) cover = true; } // the next tile decides. Only what lies deep under the ground is surely covered
                else if (p[1] < H) { const size_t i = (size_t)I(p[0], p[1], p[2]); cover = isOpaque(reg[i]) || (kind == 1 && reg[i] && reg[i] != B_WATER); s = sky[i]; l = blk[i]; }
                if (!cover && s >= (kind ? 1 : 7 - 6 * (p[1] < H && p[0] >= 0 && p[2] >= 0 && p[0] < N && p[2] < N && reg[(size_t)I(p[0], p[1], p[2])] == B_WATER))) { open = true; ls = std::max(ls, s); lb = std::max(lb, l); }
                p[ax] = in; for (int w = 0; w < 2; w++) { const size_t i = (size_t)I(p[0], p[1], p[2]); const uint8_t g = reg[i]; if (g && g != B_WATER && isOpaque(g) == (kind == 0)) { t[v - at[va]][u - at[ua]] = g; break; } p[ax] += f & 1 ? 1 : -1; if (p[ax] < at[ax] || p[ax] > at[ax] + 1) break; } }
            if (!open) continue; const int light = ls << 4 | lb; uint8_t any = 0, other = 0; for (auto& r : t) for (uint8_t g : r) if (g) { if (any && g != any) other = g; any = g; } // blocks that look different keep their own piece of the face
            auto look = [&](uint8_t g) { const BlockDef& B = BLOCKS[g]; return (f == 2 ? B.top : f == 3 ? B.bottom : B.side) << 8 | B.emis; };
            if (!other || look(other) == look(any)) {
                face(kind, f, a, b, any, light); continue; }
            for (int v = a[va]; v < b[va]; v++) { const uint8_t g0 = t[v - at[va]][a[ua] - at[ua]], g1 = t[v - at[va]][b[ua] - 1 - at[ua]]; const bool one = b[ua] - a[ua] == 2 && g0 && g1 && look(g0) == look(g1); for (int u = a[ua]; u < b[ua]; u += one ? 2 : 1) { const uint8_t g = t[v - at[va]][u - at[ua]]; if (!g) continue; int p[3] = {a[0], a[1], a[2]}, e[3] = {b[0], b[1], b[2]}; p[va] = v; e[va] = v + 1; if (!one) { p[ua] = u; e[ua] = u + 1; } face(kind, f, p, e, g, light); } } }
    }
    join(true); join(false);
    for (int y = 0; y < H; y++) { uint8_t m[FAR_TILE / 2][FAR_TILE / 2] = {}; bool any = false; for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) { const size_t i = (size_t)I(x, y, z); if (reg[i] != B_WATER) continue; const uint8_t up = y + 1 < H ? reg[i + NZ] : (uint8_t)B_AIR; if (up == B_WATER || isOpaque(up)) continue; any = true; m[z / 2][x / 2] = std::max(m[z / 2][x / 2], (uint8_t)(std::max(1, (int)sky[i]) << 4 | (lava ? 13 : blk[i]))); } // the top of the water, in pieces of up to 8 by 8 m, so that it bends with the land
        if (any) for (int z = 0; z < N / 2; z++) for (int x = 0; x < N / 2; x++) if (const uint8_t l = m[z][x]) { int w = 1, h = 1; while (w < 4 / S && x + w < N / 2 && m[z][x + w] == l) w++; for (bool ok = true; ok && h < 4 / S && z + h < N / 2;) { for (int k = 0; k < w; k++) ok &= m[z + h][x + k] == l; if (ok) h++; } for (int s = 0; s < h; s++) for (int k = 0; k < w; k++) m[z + s][x + k] = 0; const int a[3] = {x * 2, y, z * 2}, b[3] = {(x + w) * 2, y + 1, (z + h) * 2}; face(2, 2, a, b, B_WATER, l); } }
    for (auto& q : flats) { const int ax = q.f / 2, ua = ax == 0 ? 2 : 0, va = ax == 1 ? 2 : 1, w = q.u1 - q.u0, h = q.v1 - q.v0; int a[3], b[3]; a[ax] = b[ax] = q.at; a[ua] = q.u0; b[ua] = q.u1; a[va] = q.v0; b[va] = q.v1; const BlockDef& B = BLOCKS[q.t];
        for (int c0 = 0; c0 < 4; c0++) { TVert v; int p[3]; for (int k = 0; k < 3; k++) p[k] = FC[q.f][c0][k] ? b[k] : a[k]; v.x = (int16_t)(p[0] * 32 * S); v.y = (int16_t)(p[1] * 32 * S - (q.to == 2 ? 4 : 0)); v.z = (int16_t)(p[2] * 32 * S); v.n = q.f; v.ao = q.f == 2 ? 250 : 225; v.u = (uint8_t)(c0 == 1 || c0 == 2 ? w * 16 * S : 0); v.v = (uint8_t)(c0 < 2 ? h * 16 * S : 0); v.layer = q.f == 2 ? B.top : q.f == 3 ? B.bottom : B.side; v.emis = B.emis; v.r = q.r; v.g = q.g; v.b = q.b; v.light = q.l; (q.to == 0 ? vo : q.to == 1 ? vc : vw).push_back(v); } }
    d.nO = (int)vo.size() / 4; d.nC = (int)vc.size() / 4; d.nW = (int)vw.size() / 4; d.nOd = d.nCd = 0; d.minY = mn; d.maxY = mx; d.v.reserve(vo.size() + vc.size() + vw.size()); for (auto* l : {&vo, &vc, &vw}) d.v.insert(d.v.end(), l->begin(), l->end());
}

void World::farApply(Done& d) {
    FarTile& T = tiles[(size_t)(d.cz / FAR_CHUNKS * FAR_N + d.cx / FAR_CHUNKS)]; FarTile::Form& t = d.fine ? T.fine : T.coarse; farFlight--; t.building = false; gfx::freeBuf(t.vb); t.vb = d.v.empty() ? 0 : gfx::newBuf(d.v.data(), d.v.size() * sizeof(TVert));
    farQuads += (size_t)(d.nO + d.nC + d.nW) - (size_t)t.quads(); t.nO = d.nO; t.nC = d.nC; t.nW = d.nW; t.minY = d.minY; t.maxY = d.maxY; if (!t.ok && !d.fine) farReady++; t.ok = true;
}
void World::farStale(int chunk) { FarTile& t = tiles[(size_t)(chunk / NC / FAR_CHUNKS * FAR_N + chunk % NC / FAR_CHUNKS)]; t.fine.stale = t.coarse.stale = true; }
void World::farClear() { for (auto& t : tiles) { gfx::freeBuf(t.fine.vb); gfx::freeBuf(t.coarse.vb); t = FarTile(); } farReady = 0; farQuads = 0; farFlight = 0; }
// Which tiles to build next, nearest first. The detailed land comes before them; while that is still growing, only one of these goes along with it.
void World::farPlan(vec3 cam, int R, std::vector<Job>& add, int room) {
    if (planet->station || farOff) return; room = std::min(room, (inFlight > farFlight ? 1 : helpers() + 1) - farFlight);
    static std::vector<ivec3> ring; if (ring.empty()) { for (int z = -FAR_N / 2; z < FAR_N / 2; z++) for (int x = -FAR_N / 2; x < FAR_N / 2; x++) ring.push_back({x, x * x + z * z, z}); std::stable_sort(ring.begin(), ring.end(), [](const ivec3& a, const ivec3& b) { return a.y < b.y; }); }
    const int tx = (int)floorf(cam.x / FAR_TILE), tz = (int)floorf(cam.z / FAR_TILE), near = R * CS / FAR_TILE - 3, most = (int)(farFine(R) / FAR_TILE) + 2; // the fine ones are there a little before anything of them is to be seen
    for (int pass = 0; pass < 2; pass++) for (auto& o : ring) { const int x = (tx + o.x) & (FAR_N - 1), z = (tz + o.z) & (FAR_N - 1); FarTile& T = tiles[(size_t)(z * FAR_N + x)]; FarTile::Form& t = pass ? T.fine : T.coarse;
        if (pass && o.y > most * most) { if (o.y > (most + 1) * (most + 1) && t.ok && !t.building) { gfx::freeBuf(t.vb); farQuads -= (size_t)t.quads(); t = FarTile::Form(); } continue; }
        if (room <= 0 || t.building || (t.ok && !t.stale) || (t.ok && o.y < near * near)) continue; // what you change round you is built anew when it gets far enough away to matter
        Job j; j.type = JOB_FAR; j.fine = pass; j.cx = x * FAR_CHUNKS; j.cz = z * FAR_CHUNKS; j.epoch = epoch; j.planet = planet; for (int k = 0; k < FAR_CHUNKS * FAR_CHUNKS; k++) { auto it = edits.find((j.cz + k / FAR_CHUNKS) * NC + j.cx + k % FAR_CHUNKS); if (it != edits.end()) for (auto& e : it->second) j.ed.push_back(e); j.upTo[k] = (int)j.ed.size(); }
        t.building = true; t.stale = false; farFlight++; inFlight++; room--; add.push_back(std::move(j)); }
}
void World::finishFar(vec3 cam, int R) { finishAll(cam, R); if (!planet || planet->station) return; do { update(cam, R); lend(); } while (inFlight > 0); for (auto& t : tiles) t.fine.shown = t.coarse.shown = 1; }
