// What ray tracing needs to know: the blocks round you, as the shaders' rays read them (trace() in shaders.h). For every cell four numbers:
// the block, its light, what it is to a ray, and for empty ones how far the next thing is, so that a ray crosses open air in few steps.
#include "render.h"
#include "platform.h"

enum { RK_AIR, RK_WHOLE, RK_CUT, RK_SHAPE, RK_PLANT, RK_WATER }; // the shaders know these by number
static int kindOf(uint8_t b) {
    if (!b || !isBlock(b)) return RK_AIR; if (b == B_WATER) return RK_WATER; const int f = BLOCKS[b].flags; if (f & BF_PLANT) return RK_PLANT; if (f & BF_MODEL) return isGadget(b) ? RK_AIR : RK_SHAPE; /* gadgets move, so they are drawn with the creatures */ return f & BF_CUTOUT ? RK_CUT : RK_WHOLE;
}
static void makeTables(const std::vector<uint8_t>& tex, std::vector<uint8_t>& shapes, std::vector<uint8_t>& info) {
    shapes.assign(256 * 256 * 16, 0); info.assign(256 * 2 * 4, 0);
    for (int b = 0; b < 256; b++) {
        const BlockDef& B = BLOCKS[b]; const int k = kindOf((uint8_t)b); uint8_t* q = &info[(size_t)b * 4]; q[0] = B.top; q[1] = B.side; q[2] = B.bottom; q[3] = (uint8_t)k; info[(size_t)(256 + b) * 4] = B.emis;
        auto put = [&](int x, int y, int z, int layer) { if (x >= 0 && y >= 0 && z >= 0 && x < 16 && y < 16 && z < 16) shapes[((size_t)y * 256 + (size_t)((b >> 4) * 16 + z)) * 256 + (size_t)((b & 15) * 16 + x)] = (uint8_t)(layer + 1); };
        if (k == RK_SHAPE) for (auto& m : blockModel((uint8_t)b)) for (int y = m.a[1]; y < m.b[1]; y++) for (int z = m.a[2]; z < m.b[2]; z++) for (int x = m.a[0]; x < m.b[0]; x++) put(x, y, z, m.tex);
        if (k == RK_PLANT) for (int y = 0; y < 15; y++) for (int i = 0; i < 16; i++) { const int u = std::min(15, std::max(0, (int)((i + 0.5f - 1.6f) / 12.8f * 16))), v = 15 - std::min(15, (int)((y + 0.5f) / 15 * 16)); if (i < 2 || i > 13 || tex[(((size_t)B.side * 16 + (size_t)v) * 16 + (size_t)u) * 4 + 3] < 128) continue; put(i, y, i, B.side); put(i, y, 15 - i, B.side); }
    }
}
static void makeChunk(const ChunkData& d, const ChunkData* light, uint8_t* out) {
    static uint8_t kinds[256]; static bool have = false; if (!have) { have = true; for (int b = 0; b < 256; b++) kinds[b] = (uint8_t)kindOf((uint8_t)b); }
    static uint8_t far_[(WH + 2) * 18 * 18]; memset(far_, 0, sizeof far_); auto at = [](int x, int y, int z) { return ((y + 1) * 18 + z + 1) * 18 + x + 1; };
    for (int z = -1; z <= CS; z++) for (int x = -1; x <= CS; x++) far_[at(x, -1, z)] = far_[at(x, WH, z)] = 120; // open above and below: what is next to this chunk it does not know, so steps end at its sides
    for (int y = 0; y < WH; y++) for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) far_[at(x, y, z)] = kinds[d.b[Planet::idx(x, y, z)]] ? 0 : 120;
    int back[13], n = 0; for (int dy = -1; dy <= 0; dy++) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (dy < 0 || dz < 0 || (dz == 0 && dx < 0)) back[n++] = (dy * 18 + dz) * 18 + dx;
    for (int y = 0; y < WH; y++) for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { const int i = at(x, y, z); int m = far_[i]; if (!m) continue; for (int k = 0; k < 13; k++) m = std::min(m, far_[i + back[k]] + 1); far_[i] = (uint8_t)m; }
    for (int y = WH - 1; y >= 0; y--) for (int z = CS - 1; z >= 0; z--) for (int x = CS - 1; x >= 0; x--) { const int i = at(x, y, z); int m = far_[i]; if (!m) continue; for (int k = 0; k < 13; k++) m = std::min(m, far_[i - back[k]] + 1); far_[i] = (uint8_t)m; }
    for (int y = 0; y < WH; y++) for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { const int i = Planet::idx(x, y, z); uint8_t* q = out + (size_t)i * 4; q[0] = d.b[i]; q[1] = light ? light->b[i] : 0xF0; q[2] = kinds[d.b[i]]; q[3] = far_[at(x, y, z)]; }
}
bool Renderer::feedRays(const Scene& s, Frame& f) {
    if (!s.world) return false; if (gfx::traceWorks() && !rayOk) { std::vector<uint8_t> shapes, info; makeTables(tex, shapes, info); rayOk = gfx::traceReady(shapes.data(), info.data()); for (auto& r : raySlots) r = {-1, false, nullptr, nullptr}; } if (!rayOk) return false;
    const int N = gfx::RT_SIDE, bx = (int)floorf(s.cam.x / CS + 0.5f) - N / 2, bz = (int)floorf(s.cam.z / CS + 0.5f) - N / 2; static std::vector<uint8_t> buf(gfx::RT_CHUNK);
    struct Todo { int cx, cz; float d; bool mine; }; Todo todo[gfx::RT_SIDE * gfx::RT_SIDE]; int n = 0;
    for (int z = bz; z < bz + N; z++) for (int x = bx; x < bx + N; x++) {
        const Chunk& c = s.world->chunks[(size_t)((z & (NC - 1)) * NC + (x & (NC - 1)))]; RaySlot& r = raySlots[(z & (N - 1)) * N + (x & (N - 1))]; const int id = (z & (NC - 1)) * NC + (x & (NC - 1)); const bool mine = r.chunk == id && r.data; if (mine && r.data == c.data && r.light == c.light) continue;
        if (!mine && !r.empty) { gfx::traceChunk(x, z, nullptr); r = RaySlot(); } // what was here is somewhere else
        if (!c.data) { if (mine) { gfx::traceChunk(x, z, nullptr); r = RaySlot(); } continue; } todo[n++] = {x, z, hypotf(((float)x + 0.5f) * CS - s.cam.x, ((float)z + 0.5f) * CS - s.cam.z), mine}; }
    std::sort(todo, todo + n, [](const Todo& a, const Todo& b) { return a.d < b.d; }); const int most = rayFed ? 6 : 64; rayFed = true; // the nearest first, a few each frame
    for (int i = 0; i < n && i < most; i++) { const int id = (todo[i].cz & (NC - 1)) * NC + (todo[i].cx & (NC - 1)); const Chunk& c = s.world->chunks[(size_t)id]; RaySlot& r = raySlots[(todo[i].cz & (N - 1)) * N + (todo[i].cx & (N - 1))]; makeChunk(*c.data, c.light.get(), buf.data()); gfx::traceChunk(todo[i].cx, todo[i].cz, buf.data()); r = {id, false, c.data, c.light}; }
    f.rt = {1, gPlat.trace > 1 ? 1.0f : 0.0f, gPlat.trace > 2 ? 1.0f : 0.0f, gPlat.softShadows ? 1.0f : 0.0f}; f.rtBox = {(float)bx * CS, (float)bz * CS, (float)(bx + N) * CS, (float)(bz + N) * CS};
    const vec3 low(floorf(s.cam.x) - 32, floorf(s.cam.y) - 16, floorf(s.cam.z) - 32); if (gPlat.trace < 3) gathers = 0; else { f.rtG = {low, (float)(gathers % 4096)}; f.rtP = {gatherLow, gathers ? 1.0f : 0.0f}; gatherLow = low; gathers++; } return true;
}
