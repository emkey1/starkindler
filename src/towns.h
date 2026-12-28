// Villages, towns and cities on the planets: what decides how one looks, and what stands where.
#pragma once
#include <string>
#include <vector>
#include "math.h"

struct TownSpec { // everything a worker must know to build the same place
    int x = -1, z = -1;                 // the middle of the square; below zero nobody ever lived on this world
    int cap = 0, size = 0;              // 1 village, 2 small town, 3 town, 4 city, 5 great city: as large as it may ever get, and as large as it is
    int part = 0;                       // how many of a hundred houses of the next ring stand already
    int life = 100;                     // how many of a hundred houses are lived in; the rest stand empty
    int flag = -2, works = 0, own = -1; // whose colours fly there, what the trade war has built, and the lot that is yours, by its number s
    bool here() const { return x >= 0 && size > 0; }
    bool operator==(const TownSpec& o) const { return x == o.x && z == o.z && cap == o.cap && size == o.size && part == o.part && life == o.life && flag == o.flag && works == o.works && own == o.own; }
    bool operator!=(const TownSpec& o) const { return !(*this == o); }
};
enum LotKind { LOT_HOME, LOT_SHOP, LOT_FLATS, LOT_HALL, LOT_INN, LOT_SMITH, LOT_ARCHIVE, LOT_STORE, LOT_KINDS };
enum TownCell : uint8_t { TC_WILD, TC_STREET, TC_PLAZA, TC_PATH, TC_PAD, TC_BRIDGE, TC_YARD, TC_HOUSE, TC_FIELD, TC_WALL, TC_CANAL, TC_THING }; // up to TC_BRIDGE people can walk on it
struct Lot { // a house: x, z its low corner in metres from the middle of the square, w along the front, d deep
    int x, z, w, d, y, face, floors, need, kind; uint32_t s; bool lived, tight, up, site, own; // face: 0 looks to -z, 1 to +z, 2 to -x, 3 to +x; need: how large the place must be before anybody builds it; up: it stands, site: somebody is building it
    ivec3 door, step, in, bed, desk, foot, head; // in the world: the lower half of the door, the cell outside it, somewhere to stand and to sleep inside, where whoever works there does so, and the lowest step of the stairs and the floor they lead to
    float look() const { return face == 0 ? 0.0f : face == 1 ? PI : face == 2 ? -PI / 2 : PI / 2; } // the way its front looks
};
struct TownLamp { ivec3 p; };
struct FarBox { vec3 a, b, side, top; float lit; }; // a house seen from too far away to see its windows
struct Town {
    TownSpec spec; std::string name; bool on = false;
    float edge[6] = {}; /* how far the houses of each size reach */ int y0 = 0, hill = 0, R = 0, RF = 0; // the level of the outermost houses and how much higher the square is; how far houses may reach, and how far the ground is level
    std::vector<uint8_t> cells; std::vector<Lot> lots; std::vector<ivec3> lamps, seats, pads, gates, stalls; std::vector<int> paved, square, furrows; /* cells of the streets, of the square, and of paths beside a field */ std::vector<FarBox> far; std::vector<Tree> trees; ivec3 heart, board; struct Bit { ivec3 p; uint8_t b; }; std::vector<Bit> bits; ivec3 spout{0, -1, 0}; /* the gadgets of the fountain in the square, and where its water comes out */ // lamps in the streets, places to sit, landing pads, ways out, the town lamp and the notice board
    static float reach(int size) { const float K[6] = {0, 40, 54, 70, 87, 104}; return K[size < 0 ? 0 : size > 5 ? 5 : size]; }
    static const char* word(int size) { static const char* const W[6] = {"Camp", "Village", "Small town", "Town", "City", "Great city"}; return W[size < 0 ? 0 : size > 5 ? 5 : size]; }
    static float norm(float dx, float dz) { float a = dx * dx, b = dz * dz; return sqrtf(sqrtf(a * a + b * b)); } // a square with round corners; only sums that come out the same on every machine
    static constexpr float BLEND = 30; // over how many metres the level ground runs out into the hills
    int side() const { return RF * 2 + 1; }
    bool within(int dx, int dz) const { return abs(dx) <= RF && abs(dz) <= RF; }
    uint8_t cell(int dx, int dz) const { return on && within(dx, dz) ? cells[(size_t)((dz + RF) * side() + dx + RF)] : (uint8_t)TC_WILD; }
    int stand(int dx, int dz) const { uint8_t c = cell(dx, dz); return c >= TC_STREET && c <= TC_BRIDGE ? level((float)dx, (float)dz) + 1 + (c == TC_BRIDGE) : -1; } // where the feet of somebody walking there are, or -1
    std::vector<ivec3> route(ivec3 a, ivec3 b, const ivec3* round = nullptr) const; // over streets, squares and bridges, in the world; empty when there is no way; round: somebody to walk around
    int level(float dx, float dz) const { float n = norm(dx, dz); return y0 + (hill ? (int)floorf((float)hill * (1 - smooth(0, (float)RF, n)) + 0.5f) : 0); } // the top block of the ground
    float shape(float dx, float dz, float raw) const { float n = norm(dx, dz); if (n >= (float)RF + BLEND) return raw; float h = (float)level(dx, dz) + 0.5f; return n <= (float)RF ? h : lerp(h, raw, smooth(0, 1, (n - (float)RF) / BLEND)); }
};
