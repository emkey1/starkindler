#include "world.h"

// ---- one job --------------------------------------------------------------------------------
void World::run(const Job& j, Done& d) {
    d.type = j.type; d.cx = j.cx; d.cz = j.cz; d.epoch = j.epoch; d.fine = j.fine;
    if (j.type == JOB_GROW) { auto c = std::make_shared<ChunkData>(); j.planet->genChunk(j.cx, j.cz, c->b); for (auto& e : j.ed) c->b[e.first] = e.second; d.data = c; } else if (j.type == JOB_FAR) far(j, d); else mesh(j, d);
}

#ifndef __wasm__
// ---- who does them: threads -------------------------------------------------------------------
World::World() {
    chunks.resize(NC * NC); tiles.resize(FAR_N * FAR_N); int n = (int)std::thread::hardware_concurrency(); n = std::max(1, std::min(6, n - 2 < 2 ? n - 0 : n - 2));
    for (int i = 0; i < n; i++) threads.emplace_back([this] { worker(); });
}
World::~World() { { std::lock_guard<std::mutex> l(mu); stop = true; } cv.notify_all(); for (auto& t : threads) t.join(); }
void World::worker() {
    for (;;) {
        Job j; { std::unique_lock<std::mutex> l(mu); cv.wait(l, [&] { return stop || !jobs.empty(); }); if (stop) return; j = std::move(jobs.front()); jobs.pop_front(); }
        Done d; run(j, d); { std::lock_guard<std::mutex> l(mu); done.push_back(std::move(d)); } cvDone.notify_one();
    }
}
int World::helpers() const { return (int)threads.size(); }
void World::forget() { std::unique_lock<std::mutex> l(mu); inFlight -= (int)jobs.size(); jobs.clear(); epoch++; while (inFlight > 0) { if (done.empty()) cvDone.wait(l); inFlight -= (int)done.size(); done.clear(); } inFlight = 0; }
void World::collect() { std::unique_lock<std::mutex> l(mu); int n = 0; std::deque<Done> take; while (!done.empty() && n < 8) { take.push_back(std::move(done.front())); done.pop_front(); n++; } l.unlock(); for (auto& d : take) apply(d); }
void World::submit(std::vector<Job>& add, size_t urgent) { { std::lock_guard<std::mutex> l(mu); for (size_t i = 0; i < add.size(); i++) if (i < urgent) jobs.push_front(std::move(add[i])); else jobs.push_back(std::move(add[i])); } cv.notify_all(); }
void World::lend() { std::unique_lock<std::mutex> l(mu); if (done.empty()) cvDone.wait_for(l, std::chrono::milliseconds(20)); }
#else
// ---- who does them: Web Workers, or the page itself a little each frame when it may not have any -----
extern "C" int __cxa_thread_atexit(void (*)(void*), void*, void*) { return 0; } // the one thread there is never ends
World::World() { chunks.resize(NC * NC); tiles.resize(FAR_N * FAR_N); }
World::~World() {}
int World::helpers() const { return std::max(1, platWorkers()); }
void World::retry() { pause(); }
void World::forget() { jobs.clear(); done.clear(); epoch++; inFlight = 0; } // answers still on their way carry the old number and are thrown away
Pack World::pack(const Job& j) {
    Pack o; o.b.reserve(j.type == JOB_MESH ? 9 * sizeof(ChunkData) + 64 : 64 + j.ed.size() * 3); o.put(j.type); o.put(j.cx); o.put(j.cz); o.put(j.epoch); o.put(j.light); o.put(j.fine); o.put(j.planet->seed); o.put((int)j.planet->biome); o.put(j.planet->station); o.put(j.planet->exotic); o.put(j.planet->grade); o.put(j.planet->flag); o.put(j.planet->works); o.put(j.planet->town.spec); o.put(j.planet->ruin.s);
    if (j.type == JOB_MESH) for (auto& n : j.n) o.raw(n->b, sizeof n->b); else { o.put(j.upTo); o.put((int)j.ed.size()); for (auto& e : j.ed) { o.put(e.first); o.put(e.second); } } return o;
}
std::vector<uint8_t> World::runPacked(Unpack in) {
    static Planet P; static bool have = false; // the worker's own copy of the planet, or base, everybody is on
    Job j; j.type = in.get<int>(); j.cx = in.get<int>(); j.cz = in.get<int>(); j.epoch = in.get<int>(); j.light = in.get<bool>(); j.fine = in.get<bool>(); uint32_t seed = in.get<uint32_t>(); Biome bio = (Biome)in.get<int>(); int station = in.get<int>(), exotic = in.get<int>(), grade = in.get<int>(), flag = in.get<int>(), works = in.get<int>(); TownSpec town = in.get<TownSpec>(); RuinSpec ruin = in.get<RuinSpec>();
    if (!have || P.seed != seed || P.biome != bio || P.station != station || P.grade != grade || P.flag != flag || P.works != works) { P = station ? makeBase(seed, station, "", exotic, grade, flag, works) : makePlanet(seed, bio); P.town.spec = town; if (j.type != JOB_MESH) P.prepare(); have = true; } else if (j.type != JOB_MESH) { if (P.town.spec != town) P.settle(town); if (!P.ready) P.prepare(); } if (P.ruin.s != ruin) P.dig(ruin); j.planet = &P;
    if (j.type == JOB_MESH) for (auto& n : j.n) { auto c = std::make_shared<ChunkData>(); in.raw(c->b, sizeof c->b); n = c; } else { in.raw(j.upTo, sizeof j.upTo); for (int k = in.get<int>(); k > 0; k--) { uint16_t i = in.get<uint16_t>(); uint8_t b = in.get<uint8_t>(); j.ed.push_back({i, b}); } }
    Done d; run(j, d); Pack o; o.put(d.type); o.put(d.cx); o.put(d.cz); o.put(d.epoch); o.put(d.fine); if (d.type == JOB_GROW) o.raw(d.data->b, sizeof d.data->b); else { for (int v : {d.nO, d.nOd, d.nC, d.nCd, d.nW}) o.put(v); o.put(d.minY); o.put(d.maxY); o.put((int)d.v.size()); o.raw(d.v.data(), d.v.size() * sizeof(TVert)); o.put(d.light != nullptr); if (d.light) o.raw(d.light->b, sizeof d.light->b); } return std::move(o.b);
}
void World::receive(Unpack in) {
    Done d; d.type = in.get<int>(); d.cx = in.get<int>(); d.cz = in.get<int>(); d.epoch = in.get<int>(); d.fine = in.get<bool>(); if (d.epoch != epoch) return;
    if (d.type == JOB_GROW) { auto c = std::make_shared<ChunkData>(); in.raw(c->b, sizeof c->b); d.data = c; } else { d.nO = in.get<int>(); d.nOd = in.get<int>(); d.nC = in.get<int>(); d.nCd = in.get<int>(); d.nW = in.get<int>(); d.minY = in.get<float>(); d.maxY = in.get<float>(); d.v.resize((size_t)in.get<int>()); in.raw(d.v.data(), d.v.size() * sizeof(TVert)); if (in.get<bool>()) { auto l = std::make_shared<ChunkData>(); in.raw(l->b, sizeof l->b); d.light = l; } } done.push_back(std::move(d)); pump();
}
void World::pump() { if (alone || !platWorkers()) return; while (!jobs.empty() && platSend(pack(jobs.front()).b)) jobs.pop_front(); }
void World::collect() {
    auto one = [&] { Done d; run(jobs.front(), d); jobs.pop_front(); done.push_back(std::move(d)); }; if (alone) { while (!jobs.empty()) one(); } else if (!platWorkers()) { double until = platSeconds() + 0.005; while (!jobs.empty() && platSeconds() < until) one(); }
    for (int n = 0; !done.empty() && (n < 8 || alone); n++) { Done d = std::move(done.front()); done.pop_front(); apply(d); } pump();
}
void World::submit(std::vector<Job>& add, size_t urgent) { for (size_t i = 0; i < add.size(); i++) if (i < urgent) jobs.push_front(std::move(add[i])); else jobs.push_back(std::move(add[i])); pump(); }
std::vector<uint8_t> runJob(const uint8_t* job, size_t n) { Unpack in{job, job + n}; int kind = JOB_GROW; if (n >= 4) memcpy(&kind, job, 4); if (kind == JOB_CAMP) { in.get<int>(); return campJob(in); } if (kind == JOB_SITES) { in.get<int>(); return sitesJob(in); } return World::runPacked(in); }
void World::lend() {} // a page cannot stop and wait for its workers, so finishAll does the work itself
#endif

void World::pause() { forget(); for (auto& c : chunks) { if (c.meshing) c.dirty = true; if (c.generating && c.data) c.stale = true; c.generating = c.meshing = false; } for (auto& T : tiles) for (auto* t : {&T.fine, &T.coarse}) { if (t->building) t->stale = true; t->building = false; } farFlight = 0; } // nobody touches the planet until the next update
void World::again(const std::vector<int>& list) { for (int i : list) { farStale(i); if (chunks[(size_t)i].data) chunks[(size_t)i].stale = true; } } // grown anew, while what is there stays in sight
void World::load(const Planet* p, const Edits& e) { unload(); planet = p; edits = e; }
void World::unload() { forget(); for (auto& c : chunks) { gfx::freeBuf(c.vb); c = Chunk(); } farClear(); planet = nullptr; edits.clear(); quadsTotal = 0; meshed = 0; }
void World::apply(Done& d) {
    inFlight--; if (d.epoch != epoch) return; if (d.type == JOB_FAR) { farApply(d); return; } Chunk& c = chunks[d.cz * NC + d.cx];
    if (d.type == 0) { bool again = c.data != nullptr; if (again) { auto it = edits.find(d.cz * NC + d.cx); if (it != edits.end()) { auto n = std::make_shared<ChunkData>(*d.data); for (auto& e : it->second) n->b[e.first] = e.second; d.data = n; } } /* with what you built or broke while it grew */ c.data = d.data; c.generating = false; c.dirty = true; if (again) for (int k = 0; k < 9; k++) { Chunk& q = chunks[(size_t)(((d.cz + k / 3 - 1) & (NC - 1)) * NC + ((d.cx + k % 3 - 1) & (NC - 1)))]; if (q.data) q.dirty = true; } return; }
    c.meshing = false; c.light = d.light; if (wantLight && !d.light) c.dirty = true; gfx::freeBuf(c.vb); quadsTotal -= c.nOpaque + c.nDeep + c.nCut + c.nCutDeep + c.nWater; c.vb = d.v.empty() ? 0 : gfx::newBuf(d.v.data(), d.v.size() * sizeof(TVert)); c.nOpaque = d.nO; c.nDeep = d.nOd; c.nCutDeep = d.nCd; c.nCut = d.nC; c.nWater = d.nW; c.minY = d.minY; c.maxY = d.maxY; if (!c.hasMesh) meshed++; c.hasMesh = true; quadsTotal += c.nOpaque + c.nDeep + c.nCut + c.nCutDeep + c.nWater;
}
void World::update(vec3 cam, int R) {
    if (!planet) return;
    collect(); static bool kept = false; if (kept != wantLight) { kept = wantLight; for (auto& c : chunks) { if (!kept) c.light = nullptr; else if (c.hasMesh && !c.light) c.dirty = true; } }
    if (orderR != R) { orderR = R; order.clear(); for (int z = -R - 1; z <= R + 1; z++) for (int x = -R - 1; x <= R + 1; x++) { int d = x * x + z * z; if (d <= (R + 1) * (R + 1) + 1) order.push_back({x, d, z}); } std::stable_sort(order.begin(), order.end(), [](const ivec3& a, const ivec3& b) { return a.y < b.y; }); }
    int ccx = (int)floorf(cam.x / CS), ccz = (int)floorf(cam.z / CS); int cap = helpers() * 3 + 2, budget = cap - inFlight;
    std::vector<Job> add;
    auto at = [&](int x, int z) -> Chunk& { return chunks[(z & (NC - 1)) * NC + (x & (NC - 1))]; };
    auto tryMesh = [&](int cx, int cz) { Chunk& c = at(cx, cz); if (!c.data || c.meshing || !c.dirty) return false; Job j; j.type = 1; j.cx = cx & (NC - 1); j.cz = cz & (NC - 1); j.epoch = epoch; j.light = wantLight; j.planet = planet; for (int k = 0; k < 9; k++) { Chunk& q = at(cx + k % 3 - 1, cz + k / 3 - 1); if (!q.data) return false; j.n[k] = q.data; } c.dirty = false; c.meshing = true; add.push_back(std::move(j)); inFlight++; budget--; return true; };
    for (int k = 0; k < 9; k++) { int x = ccx + k % 3 - 1, z = ccz + k / 3 - 1; Chunk& c = at(x, z); if (c.urgent && !c.meshing) { c.urgent = false; tryMesh(x, z); } }
    size_t urgentN = add.size();
    for (auto& o : order) {
        if (budget <= 0) break; int x = ccx + o.x, z = ccz + o.z; Chunk& c = at(x, z);
        if (!c.data || (c.stale && !c.generating)) { if (!c.generating) { c.generating = true; c.stale = false; Job j; j.type = 0; j.cx = x & (NC - 1); j.cz = z & (NC - 1); j.epoch = epoch; j.planet = planet; auto it = edits.find(j.cz * NC + j.cx); if (it != edits.end()) for (auto& e : it->second) j.ed.push_back(e); add.push_back(std::move(j)); inFlight++; budget--; } }
        else if (o.y <= R * R) tryMesh(x, z);
    }
    farPlan(cam, R, add, budget); if (!add.empty()) submit(add, urgentN);
    static int tick = 0; if (++tick % 30 == 0) for (int i = 0; i < NC * NC; i++) { Chunk& c = chunks[i]; if (!c.data || c.meshing) continue; int dx = ((i % NC - ccx + NC * 3 / 2) & (NC - 1)) - NC / 2, dz = ((i / NC - ccz + NC * 3 / 2) & (NC - 1)) - NC / 2; if (dx * dx + dz * dz > (R + 4) * (R + 4)) { gfx::freeBuf(c.vb); quadsTotal -= c.nOpaque + c.nDeep + c.nCut + c.nCutDeep + c.nWater; if (c.hasMesh) meshed--; c = Chunk(); } }
}
bool World::readyAround(float x, float z, int r) const { int cx = (int)floorf(x / CS), cz = (int)floorf(z / CS); for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) if (!chunks[((cz + a) & (NC - 1)) * NC + ((cx + b) & (NC - 1))].hasMesh) return false; return true; }
void World::finishAll(vec3 cam, int R) {
#ifdef __wasm__
    retry(); struct Alone { bool& a; Alone(bool& x) : a(x) { a = true; } ~Alone() { a = false; } } alone_(alone);
#endif
    struct NoFar { bool& a; bool was; NoFar(bool& x) : a(x), was(x) { a = true; } ~NoFar() { a = was; } } noFar(farOff); fresh = true; // the land beyond can wait
    for (int i = 0; i < 100000; i++) { update(cam, R); int before = inFlight; if (before == 0) { bool pend = false; int ccx = (int)floorf(cam.x / CS), ccz = (int)floorf(cam.z / CS); for (auto& o : order) { Chunk& c = chunks[((ccz + o.z) & (NC - 1)) * NC + ((ccx + o.x) & (NC - 1))]; if (!c.data || c.stale || (o.y <= R * R && (!c.hasMesh || c.dirty))) { pend = true; break; } } if (!pend) return; continue; }
        lend(); }
}
uint8_t World::get(int x, int y, int z) const {
    if (y < 0) return B_BEDROCK; if (y >= WH) return B_AIR; x = wrapi(x); z = wrapi(z); auto& d = chunks[(z / CS) * NC + x / CS].data; return d ? d->b[Planet::idx(x % CS, y, z % CS)] : (uint8_t)B_STONE;
}
bool World::edited(int x, int y, int z) const {
    if (y < 0 || y >= WH) return false; x = wrapi(x); z = wrapi(z); auto c = edits.find((z / CS) * NC + x / CS); return c != edits.end() && c->second.count((uint16_t)Planet::idx(x % CS, y, z % CS)) > 0;
}
void World::set(int x, int y, int z, uint8_t v, bool record) {
    if (y < 1 || y >= WH) return; x = wrapi(x); z = wrapi(z); int cx = x / CS, cz = z / CS, lx = x % CS, lz = z % CS; Chunk& c = chunks[cz * NC + cx]; int i = Planet::idx(lx, y, lz);
    if (record) { edits[cz * NC + cx][(uint16_t)i] = v; farStale(cz * NC + cx); } if (!c.data) return; uint8_t old = c.data->b[i]; auto n = std::make_shared<ChunkData>(*c.data); n->b[i] = v; c.data = n; c.dirty = c.urgent = true;
    int reach = (BLOCKS[v].light > 0 || BLOCKS[old].light > 0) ? 14 : 3;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (a || b) { int dx = a < 0 ? lx : a > 0 ? CS - 1 - lx : 0, dz = b < 0 ? lz : b > 0 ? CS - 1 - lz : 0; if (dx < reach && dz < reach) { Chunk& q = chunks[((cz + b) & (NC - 1)) * NC + ((cx + a) & (NC - 1))]; q.dirty = true; if (dx < 1 && dz < 1) q.urgent = true; } }
}
int World::groundY(float x, float z, int from) const { int ix = (int)floorf(x), iz = (int)floorf(z); if (planet && !chunks[(size_t)((wrapi(iz) / CS) * NC + wrapi(ix) / CS)].data) return planet->topSolid(ix, iz) + 1; // not streamed in yet: ask the generator
    for (int y = std::min(from, WH - 1); y > 0; y--) if (solid(ix, y, iz)) return y + 1; return 1; }
int World::lightAt(int x, int y, int z) const { for (int k = y + 1; k < WH; k++) if (isOpaque(get(x, k, z))) return 0; return 1; }
static bool touches(uint8_t b, vec3 o, vec3 d, float from, float to, bool climbs) { // whether a ray meets a thin thing on its way through that cell, rather than passing over it
    if (b == B_LEVER || b == B_BUTTON) return true; for (int k = 0; k <= 8; k++) { vec3 q = o + d * (from + (to - from) * (float)k / 8); if (q.y < (b == B_WIRE ? 0.16f : 0.28f) || (climbs && fabsf(q.x - 0.5f) < 0.2f && fabsf(q.z - 0.5f) < 0.2f)) return true; } return false;
}
RayHit World::raycast(vec3 o, vec3 d, float maxD, bool plants) const {
    RayHit h; ivec3 p{(int)floorf(o.x), (int)floorf(o.y), (int)floorf(o.z)}; int st[3]; float tm[3], td[3]; const float* O = &o.x; const float* D = &d.x; int* P = &p.x;
    for (int k = 0; k < 3; k++) { st[k] = D[k] > 0 ? 1 : -1; td[k] = D[k] != 0 ? fabsf(1 / D[k]) : 1e9f; tm[k] = D[k] != 0 ? (D[k] > 0 ? P[k] + 1 - O[k] : O[k] - P[k]) * td[k] : 1e9f; }
    ivec3 n; float t = 0;
    while (t <= maxD) { uint8_t b = get(p.x, p.y, p.z); if (isSolid(b) || (plants && (isPlant(b) || isOpenDoor(b) || (isThin(b) && touches(b, o - vec3((float)p.x, (float)p.y, (float)p.z), d, t, std::min(tm[0], std::min(tm[1], tm[2])), b == B_WIRE && (isGadget(get(p.x, p.y + 1, p.z)) || isGadget(get(p.x, p.y - 1, p.z)))))))) { h.hit = true; h.p = p; h.n = isThin(b) && n == ivec3{} ? ivec3{0, 1, 0} : n; h.block = b; h.dist = t; return h; } int a = tm[0] < tm[1] ? (tm[0] < tm[2] ? 0 : 2) : (tm[1] < tm[2] ? 1 : 2); t = tm[a]; tm[a] += td[a]; P[a] += st[a]; n = {}; (&n.x)[a] = -st[a]; }
    return h;
}

// ---- lighting and meshing (worker threads) --------------------------------------------------
static const int FN[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
static const uint8_t FC[6][4][3] = {{{1,0,1},{1,0,0},{1,1,0},{1,1,1}}, {{0,0,0},{0,0,1},{0,1,1},{0,1,0}}, {{0,1,1},{1,1,1},{1,1,0},{0,1,0}}, {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}, {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}, {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}};
static const uint8_t FUV[4][2] = {{0, 16}, {16, 16}, {16, 0}, {0, 0}};
void World::mesh(const Job& j, Done& d) {
    constexpr int W = 48; static thread_local std::vector<uint8_t> reg, sky, blk; static thread_local std::vector<int> q;
    int H = 1; for (int k = 0; k < 9; k++) for (int y = WH - 1; y >= H; y--) { const uint8_t* r = j.n[k]->b + y * CS * CS; bool any = false; for (int i = 0; i < CS * CS && !any; i++) any = r[i] != 0; if (any) { H = y + 1; break; } }
    H = std::min(WH, H + 2); size_t N = (size_t)W * W * H; reg.assign(N, 0); sky.assign(N, 0); blk.assign(N, 0); q.clear();
    for (int y = 0; y < H; y++) for (int z = 0; z < W; z++) for (int k = 0; k < 3; k++) memcpy(&reg[(y * W + z) * W + k * CS], j.n[(z / CS) * 3 + k]->b + (y * CS + z % CS) * CS, CS);
    auto I = [&](int x, int y, int z) { return (y * W + z) * W + x; }; static const int DI[6] = {1, -1, W * W, -W * W, W, -W};
    int low[W * W];
    for (int z = 0; z < W; z++) for (int x = 0; x < W; x++) { int l = 15, y = H - 1; low[z * W + x] = 0; for (; y >= 0 && l > 0; y--) { uint8_t b = reg[I(x, y, z)]; if (isOpaque(b)) break; if (b == B_WATER) l = std::max(0, l - 2); else if (b == B_LEAF || b == B_LEAF2) l = std::max(0, l - 1); sky[I(x, y, z)] = (uint8_t)l; } low[z * W + x] = y + 1; }
    for (int z = 1; z < W - 1; z++) for (int x = 1; x < W - 1; x++) { int m = std::max(std::max(low[z * W + x - 1], low[z * W + x + 1]), std::max(low[z * W - W + x], low[z * W + W + x])); for (int y = low[z * W + x]; y < std::min(H, std::max(m, low[z * W + x] + 1)); y++) q.push_back(I(x, y, z)); }
    auto flood = [&](std::vector<uint8_t>& L) { for (size_t h = 0; h < q.size(); h++) { int i = q[h], l = L[i]; if (l < 2) continue; int x = i % W, z = (i / W) % W, y = i / (W * W); for (int f = 0; f < 6; f++) { if ((f == 0 && x == W - 1) || (f == 1 && x == 0) || (f == 2 && y == H - 1) || (f == 3 && y == 0) || (f == 4 && z == W - 1) || (f == 5 && z == 0)) continue; int k = i + DI[f]; uint8_t b = reg[k]; if (isOpaque(b)) continue; int n = l - (b == B_WATER ? 2 : 1); if (n > L[k]) { L[k] = (uint8_t)n; q.push_back(k); } } } q.clear(); };
    flood(sky);
    for (size_t i = 0; i < N; i++) if (uint8_t l = BLOCKS[reg[i]].light) { blk[i] = l; q.push_back((int)i); }
    flood(blk);
    if (j.light) { auto l = std::make_shared<ChunkData>(); memset(l->b, 0xF0, sizeof l->b); for (int y = 0; y < H; y++) for (int z = 0; z < CS; z++) for (int x = 0; x < CS; x++) { int i = I(x + CS, y, z + CS); l->b[Planet::idx(x, y, z)] = (uint8_t)(sky[i] << 4 | blk[i]); } d.light = l; }
    static thread_local std::vector<uint8_t> view; view.resize(N); // which sides of a window you can see out of: the ones with less of the sky than the side across from them. Only windows have an entry
    auto roofed = [&](int i, int x, int z, int y, int f) { int n = 0, sx = FN[f][2], sz = FN[f][0]; for (int t = -3; t <= 3; t++) for (int k = 1; k <= 3; k++) { int dx = FN[f][0] * k + sx * t, dz = FN[f][2] * k + sz * t; if (isOpaque(reg[i + dz * W + dx])) break; n += y < low[(z + dz) * W + x + dx]; } return n; }; // under a stairwell to the roof it is as bright as in the street, but there is a ceiling beside it
    for (int y = 0; y < H; y++) for (int z = CS - 1; z <= 2 * CS; z++) for (int x = CS - 1; x <= 2 * CS; x++) { int i = I(x, y, z); if (!isWindow(reg[i])) continue; view[i] = 0;
        for (int f : {0, 1, 4, 5}) { int a = i + DI[f], c = i + DI[f ^ 1]; if (isOpaque(reg[a]) || isOpaque(reg[c]) || !(sky[a] != sky[c] ? sky[a] < sky[c] : roofed(i, x, z, y, f) > roofed(i, x, z, y, f ^ 1))) continue; view[i] |= (uint8_t)(1 << f); sky[i] = std::max(sky[i], (uint8_t)(sky[c] - 1)); blk[i] = std::max(blk[i], (uint8_t)std::max(0, std::max(blk[a], blk[c]) - 1)); } } // some light for the wall around the pane
    static thread_local std::vector<TVert> vo, vc, vw, vod, vcd; vo.clear(); vc.clear(); vw.clear(); vod.clear(); vcd.clear(); float mn = WH, mxy = 0; const Planet* P = j.planet; bool lava = P->lava;
    for (int y = 0; y < H; y++) for (int z = CS; z < 2 * CS; z++) for (int x = CS; x < 2 * CS; x++) {
        int i = I(x, y, z); uint8_t b = reg[i]; if (!b) continue; const BlockDef& B = BLOCKS[b]; int lx = x - CS, lz = z - CS, wx = j.cx * CS + lx, wz = j.cz * CS + lz; uint32_t hs = hash3(wx, y, wz, 77); auto all = [&] { return vo.size() + vc.size() + vw.size() + vod.size() + vcd.size(); }; size_t before = all();
        if (B.flags & BF_PLANT) {
            float ox = ((hs & 15) - 7.5f) * 0.35f, oz = (((hs >> 4) & 15) - 7.5f) * 0.35f; uint8_t li = (uint8_t)(sky[i] << 4 | blk[i]), t = (uint8_t)(225 + (hs >> 8) % 30); float h = 0.85f + ((hs >> 12) & 7) * 0.04f;
            for (int k = 0; k < 2; k++) for (int c = 0; c < 4; c++) { float u = (c == 0 || c == 3) ? 0.1f : 0.9f, v = c < 2 ? 0 : h; TVert t4; t4.x = (int16_t)((lx + u) * 32 + ox); t4.y = (int16_t)((y + v) * 32); t4.z = (int16_t)((lz + (k ? 1 - u : u)) * 32 + oz); t4.n = 6; t4.ao = c < 2 ? 190 : 255; t4.u = FUV[c][0]; t4.v = FUV[c][1]; t4.layer = B.side; t4.emis = B.emis; t4.r = t4.g = t4.b = t; t4.light = li; (sky[i] ? vc : vcd).push_back(t4); }
        } else if (isGadget(b) && (B.flags & BF_MODEL)) { // drawn afresh every frame instead, because they move and light up
        } else if (B.flags & BF_MODEL) {
            uint8_t li = (uint8_t)(sky[i] << 4 | blk[i]);
            for (auto& m : blockModel(b)) for (int f = 0; f < 6; f++) for (int c = 0; c < 4; c++) { TVert t; int p[3]; for (int k = 0; k < 3; k++) p[k] = FC[f][c][k] ? m.b[k] : m.a[k]; t.x = (int16_t)(lx * 32 + p[0] * 2); t.y = (int16_t)(y * 32 + p[1] * 2); t.z = (int16_t)(lz * 32 + p[2] * 2); t.n = (uint8_t)f; t.ao = p[1] < 3 && f != 2 ? 170 : 255; int ua = f < 2 ? 2 : 0, va = (f == 2 || f == 3) ? 2 : 1; t.u = (uint8_t)std::min(16, std::max(0, p[ua])); t.v = (uint8_t)std::min(16, std::max(0, va == 1 ? 16 - p[1] : p[2])); t.layer = m.tex; t.emis = m.emis; t.r = t.g = t.b = 250; t.light = li; (sky[i] ? vo : vod).push_back(t); }
        } else if (b == B_WATER) {
            bool top = y + 1 >= H || reg[i + W * W] != B_WATER; uint8_t li = (uint8_t)(sky[i] << 4 | blk[i]); if (lava) li |= 13;
            for (int f = 0; f < 6; f++) { if (f == 2 ? !top : false) continue; int ny = y + FN[f][1]; if (ny < 0) continue; uint8_t nb = ny >= H ? (uint8_t)B_AIR : reg[i + DI[f]]; if (nb == B_WATER || isOpaque(nb)) continue; if (f != 2 && f != 3 && !isPlant(nb) && nb != B_AIR && !(BLOCKS[nb].flags & (BF_CUTOUT | BF_MODEL))) continue;
                for (int c = 0; c < 4; c++) { TVert t; t.x = (int16_t)((lx + FC[f][c][0]) * 32); t.y = (int16_t)((y + FC[f][c][1]) * 32 - (top && FC[f][c][1] ? 4 : 0)); t.z = (int16_t)((lz + FC[f][c][2]) * 32); t.n = (uint8_t)f; t.ao = 255; t.u = FUV[c][0]; t.v = FUV[c][1]; t.layer = TX_WATER; t.emis = 0; t.r = t.g = t.b = 255; t.light = li; vw.push_back(t); } }
        } else {
            bool cut = B.flags & BF_CUTOUT; float tint = 0.93f + (hs & 31) / 31.0f * 0.07f; float tr = tint, tg = tint, tb = tint;
            if (b == B_TOP || b == B_LEAF || b == B_LEAF2 || b == B_SAND || b == B_SNOW) { float n = gnoise2(wx / 16.0f, wz / 16.0f, 64, 4242) * 0.5f + gnoise2(wx / 64.0f, wz / 64.0f, 16, 4243) * 0.6f; float k = b == B_TOP ? 0.10f : 0.05f; tr *= 1 - k * 0.6f + n * k; tg *= 1 - k * 0.5f; tb *= 1 - k * 0.6f - n * k; }
            uint8_t R = (uint8_t)(sat(tr) * 255), G = (uint8_t)(sat(tg) * 255), Bc = (uint8_t)(sat(tb) * 255);
            for (int f = 0; f < 6; f++) {
                int ny = y + FN[f][1]; if (ny < 0) continue; int o = i + DI[f]; uint8_t nb = ny >= H ? (uint8_t)B_AIR : reg[o]; bool inner = isWindow(b) && (view[i] >> f & 1), reveal = isWindow(nb) && view[o] && !(isWindow(b) && view[i]); if ((isOpaque(nb) && !reveal) || (cut && nb == b)) continue; // reveal: the thickness of the wall, seen through the window in it
                int ax = f / 2, ua = ax == 0 ? 2 : 0, va = ax == 1 ? 2 : 1; int st[3] = {1, W * W, W}; int ao[4], sl[4], bl[4];
                for (int c = 0; c < 4; c++) {
                    if (ny >= H) { ao[c] = 3; sl[c] = 15 * 16; bl[c] = 0; continue; }
                    int du = FC[f][c][ua] ? 1 : -1, dv = FC[f][c][va] ? 1 : -1; auto okv = [&](int a, int s) { return a != 1 || (ny + s >= 0 && ny + s < H); };
                    bool vu = okv(ua, du), vv = okv(va, dv); int A = o + du * st[ua], C = o + dv * st[va], E = o + du * st[ua] + dv * st[va]; bool oa = vu && isOpaque(reg[A]), oc = vv && isOpaque(reg[C]), oe = vu && vv && isOpaque(reg[E]);
                    ao[c] = (oa && oc) ? 0 : 3 - oa - oc - oe; int s = sky[o], l = blk[o], n = 1; if (vu && !oa) { s += sky[A]; l += blk[A]; n++; } if (vv && !oc) { s += sky[C]; l += blk[C]; n++; } if (vu && vv && !oe && !(oa && oc)) { s += sky[E]; l += blk[E]; n++; } sl[c] = s * 16 / n; bl[c] = l * 16 / n;
                }
                bool dark = sl[0] + 8 < 16 && sl[1] + 8 < 16 && sl[2] + 8 < 16 && sl[3] + 8 < 16; auto& out = inner ? vcd : reveal ? vod : cut ? (dark ? vcd : vc) : (dark ? vod : vo); /* both only matter from indoors, so only nearby */ static const uint8_t AO[4] = {70, 135, 198, 255}; uint8_t tx = inner ? (uint8_t)TX_WINDOW_IN : f == 2 ? B.top : f == 3 ? B.bottom : B.side; int rot = (ao[0] + ao[2] < ao[1] + ao[3]) ? 1 : 0;
                for (int c0 = 0; c0 < 4; c0++) { int c = (c0 + rot) & 3; TVert t; t.x = (int16_t)((lx + FC[f][c][0]) * 32); t.y = (int16_t)((y + FC[f][c][1]) * 32); t.z = (int16_t)((lz + FC[f][c][2]) * 32); t.n = (uint8_t)f; t.ao = AO[ao[c]]; t.u = FUV[c][0]; t.v = FUV[c][1]; t.layer = tx; t.emis = inner ? 0 : B.emis; t.r = R; t.g = G; t.b = Bc; t.light = (uint8_t)(std::min(15, (sl[c] + 8) / 16) << 4 | std::min(15, (bl[c] + 8) / 16)); out.push_back(t); }
            }
        }
        if (all() != before) { mn = std::min(mn, (float)y); mxy = std::max(mxy, y + 1.2f); }
    }
    d.nO = (int)vo.size() / 4; d.nOd = (int)vod.size() / 4; d.nC = (int)vc.size() / 4; d.nCd = (int)vcd.size() / 4; d.nW = (int)vw.size() / 4; d.minY = mn; d.maxY = mxy; d.v.reserve(vo.size() + vod.size() + vc.size() + vcd.size() + vw.size()); for (auto* l : {&vo, &vod, &vc, &vcd, &vw}) d.v.insert(d.v.end(), l->begin(), l->end());
}
