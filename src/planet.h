// Procedural planets: palette, terrain shape, flora, ruins, hazards and wildlife, all from one seed.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "blocks.h"
struct Tree { int x, y, z, kind; uint32_t seed; };
#include "towns.h"

constexpr int WSIZE = 1024, WH = 128, CS = 16, NC = WSIZE / CS, SEA = 40; // worlds wrap around in x and z
inline int wrapi(int v) { return v & (WSIZE - 1); }
inline float wrapf(float v) { v = fmodf(v, (float)WSIZE); if (v < 0) v += WSIZE; return v >= WSIZE ? 0 : v; }
inline float wrapd(float d) { d = fmodf(d + WSIZE * 1.5f, (float)WSIZE); if (d < 0) d += WSIZE; return d - WSIZE * 0.5f; } // shortest signed distance

enum Biome { LUSH, ARID, FROZEN, VOLCANIC, TOXIC, PRISMATIC, BARREN, OCEAN, BIOME_COUNT };
enum Hazard { HZ_NONE, HZ_HEAT, HZ_COLD, HZ_TOXIC, HZ_RAD, HZ_VACUUM };
extern const char* BIOME_NAME[BIOME_COUNT];
extern const char* HAZARD_NAME[6];
extern const vec3 EXO_COL[EXO_COUNT];

struct Species { std::string name; int plan; float size; vec3 a, b; float neck, tail, horn, ears; int temper; int count; }; // plan 0 quad, 1 hopper, 2 floater, 3 flyer, 4 crawler
enum PoiType { POI_RUIN, POI_WRECK, POI_MONOLITH, POI_DEADSPIRE, POI_GROVE, POI_POST, POI_COUNT };
extern const char* POI_NAME[POI_COUNT];
struct Poi { int type, x, y, z; };
enum SpotKind { SPOT_MARKET, SPOT_SHIPS, SPOT_ERRANDS, SPOT_BAR };
struct Spot { int kind; ivec3 p; };                     // a counter inside a space base
struct Person { // walks between a and b when speed is set
    vec3 a, b; float yaw; int look; float speed;
    vec3 p; std::vector<vec3> way; size_t leg = 0; bool begun = false, home = false; float wait = 0, held = 0, jam = 0, beep = 0, pace = 0; // where they are, and the route they are on
};
struct Hull { vec3 at; float turn; int kind = 0; }; // a ship standing on a pad, nose towards -z before the turn
struct Berth { vec3 p; float r; }; // somebody to walk around, and how much room to give them
struct FloorMap { // where there is room to walk inside a space base, in half-metre cells
    static constexpr int W = 80, H = 160, BW = 40, BH = 80; static constexpr float X0 = 492, Z0 = 472;
    struct Slab { vec3 c, u, v; float hu, hv, top; }; // the body or the wings of a parked ship, seen from above
    std::vector<uint8_t> solid, open, tight; std::vector<Slab> slabs; std::vector<vec3> posts; // blocks two high, free cells, free cells beside something, ships, people standing still
    void addHull(const Hull& h); bool clear(vec3 p, float r) const; void build(vec3 hub); vec3 nearest(vec3 p) const;
    std::vector<vec3> route(vec3 a, vec3 b, const std::vector<Berth>& avoid) const;
    static vec3 mid(int c) { return {X0 + (c % W + 0.5f) * 0.5f, 41, Z0 + (c / W + 0.5f) * 0.5f}; }
    static int cell(vec3 p) { return std::clamp((int)floorf((p.z - Z0) * 2), 0, H - 1) * W + std::clamp((int)floorf((p.x - X0) * 2), 0, W - 1); }
};

std::string makeName(uint32_t seed, int style); // 0 star, 1 planet, 2 creature

// A Deep Ruin: where it lies and how it is built, which is all a worker must know to build the same one. See ruins.cpp
struct RuinSpec { int x = -1, y = 0, z = -1, n = 0, kind = 0; /* the middle of the first room's near wall and its floor, how many steps lead down to it, and which one it is */ bool here() const { return x >= 0; } bool operator==(const RuinSpec&) const = default; };
struct RuinBit { ivec3 p; uint8_t b, dir, mode; bool on; int room; }; // a gadget that belongs to it, as it was left
struct RuinPlan { // every block of it, in a box
    static constexpr uint8_t WILD = 255; RuinSpec s; int x0 = 0, y0 = 0, z0 = 0, w = 0, h = 0, l = 0; std::vector<uint8_t> c; std::vector<RuinBit> bits, gaps; /* its own gadgets, and the spots where one is missing */
    uint8_t at(int x, int y, int z) const { int a = wrapi(x - x0), b = y - y0, d = wrapi(z - z0); return a < w && d < l && b >= 0 && b < h ? c[(size_t)((b * l + d) * w + a)] : WILD; }
};
RuinPlan planRuin(const RuinSpec& s);
void layWireGame(const std::function<void(int, int, int, uint8_t)>& set); bool inWireGame(int x, int z); int wireAnswer(int kind), wireKinds(); // see wiregame.cpp

struct Planet {
    uint32_t seed = 1; std::string name; Biome biome = LUSH; Palette pal;
    vec3 zenith, horizon, fog, water; float waterAlpha = 0.7f; bool lava = false, frozenSea = false;
    float gravity = 22, clouds = 0.4f, air = 1, ring = 0, bodySize = 1, fogDensity = 0.1f;
    Hazard hazard = HZ_NONE; float hazardRate = 0; int weather = 0; // 0 none, 1 rain, 2 snow, 3 ash, 4 spores, 5 dust
    int exotic = I_EXO0;
    // terrain shape
    float base = 6, contAmp = 14, hillAmp = 8, mtnAmp = 0, mesa = 0, crater = 0, dune = 0, canyon = 0, over = 0, island = 0, snowLine = 999;
    int treeKind = 0, treeKind2 = 0; float treeDens = 1, plantDens = 0.1f, podDens = 0;
    std::vector<Species> fauna;
    int station = 0, grade = 2, flag = -2, works = 0; /* a trading base: how big the place is, who holds its charter (-1 nobody, -2 nobody asks yet) and what has been built */ vec3 accent{1, 0.7f, 0.35f}; std::vector<Spot> spots; std::vector<Person> folk; std::vector<Hull> hulls; FloorMap floor; // 0 a world, 1 a trading base, 2 an abandoned one, 3 your own

    // built by prepare()
    bool ready = false;
    std::vector<float> hm;                       // 256x256 heights, 4 m apart
    std::vector<Poi> pois;
    std::vector<std::vector<Tree>> trees;        // per chunk
    std::unordered_map<int, std::vector<std::pair<uint16_t, uint8_t>>> stamps; // structures per chunk

    Town town; std::vector<std::vector<std::pair<uint16_t, uint8_t>>> townStamps; // the settlement on this world, if there is one, and its blocks per chunk

    RuinPlan ruin; void dig(const RuinSpec& s) { ruin = planRuin(s); } RuinSpec ruinSite(int kind, const std::function<bool(int x, int z)>& taken) const; // the ruin under this world, if there is one, and good ground for one; ask once it is prepared. taken: whether something of yours is near there
    void prepare();
    void settle(const TownSpec& s);              // before prepare() it says what to build; after it, builds the place again as it is now
    std::vector<ivec3> townSites(int cap) const; // good ground for a place that size, best first; ask while the world is still wild
    float surf(float x, float z) const;          // smooth terrain height
    int topSolid(int x, int z) const;            // y of the highest solid block
    void genChunk(int cx, int cz, uint8_t* b) const;
    float hmAt(float x, float z) const;
    vec3 mapColor(float x, float z, float h) const;
    static inline int idx(int x, int y, int z) { return (y * CS + z) * CS + x; }
private:
    float wild(float x, float z) const;          // the same before anybody levelled it
    float lattice(int kind, int gx, int gy, int gz) const;
    bool solidAt(float h, int x, int y, int z, const float* g3) const;
    void buildPoi(const Poi& p, uint32_t s); void buildBase(); void layTown(); void buildTown(); void plantTrees(int cx, int cz);
    void stampTree(const Tree& t, int cx, int cz, uint8_t* b) const;
};
Planet makePlanet(uint32_t seed, Biome biome);
void townColours(Planet& p); std::string townName(uint32_t seed, Biome b); // see towns.cpp
Planet makeBase(uint32_t seed, int kind, const std::string& name, int exotic, int grade = 2, int flag = -2, int works = 0); // see bases.cpp
