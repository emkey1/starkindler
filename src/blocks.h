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
    B_COUNT
};
enum { BF_SOLID = 1, BF_OPAQUE = 2, BF_CUTOUT = 4, BF_PLANT = 8, BF_MODEL = 16, BF_NATURAL = 32 };

enum Tex : uint8_t {
    TX_STONE, TX_ROCK2, TX_SUB, TX_TOP, TX_TOPSIDE, TX_SAND, TX_SNOW, TX_SNOWSIDE, TX_ICE, TX_BEDROCK, TX_WATER,
    TX_LOG, TX_LOGTOP, TX_LEAF, TX_LEAF2, TX_CAP, TX_STALK, TX_CRYSTAL, TX_TUFT, TX_FLOWER, TX_FERN, TX_POD, TX_SHARD,
    TX_FERRITE, TX_COPPER, TX_EMBER, TX_EXOTIC, TX_PLANK, TX_BRICK, TX_GLASS, TX_LAMP, TX_PLATE, TX_TILE,
    TX_METAL, TX_METAL_DARK, TX_PANEL, TX_COIL, TX_GRILLE, TX_GLOW, TX_CRATE, TX_RUIN, TX_GLYPH, TX_CACHE, TX_MONOLITH, TX_HULL, TX_GLYPH_OFF, TX_RED,
    TX_LAMP_B, TX_LAMP_G, TX_LAMP_R, TX_SHROOM, TX_GEODE, TX_CLOTH, TX_CLOTH2, TX_FIELD, TX_PANE,
    TX_COUNT
};

enum Item : uint8_t { // ids below B_COUNT are the block itself
    I_NONE = 0, I_FIBER = 100, I_FERRITE, I_COPPER, I_EMBER, I_ALLOY, I_CIRCUIT, I_CELL, I_WARP, I_MEDGEL, I_HEART, I_CORE, I_CABIN, I_DOME, I_DECK, I_BRIDGE,
    I_EXO0 = 120, // one exotic per biome: 120..127
    I_ANYEXO = 200
};
constexpr int EXO_COUNT = 8;

struct BlockDef {
    const char* name; uint8_t top, side, bottom; uint8_t flags; uint8_t light, emis; float hard; uint8_t drop, dropN; const char* tip;
};
extern const BlockDef BLOCKS[B_COUNT];
inline bool isSolid(uint8_t b) { return BLOCKS[b].flags & BF_SOLID; }
inline bool isOpaque(uint8_t b) { return BLOCKS[b].flags & BF_OPAQUE; }
inline bool isPlant(uint8_t b) { return BLOCKS[b].flags & BF_PLANT; }
inline bool isMachine(uint8_t b) { return b >= B_SPIRE && b <= B_CRATE; }
inline bool isDoor(uint8_t b) { return b >= B_DOOR && b <= B_DOORZ_O; }
inline bool isOpenDoor(uint8_t b) { return b == B_DOOR_O || b == B_DOORZ_O; }
inline bool isLamp(uint8_t b) { return b == B_LAMP || (b >= B_LAMP_B && b <= B_LAMP_R); }
inline bool isUsable(uint8_t b) { return isMachine(b) || b == B_CACHE || b == B_GLYPH || b == B_DEADSPIRE || b == B_MONOLITH || isDoor(b) || b == B_BUNK || b == B_TRADER || b == B_BAY; }

struct Ingr { uint8_t item; int n; };
struct Recipe { uint8_t out; int n; std::vector<Ingr> in; int tech; int cat; }; // tech: -1 or index into TECHS
extern const std::vector<Recipe> RECIPES;
const char* itemName(uint8_t it);
std::string itemTip(uint8_t it);
inline bool isPlaceable(uint8_t it) { return it > 0 && it < B_COUNT; }
inline bool isKit(uint8_t it) { return it >= I_CABIN && it <= I_BRIDGE; } // a whole building in one item

// A machine or prop made of small boxes inside one block; units are 1/16 block.
struct MBox { int8_t a[3], b[3]; uint8_t tex, emis; };
const std::vector<MBox>& blockModel(uint8_t b);

struct Palette { vec3 stone, rock2, sub, top, sand, wood, leaf, leaf2, cap, plant, flower, exo, ice; };
constexpr int TEXN = 16;
void paintTextures(const Palette& p, uint32_t seed, std::vector<uint8_t>& out);        // TEXN*TEXN*4*TX_COUNT
void paintIcons(const std::vector<uint8_t>& tex, const vec3 exo[EXO_COUNT], std::vector<uint8_t>& out); // ICON atlas
constexpr int ICON = 48, ICON_COLS = 16, ICON_W = ICON * ICON_COLS, ICON_H = ICON * 16;
