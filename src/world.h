// The voxel world of one planet: chunk streaming on worker threads, lighting, meshing, edits.
#pragma once
#include <deque>
#include <memory>
#include "gfx.h"
#include "jobs.h"
#include "planet.h"

struct ChunkData { uint8_t b[CS * CS * WH]; };
struct Chunk {
    std::shared_ptr<const ChunkData> data, light; // light: how much of the sky and of lamps reaches each cell, a half byte each, while World::wantLight
    bool generating = false, meshing = false, dirty = true, urgent = false, hasMesh = false, stale = false; // stale: to be grown again
    gfx::Buf vb = 0; int nOpaque = 0, nDeep = 0, nCut = 0, nCutDeep = 0, nWater = 0; // laid out in this order; deep faces see no daylight and are only drawn nearby
    float minY = 0, maxY = WH;
};
constexpr int FAR_CHUNKS = 2, FAR_TILE = FAR_CHUNKS * CS, FAR_N = NC / FAR_CHUNKS; // the land beyond, in tiles of so many chunks each way: see far.cpp
struct FarTile { struct Form { gfx::Buf vb = 0; int nO = 0, nC = 0, nW = 0; float minY = 0, maxY = 0, shown = 0; bool ok = false, building = false, stale = false; int quads() const { return nO + nC + nW; } } fine, coarse; }; // shown: how much of it has faded in, which the renderer counts up. stale: a block in it has changed since
float farFine(int viewDist); // how far the fine form of them goes
struct RayHit { bool hit = false; ivec3 p, n; uint8_t block = 0; float dist = 0; };
typedef std::unordered_map<int, std::unordered_map<uint16_t, uint8_t>> Edits; // chunk -> (cell -> block)

class World {
public:
    World(); ~World();
    void load(const Planet* p, const Edits& e);  // p must be prepared and outlive the world
    void unload();
    void pause(); void again(const std::vector<int>& list); // before the planet itself changes, and which chunks to grow again after it has
    void update(vec3 cam, int radius);           // main thread, once per frame
    bool readyAround(float x, float z, int r) const;
    void finishAll(vec3 cam, int radius);        // blocks until everything in range is meshed (tests, loading)

    uint8_t get(int x, int y, int z) const;
    void set(int x, int y, int z, uint8_t b, bool record = true);
    bool edited(int x, int y, int z) const; // whether somebody has changed what grew there
    bool solid(int x, int y, int z) const { return isSolid(get(x, y, z)); }
    int groundY(float x, float z, int from = WH - 1) const; // y of the first free cell above ground
    int lightAt(int x, int y, int z) const;       // rough: is there open sky above?
    RayHit raycast(vec3 o, vec3 d, float maxDist, bool plants = true) const;

    const Planet* planet = nullptr;
    Edits edits;
    std::vector<Chunk> chunks;
    std::vector<FarTile> tiles; int farReady = 0, farFlight = 0; size_t farQuads = 0; bool farOff = false, fresh = false; // fresh: everything in range was finished in one go, so there is nothing to fade
    void finishFar(vec3 cam, int radius);        // finishAll, and the land beyond as well (tests)
    bool wantLight = false;                       // for ray tracing: keep the light of every cell too
    int meshed = 0, inFlight = 0; size_t quadsTotal = 0;
    // in a browser: a job as a Web Worker sees it, and its answer
    static std::vector<uint8_t> runPacked(Unpack in); void receive(Unpack in);
private:
    struct Job { int type, cx, cz, epoch; bool light = false, fine = false; const Planet* planet; std::shared_ptr<const ChunkData> n[9]; std::vector<std::pair<uint16_t, uint8_t>> ed; int upTo[FAR_CHUNKS * FAR_CHUNKS] = {}; /* where in ed each chunk of a far tile ends */ };
    struct Done { int type, cx, cz, epoch; bool fine = false; std::shared_ptr<const ChunkData> data, light; std::vector<TVert> v; int nO, nOd, nC, nCd, nW; float minY, maxY; };
    static void mesh(const Job& j, Done& d);
    static void run(const Job& j, Done& d);
    void apply(Done& d);
    static void far(const Job& j, Done& d); void farApply(Done& d); void farStale(int chunk); void farClear(); void farPlan(vec3 cam, int R, std::vector<Job>& add, int room); // far.cpp
    // how jobs get done: with threads, or in a browser with Web Workers (both at the top of world.cpp)
    int helpers() const; void collect(); void submit(std::vector<Job>& add, size_t urgent); void forget(); void lend();
    std::deque<Job> jobs; std::deque<Done> done; int epoch = 0;
#ifdef __wasm__
    static Pack pack(const Job& j); void pump(); bool alone = false;
public:
    void retry(); // a Web Worker has died, and whatever it was doing with it
#else
    void worker(); std::vector<std::thread> threads; std::mutex mu; std::condition_variable cv, cvDone; bool stop = false;
#endif
    std::vector<ivec3> order; int orderR = -1;
};
