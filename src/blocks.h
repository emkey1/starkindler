// Blocks, items, recipes and the procedural texture painter.
#pragma once
#include <vector>
#include <string>
#include "math.h"

enum Block : uint8_t {
    B_AIR = 0, B_STONE, B_ROCK2, B_SUB, B_TOP, B_SAND, B_SNOW, B_ICE, B_BEDROCK,
    B_WATER, B_LOG, B_LEAF, B_LEAF2, B_CAP, B_STALK, B_CRYSTAL,
    B_TUFT, B_FLOWER, B_FERN, B_POD, B_SHARD,           // plants (crossed quads, not solid)
    B_FERRITE, B_COPPER, B_EMBER, B_EXOTIC,             // ores
    B_PLANK, B_BRICK, B_GLASS, B_LAMP, B_PLATE, B_TILE, // building
    B_SPIRE, B_EXTRACTOR, B_SOLAR, B_REFINERY, B_TURRET, B_PYLON, B_CRATE, // machines
    B_RUIN, B_GLYPH, B_CACHE, B_MONOLITH, B_DEADSPIRE, B_HULL, B_CACHE_OPEN, B_GLYPH_OFF,
    B_DOOR, B_DOOR_O, B_DOORZ, B_DOORZ_O, B_LAMP_B, B_LAMP_G, B_LAMP_R, B_BUNK, B_TRADER, B_SHROOM, B_GEODE, B_FIELD, B_PANE, B_BAY, // added in 1.1; new ids go at the end so old saves keep their meaning
    B_WALL, B_WALL2, B_WALL3, B_TIMBER, B_ROOF, B_ROOF2, B_PAVE, B_PAVE2, B_WINDOW, B_WINDOW_OFF, B_LAMP_OFF, B_SOIL, B_HAY, B_SHELF, B_HEARTH, B_BARREL, // what towns are made of, added in 1.7
    B_POST, B_LANTERN, B_FENCE, B_TABLE, B_STOOL, B_AWNING, B_BANNER, B_SIGN, B_CROP, B_CROP2, B_BOX,
    B_COUNT,
    // ids from 100 on belong to the items below, so blocks go on after those
    B_LATER = 128, B_WIRE = B_LATER, B_WIREPLATE, B_LEVER, B_BUTTON, B_FPLATE, B_SENSOR, B_RELAY, B_PUSHER, B_PUSHARM, B_LIFT, B_PAD, B_BATTERY, B_WARD, B_WARD_ON, B_SHADEPLATE, // gadgets, added in 1.8: see gadgets.cpp
    B_BELT, B_HARVESTER, B_LOADER, B_PRESS, B_STORE, // factories, added in 1.9: see factory.cpp
    B_DEEPWALL, B_DEEPSLAB, B_DEEPRUNE, B_GREAT, B_GREATPART, B_GREAT_O, B_GREATPART_O, // the Deep Ruins, and the Great Door that one of them teaches, added in 1.10: see ruins.cpp
    B_NUMBER, // the Number Display, added in 1.12: see readings.cpp
    B_END
};
inline bool isBlock(uint8_t b) { return b < B_COUNT || (b >= B_LATER && b < B_END); }
enum { BF_SOLID = 1, BF_OPAQUE = 2, BF_CUTOUT = 4, BF_PLANT = 8, BF_MODEL = 16, BF_NATURAL = 32 };

enum Tex : uint8_t {
    TX_STONE, TX_ROCK2, TX_SUB, TX_TOP, TX_TOPSIDE, TX_SAND, TX_SNOW, TX_SNOWSIDE, TX_ICE, TX_BEDROCK, TX_WATER,
    TX_LOG, TX_LOGTOP, TX_LEAF, TX_LEAF2, TX_CAP, TX_STALK, TX_CRYSTAL, TX_TUFT, TX_FLOWER, TX_FERN, TX_POD, TX_SHARD,
    TX_FERRITE, TX_COPPER, TX_EMBER, TX_EXOTIC, TX_PLANK, TX_BRICK, TX_GLASS, TX_LAMP, TX_PLATE, TX_TILE,
    TX_METAL, TX_METAL_DARK, TX_PANEL, TX_COIL, TX_GRILLE, TX_GLOW, TX_CRATE, TX_RUIN, TX_GLYPH, TX_CACHE, TX_MONOLITH, TX_HULL, TX_GLYPH_OFF, TX_RED,
    TX_LAMP_B, TX_LAMP_G, TX_LAMP_R, TX_SHROOM, TX_GEODE, TX_CLOTH, TX_CLOTH2, TX_FIELD, TX_PANE,
    TX_WALL, TX_WALL2, TX_WALL3, TX_TIMBER, TX_ROOF, TX_ROOF2, TX_PAVE, TX_PAVE2, TX_WINDOW, TX_WINDOW_OFF, TX_LAMP_OFF, TX_SOIL, TX_HAY, TX_SHELF, TX_HEARTH, TX_BARREL, TX_BARRELTOP, TX_AWNING, TX_BANNER, TX_SIGN, TX_CROP, TX_CROP2, TX_BOX, TX_SHADEPLATE, TX_WIREPLATE, TX_DEEPWALL, TX_DEEPSLAB, TX_DEEPRUNE, TX_WINDOW_IN,
    TX_COUNT
};

enum Item : uint8_t { // where isBlock says so, the id is the block itself
    I_NONE = 0, I_FIBER = 100, I_FERRITE, I_COPPER, I_EMBER, I_ALLOY, I_CIRCUIT, I_CELL, I_WARP, I_MEDGEL, I_HEART, I_CORE, I_CABIN, I_DOME, I_DECK, I_BRIDGE, I_AIRLOCK, I_LIFTKIT, I_WATCH, I_WORKSHOP,
    I_EXO0 = 120, // one exotic per biome: 120..127
    I_ANYEXO = 200, I_CRATE0 // crates of trade goods, one for each kind, which are never in a pack: 201..206
};
constexpr int EXO_COUNT = 8, CRATE_COUNT = 6; inline bool isCargo(uint8_t it) { return it >= I_CRATE0 && it < I_CRATE0 + CRATE_COUNT; }

struct BlockDef {
    const char* name; uint8_t top, side, bottom; uint8_t flags; uint8_t light, emis; float hard; uint8_t drop, dropN; const char* tip;
};
extern const BlockDef BLOCKS[256]; // by id, with nothing in it where there is no such block
inline bool isSolid(uint8_t b) { return BLOCKS[b].flags & BF_SOLID; }
inline bool isOpaque(uint8_t b) { return BLOCKS[b].flags & BF_OPAQUE; }
inline bool isWindow(uint8_t b) { return b == B_WINDOW || b == B_WINDOW_OFF; } // you can see out of one from indoors, and not in: see World::mesh
inline bool isPlant(uint8_t b) { return BLOCKS[b].flags & BF_PLANT; }
inline bool isMachine(uint8_t b) { return b >= B_SPIRE && b <= B_CRATE; }
inline bool isDoor(uint8_t b) { return b >= B_DOOR && b <= B_DOORZ_O; }
inline bool isOpenDoor(uint8_t b) { return b == B_DOOR_O || b == B_DOORZ_O; }
inline bool isLamp(uint8_t b) { return b == B_LAMP || (b >= B_LAMP_B && b <= B_LAMP_R); }
constexpr uint8_t NIGHTGLOW = 10; // a block that gives off this much shines only after dark, like a window: see the shaders
inline bool isWorks(uint8_t b) { return b >= B_BELT && b <= B_STORE; } // the parts of a factory, which are gadgets too
inline bool isGreat(uint8_t b) { return b >= B_GREAT && b <= B_GREATPART_O; } // a Great Door: the block in the middle of its foot, which has the entry, and the eight around it
inline bool isGadget(uint8_t b) { return (b >= B_WIRE && b <= B_WARD_ON) || isWorks(b) || isGreat(b) || b == B_NUMBER; } // has an entry of its own in the list of the world it stands on: which way it points, how it is set
inline bool isThin(uint8_t b) { return b == B_WIRE || b == B_LEVER || b == B_BUTTON || b == B_FPLATE || b == B_PAD || b == B_BELT || b == B_GREAT_O; } // you walk through these, and can still point at them
inline bool shadeProof(uint8_t b) { return b == B_SHADEPLATE || b == B_WIREPLATE || isGreat(b); }
inline bool isUsable(uint8_t b) { return (isGadget(b) && b != B_WIRE && b != B_WIREPLATE && b != B_PUSHARM) || isMachine(b) || b == B_CACHE || b == B_GLYPH || b == B_DEADSPIRE || b == B_MONOLITH || isDoor(b) || b == B_BUNK || b == B_TRADER || b == B_BAY || b == B_DEEPRUNE; }

struct Ingr { uint8_t item; int n; };
struct Recipe { uint8_t out; int n; std::vector<Ingr> in; int tech; int cat; }; // tech: -1, index into TECHS, KNOWN_IN_TOWNS or KNOWN_BELOW
constexpr int KNOWN_IN_TOWNS = 100, KNOWN_BELOW = 101; // builders there show you how; a Deep Ruin does
extern const std::vector<Recipe> RECIPES;
const char* itemName(uint8_t it);
std::string itemTip(uint8_t it);
inline bool isPlaceable(uint8_t it) { return it > 0 && isBlock(it); }
inline bool isKit(uint8_t it) { return it >= I_CABIN && it <= I_WORKSHOP; } // a whole building in one item

// A machine or prop made of small boxes inside one block; units are 1/16 block.
struct MBox { int8_t a[3], b[3]; uint8_t tex, emis; };
const std::vector<MBox>& blockModel(uint8_t b);

struct Palette { vec3 stone, rock2, sub, top, sand, wood, leaf, leaf2, cap, plant, flower, exo, ice, wall{0.92f, 0.88f, 0.78f}, wall2{0.86f, 0.62f, 0.44f}, wall3{0.62f, 0.74f, 0.76f}, roof{0.70f, 0.34f, 0.24f}, roof2{0.36f, 0.42f, 0.52f}, pave{0.62f, 0.60f, 0.56f}, cloth{0.86f, 0.30f, 0.26f}, lampB{0.42f, 0.76f, 1.0f}, lampG{0.46f, 1.0f, 0.60f}, lampR{1.0f, 0.46f, 0.66f}; };
constexpr int TEXN = 16;
void paintTextures(const Palette& p, uint32_t seed, std::vector<uint8_t>& out);        // TEXN*TEXN*4*TX_COUNT
void paintIcons(const std::vector<uint8_t>& tex, const vec3 exo[EXO_COUNT], std::vector<uint8_t>& out); // ICON atlas
constexpr int ICON = 48, ICON_COLS = 16, ICON_W = ICON * ICON_COLS, ICON_H = ICON * 16;
