// Procedural planets: palette, terrain shape, flora, ruins, hazards and wildlife, all from one seed.
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "blocks.h"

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
struct Person { vec3 a, b; float yaw; int look; float speed; }; // walks between a and b when speed is set
struct Tree { int x, y, z, kind; uint32_t seed; };

std::string makeName(uint32_t seed, int style); // 0 star, 1 planet, 2 creature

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
    int station = 0; vec3 accent{1, 0.7f, 0.35f}; std::vector<Spot> spots; std::vector<Person> folk; // 0 a world, 1 a trading base, 2 an abandoned one, 3 your own

    // built by prepare()
    bool ready = false;
    std::vector<float> hm;                       // 256x256 heights, 4 m apart
    std::vector<Poi> pois;
    std::vector<std::vector<Tree>> trees;        // per chunk
    std::unordered_map<int, std::vector<std::pair<uint16_t, uint8_t>>> stamps; // structures per chunk

    void prepare();
    float surf(float x, float z) const;          // smooth terrain height
    int topSolid(int x, int z) const;            // y of the highest solid block
    void genChunk(int cx, int cz, uint8_t* b) const;
    float hmAt(float x, float z) const;
    vec3 mapColor(float x, float z, float h) const;
    static inline int idx(int x, int y, int z) { return (y * CS + z) * CS + x; }
private:
    float lattice(int kind, int gx, int gy, int gz) const;
    bool solidAt(float h, int x, int y, int z, const float* g3) const;
    void buildPoi(const Poi& p, uint32_t s); void buildBase();
    void stampTree(const Tree& t, int cx, int cz, uint8_t* b) const;
};
Planet makePlanet(uint32_t seed, Biome biome);
Planet makeBase(uint32_t seed, int kind, const std::string& name, int exotic); // see bases.cpp
