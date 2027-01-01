#include "blocks.h"
#define S BF_SOLID
#define O (BF_SOLID | BF_OPAQUE)
#define N BF_NATURAL
#define NONE8 {}, {}, {}, {}, {}, {}, {}, {}
const BlockDef BLOCKS[256] = {
    {"Air", 0, 0, 0, 0, 0, 0, 0, 0, 0, ""},
    {"Stone", TX_STONE, TX_STONE, TX_STONE, O | N, 0, 0, 1.0f, B_STONE, 1, "Common rock. Cuts into brick."},
    {"Dark Rock", TX_ROCK2, TX_ROCK2, TX_ROCK2, O | N, 0, 0, 1.3f, B_STONE, 1, "Dense banded rock."},
    {"Subsoil", TX_SUB, TX_SUB, TX_SUB, O | N, 0, 0, 0.45f, B_SUB, 1, "Loose ground."},
    {"Topsoil", TX_TOP, TX_TOPSIDE, TX_SUB, O | N, 0, 0, 0.5f, B_TOP, 1, "Living ground."},
    {"Sand", TX_SAND, TX_SAND, TX_SAND, O | N, 0, 0, 0.4f, B_SAND, 1, "Melts into glass."},
    {"Snow", TX_SNOW, TX_SNOWSIDE, TX_SUB, O | N, 0, 0, 0.35f, B_SNOW, 1, "Packed snow."},
    {"Ice", TX_ICE, TX_ICE, TX_ICE, O | N, 0, 0, 0.7f, B_ICE, 1, "Clear old ice."},
    {"Mantle", TX_BEDROCK, TX_BEDROCK, TX_BEDROCK, O, 0, 0, 1e9f, 0, 0, "Nothing digs through this."},
    {"Water", TX_WATER, TX_WATER, TX_WATER, 0, 0, 0, 1e9f, 0, 0, ""},
    {"Timber", TX_LOGTOP, TX_LOG, TX_LOGTOP, O | N, 0, 0, 0.8f, B_LOG, 1, "Cut into planks, or burn for fiber."},
    {"Leaves", TX_LEAF, TX_LEAF, TX_LEAF, S | BF_CUTOUT | N, 0, 0, 0.2f, I_FIBER, 1, ""},
    {"Leaves", TX_LEAF2, TX_LEAF2, TX_LEAF2, S | BF_CUTOUT | N, 0, 0, 0.2f, I_FIBER, 1, ""},
    {"Giant Cap", TX_CAP, TX_CAP, TX_STALK, O | N, 0, 0, 0.35f, I_FIBER, 2, ""},
    {"Stalk", TX_STALK, TX_STALK, TX_STALK, O | N, 0, 0, 0.5f, I_FIBER, 2, ""},
    {"Spire Crystal", TX_CRYSTAL, TX_CRYSTAL, TX_CRYSTAL, O | N, 7, 70, 1.0f, B_CRYSTAL, 1, "Hums when you lean on it."},
    {"Tuft", TX_TUFT, TX_TUFT, TX_TUFT, BF_PLANT | N, 0, 0, 0.05f, I_FIBER, 1, ""},
    {"Bloom", TX_FLOWER, TX_FLOWER, TX_FLOWER, BF_PLANT | N, 0, 0, 0.05f, I_FIBER, 2, ""},
    {"Fern", TX_FERN, TX_FERN, TX_FERN, BF_PLANT | N, 0, 0, 0.05f, I_FIBER, 1, ""},
    {"Glowpod", TX_POD, TX_POD, TX_POD, BF_PLANT | N, 8, 120, 0.05f, I_FIBER, 2, ""},
    {"Ember Shard", TX_SHARD, TX_SHARD, TX_SHARD, BF_PLANT | N, 11, 200, 0.3f, I_EMBER, 2, ""},
    {"Ferrite Ore", TX_FERRITE, TX_FERRITE, TX_FERRITE, O | N, 0, 0, 1.3f, I_FERRITE, 2, ""},
    {"Copper Ore", TX_COPPER, TX_COPPER, TX_COPPER, O | N, 0, 0, 1.3f, I_COPPER, 2, ""},
    {"Ember Ore", TX_EMBER, TX_EMBER, TX_EMBER, O | N, 8, 180, 1.4f, I_EMBER, 3, ""},
    {"Exotic Ore", TX_EXOTIC, TX_EXOTIC, TX_EXOTIC, O | N, 7, 150, 2.0f, I_EXO0, 2, ""},
    {"Planks", TX_PLANK, TX_PLANK, TX_PLANK, O, 0, 0, 0.7f, B_PLANK, 1, "Light building block."},
    {"Stone Brick", TX_BRICK, TX_BRICK, TX_BRICK, O, 0, 0, 1.6f, B_BRICK, 1, "Shades need time to claw through this."},
    {"Glass", TX_GLASS, TX_GLASS, TX_GLASS, S | BF_CUTOUT, 0, 0, 0.3f, B_GLASS, 1, "Lets light in, keeps weather out."},
    {"Lamp", TX_LAMP, TX_LAMP, TX_LAMP, O, 15, 105, 0.4f, B_LAMP, 1, "Bright. Shades avoid spawning near light."},
    {"Hull Plate", TX_PLATE, TX_PLATE, TX_PLATE, O, 0, 0, 3.0f, B_PLATE, 1, "The toughest wall you can build."},
    {"Floor Tile", TX_TILE, TX_TILE, TX_TILE, O, 0, 0, 1.0f, B_TILE, 1, "Clean and flat."},
    {"Spire", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 15, 255, 5.0f, B_SPIRE, 1, "Founds an outpost. Kindle it to relight this star."},
    {"Extractor", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 4, 160, 3.5f, B_EXTRACTOR, 1, "Mines ore into the shared Vault. Needs 2 power. Press E on it to pick the ore."},
    {"Solar Array", TX_PANEL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 40, 3.5f, B_SOLAR, 1, "Supplies 3 power to its outpost."},
    {"Refinery", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 7, 200, 3.5f, B_REFINERY, 1, "Turns Vault ferrite into alloy. Needs 2 power."},
    {"Turret", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 3, 160, 3.5f, B_TURRET, 1, "Shoots Shades on sight. Needs 1 power."},
    {"Ward Pylon", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 10, 200, 3.5f, B_PYLON, 1, "Heals you and slows Shades nearby. Needs 2 power."},
    {"Vault Terminal", TX_CRATE, TX_CRATE, TX_CRATE, O, 0, 0, 1.0f, B_CRATE, 1, "Opens the shared Vault from anywhere on a lit world."},
    {"Ancient Stone", TX_RUIN, TX_RUIN, TX_RUIN, O, 0, 0, 1.8f, B_RUIN, 1, "Older than the Hush."},
    {"Glyph Stone", TX_GLYPH, TX_GLYPH, TX_GLYPH, O, 9, 200, 3.0f, B_RUIN, 1, "Use it to read the glyphs."},
    {"Cache", TX_CACHE, TX_CACHE, TX_CACHE, O, 6, 160, 2.0f, 0, 0, "Use it to open."},
    {"Monolith", TX_MONOLITH, TX_MONOLITH, TX_MONOLITH, O, 5, 120, 1e9f, 0, 0, "It is listening."},
    {"Dead Spire", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1e9f, 0, 0, "Someone lit this once. Use it to repair."},
    {"Wreck Hull", TX_HULL, TX_HULL, TX_HULL, O, 0, 0, 2.0f, I_ALLOY, 1, "Salvage."},
    {"Open Cache", TX_CRATE, TX_CRATE, TX_CRATE, O, 0, 0, 1.0f, 0, 0, "Empty."},
    {"Glyph Stone", TX_GLYPH_OFF, TX_GLYPH_OFF, TX_GLYPH_OFF, O, 0, 0, 2.0f, B_RUIN, 1, "Already read."},
    {"Door", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.8f, B_DOOR, 1, "Two blocks tall. Press E to open and close it. Shades have to claw through."},
    {"Door", TX_PLANK, TX_PLANK, TX_PLANK, BF_MODEL, 0, 0, 0.8f, B_DOOR, 1, ""},
    {"Door", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.8f, B_DOOR, 1, ""},
    {"Door", TX_PLANK, TX_PLANK, TX_PLANK, BF_MODEL, 0, 0, 0.8f, B_DOOR, 1, ""},
    {"Azure Lamp", TX_LAMP_B, TX_LAMP_B, TX_LAMP_B, O, 15, 105, 0.4f, B_LAMP_B, 1, "Cool light. Shades avoid spawning near it."},
    {"Jade Lamp", TX_LAMP_G, TX_LAMP_G, TX_LAMP_G, O, 15, 105, 0.4f, B_LAMP_G, 1, "Green light. Shades avoid spawning near it."},
    {"Rose Lamp", TX_LAMP_R, TX_LAMP_R, TX_LAMP_R, O, 15, 105, 0.4f, B_LAMP_R, 1, "Warm pink light. Shades avoid spawning near it."},
    {"Bunk", TX_CLOTH, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.7f, B_BUNK, 1, "Sleep through the night, and wake here if you fall."},
    {"Trade Counter", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 9, 200, 1e9f, 0, 0, "The Keeper's counter."},
    {"Glowcap", TX_SHROOM, TX_SHROOM, TX_SHROOM, BF_PLANT | N, 9, 62, 0.05f, I_FIBER, 2, ""},
    {"Geode", TX_GEODE, TX_GEODE, TX_GEODE, O | N, 8, 130, 1.3f, I_EXO0, 1, ""},
    {"Force Field", TX_FIELD, TX_FIELD, TX_FIELD, S | BF_CUTOUT, 5, 150, 1e9f, 0, 0, "Keeps the air in. Ships pass through."},
    {"Clear Pane", TX_PANE, TX_PANE, TX_PANE, S | BF_CUTOUT, 0, 0, 0.3f, B_PANE, 1, "Glass you hardly see. Made for views."},
    {"Drone Bay", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 7, 200, 1.5f, B_BAY, 1, "On your own space base, sends drones to the asteroids and ore to the Vault."},
    {"Plaster", TX_WALL, TX_WALL, TX_WALL, O, 0, 0, 1.0f, B_WALL, 1, "A smooth wall in the colour of the place."},
    {"Bold Plaster", TX_WALL2, TX_WALL2, TX_WALL2, O, 0, 0, 1.0f, B_WALL2, 1, "For the house everybody notices."},
    {"Soft Plaster", TX_WALL3, TX_WALL3, TX_WALL3, O, 0, 0, 1.0f, B_WALL3, 1, "For the house next door to that one."},
    {"Timber Frame", TX_WALL, TX_TIMBER, TX_WALL, O, 0, 0, 1.0f, B_TIMBER, 1, "Plaster between beams."},
    {"Roof Tile", TX_ROOF, TX_ROOF, TX_PLANK, O, 0, 0, 0.8f, B_ROOF, 1, "Keeps the rain out, and tells people whose street it is."},
    {"Slate", TX_ROOF2, TX_ROOF2, TX_PLANK, O, 0, 0, 0.8f, B_ROOF2, 1, "A darker roof."},
    {"Paving", TX_PAVE, TX_PAVE, TX_PAVE, O, 0, 0, 1.2f, B_PAVE, 1, "Small stones, laid close."},
    {"Flagstone", TX_PAVE2, TX_PAVE2, TX_PAVE2, O, 0, 0, 1.2f, B_PAVE2, 1, "Large stones, for squares."},
    {"Window", TX_WALL, TX_WINDOW, TX_WALL, O, 0, NIGHTGLOW, 0.6f, B_WINDOW, 1, "See out of it from indoors. Lit from inside after dark."},
    {"Dark Window", TX_WALL, TX_WINDOW_OFF, TX_WALL, O, 0, 0, 0.6f, B_WINDOW_OFF, 1, "Nobody home."},
    {"Dead Lamp", TX_LAMP_OFF, TX_LAMP_OFF, TX_LAMP_OFF, O, 0, 0, 0.4f, B_LAMP_OFF, 1, "It has not been lit for a long time."},
    {"Tilled Soil", TX_SOIL, TX_SUB, TX_SUB, O, 0, 0, 0.5f, B_SOIL, 1, "Somebody has put work into this."},
    {"Hay Bale", TX_HAY, TX_HAY, TX_HAY, O, 0, 0, 0.4f, B_HAY, 1, "Smells of summer."},
    {"Bookshelf", TX_PLANK, TX_SHELF, TX_PLANK, O, 0, 0, 0.8f, B_SHELF, 1, "Mostly ledgers."},
    {"Hearth", TX_BRICK, TX_HEARTH, TX_BRICK, O, 11, 190, 1.6f, B_HEARTH, 1, "A fire that minds itself."},
    {"Barrel", TX_BARRELTOP, TX_BARREL, TX_BARRELTOP, O, 0, 0, 0.7f, B_BARREL, 1, "Whatever is in it, somebody counted it."},
    {"Post", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.6f, B_POST, 1, "Holds up a lantern, a roof or a conversation."},
    {"Lantern", TX_LAMP, TX_LAMP, TX_LAMP, S | BF_MODEL, 14, 105, 0.4f, B_LANTERN, 1, "Shades avoid spawning near light."},
    {"Fence", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.6f, B_FENCE, 1, "Mostly a suggestion."},
    {"Table", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.6f, B_TABLE, 1, "Four legs and a purpose."},
    {"Stool", TX_PLANK, TX_PLANK, TX_PLANK, S | BF_MODEL, 0, 0, 0.5f, B_STOOL, 1, "Sit down for a moment."},
    {"Awning", TX_AWNING, TX_AWNING, TX_AWNING, BF_MODEL, 0, 0, 0.3f, B_AWNING, 1, "Shade, by the yard."},
    {"Banner", TX_BANNER, TX_BANNER, TX_BANNER, BF_MODEL, 0, 0, 0.3f, B_BANNER, 1, "Says who looks after this place."},
    {"Sign", TX_SIGN, TX_SIGN, TX_SIGN, BF_MODEL, 0, 0, 0.3f, B_SIGN, 1, "Hangs over a door."},
    {"Grain", TX_CROP, TX_CROP, TX_CROP, BF_PLANT, 0, 0, 0.05f, I_FIBER, 2, ""},
    {"Greens", TX_CROP2, TX_CROP2, TX_CROP2, BF_PLANT, 0, 0, 0.05f, I_FIBER, 2, ""},
    {"Box", TX_BOX, TX_BOX, TX_BOX, O, 0, 0, 0.7f, B_BOX, 1, "This side up, wherever that is."},
    {}, NONE8, NONE8, NONE8, NONE8, NONE8, // these ids are items
    {"Lightwire", TX_GLOW, TX_GLOW, TX_GLOW, BF_MODEL, 0, 0, 0.15f, B_WIRE, 1, "Carries light from a switch to whatever it touches: doors, lamps, machines, gadgets. Wires that touch are one wire."},
    {"Plated Lightwire", TX_WIREPLATE, TX_WIREPLATE, TX_WIREPLATE, O, 0, 0, 3.0f, B_WIREPLATE, 1, "Lightwire inside a full block, for running it through walls. Shades cannot break it."},
    {"Lever", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 0.4f, B_LEVER, 1, "Press E to switch it on, and again to switch it off. Goes on floors, walls and ceilings."},
    {"Button", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 0.4f, B_BUTTON, 1, "Press E and it is on for one second. Goes on floors, walls and ceilings."},
    {"Floor Plate", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 0.6f, B_FPLATE, 1, "On while somebody stands on it. Press E to choose who counts."},
    {"Sensor", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.2f, B_SENSOR, 1, "On by itself: at night, near Shades, people or animals, in danger, or when your Store, battery or belt says so. Press E to see every choice."},
    {"Relay", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.0f, B_RELAY, 1, "Takes light in from the back and sides and decides if any goes out in front. Press E to see all it can do, choose one, and turn it."},
    {"Pusher", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_PUSHER, 1, "Pushes up to eight blocks one step while it gets light, then pulls the nearest one back. Needs power."},
    {"Pusher", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_PUSHER, 1, ""},
    {"Lift", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_LIFT, 1, "Goes up while it gets light, and down when it does not. Put them side by side for a platform, up to five by five. Needs power."},
    {"Launch Pad", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 1.2f, B_PAD, 1, "Throws whoever steps on it, and you land softly. Press E to choose how far. Needs power."},
    {"Ember Battery", TX_COIL, TX_COIL, TX_COIL, S | BF_MODEL, 0, 0, 1.6f, B_BATTERY, 1, "Powers gadgets within 12 blocks where there is no Spire. Press E to put Ember in."},
    {"Ward Lamp", TX_LAMP_B, TX_LAMP_B, TX_LAMP_B, S | BF_MODEL, 0, 0, 1.6f, B_WARD, 1, "Shades keep out of its light, nine blocks around, and burn in it. In a raid they push on, slower. Needs power. A wire can switch it."},
    {"Ward Lamp", TX_LAMP_B, TX_LAMP_B, TX_LAMP_B, S | BF_MODEL, 15, 200, 1.6f, B_WARD, 1, ""},
    {"Shadeplate", TX_SHADEPLATE, TX_SHADEPLATE, TX_SHADEPLATE, O, 0, 0, 3.0f, B_SHADEPLATE, 1, "Ember fused into brick. Shades cannot break it, so put your gadgets behind it."},
    {"Belt", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 0.4f, B_BELT, 1, "Carries things the way you look when you place it, into a Press, a Vault Crate or a Spire. Climbs and drops one block at a time. Where it can only go left or right, it shares out. Needs no power."},
    {"Harvester", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_HARVESTER, 1, "Gathers Fiber on worlds where plants grow, and sand on the others. Puts it on a belt beside it, or in the Vault. Takes 2 power from a Spire."},
    {"Loader", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_LOADER, 1, "Takes one kind of thing out of the Vault and puts it on the belt beside it. Press E to choose what. Takes 1 power from a Spire."},
    {"Press", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.8f, B_PRESS, 1, "Makes Circuits, Medgels or Launch Cells out of what belts bring it. Press E to choose. Once the Heart burns it can pack trade goods too, which need a Store. Takes 3 power, and a Spire can run four."},
    {"Store", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.6f, B_STORE, 1, "Holds 64 crates of trade goods from the Presses beside it or from a belt. Press E to load them into your ship when it is parked within 26 blocks. Each Spire can have one, and it takes no power."},
    {"Deep Stone", TX_DEEPWALL, TX_DEEPWALL, TX_DEEPWALL, O, 0, 0, 1e9f, 0, 0, "Older than the ground around it. Nothing you have cuts it."},
    {"Moving Stone", TX_DEEPSLAB, TX_DEEPSLAB, TX_DEEPSLAB, O, 0, 0, 1e9f, 0, 0, "The Pushers beside it move it. Nothing else does."},
    {"Speaking Stone", TX_DEEPWALL, TX_DEEPRUNE, TX_DEEPWALL, O, 11, 160, 1e9f, 0, 0, "It says what this place asks of you."},
    {"Great Door", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 3.0f, B_GREAT, 1, "Three blocks wide and three high. Opens while its wire is lit. Shades cannot break it. Needs no power."},
    {"Great Door", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 3.0f, B_GREAT, 1, ""},
    {"Great Door", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 3.0f, B_GREAT, 1, ""},
    {"Great Door", TX_METAL, TX_METAL, TX_METAL, BF_MODEL, 0, 0, 3.0f, B_GREAT, 1, ""},
    {"Number Display", TX_METAL, TX_METAL, TX_METAL, S | BF_MODEL, 0, 0, 1.0f, B_NUMBER, 1, "Shows a number on all four sides: how often light came in, the crates in your Store, or the Ember in a battery. Press E to choose. Needs no power."},
};
#undef NONE8
#undef S
#undef O
#undef N

static const char* EXO_NAMES[EXO_COUNT] = {"Verdant Sap", "Sun Amber", "Cryolite", "Pyre Glass", "Spore Gel", "Prism Shard", "Helion Dust", "Deep Pearl"};
static const char* EXO_FROM[EXO_COUNT] = {"lush", "arid", "frozen", "volcanic", "toxic", "prismatic", "barren", "ocean"};
const char* itemName(uint8_t it) {
    if (isBlock(it)) return BLOCKS[it].name;
    if (it >= I_EXO0 && it < I_EXO0 + EXO_COUNT) return EXO_NAMES[it - I_EXO0];
    switch (it) {
        case I_FIBER: return "Fiber"; case I_FERRITE: return "Ferrite"; case I_COPPER: return "Copper"; case I_EMBER: return "Ember"; case I_ALLOY: return "Alloy";
        case I_CIRCUIT: return "Circuit"; case I_CELL: return "Launch Cell"; case I_WARP: return "Warp Cell"; case I_MEDGEL: return "Medgel"; case I_HEART: return "Heartseed"; case I_CORE: return "Base Core"; case I_CABIN: return "Cabin Kit"; case I_DOME: return "Glass Dome Kit"; case I_DECK: return "Deck Kit"; case I_BRIDGE: return "Bridge Kit"; case I_AIRLOCK: return "Airlock Kit"; case I_LIFTKIT: return "Lift Kit"; case I_WATCH: return "Watch Post Kit"; case I_WORKSHOP: return "Workshop Kit"; case I_ANYEXO: return "Any exotic"; case I_CRATE0: return "Provisions"; case I_CRATE0 + 1: return "Ingots"; case I_CRATE0 + 2: return "Emberglass"; case I_CRATE0 + 3: return "Medicine"; case I_CRATE0 + 4: return "Machinery"; case I_CRATE0 + 5: return "Curios";
    }
    return "?";
}
std::string itemTip(uint8_t it) {
    if (isBlock(it)) return BLOCKS[it].tip;
    if (it >= I_EXO0 && it < I_EXO0 + EXO_COUNT) return std::string("Exotic. Mined on ") + EXO_FROM[it - I_EXO0] + " worlds.";
    switch (it) {
        case I_FIBER: return "From plants and leaves. Burns, binds and heals."; case I_FERRITE: return "Rust-red ore. The bones of every machine."; case I_COPPER: return "Green-streaked ore. Carries power.";
        case I_EMBER: return "Warm orange crystal. Fuel for ships and spires."; case I_ALLOY: return "Ferrite hardened with fiber."; case I_CIRCUIT: return "Copper etched around an ember.";
        case I_CELL: return "Fuel for one launch from a planet."; case I_WARP: return "Fuel for one jump between stars."; case I_MEDGEL: return "Restores 50 health. Press H to use."; case I_CABIN: return "Right-click to unfold a cabin with a door, a lamp and a bunk. Good shelter on harsh worlds."; case I_DOME: return "Right-click to unfold a glass dome with a small garden."; case I_DECK: return "Right-click to unfold a level platform, eleven blocks across, with lamps."; case I_BRIDGE: return "Right-click to unfold eighteen blocks of bridge straight ahead."; case I_AIRLOCK: return "Right-click to unfold a short passage with a door at each end. They open for you as you walk up, and for nobody else."; case I_LIFTKIT: return "Right-click to unfold a lift six blocks high, with a button below and one on the landing. Its battery starts with 5 Ember."; case I_WORKSHOP: return "Right-click to unfold a small factory near a kindled Spire: two Loaders, belts, a Press that makes Circuits and two Solar Arrays. Pull its lever and it starts."; case I_WATCH: return "Right-click to unfold a post that sees Shades coming and lights its lamps. Its battery starts with 5 Ember."; case I_CORE: return "Unfolds into a space base of your own. Press B with it in open space."; case I_HEART: return "Kindles the star at the galactic core.";
    }
    return "";
}
enum { TK_NONE = -1, TK_SOLAR = 0 };
// cat: 0 build, 1 parts, 2 machines, 3 ship, 4 what towns are built with, 5 gadgets, 6 what a quest asks for, once: see Game::questOver
const std::vector<Recipe> RECIPES = {
    {B_PLANK, 4, {{B_LOG, 1}}, -1, 0}, {B_BRICK, 4, {{B_STONE, 4}}, -1, 0}, {B_GLASS, 4, {{B_SAND, 3}, {I_EMBER, 1}}, -1, 0}, {B_GLASS, 2, {{B_STONE, 4}, {I_EMBER, 1}}, -1, 0}, {B_LAMP, 2, {{I_EMBER, 1}, {I_COPPER, 1}}, -1, 0},
    {B_TILE, 4, {{B_STONE, 2}, {B_SAND, 2}}, -1, 0}, {B_PLATE, 4, {{I_ALLOY, 1}, {B_STONE, 2}}, -1, 0},
    {I_CABIN, 1, {{B_LOG, 8}, {I_FIBER, 6}, {I_ALLOY, 1}}, -1, 0}, {I_DOME, 1, {{B_GLASS, 8}, {I_ALLOY, 3}, {I_EMBER, 2}}, -1, 0}, {I_DECK, 1, {{B_STONE, 12}, {I_ALLOY, 2}}, -1, 0}, {I_BRIDGE, 1, {{B_STONE, 8}, {I_ALLOY, 1}}, -1, 0}, {B_PANE, 2, {{B_GLASS, 2}}, -1, 0}, {B_DOOR, 1, {{B_PLANK, 4}}, -1, 0}, {B_BUNK, 1, {{B_PLANK, 3}, {I_FIBER, 6}}, -1, 0}, {B_LAMP_B, 2, {{B_LAMP, 2}, {I_COPPER, 1}}, -1, 0}, {B_LAMP_G, 2, {{B_LAMP, 2}, {I_FIBER, 2}}, -1, 0}, {B_LAMP_R, 2, {{B_LAMP, 2}, {I_FERRITE, 1}}, -1, 0},
    {B_WALL, 4, {{B_SAND, 2}, {B_STONE, 2}}, KNOWN_IN_TOWNS, 4}, {B_WALL2, 4, {{B_WALL, 4}, {I_FERRITE, 1}}, KNOWN_IN_TOWNS, 4}, {B_WALL3, 4, {{B_WALL, 4}, {I_COPPER, 1}}, KNOWN_IN_TOWNS, 4}, {B_TIMBER, 4, {{B_WALL, 3}, {B_LOG, 1}}, KNOWN_IN_TOWNS, 4}, {B_ROOF, 4, {{B_SUB, 3}, {I_EMBER, 1}}, KNOWN_IN_TOWNS, 4}, {B_ROOF2, 4, {{B_STONE, 3}, {I_EMBER, 1}}, KNOWN_IN_TOWNS, 4}, {B_PAVE, 4, {{B_STONE, 3}}, KNOWN_IN_TOWNS, 4}, {B_PAVE2, 4, {{B_STONE, 4}}, KNOWN_IN_TOWNS, 4},
    {B_WINDOW, 2, {{B_GLASS, 2}, {I_EMBER, 1}}, KNOWN_IN_TOWNS, 4}, {B_POST, 4, {{B_LOG, 1}}, KNOWN_IN_TOWNS, 4}, {B_LANTERN, 2, {{B_LAMP, 1}, {I_FERRITE, 1}}, KNOWN_IN_TOWNS, 4}, {B_FENCE, 4, {{B_PLANK, 2}}, KNOWN_IN_TOWNS, 4}, {B_TABLE, 1, {{B_PLANK, 2}}, KNOWN_IN_TOWNS, 4}, {B_STOOL, 2, {{B_PLANK, 1}}, KNOWN_IN_TOWNS, 4}, {B_SHELF, 1, {{B_PLANK, 3}, {I_FIBER, 1}}, KNOWN_IN_TOWNS, 4}, {B_HEARTH, 1, {{B_BRICK, 4}, {I_EMBER, 2}}, KNOWN_IN_TOWNS, 4}, {B_BARREL, 1, {{B_PLANK, 3}, {I_FERRITE, 1}}, KNOWN_IN_TOWNS, 4}, {B_BOX, 1, {{B_PLANK, 4}}, KNOWN_IN_TOWNS, 4}, {B_AWNING, 4, {{I_FIBER, 4}}, KNOWN_IN_TOWNS, 4}, {B_BANNER, 1, {{I_FIBER, 4}}, KNOWN_IN_TOWNS, 4}, {B_HAY, 1, {{I_FIBER, 8}}, KNOWN_IN_TOWNS, 4},
    {I_FIBER, 3, {{B_LOG, 1}}, -1, 1}, {I_ALLOY, 1, {{I_FERRITE, 3}, {I_FIBER, 2}}, -1, 1}, {I_CIRCUIT, 1, {{I_COPPER, 2}, {I_EMBER, 1}}, -1, 1}, {I_MEDGEL, 1, {{I_FIBER, 8}, {I_EMBER, 1}}, -1, 1},
    {B_SPIRE, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 2}, {I_EMBER, 6}}, -1, 2}, {B_SOLAR, 1, {{B_GLASS, 2}, {I_COPPER, 3}, {I_ALLOY, 1}}, -1, 2}, {B_EXTRACTOR, 1, {{I_ALLOY, 3}, {I_CIRCUIT, 1}}, -1, 2},
    {B_TURRET, 1, {{I_ALLOY, 3}, {I_CIRCUIT, 2}}, -1, 2}, {B_REFINERY, 1, {{B_BRICK, 6}, {I_ALLOY, 3}, {I_CIRCUIT, 2}}, 5, 2}, {B_PYLON, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 3}, {I_ANYEXO, 2}}, 9, 2}, {B_CRATE, 1, {{I_ALLOY, 1}, {I_CIRCUIT, 1}}, -1, 2},
    {I_CELL, 1, {{I_EMBER, 3}, {I_FIBER, 3}}, -1, 3}, {I_WARP, 1, {{I_ALLOY, 2}, {I_CIRCUIT, 2}, {I_ANYEXO, 3}}, -1, 3},
    {B_BAY, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 3}}, -1, 2},
    {I_CORE, 1, {{I_ALLOY, 10}, {I_CIRCUIT, 6}, {I_ANYEXO, 3}}, -1, 3},
    {B_WIRE, 8, {{I_COPPER, 1}, {I_EMBER, 1}}, -1, 5}, {B_LEVER, 1, {{I_FERRITE, 1}, {I_COPPER, 1}}, -1, 5}, {B_BUTTON, 1, {{I_FERRITE, 1}, {I_COPPER, 1}}, -1, 5}, {B_FPLATE, 1, {{I_FERRITE, 2}, {I_COPPER, 1}}, -1, 5}, {B_SENSOR, 1, {{I_CIRCUIT, 1}, {I_EXO0 + 5, 1}}, -1, 5}, {B_RELAY, 1, {{I_CIRCUIT, 1}, {I_COPPER, 1}}, -1, 5}, {B_NUMBER, 1, {{I_CIRCUIT, 1}, {I_COPPER, 2}, {B_GLASS, 1}}, -1, 5},
    {B_PUSHER, 1, {{I_ALLOY, 2}, {I_CIRCUIT, 1}}, 14, 5}, {B_LIFT, 3, {{I_ALLOY, 3}, {I_EXO0 + 2, 1}}, 14, 5}, {B_PAD, 1, {{I_ALLOY, 2}, {I_EXO0 + 1, 1}}, 14, 5}, {B_BATTERY, 1, {{I_ALLOY, 1}, {I_COPPER, 4}}, -1, 5},
    {B_WARD, 1, {{I_ALLOY, 2}, {I_CIRCUIT, 1}, {I_ANYEXO, 1}}, -1, 5}, {B_SHADEPLATE, 4, {{B_BRICK, 4}, {I_ALLOY, 1}, {I_EMBER, 1}}, -1, 5}, {B_WIREPLATE, 2, {{B_WIRE, 2}, {I_ALLOY, 1}}, -1, 5},
    {B_BELT, 6, {{I_FERRITE, 2}, {I_FIBER, 1}}, 18, 5}, {B_PRESS, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 3}}, 18, 5}, {B_LOADER, 1, {{I_ALLOY, 2}, {I_CIRCUIT, 1}}, 18, 5}, {B_HARVESTER, 1, {{I_ALLOY, 2}, {I_CIRCUIT, 1}}, 18, 5}, {B_STORE, 1, {{I_ALLOY, 3}, {B_PLANK, 8}}, 18, 5},
    {B_GREAT, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 1}, {B_SHADEPLATE, 2}}, KNOWN_BELOW, 5},
    {I_WORKSHOP, 1, {{I_ALLOY, 12}, {I_CIRCUIT, 6}, {I_COPPER, 8}, {B_GLASS, 4}}, 18, 5}, {I_AIRLOCK, 1, {{B_BRICK, 16}, {I_ALLOY, 2}, {I_COPPER, 4}}, -1, 5}, {I_WATCH, 1, {{I_ALLOY, 4}, {I_CIRCUIT, 2}, {I_EXO0 + 5, 1}, {I_EMBER, 6}}, -1, 5}, {I_LIFTKIT, 1, {{I_ALLOY, 8}, {I_CIRCUIT, 2}, {I_EXO0 + 2, 3}, {I_EMBER, 6}}, 14, 5},
    {I_HEART, 1, {{I_WARP, 2}, {I_ALLOY, 10}, {I_ANYEXO, 0}}, 3, 6}, // plus five different exotics, checked in code
};

const std::vector<MBox>& blockModel(uint8_t b) {
    static const std::vector<MBox> none;
    static const std::vector<MBox> spire = {{{1,0,1},{15,3,15},TX_METAL_DARK,0},{{3,3,3},{13,5,13},TX_METAL,0},{{6,5,6},{10,16,10},TX_GLOW,255},{{4,5,4},{6,14,6},TX_METAL,0},{{10,5,4},{12,14,6},TX_METAL,0},{{4,5,10},{6,14,12},TX_METAL,0},{{10,5,10},{12,14,12},TX_METAL,0},{{3,13,3},{13,14,13},TX_METAL_DARK,0}};
    static const std::vector<MBox> dead = {{{1,0,1},{15,3,15},TX_METAL_DARK,0},{{3,3,3},{13,5,13},TX_METAL_DARK,0},{{6,5,6},{10,13,10},TX_RUIN,0},{{4,5,4},{6,14,6},TX_METAL_DARK,0},{{10,5,4},{12,9,6},TX_METAL_DARK,0},{{4,5,10},{6,11,12},TX_METAL_DARK,0},{{10,5,10},{12,14,12},TX_METAL_DARK,0}};
    static const std::vector<MBox> extractor = {{{1,0,1},{15,2,15},TX_METAL_DARK,0},{{2,2,2},{4,14,4},TX_METAL,0},{{12,2,2},{14,14,4},TX_METAL,0},{{2,2,12},{4,14,14},TX_METAL,0},{{12,2,12},{14,14,14},TX_METAL,0},{{1,13,1},{15,16,15},TX_METAL,0},{{6,0,6},{10,13,10},TX_COIL,120},{{5,6,5},{11,9,11},TX_METAL_DARK,0},{{6,16,6},{10,17,10},TX_GLOW,200}};
    static const std::vector<MBox> solar = {{{6,0,6},{10,7,10},TX_METAL_DARK,0},{{0,7,0},{16,9,16},TX_METAL,0},{{1,9,1},{15,10,15},TX_PANEL,30}};
    static const std::vector<MBox> refinery = {{{1,0,1},{15,10,15},TX_BRICK,0},{{0,0,0},{16,2,16},TX_METAL_DARK,0},{{4,2,0},{12,8,2},TX_EMBER,220},{{0,10,0},{16,12,16},TX_METAL,0},{{9,12,9},{14,17,14},TX_METAL_DARK,0},{{3,12,3},{7,15,7},TX_COIL,60}};
    static const std::vector<MBox> turret = {{{2,0,2},{14,3,14},TX_METAL_DARK,0},{{5,3,5},{11,9,11},TX_METAL,0}};
    static const std::vector<MBox> pylon = {{{3,0,3},{13,2,13},TX_METAL_DARK,0},{{6,2,6},{10,16,10},TX_METAL,0},{{5,5,5},{11,7,11},TX_GLOW,220},{{5,10,5},{11,12,11},TX_GLOW,220}};
    static const std::vector<MBox> door = {{{0,0,6},{16,16,10},TX_PLANK,0},{{12,7,5},{14,9,11},TX_GLOW,60}}, doorO = {{{0,0,0},{3,16,16},TX_PLANK,0},{{3,7,12},{4,9,14},TX_GLOW,60}}, doorZ = {{{6,0,0},{10,16,16},TX_PLANK,0},{{5,7,12},{11,9,14},TX_GLOW,60}}, doorZO = {{{0,0,0},{16,16,3},TX_PLANK,0},{{12,7,3},{14,9,4},TX_GLOW,60}};
    static const std::vector<MBox> bunk = {{{0,0,0},{16,5,16},TX_PLANK,0},{{1,5,1},{15,8,15},TX_CLOTH,0},{{2,8,1},{14,10,5},TX_CLOTH2,0}};
    static const std::vector<MBox> trader = {{{1,0,3},{15,9,13},TX_METAL_DARK,0},{{0,9,2},{16,11,14},TX_METAL,0},{{2,11,9},{14,16,11},TX_PANEL,170},{{3,11,4},{6,13,7},TX_GLOW,200},{{9,11,4},{13,12,7},TX_COIL,120}};
    static const std::vector<MBox> bay = {{{0,0,0},{16,3,16},TX_METAL_DARK,0},{{1,3,1},{15,4,15},TX_PANEL,60},{{5,7,4},{11,10,12},TX_METAL,0},{{6,8,3},{10,9,4},TX_GLOW,255},{{1,9,6},{5,10,10},TX_METAL_DARK,0},{{11,9,6},{15,10,10},TX_METAL_DARK,0},{{2,10,7},{4,11,9},TX_COIL,160},{{12,10,7},{14,11,9},TX_COIL,160}};
    static const std::vector<MBox> post = {{{6,0,6},{10,16,10},TX_PLANK,0}}, lantern = {{{7,0,7},{9,3,9},TX_METAL_DARK,0},{{4,3,4},{12,5,12},TX_METAL_DARK,0},{{5,5,5},{11,12,11},TX_GLOW,120},{{4,12,4},{12,14,12},TX_METAL_DARK,0},{{6,14,6},{10,16,10},TX_METAL_DARK,0}}, fence = {{{6,0,6},{10,15,10},TX_PLANK,0},{{0,5,7},{16,8,9},TX_PLANK,0},{{0,11,7},{16,14,9},TX_PLANK,0},{{7,5,0},{9,8,16},TX_PLANK,0},{{7,11,0},{9,14,16},TX_PLANK,0}};
    static const std::vector<MBox> table = {{{0,12,0},{16,14,16},TX_PLANK,0},{{1,0,1},{3,12,3},TX_PLANK,0},{{13,0,1},{15,12,3},TX_PLANK,0},{{1,0,13},{3,12,15},TX_PLANK,0},{{13,0,13},{15,12,15},TX_PLANK,0},{{5,14,5},{8,17,8},TX_CLOTH2,0}}, stool = {{{4,7,4},{12,9,12},TX_PLANK,0},{{5,0,5},{7,7,7},TX_PLANK,0},{{9,0,9},{11,7,11},TX_PLANK,0},{{9,0,5},{11,7,7},TX_PLANK,0},{{5,0,9},{7,7,11},TX_PLANK,0}};
    static const std::vector<MBox> awning = {{{0,12,0},{16,14,16},TX_AWNING,0},{{0,8,0},{16,12,1},TX_AWNING,0},{{0,8,15},{16,12,16},TX_AWNING,0},{{0,8,1},{1,12,15},TX_AWNING,0},{{15,8,1},{16,12,15},TX_AWNING,0}}, banner = {{{2,0,7},{14,16,9},TX_BANNER,0}}, sign = {{{7,13,0},{9,15,16},TX_METAL_DARK,0},{{7,2,3},{9,12,13},TX_SIGN,0}};
    // gadgets, as they are when nothing is happening. Up is away from what they stand on, and a relay points along z; scene drawing turns them (see drawGadgets)
    static const std::vector<MBox> wire = {{{6,0,6},{10,2,10},TX_GLOW,255},{{0,0,7},{6,2,9},TX_GLOW,255},{{10,0,7},{16,2,9},TX_GLOW,255},{{7,0,0},{9,2,6},TX_GLOW,255},{{7,0,10},{9,2,16},TX_GLOW,255}}, lever = {{{4,0,4},{12,3,12},TX_METAL_DARK,0},{{7,3,7},{9,11,9},TX_METAL,0},{{6,11,6},{10,15,10},TX_GLOW,200}}, button = {{{3,0,3},{13,2,13},TX_METAL_DARK,0},{{5,2,5},{11,5,11},TX_GLOW,200}}, fplate = {{{1,0,1},{15,1,15},TX_METAL_DARK,0},{{2,1,2},{14,2,14},TX_METAL,0},{{6,2,6},{10,3,10},TX_GLOW,200}};
    static const std::vector<MBox> sensor = {{{2,0,2},{14,3,14},TX_METAL_DARK,0},{{4,3,4},{12,11,12},TX_METAL,0},{{3,11,3},{13,15,13},TX_GLOW,200},{{5,15,5},{11,16,11},TX_METAL_DARK,0}}, relay = {{{1,0,1},{15,5,15},TX_METAL_DARK,0},{{7,5,7},{9,7,11},TX_GLOW,200},{{4,5,11},{12,7,13},TX_GLOW,200},{{6,5,13},{10,7,15},TX_GLOW,200},{{4,5,2},{12,6,6},TX_METAL,0}};
    static const std::vector<MBox> pusher = {{{1,0,1},{15,12,15},TX_METAL_DARK,0},{{0,2,0},{16,5,16},TX_METAL,0},{{0,12,0},{16,16,16},TX_COIL,40}}, pushArm = {{{6,0,6},{10,12,10},TX_METAL,0},{{0,12,0},{16,16,16},TX_COIL,40}}, lift = {{{0,0,0},{16,10,16},TX_METAL_DARK,0},{{2,10,2},{14,12,14},TX_GLOW,200},{{0,12,0},{16,16,16},TX_METAL,0}}, pad = {{{0,0,0},{16,2,16},TX_METAL_DARK,0},{{1,2,1},{15,3,15},TX_METAL,0},{{6,3,3},{10,4,10},TX_GLOW,220},{{4,3,8},{12,4,11},TX_GLOW,220},{{6,3,11},{10,4,14},TX_GLOW,220}};
    static const std::vector<MBox> battery = {{{1,0,1},{15,3,15},TX_METAL_DARK,0},{{3,3,3},{13,12,13},TX_COIL,120},{{1,12,1},{15,14,15},TX_METAL_DARK,0},{{6,14,6},{10,16,10},TX_GLOW,200}}, ward = {{{4,0,4},{12,2,12},TX_METAL_DARK,0},{{7,2,7},{9,7,9},TX_METAL,0},{{4,7,4},{12,14,12},TX_LAMP_B,220},{{3,14,3},{13,16,13},TX_METAL_DARK,0}};
    // factories: a belt runs along z
    static const std::vector<MBox> belt = {{{1,0,0},{15,2,16},TX_METAL_DARK,0},{{0,0,0},{1,4,16},TX_METAL,0},{{15,0,0},{16,4,16},TX_METAL,0},{{6,2,5},{10,3,7},TX_COIL,60},{{4,2,3},{6,3,5},TX_COIL,60},{{10,2,3},{12,3,5},TX_COIL,60},{{6,2,12},{10,3,14},TX_COIL,60},{{4,2,10},{6,3,12},TX_COIL,60},{{10,2,10},{12,3,12},TX_COIL,60}}, harvester = {{{1,0,1},{15,4,15},TX_METAL_DARK,0},{{5,4,5},{11,10,11},TX_METAL,0},{{0,10,6},{16,12,10},TX_COIL,60},{{6,12,6},{10,15,10},TX_GLOW,200}};
    static const std::vector<MBox> loader = {{{2,0,2},{14,4,14},TX_METAL_DARK,0},{{4,4,4},{12,9,12},TX_METAL,0},{{1,9,1},{15,12,15},TX_METAL_DARK,0},{{3,12,3},{13,13,13},TX_GLOW,200}}, press = {{{0,0,0},{16,4,16},TX_METAL_DARK,0},{{1,4,1},{3,14,3},TX_METAL,0},{{13,4,1},{15,14,3},TX_METAL,0},{{1,4,13},{3,14,15},TX_METAL,0},{{13,4,13},{15,14,15},TX_METAL,0},{{0,13,0},{16,16,16},TX_METAL_DARK,0},{{3,7,3},{13,10,13},TX_COIL,60},{{7,10,7},{9,13,9},TX_METAL,0},{{4,4,4},{12,5,12},TX_GLOW,200}};
    static const std::vector<MBox> store = {{{0,0,0},{16,2,16},TX_METAL_DARK,0},{{0,2,0},{2,14,2},TX_METAL,0},{{14,2,0},{16,14,2},TX_METAL,0},{{0,2,14},{2,14,16},TX_METAL,0},{{14,2,14},{16,14,16},TX_METAL,0},{{0,14,0},{16,16,16},TX_COIL,40},{{2,2,2},{8,8,8},TX_CRATE,0},{{9,2,3},{14,7,8},TX_CRATE,0},{{3,2,9},{8,7,14},TX_CRATE,0},{{9,2,9},{14,7,14},TX_CRATE,0},{{3,8,3},{8,12,8},TX_CRATE,0}};
    static const std::vector<MBox> great = {{{0,0,6},{16,2,10},TX_METAL_DARK,0},{{0,14,6},{16,16,10},TX_METAL_DARK,0},{{0,2,6},{2,14,10},TX_METAL_DARK,0},{{14,2,6},{16,14,10},TX_METAL_DARK,0},{{2,2,7},{7,14,9},TX_COIL,20},{{9,2,7},{14,14,9},TX_COIL,20},{{7,2,7},{9,14,9},TX_GLOW,200}};
    static const std::vector<MBox> number = {{{0,0,0},{16,2,16},TX_METAL,0},{{1,2,1},{15,14,15},TX_METAL_DARK,0},{{0,14,0},{16,16,16},TX_METAL,0},{{3,4,15},{5,12,16},TX_GLOW,200},{{7,4,15},{13,6,16},TX_GLOW,200},{{7,6,15},{9,8,16},TX_GLOW,200},{{7,7,15},{13,9,16},TX_GLOW,200},{{11,9,15},{13,10,16},TX_GLOW,200},{{7,10,15},{13,12,16},TX_GLOW,200}}; // it says 12 for its icon. In the world it shows what it reads
    switch (b) { case B_NUMBER: return number; case B_GREAT: return great; case B_STORE: return store; case B_BELT: return belt; case B_HARVESTER: return harvester; case B_LOADER: return loader; case B_PRESS: return press; case B_WIRE: return wire; case B_LEVER: return lever; case B_BUTTON: return button; case B_FPLATE: return fplate; case B_SENSOR: return sensor; case B_RELAY: return relay; case B_PUSHER: return pusher; case B_PUSHARM: return pushArm; case B_LIFT: return lift; case B_PAD: return pad; case B_BATTERY: return battery; case B_WARD: case B_WARD_ON: return ward; case B_POST: return post; case B_LANTERN: return lantern; case B_FENCE: return fence; case B_TABLE: return table; case B_STOOL: return stool; case B_AWNING: return awning; case B_BANNER: return banner; case B_SIGN: return sign; case B_DOOR: return door; case B_DOOR_O: return doorO; case B_DOORZ: return doorZ; case B_DOORZ_O: return doorZO; case B_BUNK: return bunk; case B_TRADER: return trader; case B_BAY: return bay; case B_SPIRE: return spire; case B_DEADSPIRE: return dead; case B_EXTRACTOR: return extractor; case B_SOLAR: return solar; case B_REFINERY: return refinery; case B_TURRET: return turret; case B_PYLON: return pylon; }
    return none;
}

// ------------------------------------------------------------------ texture painter
namespace {
struct Px { float r, g, b, a; };
struct Painter {
    uint8_t* d; uint32_t seed;
    void put(int x, int y, vec3 c, float a = 0) { uint8_t* p = d + ((y & 15) * 16 + (x & 15)) * 4; p[0] = (uint8_t)(sat(c.x) * 255); p[1] = (uint8_t)(sat(c.y) * 255); p[2] = (uint8_t)(sat(c.z) * 255); p[3] = (uint8_t)(sat(a) * 255); }
    float h(int x, int y, int k = 0) const { return h01(hash3(x & 15, y & 15, k, seed)); }
    float vn(float x, float y, int per, int k) const { // tileable value noise
        int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        auto g = [&](int a, int b) { return h01(hash3(((a % per) + per) % per, ((b % per) + per) % per, k, seed)); };
        return lerp(lerp(g(xi, yi), g(xi + 1, yi), fx), lerp(g(xi, yi + 1), g(xi + 1, yi + 1), fx), fy);
    }
    float mott(int x, int y, int k) const { return vn(x / 4.0f, y / 4.0f, 4, k) * 0.5f + vn(x / 2.0f, y / 2.0f, 8, k + 1) * 0.3f + h(x, y, k + 2) * 0.2f; }
};
}
void paintTextures(const Palette& P, uint32_t seed, std::vector<uint8_t>& out) {
    out.assign(TEXN * TEXN * 4 * TX_COUNT, 0);
    auto T = [&](int t) { return Painter{out.data() + t * TEXN * TEXN * 4, seed * 31 + (uint32_t)t * 977}; };
    auto fill = [&](int t, auto fn) { Painter p = T(t); for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) fn(p, x, y); };
    auto rock = [&](Painter& p, int x, int y, vec3 c) { float m = p.mott(x, y, 1); float v = 0.74f + 0.42f * m; float cr = fabsf(p.vn(x / 3.2f, y / 2.7f, 5, 9) - 0.5f); if (cr < 0.045f) v *= 0.80f; return c * v; };
    fill(TX_STONE, [&](Painter& p, int x, int y) { p.put(x, y, rock(p, x, y, P.stone)); });
    fill(TX_ROCK2, [&](Painter& p, int x, int y) { float b = p.vn(x / 8.0f, y / 2.0f, 8, 3); p.put(x, y, lerp(P.rock2, P.stone, 0.25f * b) * (0.72f + 0.35f * b + 0.12f * p.h(x, y))); });
    fill(TX_SUB, [&](Painter& p, int x, int y) { float m = p.mott(x, y, 1); vec3 c = P.sub * (0.76f + 0.4f * m); if (p.h(x, y, 7) > 0.94f) c = c * 1.25f; p.put(x, y, c); });
    fill(TX_TOP, [&](Painter& p, int x, int y) { float m = p.mott(x, y, 1); vec3 c = P.top * (0.80f + 0.34f * m); if (p.h(x, y, 5) > 0.88f) c = c * 1.13f; p.put(x, y, c); });
    fill(TX_TOPSIDE, [&](Painter& p, int x, int y) { int d = 4 + (int)(p.vn(x / 2.0f, 0, 8, 4) * 4); float m = p.mott(x, y, 1); vec3 c = y < d ? P.top * (0.78f + 0.34f * m) * (y == d - 1 ? 0.82f : 1) : P.sub * (0.76f + 0.4f * m); p.put(x, y, c); });
    fill(TX_SAND, [&](Painter& p, int x, int y) { float r = sinf((y + 1.8f * sinf(x * TAU / 16)) * TAU / 5.333f) * 0.5f + 0.5f; p.put(x, y, P.sand * (0.86f + 0.08f * r + 0.12f * p.h(x, y))); });
    fill(TX_SNOW, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.90f, 0.94f, 0.99f) * (0.93f + 0.09f * p.mott(x, y, 1))); });
    fill(TX_SNOWSIDE, [&](Painter& p, int x, int y) { int d = 6 + (int)(p.vn(x / 2.0f, 0, 8, 4) * 4); float m = p.mott(x, y, 1); p.put(x, y, y < d ? vec3(0.90f, 0.94f, 0.99f) * (0.9f + 0.1f * m) : P.sub * (0.76f + 0.4f * m)); });
    fill(TX_ICE, [&](Painter& p, int x, int y) { float m = p.vn((x + y) / 4.0f, (x - y + 16) / 8.0f, 8, 2); p.put(x, y, P.ice * (0.85f + 0.22f * m + (fabsf(m - 0.5f) < 0.03f ? 0.15f : 0))); });
    fill(TX_BEDROCK, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.16f, 0.15f, 0.18f) * (0.6f + 0.9f * p.mott(x, y, 1))); });
    fill(TX_WATER, [&](Painter& p, int x, int y) { p.put(x, y, vec3(1), 1); });
    fill(TX_LOG, [&](Painter& p, int x, int y) { float g = p.vn(x / 1.6f, y / 8.0f, 10, 1); vec3 c = P.wood * (0.62f + 0.55f * g); if (p.vn(x / 2.0f, y / 5.3f, 8, 5) > 0.78f) c = c * 0.7f; p.put(x, y, c); });
    fill(TX_LOGTOP, [&](Painter& p, int x, int y) { float r = sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f)); float g = sinf(r * 2.2f) * 0.5f + 0.5f; p.put(x, y, r > 7.2f ? P.wood * 0.8f : lerp(P.wood, vec3(0.9f, 0.8f, 0.62f), 0.5f) * (0.75f + 0.28f * g)); });
    auto leaf = [&](int t, vec3 c0) { fill(t, [&](Painter& p, int x, int y) { float m = p.vn(x / 2.0f, y / 2.0f, 8, 1) * 0.55f + p.h(x, y) * 0.45f; p.put(x, y, c0 * (0.55f + 0.65f * m), m > 0.27f ? 1 : 0); }); };
    leaf(TX_LEAF, P.leaf); leaf(TX_LEAF2, P.leaf2);
    fill(TX_CAP, [&](Painter& p, int x, int y) { float m = p.mott(x, y, 1); vec3 c = P.cap * (0.8f + 0.3f * m); float s = p.vn(x / 4.0f, y / 4.0f, 4, 8); if (s > 0.70f) c = lerp(c, vec3(1, 0.96f, 0.88f), 0.75f); p.put(x, y, c); });
    fill(TX_STALK, [&](Painter& p, int x, int y) { float g = p.vn(x / 2.0f, y / 8.0f, 8, 1); p.put(x, y, lerp(P.cap, vec3(0.92f, 0.88f, 0.8f), 0.72f) * (0.72f + 0.35f * g)); });
    fill(TX_CRYSTAL, [&](Painter& p, int x, int y) { float m = p.vn((x + y) / 4.0f, (x - y + 16) / 4.0f, 8, 2); float f = m > 0.55f ? 1.15f : 0.8f; p.put(x, y, P.exo * f, m * 0.6f); });
    auto blade = [&](int t, vec3 c0, int n, float hgt, float spread) { Painter p = T(t); for (int i = 0; i < n; i++) { float x0 = 2.5f + 11.0f * (i + 0.5f) / n, lean = (p.h(i, 1) - 0.5f) * spread, H = hgt * (0.6f + 0.4f * p.h(i, 2)); for (int k = 0; k < (int)H; k++) { float t2 = k / H; int x = (int)(x0 + lean * t2 * t2); if (x < 0 || x > 15) continue; p.put(x, 15 - k, c0 * (0.55f + 0.6f * t2) * (0.9f + 0.2f * p.h(i, 3)), 1); if (t2 < 0.45f && x < 15) p.put(x + 1, 15 - k, c0 * (0.5f + 0.5f * t2), 1); } } };
    blade(TX_TUFT, P.plant, 7, 12, 7); blade(TX_FERN, lerp(P.plant, P.leaf, 0.6f), 9, 15, 13);
    { Painter p = T(TX_FLOWER); for (int k = 0; k < 9; k++) p.put(7 + (k > 5), 15 - k, P.plant * 0.8f, 1); for (int k = 0; k < 3; k++) { p.put(5 + k, 12 - k / 2, P.plant, 1); p.put(9 + k, 11 + k / 2, P.plant, 1); }
      for (int y = 1; y < 9; y++) for (int x = 3; x < 13; x++) { float dx = x - 7.7f, dy = y - 4.8f, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx); if (r < 2.4f + 1.7f * fabsf(cosf(a * 2.5f))) p.put(x, y, r < 1.4f ? vec3(1, 0.85f, 0.35f) : P.flower * (0.75f + 0.09f * r), 1); } }
    { Painter p = T(TX_POD); for (int s = 0; s < 3; s++) { int bx = 3 + s * 5, H = 6 + (int)(p.h(s, 1) * 5); for (int k = 0; k < H; k++) p.put(bx, 15 - k, P.plant * 0.6f, 1); for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x * x + y * y < 6 && 15 - H + y >= 0) p.put(bx + x, 15 - H + y, lerp(P.flower, vec3(1), 0.35f), 1); } }
    { Painter p = T(TX_SHARD); const int sx[3] = {7, 3, 12}, sh[3] = {14, 8, 9}; for (int s = 0; s < 3; s++) for (int k = 0; k < sh[s]; k++) { int w = (sh[s] - k) * 2 / sh[s] + (k < 2 ? 1 : 0); for (int x = -w; x <= w; x++) { float t = (float)k / sh[s]; p.put(sx[s] + x + (s == 1 ? -k / 5 : s == 2 ? k / 5 : 0), 15 - k, lerp(vec3(1, 0.42f, 0.10f), vec3(1, 0.86f, 0.45f), t * 0.7f + (x < 0 ? 0.25f : 0)), 1); } } }
    auto ore = [&](int t, vec3 c, vec3 c2, float glow) { fill(t, [&](Painter& p, int x, int y) { vec3 b = rock(p, x, y, P.stone); float m = p.vn(x / 2.6667f, y / 2.6667f, 6, 21); if (m > 0.62f) { float hi = p.h(x, y, 3); p.put(x, y, lerp(c, c2, hi) * (m > 0.72f ? 1.12f : 0.85f), glow); } else p.put(x, y, m > 0.56f ? b * 0.62f : b, 0); }); };
    ore(TX_FERRITE, {0.80f, 0.36f, 0.24f}, {0.95f, 0.58f, 0.40f}, 0); ore(TX_COPPER, {0.18f, 0.62f, 0.52f}, {0.92f, 0.62f, 0.32f}, 0); ore(TX_EMBER, {1.0f, 0.50f, 0.12f}, {1.0f, 0.80f, 0.36f}, 1); ore(TX_EXOTIC, P.exo, lerp(P.exo, vec3(1), 0.5f), 1);
    fill(TX_PLANK, [&](Painter& p, int x, int y) { int row = y / 4; float g = p.vn((x + row * 5) / 8.0f, y / 1.0f, 16, 1); vec3 c = lerp(P.wood, vec3(0.86f, 0.70f, 0.48f), 0.55f) * (0.78f + 0.25f * g + 0.06f * (row & 1)); if (y % 4 == 3 || (x + row * 7) % 16 == 0) c = c * 0.62f; p.put(x, y, c); });
    fill(TX_BRICK, [&](Painter& p, int x, int y) { int row = y / 4; int ox = (x + (row & 1) * 4) % 8; bool j = y % 4 == 3 || ox == 7; vec3 c = lerp(P.stone, vec3(0.62f), 0.35f); p.put(x, y, j ? c * 0.55f : c * (0.86f + 0.22f * h01(hash3((x + (row & 1) * 4) / 8, row, 5, p.seed)) + 0.08f * p.h(x, y))); });
    fill(TX_GLASS, [&](Painter& p, int x, int y) { bool e = x == 0 || y == 0 || x == 15 || y == 15; bool s = (x + y == 9 || x + y == 10 || x + y == 21) && x > 1 && y > 1 && x < 14 && y < 14; p.put(x, y, e ? vec3(0.72f, 0.84f, 0.90f) : vec3(0.92f, 0.98f, 1.0f), (e || s) ? 1 : 0); });
    fill(TX_LAMP, [&](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13; float r = 1 - sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f)) / 12; p.put(x, y, e ? vec3(0.32f, 0.30f, 0.32f) * (0.8f + 0.3f * p.h(x, y)) : vec3(1.0f, 0.84f, 0.55f) * (0.7f + 0.4f * r), e ? 0 : 1); });
    fill(TX_PLATE, [&](Painter& p, int x, int y) { bool e = x == 0 || y == 0, e2 = x == 15 || y == 15, r = (x == 2 || x == 13) && (y == 2 || y == 13); p.put(x, y, vec3(0.56f, 0.60f, 0.66f) * (e ? 1.22f : e2 ? 0.66f : r ? 0.6f : 0.94f + 0.08f * p.h(x, y))); });
    fill(TX_TILE, [&](Painter& p, int x, int y) { bool j = x % 8 == 0 || y % 8 == 0; p.put(x, y, vec3(0.80f, 0.79f, 0.76f) * (j ? 0.74f : 0.95f + 0.07f * p.h(x, y) + (((x / 8 + y / 8) & 1) ? 0.03f : -0.03f))); });
    fill(TX_METAL, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.70f, 0.72f, 0.76f) * (0.88f + 0.12f * p.vn(x / 8.0f, y / 1.0f, 16, 1) + (y == 0 ? 0.1f : 0))); });
    fill(TX_METAL_DARK, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.30f, 0.32f, 0.37f) * (0.88f + 0.18f * p.vn(x / 8.0f, y / 1.0f, 16, 1))); });
    fill(TX_PANEL, [&](Painter& p, int x, int y) { bool j = x % 4 == 0 || y % 4 == 0; p.put(x, y, j ? vec3(0.45f, 0.55f, 0.68f) : vec3(0.10f, 0.20f, 0.44f) * (0.9f + 0.5f * (x + y) / 30.0f), j ? 0 : 0.35f); });
    fill(TX_COIL, [&](Painter& p, int x, int y) { bool b = (y / 2) & 1; p.put(x, y, b ? vec3(1.0f, 0.62f, 0.25f) : vec3(0.34f, 0.24f, 0.20f), b ? 1 : 0); });
    fill(TX_GRILLE, [&](Painter& p, int x, int y) { p.put(x, y, (y % 3) ? vec3(0.4f, 0.42f, 0.46f) : vec3(0.12f)); });
    fill(TX_GLOW, [&](Painter& p, int x, int y) { p.put(x, y, vec3(1.0f, 0.80f, 0.42f) * (0.85f + 0.15f * p.h(x, y)), 1); });
    fill(TX_CRATE, [&](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13; bool s = y >= 6 && y <= 8 && x > 4 && x < 11; p.put(x, y, s ? vec3(0.4f, 0.9f, 1.0f) : e ? vec3(0.42f, 0.45f, 0.52f) : vec3(0.62f, 0.65f, 0.70f) * (0.9f + 0.1f * p.h(x, y)), s ? 0.8f : 0); });
    fill(TX_RUIN, [&](Painter& p, int x, int y) { float m = p.mott(x, y, 1); bool j = y % 8 == 7 || (x + (y / 8) * 8) % 16 == 15; p.put(x, y, lerp(vec3(0.62f, 0.60f, 0.54f), P.stone, 0.25f) * (j ? 0.55f : 0.78f + 0.36f * m)); });
    auto glyph = [&](int t, vec3 g, float a) { fill(t, [&](Painter& p, int x, int y) { float m = p.mott(x, y, 1); vec3 b = lerp(vec3(0.50f, 0.49f, 0.46f), P.stone, 0.25f) * (0.7f + 0.36f * m); int gx = x < 8 ? x : 15 - x; bool on = (gx >= 2 && gx < 8 && y >= 2 && y < 14) && ((h01(hash3(gx / 2, y / 2, 3, seed)) > 0.52f) || gx == 7); p.put(x, y, on ? g : b, on ? a : 0); }); };
    auto deep = [&](Painter& p, int x, int y, int lay) { bool j = lay ? x == 0 || y == 0 || x == 15 || y == 15 : y % 8 == 7 || (x + (y / 8) * 5) % 16 == 15; return lerp(vec3(0.30f, 0.29f, 0.40f), P.stone, 0.12f) * (j ? 0.50f : 0.80f + 0.30f * p.mott(x, y, 1)); };
    fill(TX_DEEPWALL, [&](Painter& p, int x, int y) { p.put(x, y, deep(p, x, y, 0)); });
    fill(TX_DEEPSLAB, [&](Painter& p, int x, int y) { int k = abs(x * 2 - 15) + abs(y * 2 - 15); bool v = k == 12 || k == 14; p.put(x, y, v ? vec3(0.88f, 0.54f, 0.24f) : deep(p, x, y, 1) * 1.35f, v ? 0.35f : 0); });
    fill(TX_DEEPRUNE, [&](Painter& p, int x, int y) { int gx = x < 8 ? x : 15 - x; bool in = gx >= 3 && y >= 3 && y < 13, on = in && (y % 3 == 0 ? h01(hash3(gx / 2, y, 5, 71)) > 0.25f : gx == 7 || (gx == 4 && y % 3 == 1)); p.put(x, y, on ? vec3(1.0f, 0.80f, 0.45f) : deep(p, x, y, 1) * (in ? 0.55f : 1), on ? 1 : 0); });
    glyph(TX_GLYPH, {0.45f, 0.95f, 1.0f}, 1); glyph(TX_GLYPH_OFF, {0.24f, 0.28f, 0.30f}, 0);
    fill(TX_CACHE, [&](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13, l = y == 6 || y == 7, k = x > 5 && x < 10 && y > 4 && y < 10; p.put(x, y, k ? vec3(1.0f, 0.82f, 0.35f) : l ? vec3(0.2f) : e ? vec3(0.62f, 0.48f, 0.24f) : vec3(0.36f, 0.30f, 0.26f) * (0.9f + 0.2f * p.h(x, y)), k ? 1 : 0); });
    fill(TX_MONOLITH, [&](Painter& p, int x, int y) { float m = p.vn(x / 4.0f, y / 4.0f, 4, 2); bool v = fabsf(m - 0.5f) < 0.04f; p.put(x, y, v ? vec3(0.75f, 0.45f, 1.0f) : vec3(0.09f, 0.08f, 0.12f) * (0.8f + 0.5f * p.h(x, y)), v ? 1 : 0); });
    fill(TX_HULL, [&](Painter& p, int x, int y) { bool j = x % 8 == 0 || y % 8 == 0; float m = p.mott(x, y, 1); p.put(x, y, lerp(vec3(0.72f, 0.70f, 0.66f), vec3(0.45f, 0.26f, 0.16f), m > 0.55f ? 0.6f : 0.1f) * (j ? 0.6f : 0.95f)); });
    auto lampTex = [&](int t, vec3 c) { fill(t, [&, c](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13; float r = 1 - sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f)) / 12; p.put(x, y, e ? vec3(0.32f, 0.30f, 0.32f) * (0.8f + 0.3f * p.h(x, y)) : c * (0.7f + 0.4f * r), e ? 0 : 1); }); };
    lampTex(TX_LAMP_B, {0.42f, 0.76f, 1.0f}); lampTex(TX_LAMP_G, {0.46f, 1.0f, 0.60f}); lampTex(TX_LAMP_R, {1.0f, 0.46f, 0.66f});
    fill(TX_GEODE, [&](Painter& p, int x, int y) { float m = p.vn((x + y) / 4.0f, (x - y + 16) / 4.0f, 8, 5); bool k = m > 0.50f; p.put(x, y, k ? lerp(P.exo, vec3(1), 0.25f * p.h(x, y)) : P.stone * (0.55f + 0.25f * p.h(x, y)), k ? 0.95f : 0); });
    fill(TX_PANE, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.62f, 0.72f, 0.80f), x == 0 && y == 0 ? 1 : 0); });
    fill(TX_FIELD, [&](Painter& p, int x, int y) { bool g = (x + y) % 8 == 0 || (x - y + 16) % 8 == 0; p.put(x, y, vec3(0.30f, 0.78f, 1.0f), g ? 1 : 0); });
    fill(TX_CLOTH, [&](Painter& p, int x, int y) { bool s = (x / 2 + y / 2) % 4 == 0; p.put(x, y, (s ? vec3(0.96f, 0.72f, 0.32f) : vec3(0.20f, 0.36f, 0.62f)) * (0.9f + 0.15f * p.h(x, y))); });
    fill(TX_CLOTH2, [&](Painter& p, int x, int y) { p.put(x, y, vec3(0.90f, 0.90f, 0.86f) * (0.9f + 0.1f * p.h(x, y))); });
    { Painter p = T(TX_SHROOM); vec3 cap = lerp(P.flower, vec3(0.06f, 0.72f, 0.66f), 0.72f); for (int s = 0; s < 3; s++) { int bx = 3 + s * 5, H = 4 + (int)(p.h(s, 3) * 7); for (int k = 0; k < H; k++) p.put(bx, 15 - k, vec3(0.42f, 0.50f, 0.46f), 1); for (int y = 0; y < 3; y++) for (int x = -2 + (y == 2); x <= 2 - (y == 2); x++) if (15 - H - y >= 0) p.put(bx + x, 15 - H - y, cap * (0.8f + 0.12f * y), 1); } }
    fill(TX_RED, [&](Painter& p, int x, int y) { p.put(x, y, vec3(1.0f, 0.25f, 0.2f), 1); });
    fill(TX_SHADEPLATE, [&](Painter& p, int x, int y) { int row = y / 8, ox = (x + row * 8) % 16; bool j = y % 8 == 7 || ox == 15, v = !j && (abs(ox - 7) + abs(y % 8 - 3) == 3); p.put(x, y, v ? vec3(1.0f, 0.62f, 0.26f) : vec3(0.34f, 0.33f, 0.42f) * (j ? 0.55f : 0.90f + 0.14f * p.h(x, y)), v ? 0.7f : 0); });
    fill(TX_WIREPLATE, [&](Painter& p, int x, int y) { bool e = x == 0 || y == 0 || x == 15 || y == 15, w = x == 7 || x == 8 || y == 7 || y == 8; p.put(x, y, w && !e ? vec3(0.55f, 0.36f, 0.20f) : vec3(0.46f, 0.49f, 0.56f) * (e ? 0.66f : 0.94f + 0.08f * p.h(x, y))); });
    // what towns are made of
    auto plaster = [&](int t, vec3 c) { fill(t, [&, c](Painter& p, int x, int y) { p.put(x, y, c * (0.94f + 0.07f * p.mott(x, y, 1) + (p.h(x, y, 4) > 0.95f ? -0.05f : 0))); }); };
    plaster(TX_WALL, P.wall); plaster(TX_WALL2, P.wall2); plaster(TX_WALL3, P.wall3);
    fill(TX_TIMBER, [&](Painter& p, int x, int y) { bool beam = x < 2 || x > 13 || y < 2 || y > 14 || abs(x - y) < 2; p.put(x, y, beam ? lerp(P.wood, vec3(0.30f, 0.20f, 0.13f), 0.5f) * (0.80f + 0.25f * p.h(x / 2, y)) : P.wall * (0.93f + 0.07f * p.mott(x, y, 1))); });
    auto roofing = [&](int t, vec3 c, int tall, int wide) { fill(t, [&, c, tall, wide](Painter& p, int x, int y) { int row = y / tall, ox = (x + (row & 1) * wide / 2) % 16 % wide, in = y % tall; float k = 0.72f + 0.34f * in / (tall - 1) - (ox == 0 ? 0.20f : 0) + 0.14f * h01(hash3(((x + (row & 1) * wide / 2) % 16) / wide, row, 9, p.seed)); p.put(x, y, c * (in == 0 ? k * 0.72f : k)); }); };
    roofing(TX_ROOF, P.roof, 4, 4); roofing(TX_ROOF2, P.roof2, 4, 8);
    fill(TX_PAVE, [&](Painter& p, int x, int y) { float d1 = 99, d2 = 99; uint32_t who = 0; for (int gy = -1; gy < 5; gy++) for (int gx = -1; gx < 5; gx++) { uint32_t q = hash3(gx & 3, gy & 3, 3, p.seed); float px = (gx + 0.2f + 0.6f * h01(q)) * 4, py = (gy + 0.2f + 0.6f * h01(hash32(q))) * 4, d = sqrtf((x + 0.5f - px) * (x + 0.5f - px) + (y + 0.5f - py) * (y + 0.5f - py)); if (d < d1) { d2 = d1; d1 = d; who = q; } else if (d < d2) d2 = d; } p.put(x, y, d2 - d1 < 0.75f ? P.pave * 0.62f : P.pave * (0.86f + 0.22f * h01(hash32(who + 5)) + 0.05f * p.h(x, y))); });
    fill(TX_PAVE2, [&](Painter& p, int x, int y) { int row = y / 8, ox = (x + row * 5) % 16; bool j = y % 8 == 0 || ox == 0 || (row && ox == 9); p.put(x, y, lerp(P.pave, vec3(0.80f, 0.78f, 0.74f), 0.35f) * (j ? 0.70f : 0.94f + 0.08f * h01(hash3(ox > 9, row, 7, p.seed)) + 0.06f * p.h(x, y))); });
    auto window = [&](int t, bool lit) { fill(t, [&, lit](Painter& p, int x, int y) { bool wall = x < 2 || x > 13 || y < 1 || y > 13, sill = y == 13 || y == 14, frame = !wall && (x == 2 || x == 13 || y == 1 || y == 12 || x == 7 || x == 8 || y == 6); vec3 pane = lit ? vec3(0.98f, 0.78f, 0.46f) * (0.80f + 0.20f * h01(hash3(x > 7, y > 6, 5, p.seed)) + 0.012f * (13 - y)) : vec3(0.10f, 0.12f, 0.15f) * (0.8f + 0.5f * (((x + y) % 11) < 2)); if (!lit && x > 8 && y < 6 && x + y > 13) pane = vec3(0.02f);
        p.put(x, y, sill && x > 0 && x < 15 ? lerp(P.wall, P.wood, 0.7f) * 0.95f : wall ? P.wall * (0.94f + 0.06f * p.mott(x, y, 1)) : frame ? lerp(P.wood, vec3(0.92f, 0.90f, 0.84f), 0.55f) : pane, lit && !wall && !frame && !sill ? 1 : 0); }); };
    window(TX_WINDOW, true); window(TX_WINDOW_OFF, false);
    fill(TX_WINDOW_IN, [&](Painter& p, int x, int y) { bool sill = y > 13, frame = x == 0 || x == 15 || y == 0 || x == 7 || x == 8 || y == 5; p.put(x, y, (sill ? lerp(P.wall, P.wood, 0.7f) * 0.95f : lerp(P.wood, vec3(0.92f, 0.90f, 0.84f), 0.55f)) * (0.95f + 0.05f * p.h(x, y)), sill || frame ? 1 : 0); }); // from indoors: a frame, and nothing where the panes are
    fill(TX_LAMP_OFF, [&](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13; p.put(x, y, e ? vec3(0.26f, 0.24f, 0.25f) * (0.8f + 0.3f * p.h(x, y)) : vec3(0.20f, 0.19f, 0.18f) * (0.8f + 0.3f * p.mott(x, y, 1) + ((x * 3 + y * 2) % 13 == 0 ? 0.5f : 0))); });
    fill(TX_SOIL, [&](Painter& p, int x, int y) { float f = 0.5f + 0.5f * sinf(y * TAU / 5.333f); p.put(x, y, lerp(P.sub, vec3(0.30f, 0.20f, 0.13f), 0.6f) * (0.62f + 0.46f * f + 0.14f * p.h(x, y))); });
    fill(TX_HAY, [&](Painter& p, int x, int y) { float g = p.vn(x / 1.0f, y / 4.0f, 16, 1); bool band = x == 4 || x == 11; p.put(x, y, band ? vec3(0.46f, 0.32f, 0.16f) : vec3(0.90f, 0.74f, 0.34f) * (0.70f + 0.38f * g)); });
    fill(TX_SHELF, [&](Painter& p, int x, int y) { int in = y % 8; uint32_t q = hash3(x / 2, y / 8, 11, p.seed); bool wood = in == 7 || x == 0 || x == 15, gap = !wood && in < 1 + (int)(q % 3); p.put(x, y, wood ? lerp(P.wood, vec3(0.86f, 0.70f, 0.48f), 0.45f) * 0.85f : gap ? vec3(0.12f, 0.09f, 0.07f) : hsv(h01(q), 0.45f, 0.42f + 0.3f * h01(hash32(q))) * (x & 1 ? 0.85f : 1)); });
    fill(TX_HEARTH, [&](Painter& p, int x, int y) { float dx = (x - 7.5f) / 5.5f, dy = (y - 15.5f) / 11.0f; bool hole = dx * dx + dy * dy < 1; float f = p.vn(x / 2.0f, y / 4.0f, 8, 2) * (y - 3.0f) / 12.0f; bool fire = hole && f > 0.30f; int row = y / 4, ox = (x + (row & 1) * 4) % 8; vec3 c = lerp(P.stone, vec3(0.62f), 0.35f) * (y % 4 == 3 || ox == 7 ? 0.55f : 0.9f); p.put(x, y, fire ? lerp(vec3(1, 0.36f, 0.08f), vec3(1, 0.86f, 0.40f), sat(f * 2 - 0.5f)) : hole ? vec3(0.09f, 0.07f, 0.07f) : c, fire ? 1 : 0); });
    fill(TX_BARREL, [&](Painter& p, int x, int y) { bool hoop = y == 2 || y == 3 || y == 12 || y == 13; float round = 1 - fabsf(x - 7.5f) / 16; p.put(x, y, (hoop ? vec3(0.36f, 0.37f, 0.40f) : lerp(P.wood, vec3(0.70f, 0.50f, 0.30f), 0.6f) * (x % 4 == 0 ? 0.7f : 0.92f + 0.1f * p.h(x, y))) * round); });
    fill(TX_BARRELTOP, [&](Painter& p, int x, int y) { float r = sqrtf((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f)); p.put(x, y, r > 7.6f ? P.wood * 0.55f : r > 6.4f ? vec3(0.36f, 0.37f, 0.40f) : lerp(P.wood, vec3(0.70f, 0.50f, 0.30f), 0.6f) * (x % 4 == 0 ? 0.7f : 0.95f)); });
    fill(TX_BOX, [&](Painter& p, int x, int y) { bool e = x < 2 || y < 2 || x > 13 || y > 13, cross = abs(x - y) < 2 || abs(x + y - 15) < 2; vec3 c = lerp(P.wood, vec3(0.86f, 0.68f, 0.44f), 0.6f); p.put(x, y, c * (e ? 0.72f : cross ? 0.86f : (x % 4 == 0 ? 0.80f : 1.0f)) * (0.92f + 0.12f * p.h(x, y))); });
    fill(TX_AWNING, [&](Painter& p, int x, int y) { p.put(x, y, ((x / 4) & 1 ? P.cloth : vec3(0.95f, 0.93f, 0.86f)) * (0.92f + 0.08f * p.h(x, y))); });
    fill(TX_BANNER, [&](Painter& p, int x, int y) { float dx = fabsf(x - 7.5f), dy = fabsf(y - 7.5f); bool star = dx * dy < 2.6f && dx + dy < 6.6f, edge = x < 3 || x > 12; p.put(x, y, star ? vec3(1.0f, 0.88f, 0.55f) : P.cloth * (edge ? 0.72f : 0.95f + 0.05f * p.h(x, y))); });
    fill(TX_SIGN, [&](Painter& p, int x, int y) { bool e = x < 2 || x > 13 || y < 2 || y > 13; float dx = fabsf(x - 7.5f), dy = fabsf(y - 7.5f); p.put(x, y, e ? P.wood * 0.6f : dx + dy < 4 ? P.cloth : lerp(P.wood, vec3(0.90f, 0.78f, 0.56f), 0.7f) * (0.9f + 0.1f * p.h(x, y))); });
    { Painter p = T(TX_CROP); for (int s = 0; s < 8; s++) { int bx = s * 2 + (int)(p.h(s, 1) * 2), H = 9 + (int)(p.h(s, 2) * 5); for (int k = 0; k < H; k++) p.put(std::min(15, bx), 15 - k, lerp(vec3(0.62f, 0.58f, 0.24f), vec3(0.95f, 0.80f, 0.36f), (float)k / H), 1); for (int k = 0; k < 4; k++) if (bx < 15) p.put(bx + 1, 15 - H + k + 1, vec3(0.98f, 0.84f, 0.42f) * (0.85f + 0.1f * k / 4), 1); } }
    { Painter p = T(TX_CROP2); vec3 g = lerp(P.plant, vec3(0.30f, 0.62f, 0.26f), 0.6f); for (int s = 0; s < 3; s++) { int bx = 3 + s * 5; for (int y = 0; y < 7; y++) for (int x = -2; x <= 2; x++) if (abs(x) <= (y < 2 ? y : 2) && p.h(bx + x, y) > 0.12f) p.put(bx + x, 9 + y, g * (0.65f + 0.06f * (6 - y) + 0.2f * p.h(x + 3, y, 2)), 1); p.put(bx, 8, lerp(P.flower, vec3(1), 0.2f), 1); } }
}

// ------------------------------------------------------------------ item icons
void paintIcons(const std::vector<uint8_t>& tex, const vec3 exo[EXO_COUNT], std::vector<uint8_t>& out) {
    out.assign((size_t)ICON_W * ICON_H * 4, 0);
    auto put = [&](int id, int x, int y, vec3 c, float a) { if (x < 0 || y < 0 || x >= ICON || y >= ICON) return; uint8_t* p = &out[(((id / ICON_COLS) * ICON + y) * ICON_W + (id % ICON_COLS) * ICON + x) * 4]; p[0] = (uint8_t)(sat(c.x) * 255); p[1] = (uint8_t)(sat(c.y) * 255); p[2] = (uint8_t)(sat(c.z) * 255); p[3] = (uint8_t)(sat(a) * 255); };
    auto smp = [&](int t, float u, float v, float& a) { int x = std::min(15, std::max(0, (int)(u * 16))), y = std::min(15, std::max(0, (int)(v * 16))); const uint8_t* p = &tex[(t * 256 + y * 16 + x) * 4]; a = p[3] / 255.0f; return vec3(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f); };
    // Boxes are ray traced in an isometric view with 2x2 samples.
    vec3 D = normalize(vec3(-1, -0.82f, -1)), R = normalize(cross(D, vec3(0, 1, 0))), U = cross(R, D);
    for (int b = 1; b < B_END; b++) {
        if (!isBlock((uint8_t)b)) continue;
        const BlockDef& B = BLOCKS[b];
        if (B.flags & BF_PLANT) { for (int y = 0; y < ICON; y++) for (int x = 0; x < ICON; x++) { float a; vec3 c = smp(B.side, (x + 0.5f) / ICON, (y + 0.5f) / ICON, a); if (a > 0.5f) put(b, x, y, c * 1.1f, 1); } continue; }
        std::vector<MBox> boxes = blockModel((uint8_t)b); bool model = !boxes.empty();
        if (b == B_TURRET) { boxes.push_back({{4, 9, 4}, {12, 14, 12}, TX_METAL_DARK, 0}); boxes.push_back({{12, 10, 7}, {18, 12, 9}, TX_GLOW, 200}); }
        if (!model) boxes.push_back({{0, 0, 0}, {16, 16, 16}, 255, 0});
        for (int y = 0; y < ICON; y++) for (int x = 0; x < ICON; x++) {
            vec3 acc(0); float cov = 0;
            for (int s = 0; s < 4; s++) {
                float sx = ((x + (s & 1) * 0.5f + 0.25f) / ICON - 0.5f) * 1.78f, sy = (0.5f - (y + (s >> 1) * 0.5f + 0.25f) / ICON) * 1.78f;
                vec3 o = vec3(0.5f) + R * sx + U * sy - D * 4; float best = 1e9f; vec3 bc; bool hit = false;
                for (auto& m : boxes) {
                    float t0 = -1e9f, t1 = 1e9f; int ax = 0; const float* oo = &o.x; const float* dd = &D.x;
                    for (int k = 0; k < 3; k++) { float a = (m.a[k] / 16.0f - oo[k]) / dd[k], c = (m.b[k] / 16.0f - oo[k]) / dd[k]; if (a > c) std::swap(a, c); if (a > t0) { t0 = a; ax = k; } t1 = std::min(t1, c); }
                    if (t0 > t1 || t0 >= best) continue;
                    vec3 p = o + D * t0; float u = ax == 0 ? p.z : p.x, v = ax == 1 ? p.z : 1 - p.y; float a; vec3 c = smp(m.tex == 255 ? (ax == 1 ? B.top : B.side) : m.tex, u - floorf(u), v - floorf(v), a);
                    if ((B.flags & BF_CUTOUT) && a < 0.5f) { if (b == B_GLASS || b == B_PANE) { c = vec3(0.75f, 0.88f, 0.95f); } else c = c * 0.6f; }
                    best = t0; bc = c * (ax == 1 ? 1.12f : ax == 0 ? 0.70f : 0.90f); hit = true;
                }
                if (hit) { acc += bc; cov += 1; }
            }
            if (cov > 0) put(b, x, y, acc / cov, cov / 4 * (b == B_GLASS ? 0.75f : b == B_PANE ? 0.55f : 1));
        }
    }
    // Loose materials: simple shaded shapes from signed distance functions.
    auto shape = [&](int id, vec3 c, vec3 c2, auto sdf) {
        for (int y = 0; y < ICON; y++) for (int x = 0; x < ICON; x++) {
            float px = (x + 0.5f) / ICON * 2 - 1, py = (y + 0.5f) / ICON * 2 - 1; int part = 0; float d = sdf(px, py, part); float a = sat(0.5f - d * ICON * 0.5f);
            if (a > 0) { float l = 0.78f + 0.35f * sat(0.5f - py * 0.5f - px * 0.25f); float edge = sat((-d) * 14); vec3 k = part ? c2 : c; put(id, x, y, k * l * (0.62f + 0.38f * edge), a); }
        }
    };
    auto rbox = [](float x, float y, float w, float h, float r) { float dx = fabsf(x) - w + r, dy = fabsf(y) - h + r; return sqrtf(std::max(dx, 0.f) * std::max(dx, 0.f) + std::max(dy, 0.f) * std::max(dy, 0.f)) + std::min(std::max(dx, dy), 0.f) - r; };
    auto gem = [](float x, float y, int& part) { float d = std::max(fabsf(x) * 0.80f + fabsf(y) * 0.52f - 0.42f, fabsf(x) - 0.52f); part = (x > 0) ^ (y > -0.12f); return d; };
    auto lump = [](float x, float y, int& part, uint32_t s) { float a = atan2f(y, x), r = 0.60f + 0.10f * sinf(a * 3 + s) + 0.07f * sinf(a * 5 + s * 2.0f); part = sinf(x * 9 + s) * sinf(y * 8 + s * 1.7f) > 0.35f; return sqrtf(x * x + y * y) - r; };
    shape(I_FIBER, {0.52f, 0.78f, 0.36f}, {0.36f, 0.60f, 0.26f}, [&](float x, float y, int& p) { float d = 9; for (int i = -2; i <= 2; i++) { float cx = i * 0.20f + y * i * -0.16f; d = std::min(d, std::max(fabsf(x - cx) - 0.085f, fabsf(y) - 0.70f + fabsf((float)i) * 0.07f)); if (fabsf(x - cx) < 0.05f && (i & 1)) p = 1; } float b = rbox(x, y - 0.12f, 0.42f, 0.10f, 0.04f); if (b < 0) { p = 1; } return std::min(d, b); });
    shape(I_FERRITE, {0.78f, 0.38f, 0.26f}, {0.96f, 0.62f, 0.44f}, [&](float x, float y, int& p) { return lump(x, y, p, 1); });
    shape(I_COPPER, {0.24f, 0.66f, 0.56f}, {0.95f, 0.66f, 0.36f}, [&](float x, float y, int& p) { return lump(x, y, p, 4); });
    shape(I_EMBER, {1.0f, 0.52f, 0.14f}, {1.0f, 0.84f, 0.42f}, [&](float x, float y, int& p) { return gem(x, y, p); });
    shape(I_ALLOY, {0.66f, 0.72f, 0.82f}, {0.86f, 0.90f, 0.97f}, [&](float x, float y, int& p) { float X = x + y * 0.35f; float d = rbox(X, y, 0.66f, 0.36f, 0.06f); p = y < -0.08f; return d; });
    shape(I_CIRCUIT, {0.14f, 0.50f, 0.38f}, {1.0f, 0.80f, 0.36f}, [&](float x, float y, int& p) { float d = rbox(x, y, 0.62f, 0.62f, 0.08f); p = (rbox(x, y, 0.22f, 0.22f, 0.02f) < 0) || (fabsf(fmodf(fabsf(x) + 0.02f, 0.30f) - 0.15f) < 0.04f && fabsf(y) > 0.30f && fabsf(y) < 0.56f); return d; });
    shape(I_CELL, {0.55f, 0.60f, 0.68f}, {1.0f, 0.62f, 0.22f}, [&](float x, float y, int& p) { float d = std::min(rbox(x, y + 0.05f, 0.34f, 0.62f, 0.12f), rbox(x, y + 0.72f, 0.14f, 0.10f, 0.03f)); p = rbox(x, y - 0.02f, 0.20f, 0.36f, 0.06f) < 0; return d; });
    shape(I_WARP, {0.42f, 0.44f, 0.62f}, {0.72f, 0.56f, 1.0f}, [&](float x, float y, int& p) { float r = sqrtf(x * x + y * y); float d = std::max(r - 0.72f, 0.0f - r); p = fabsf(r - 0.44f) < 0.12f || r < 0.14f; return d; });
    shape(I_MEDGEL, {0.90f, 0.92f, 0.95f}, {0.95f, 0.32f, 0.36f}, [&](float x, float y, int& p) { float d = rbox(x, y, 0.62f, 0.50f, 0.14f); p = (fabsf(x) < 0.10f && fabsf(y) < 0.30f) || (fabsf(y) < 0.10f && fabsf(x) < 0.30f); return d; });
    shape(I_CABIN, {0.62f, 0.44f, 0.28f}, {0.85f, 0.45f, 0.25f}, [&](float x, float y, int& p) { float roof = std::max(fabsf(x) * 0.62f + y * -1.0f - 0.62f, y + 0.02f); roof = std::max(fabsf(x) * 0.75f - (y + 0.74f) * 0.9f, y + 0.05f); float wall = rbox(x, y - 0.32f, 0.50f, 0.38f, 0.02f), door = rbox(x, y - 0.42f, 0.13f, 0.28f, 0.01f); p = roof < wall || door < 0; return std::min(roof, wall); });
    shape(I_DOME, {0.55f, 0.82f, 0.95f}, {0.45f, 0.75f, 0.45f}, [&](float x, float y, int& p) { float r = sqrtf(x * x + (y - 0.35f) * (y - 0.35f)); p = y > 0.22f || fabsf(x) < 0.05f; return std::max(r - 0.80f, y - 0.42f); });
    shape(I_DECK, {0.74f, 0.75f, 0.78f}, {0.45f, 0.80f, 1.0f}, [&](float x, float y, int& p) { float s = fabsf(x) * 0.5f + fabsf(y - 0.1f) - 0.42f; float l = std::min(rbox(fabsf(x) - 0.66f, y + 0.12f, 0.06f, 0.20f, 0.02f), rbox(x, y + 0.42f, 0.06f, 0.14f, 0.02f)); p = l < s; return std::min(s, l); });
    shape(I_AIRLOCK, {0.62f, 0.60f, 0.62f}, {0.80f, 0.55f, 0.30f}, [&](float x, float y, int& p) { float wall = rbox(x, y, 0.74f, 0.66f, 0.04f), d = rbox(x, y - 0.14f, 0.26f, 0.50f, 0.02f), l = rbox(x, y + 0.50f, 0.14f, 0.09f, 0.02f); p = std::min(d, l) < 0; return wall; });
    shape(I_LIFTKIT, {0.66f, 0.68f, 0.72f}, {1.0f, 0.72f, 0.34f}, [&](float x, float y, int& p) { float plat = rbox(x + 0.08f, y - 0.56f, 0.56f, 0.12f, 0.02f), post = rbox(x - 0.66f, y, 0.10f, 0.76f, 0.02f), stem = rbox(x + 0.08f, y - 0.05f, 0.09f, 0.30f, 0.01f), tip = std::max(fabsf(x + 0.08f) * 0.9f - (y + 0.72f) * 0.9f, y + 0.30f); p = std::min(stem, tip) < 0; return std::min(std::min(plat, post), std::min(stem, tip)); });
    shape(I_WORKSHOP, {0.36f, 0.38f, 0.45f}, {1.0f, 0.72f, 0.34f}, [&](float x, float y, int& p) { float top = rbox(x, y + 0.50f, 0.34f, 0.12f, 0.02f), low = rbox(x, y - 0.10f, 0.34f, 0.14f, 0.02f), legs = rbox(fabsf(x) - 0.28f, y + 0.20f, 0.06f, 0.30f, 0.01f), ram = rbox(x, y + 0.28f, 0.10f, 0.14f, 0.01f), run = rbox(x, y - 0.42f, 0.74f, 0.10f, 0.05f), load = rbox(fabsf(x) - 0.54f, y - 0.20f, 0.11f, 0.11f, 0.02f); if (ram < 0 || load < 0) p = 1; return std::min(std::min(std::min(top, low), std::min(legs, ram)), std::min(run, load)); });
    shape(I_WATCH, {0.40f, 0.38f, 0.48f}, {0.45f, 0.80f, 1.0f}, [&](float x, float y, int& p) { float post = rbox(x, y - 0.30f, 0.16f, 0.50f, 0.02f), arms = rbox(x, y - 0.20f, 0.56f, 0.09f, 0.02f), lamp = rbox(x, y + 0.42f, 0.24f, 0.26f, 0.04f), side = rbox(fabsf(x) - 0.52f, y - 0.02f, 0.13f, 0.13f, 0.02f); p = std::min(lamp, side) < 0; return std::min(std::min(post, arms), std::min(lamp, side)); });
    shape(I_BRIDGE, {0.74f, 0.75f, 0.78f}, {0.40f, 0.42f, 0.48f}, [&](float x, float y, int& p) { float top = rbox(x, y + 0.12f, 0.86f, 0.10f, 0.02f), r = sqrtf(x * x + (y - 0.62f) * (y - 0.62f)); float arch = std::max(fabsf(r - 0.62f) - 0.09f, y - 0.45f); p = arch < top; return std::min(top, arch); });
    shape(I_CORE, {0.80f, 0.84f, 0.90f}, {0.35f, 0.80f, 1.0f}, [&](float x, float y, int& p) { float r = sqrtf(x * x + y * y); p = r < 0.26f; return std::min(std::max(fabsf(r - 0.56f) - 0.09f, -1.0f), std::min(r - 0.32f, rbox(x, y, 0.62f, 0.07f, 0.02f))); });
    shape(I_HEART, {1.0f, 0.78f, 0.36f}, {1.0f, 0.97f, 0.80f}, [&](float x, float y, int& p) { float a = atan2f(y, x), r = sqrtf(x * x + y * y); float d = r - 0.46f - 0.26f * powf(fabsf(cosf(a * 4)), 6); p = r < 0.34f; return d; });
    for (int i = 0; i < EXO_COUNT; i++) shape(I_EXO0 + i, exo[i], lerp(exo[i], vec3(1), 0.45f), [&](float x, float y, int& p) { float q = 0.35f * i; float X = x * cosf(q) - y * sinf(q), Y = x * sinf(q) + y * cosf(q); if (i % 3 == 0) return gem(X, Y, p); if (i % 3 == 1) { float d = std::max(fabsf(X), fabsf(Y) * 0.62f + fabsf(X) * 0.5f) - 0.44f; p = X > 0; return d; } float r = sqrtf(x * x + y * y); p = x * -0.6f - y > 0.18f; return r - 0.52f; });
    shape(I_ANYEXO, {0.80f, 0.60f, 1.0f}, {0.55f, 0.95f, 0.95f}, [&](float x, float y, int& p) { return gem(x, y, p); });
}
