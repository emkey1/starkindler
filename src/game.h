// Game state and rules: player, inventory, ship, creatures, outposts, galaxy and the Hush.
#pragma once
#include <array>
#include <functional>
#include "platform.h"
#include "render.h"

struct Slot { uint8_t item = 0; int n = 0; };
constexpr int INV = 36, HOT = 9, STACK = 99;

struct Tech { const char* name; const char* desc; int cost; int pre; int branch; }; // branch 0 explorer, 1 builder, 2 warden
enum { TE_JET, TE_SUIT, TE_SCAN, TE_HEART, TE_JUMP, TE_REFINE, TE_DRILL, TE_BEAM, TE_SOLAR, TE_WARD, TE_TURRET, TE_SPIRE, TE_LANCE, TE_BOOST, TE_MOVE, TE_WIRE, TE_LEDGER, TE_ROUTES, TECH_N }; constexpr int TECH_FIRST = 14; // how many there were at first: see serialize
extern const Tech TECHS[TECH_N];

struct StarSys {
    std::string name; vec2 pos; uint32_t seed = 0; vec3 col; int nPlanets = 0; uint32_t pseed[5] = {}; int pbiome[5] = {}; std::string pname[5];
    bool visited = false, known = false, lit = false, core = false; float hush = 0; bool source = false; std::vector<int> links; int raids = 0;
};
struct Mach { uint8_t type; ivec3 p; int mode = 0; float cd = 0, yaw = 0, pitch = 0; };
struct Outpost {
    int sys = 0, planet = 0; ivec3 spire; bool kindled = false; float hp = 100, maxHp = 100; std::vector<Mach> m; std::string name;
    float supply = 0, demand = 0, eff = 1, acc[8] = {}; int warding = 0; /* Ward Lamps that burn on its power */ int count(uint8_t t) const { int n = 0; for (auto& q : m) n += q.type == t; return n; }
};
struct Gadget { ivec3 p; uint8_t b = 0, dir = 2, mode = 0, was = 0; bool on = false, out = false; float t = 0, charge = 0, h = 0, move = 0; int net = -1, by[6] = {-1, -1, -1, -1, -1, -1}; }; // see gadgets.cpp. was: the lamp this one is while its wire is lit; charge: Ember in a battery; h: how high a lift stands; by: its neighbours in the list
struct Rig { std::vector<Gadget> g; std::vector<ivec3> off; }; // the gadgets of one world, and the machines their wires have switched off
struct Slab { float x, z, y0, y1; }; struct Lift { std::vector<int> of; int why = 0; }; constexpr int GADGET_MAX = 3000;
struct Raid { bool active = false; int outpost = -1; float eta = 0; float strength = 0; int wave = 0, toSpawn = 0; float spawnCd = 0; bool live = false; };
enum MobKind { M_FAUNA, M_CRAWLER, M_WISP, M_BRUTE };
struct Mob { int kind = 0, species = 0; vec3 pos, vel, target; float yaw = 0, hp = 10, maxHp = 10, t = 0, hurt = 0, cd = 0, think = 0, size = 1; bool ground = false, flee = false, angry = false, raid = false, dead = false, hunt = false, pet = false; int stuck = 0; };
struct Part { vec3 p, v; vec3 c; float life, max, size, grav; bool add; };
struct Beam { vec3 a, b; vec3 c; float life, w; };
struct Toast { std::string s; vec3 c; float t, life = 5; };
struct Marker { vec3 p; std::string s; vec3 c; float t; };

struct Player {
    vec3 pos, vel; float yaw = 0, pitch = 0, hp = 100, suit = 100, jet = 1, eye = 1.62f, walk = 0, hurtT = 99, step = 0, safe = 0, lastHit = 0, hitYaw = 0, hitT = 9; bool ground = false, water = false, headWater = false, jetting = false, lamp = false, sprint = false;
    std::array<Slot, INV> inv; int sel = 0; float mine = 0, cool = 0, fallV = 0; ivec3 mineAt; bool mining = false; float swing = 0;
};
enum ShipMode { SH_PARKED, SH_FLY, SH_SPACE };
struct Ship { int sys = 0, planet = 0; vec3 pos; float yaw = 0, pitch = 0, roll = 0, throttle = 0, speed = 0; vec3 vel; bool boost = false; int landing = 0; float gear = 1; bool ok = false; float lift = 0; };
enum Screen { UI_NONE, UI_TITLE, UI_PAUSE, UI_INV, UI_TECH, UI_MAP, UI_CODEX, UI_CONSOLE, UI_END, UI_HELP, UI_VAULT, UI_INTRO, UI_WORLD, UI_TRADE, UI_SHIP, UI_CREW, UI_JOURNEYS, UI_UPDATE, UI_EXCHANGE, UI_HOUSES, UI_WORKS, UI_TALK, UI_TOWN, UI_LOG };
enum ShipMod { MOD_BURN, MOD_LASER, MOD_SCOOP, MOD_RANGE, MOD_PODS, MOD_N }; constexpr int POD_MAX = 3; /* Cargo Pods come in rows */
extern const char* MOD_NAME[MOD_N]; extern const char* MOD_TEXT[MOD_N]; extern const int MOD_COST[MOD_N]; extern const Ingr MOD_ALSO[MOD_N];
constexpr int PAINT_N = 6; struct Paint { const char* name; vec3 hull, trim, glass; }; extern const Paint PAINTS[PAINT_N + 1]; /* the last one is won, not bought */
enum HullKind { HU_WAYFARER, HU_KESTREL, HU_DROVER, HU_BASTION, HULL_N };
struct HullDef { const char *name, *kind, *text; int cost; float speed, turn, laser, armour, range, scoop; vec3 eng, seat; int crates; }; extern const HullDef HULLS[HULL_N]; // the ships you can fly: see ships.cpp
enum Trait { TR_QUICK, TR_CAREFUL, TR_STRONG, TR_LAMP, TR_EYE, TRAIT_N }; extern const char* TRAIT_NAME[TRAIT_N]; extern const char* TRAIT_TEXT[TRAIT_N];
enum Order { OR_NONE, OR_LIGHT, OR_HAUL, OR_SURVEY, OR_GUARD, OR_TRADE, OR_MOVE, ORDER_N }; extern const char* ORDER_NAME[ORDER_N];
enum CapState { CA_IDLE, CA_OUT, CA_WORK, CA_BACK, CA_GUARD, CA_REPAIR, CA_ADRIFT };
struct Captain { std::string name; uint32_t seed = 0; int trait = 0, rank = 0, paint = 1, home = 1, target = -1, order = 0, state = 0, trips = 0, paid = 0; float t = 0, span = 1, risk = 0; bool failed = false, hurt = false; std::vector<int> way; int good = -1, crates = 0, cost = 0, earned = 0, empty = 0; /* on a trade route; empty counts the legs in a row with nothing worth carrying */ }; // a pilot who flies for you: see captains.cpp
struct SpaceBase { vec3 pos; int kind = 1; uint32_t seed = 0; std::string name; int index = 0; vec3 mouth() const { return pos + (kind == 3 ? vec3(0, 3, -24) : vec3(0, 5, -40)); } };
struct OwnBase { int sys = 0; vec3 pos; uint32_t seed = 0; std::string name; int bays = 0; };
struct Wraith { vec3 p, v; float hp = 40, maxHp = 40, t = 0, cd = 3, hurt = 0, yaw = 0, pitch = 0; int kind = 0; }; // kind 1 is a raider after your cargo
struct Bolt { vec3 p, v; float life = 5; int kind = 0; };
struct Rock { vec3 p; float r = 8, hp = 40, spin = 0; int ore = 0; float gone = 0; };
constexpr int AT_BASE = 100; // curPlanet at or above this means you are inside a space base
struct Offer { uint8_t a = 0; int an = 0; uint8_t b = 0; int bn = 0, cost = 0, gain = 0, gear = 0; bool hot = false; }; // give a for b, or for Lumen, or pay Lumen; gear 1..3, 9 = chart
struct Errand { int kind = 0, poi = -1, target = -1, n = 0, base = 0, lumen = 0; uint8_t item = 0, gift = 0; int giftN = 0; uint32_t world = 0; vec3 at; }; // 1 bring goods, 2 visit a landmark, 3 record creatures, 4 burn Shades, 5 carry a parcel to another star's base, 6 crack asteroids, 7 set foot on a world, 8 bring trade goods (which one is in base)
enum Gear { G_BOOTS, G_LENS, G_CLOAK, GEAR_N };
extern const char* GEAR_NAME[GEAR_N]; extern const char* GEAR_TEXT[GEAR_N]; extern const int GEAR_COST[GEAR_N];

// the second act: what the bases trade in, the houses that want their charters, and what each star's market looks like. See houses.cpp
enum Good { GD_FOOD, GD_METAL, GD_GLASS, GD_MEDS, GD_MACHINE, GD_CURIO, GOOD_N }; struct GoodDef { const char *name, *text; int price, depth; vec3 col; }; extern const GoodDef GOODS[GOOD_N];
constexpr int HOUSE_N = 4; struct HouseDef { const char *name, *brief, *text; vec3 col; }; extern const HouseDef HOUSES[HOUSE_N]; // house 0 is yours
struct Market { float stock[GOOD_N] = {}, share[HOUSE_N] = {}, need[GOOD_N] = {}; int holder = -1, gifts = 0, grade = 1, works = 0, jubilee = 0; float fed = 0, mine = 0; }; // stock runs from 0, bare shelves, to 1, more than they can use; the shares add up to 1 at most; need is what is still missing before the place grows, and mine how much of the rest you brought
struct Hauler { int house = 1, at = 1, to = -1, good = 0; float t = 0, span = 1, wait = 0; }; // a rival's freighter, on its way or docked
struct Rival { int aim = -1; bool bid = false; float left = 0, think = 30; }; // the star a house is working on, whether that is one it wants to take off somebody, and how long it will keep trying
struct News { float when = 0; int house = -1; std::string text; };
// what keeps it going for as long as you like: places that grow, what happens between them, seasons, ages, and what people make of you. See ages.cpp
constexpr int GRADES = 5; extern const char* GRADE_NAME[GRADES + 1]; // from 1, a dock, to 5, a capital
enum WorkKind { WK_OFFICE, WK_GARDEN, WK_STORE, WK_LIGHT, WK_HALL, WK_YARD, WORK_N }; struct WorkDef { const char *name, *text; int cost; }; extern const WorkDef WORKS[WORK_N]; // what you can build at a star whose charter you hold
enum PerkKind { PK_FEES, PK_PACK, PK_NAME, PK_EYE, PK_CREW, PK_FAST, PK_HELP, PK_ROOTS, PERK_N }; constexpr int PERK_MAX = 3; enum Fame { FM_AGE = 25, FM_SEASON = 12, FM_CHARTER = 8, FM_AGAIN = 3, FM_LIGHT = 8, FM_HELP = 7, FM_GROW = 3, FM_WORK = 4, FM_JOB = 3, FM_SALE = 3, FM_ERRAND = 2 }; /* what makes a name, and how much: the screen reads them from here too */ struct PerkDef { const char *name, *text, *at[PERK_MAX]; }; extern const PerkDef PERKS[PERK_N]; // what one, two and three squares of it come to
enum HapKind { HP_SHORT, HP_GLUT, HP_FEST, HP_STRIKE, HP_FEVER, HP_DIM, HP_CONVOY, HP_NEST, HP_N }; struct Happening { int kind = 0, star = 0, good = 0, need = 0, got = 0, mine = 0; float left = 0, span = 1; }; // something going on at a star, for a while: how much it takes, how much of that has come, and how much of it from you
enum ThemeKind { TH_OPEN, TH_COLD, TH_BUILD, TH_LAMPS, TH_QUIET, TH_CLAIMS, TH_FEST, TH_DIM, TH_RAID, THEME_N }; struct ThemeDef { const char *name, *text; }; extern const ThemeDef THEMES[THEME_N];
enum GoalKind { GO_WIN, GO_GROW, GO_CRATES, GO_HELP, GO_LIGHT, GOAL_N }; struct Tally { int sales = 0, crates = 0, won = 0, lost = 0, grown = 0, helped = 0, lit = 0, feasts = 0; }; // what you did in a season
struct Era { int age = 1, aim = 0, aimAt = 0, season = 0, theme = TH_OPEN, goal = 0, want = 0, met = 0, taken = 0, lastTheme = -1, lastMet = 0, told = 0; float left = 0, nextHap = 200, renown = 0, aged = 0; int perk[PERK_N] = {}, crest[HOUSE_N] = {}; Tally now, last, all; };

// towns, and the people in them. See places.cpp
struct Place { // a settlement as this journey knows it
    int x = -1, z = -1, cap = 0, own = -1, deeds = 0, met = 0, wish = 0; // where its square is, how large it can get, the house that is yours, what you have done for them, whom you have met, and the building plan they are collecting for
    float grown = 0, due = 0, life = 100, esteem = 0, last = 0; std::array<int, 3> got{}; // sizes gained since you found it, growth paid for but not built yet, how many of a hundred houses are lived in, what they think of you, when it was last looked at, and what has come in for the plan
};

std::string firstName(uint32_t s), lostName(int target); // see souls.cpp and places.cpp
enum SoulKind { SO_FOLK, SO_CHILD, SO_FARMER, SO_GUARD, SO_MAYOR, SO_TRADER, SO_KEEPER, SO_SMITH, SO_SCHOLAR, SO_HARBOUR, SO_LAMP, SO_BARD, SOUL_KINDS };
struct Soul { // somebody who lives in the town you are in
    uint32_t s = 0; int kind = SO_FOLK, lot = -1, goal = 0; std::string name; vec3 p, off; float yaw = 0, look = 0, speed = 1.35f, pace = 0, walk = 0, wait = 0, held = 0, talk = 0; std::vector<ivec3> way; size_t leg = 0; bool in = false, post = false, sit = false, guest = false; // in: behind a door; post: stands where they work; guest: only there because you came by
};

struct BodySpace { vec3 pos; float radius; int planet; };
struct Quest { std::string title, hint; float progress = -1; };

class Game {
public:
    Game(); ~Game() { world.pause(); } // nobody may still be building ground while it is taken away
    // lifecycle
    void newGame(uint32_t seed); bool save(); bool loadSave(); bool hasSave() { return latest() > 0; }
    // journeys: several can be under way at once, each in a file of its own; see saves.cpp
    struct About { bool there = false, whole = false, creative = false; int64_t when = 0; float played = 0; int lit = 0, dark = 0, lumen = 0; std::string world, star; }; // what the list says about one, without loading it
    static constexpr int SLOTS = 6; int journey = 1, dropped = 0; std::array<About, SLOTS + 1> shelf; bool shelfOld = true; static std::string placeOf(int i); void lookAtShelf(); int latest(); int freeSlot(); bool dropSlot(int i); bool undropSlot(); int undoRow(); std::string aboutText(int i, bool all), aboutName(int i); std::string whenText(int64_t when) const;
    enum { NOT_A_SAVE, OPENED, NO_ROOM }; int bringIn(const uint8_t* d, size_t n); // the page knows the answers by number
    std::string tipT, tipB; struct Need { uint8_t item; int n, have; std::string head; }; std::vector<Need> tipIn; /* what it takes */ vec4 tipBy; /* the row it is about, for a card that stands beside the list */ vec4 tipCard; /* where the last one was drawn */ std::string madeOf(uint8_t item) const; void placeHint(); std::string postSays;
    struct Word { vec4 at, in; std::string t; }; static inline bool watch = false; std::vector<Word> words; std::vector<vec4> panels; /* for the tests: what is written where, to find words that run out of their panel or over each other */
    void aside(Screen s); void updates(); std::string shelfSays; void tell(const std::string& s) { if (started) toast(s, {1, 0.7f, 0.5f}); else shelfSays = s; }
    void frame(double dt, Input& in);
    void tick(float dt, Input& in);               // simulation only, used by the bots too
    void buildScene(Scene& s); void buildUI(Input& in);

    // world access
    World world; Planet planet; Renderer ren; std::vector<UVert> ui; Scene scene;
    uint32_t seed = 1; float time = 0, tod = 0.10f, playTime = 0, restA = 0, restB = 0, restC = 0; static void run(float& t, float& rest, float dt) { float add = dt + rest, was = t; t += add; rest = add - (t - was); } /* a clock that is right after a thousand hours as well: what a float drops is kept for the next frame */ bool started = false; Screen screen = UI_TITLE; int viewDist = 12;
    Player pl; Ship ship; ShipMode mode = SH_PARKED; bool aboard = false; int curSys = 0, curPlanet = 0; bool inSpace = false; float fade = 0, storm = 0, stormT = 60; bool stormOn = false;
    std::vector<StarSys> stars; std::vector<Outpost> posts; std::array<int, 256> vault{}; Raid raid; float cycleT = 0; int cycle = 0; int lumen = 0; std::array<bool, TECH_N> tech{};
    std::unordered_map<uint32_t, Edits> saved; // per planet seed
    std::unordered_map<uint32_t, float> discovered; // hashed ids
    struct Log { std::string cat, name, text; }; std::vector<Log> codex;
    std::vector<Mob> mobs; std::vector<Part> parts; std::vector<Beam> beams; std::vector<Toast> toasts; std::vector<Marker> markers; float scanT = 0; vec3 scanPos; int won = 0; float sens = 1, volume = 0.8f, music = 0.8f; // volume is everything but the music
    int stat[8] = {}; // 0 blocks mined 1 placed 2 kills 3 discoveries 4 stars lit 5 launches 6 jumps 7 crafted
    int consolePost = -1, mapSel = -1, craftCat = 0; Slot held; float shake = 0, spawnT = 0; int questDone = 0; float firstRaid = -1; bool everLit = false; int boardedPlanet = -1; vec3 camPos, camFwd{0, 0, -1}, camUp{0, 1, 0}; bool muteHints = false; std::string endText; float endT = 0; int gameSpeed = 1;
    std::vector<BodySpace> spaceBodies;
    // opening, first steps and one-time tips
    bool skipIntro = false, lampAuto = true; uint32_t nextSeed = 0; /* which galaxy "New journey" begins in; 0 for one nobody has seen */ int foes = 1; void setFoes(int v); void prefs(bool write); float foeDmg() const { return foes == 1 ? 0.45f : 1; } // enemies: 0 off, 1 gentle, 2 fierce
    std::string killer; enum Reel { RE_FALL, RE_HEART, RE_TRADE, RE_MAKE, REEL_N }; int reel = RE_FALL; void playReel(int k); void stepReel(float dt); void endIntro(); /* the scenes: how it begins, the Heart lit, the trade war, and Creative */ float introT = 0, wakeT = 0, black = 0, cardT = 99; std::string cardA, cardB;
    int tut = TUT_N; float tutT = 0, tutOk = 0, tutA = 0; vec3 tutMark; bool tutHas = false; uint32_t tips = 0; struct TipCard { std::string title, body; float t; }; std::vector<TipCard> tipQ;
    enum { TUT_LOOK, TUT_MOVE, TUT_JET, TUT_SCAN, TUT_MINE, TUT_FIBER, TUT_PACK, TUT_CRAFT, TUT_PLACE, TUT_GOAL, TUT_N };
    enum { TIP_NIGHT, TIP_SPIRE, TIP_KINDLED, TIP_RAID, TIP_FLY, TIP_SPACE, TIP_HAZARD, TIP_MAP, TIP_RESEARCH, TIP_PLANETMAP, TIP_ANIMAL, TIP_TRADER, TIP_BUNK, TIP_BASE, TIP_ORBIT, TIP_STARS, TIP_CAPTAIN, TIP_HULL, TIP_TRADE, TIP_SELL, TIP_CHARTER, TIP_ROUTE, TIP_RAIDER, TIP_GROW, TIP_HAPPEN, TIP_RANK, TIP_TOWN, TIP_HALL, TIP_EMPTY, TIP_HOUSE, TIP_GADGET };
    void stepTutorial(float dt, Input& in); void tip(int id, const char* title, const char* body); void placeCard(const std::string& a, const std::string& b) { cardA = a; cardB = b; cardT = 0; }

    // exploring: what you have seen of each world, and a waypoint
    std::unordered_map<uint32_t, std::array<uint8_t, 512>> seen; bool mapDirty = true, wayOn = false; uint32_t mapFor = 0, wayWorld = 0; vec3 way; float mapZoom = 1, exploreT = 0;
    void reveal(vec3 at, float r); bool isSeen(float x, float z) const; void paintMap(); void stepExplore(float dt);
    // a companion: one creature that follows, fights and carries you
    bool petHave = false, riding = false; uint32_t petSeed = 0; int petBiome = 0, petKind = 0; float petSize = 1, rideY = 0; Species petSp; const Species& spec(const Mob& m) const { return m.pet ? petSp : planet.fauna[(size_t)m.species]; }
    void clearExtras(); void stepPets(float dt); void stepPet(Mob& m, float dt); int petTarget() const; void befriend(int i); bool luring() const { return !aboard && !inSpace && pl.inv[(size_t)pl.sel].item == I_FIBER; }
    // waystations, gear, doors and beds
    std::vector<std::pair<ivec3, uint8_t>> unfold; size_t unfoldAt = 0; void kitCells(uint8_t kit, ivec3& o, int& dir, std::vector<std::pair<ivec3, uint8_t>>& out); bool placeKit(); void stepUnfold(); // prefab buildings
    int tradePoi = -1; std::unordered_map<uint32_t, int> sold; std::vector<Offer> offers(int poi) const; bool trade(int poi, int i); uint32_t soldKey(int poi, int i, const Offer& o) const; std::string postName(int poi) const; bool charted() const { return discovered.count(hash2((int)planet.seed, 77, 0xC4A27)) > 0; }
    bool owns(int g) const { return discovered.count(0xE2000000u + (uint32_t)g) > 0; } float reach() const { return owns(G_LENS) ? 8.5f : 5.5f; }
    Errand job; Errand jobAt(int poi) const; std::string jobText(const Errand& j) const; bool jobReady() const; void finishJob(); void stepJob(); int creaturesKnown() const { int n = 0; for (auto& l : codex) n += l.cat == "Creature"; return n; }
    // now and then a star shard comes down within walking distance
    float starT = 200, fallT = 0, fallenT = 0; vec3 fallAt; vec3 fallPos() const { return fallAt + vec3(-70, 120, -46) * (fallT / 4.0f); } void stepFallen(float dt);
    // gadgets: see gadgets.cpp
    std::unordered_map<uint32_t, Rig> rigs; std::unordered_map<int, int> gadAt; bool gadFresh = false; uint32_t rigFor = 0; int nets = 0, gadTick = 0; float gadT = 0, flung = 0, clawT = -9; std::vector<int> batteries, wards; std::vector<Lift> lifts; std::vector<Slab> slabs; std::unordered_map<int, bool> doorLit; std::vector<std::array<int, 6>> kitBits, unfoldBits; // how the gadgets in a kit are set: where, which way, which choice, how much Ember
    uint8_t blockAt(ivec3 p) const; Gadget* gadget(ivec3 p); bool switchedOff(uint32_t world, ivec3 p) const, barred(ivec3 q) const; void indexGadgets(); void layLifts(); void arriveGadgets(); void tidyGadgets(); void gadgetPlaced(ivec3 q, uint8_t b, int dir, int mode = 0, float charge = 0); void gadgetGone(ivec3 q, uint8_t b, bool drop); bool pusherOf(ivec3 arm, ivec3& at); int gadgetDir(uint8_t b) const; std::string gadgetNo(uint8_t b, ivec3 q);
    int powerAt(ivec3 p, float ember, bool spend); float nearby(ivec3 p, float v) const; bool pushable(ivec3 p, uint8_t b); void shift(ivec3 from, int dir); bool push(int i), pull(int i); bool hitsSlab(vec3 p, float hw, float h, float* top = nullptr) const; void stepLifts(float dt); void stepPads(float dt); bool sensed(const Gadget& a) const; void tickGadgets(); void stepGadgets(float dt); bool warded(vec3 p, vec3& away) const; void shadesAtGadgets(); std::string gadgetVerb(ivec3 p), gadgetState(ivec3 p); void useGadget(ivec3 p); void drawGadgets(Scene& s); RayHit aimAt(float far) const;
    bool homeSet = false; int homeSys = 0, homePlanet = 0; vec3 homePos; bool useExtras(const RayHit& h); void sleepAt(ivec3 p);

    // space bases: see bases.cpp
    std::vector<SpaceBase> spaceBases; std::vector<OwnBase> bases; std::vector<Rock> rocks; float dockT = 0, launchT = 0; int dockAt = -1; vec3 dockP[4]; int paint = 0; bool ownShip = true; float laserT = 0; int aimRock = -1; struct Block3 { vec3 p; vec3 c; float em; float w; }; std::vector<Block3> shell; uint32_t shellFor = 0;
    bool docked() const { return !inSpace && curPlanet >= AT_BASE; } bool sealed() const { return docked() && planet.station != 3; } bool hasMod(int m) const { return discovered.count(0xE4000000u + (uint32_t)m) > 0; } bool hasPaint(int m) const { return !m || discovered.count(0xE5000000u + (uint32_t)m) > 0; }
    void setupSpace(); void setupBases(); int nearBase(float& dist) const; int dockable() const; void startDock(int i); void stepDock(float dt); void enterBase(int index, bool arriving); void leaveBase(); void stepLaunch(float dt); bool deployBase(); void stepRocks(float dt, Input& in); void buildShell(const SpaceBase& B);
    std::vector<Wraith> wraiths; std::vector<Bolt> bolts; float wraithT = 25, bayT = 0; int bayTurn = 0; void stepWraiths(float dt, Input& in); void drawWraiths(Scene& s); void uiSpaceThreats(); void towHome(const char* why = nullptr); void stepBays(float dt); OwnBase* hereBase() { int i = curPlanet - AT_BASE - 1; return docked() && i >= 0 && i < (int)bases.size() ? &bases[(size_t)i] : nullptr; }
    bool shuttleTo(int sys); bool shuttleOk(int sys) const { return sealed() && planet.station == 1 && sys != curSys && stars[(size_t)sys].visited && (stars[(size_t)sys].lit || ownBaseAt(sys)); }
    int wardens() const { auto i = discovered.find(0xE8000000u); return i == discovered.end() ? 0 : (int)i->second; }
    // finding your way between stars: see guide.cpp
    int course = -1, trip = -1, aimStar = -1; float warpT = 0; struct Mark { int at, to; bool gold; }; std::vector<int> routeTo(int t) const; int goingTo() const; std::vector<Mark> marks() const; std::string markText(const Mark& m) const; // the next star to light, a star you asked to be shown, and the way to each
    vec3 starDir(int i, bool ground = false) const; bool starShown(int i) const; bool starHidden(vec3 d) const; std::string starState(int i) const; int nextStar() const; int emberFor(int sys) const; Quest lightQuest(int t) const; void stepGuide(float dt, Input& in); void drawStars(Scene& s); void uiStars(); void mapFrame(float& left, float& cx, float& cy, float& R) const;
    // captains: see captains.cpp
    std::vector<Captain> caps; int capSel = -1; int capMax() const; bool captainFor(int sys) const; float guardAt(int sys) const; std::vector<int> starPath(int a, int b, float& len, int& darks) const; float capTravel(const Captain& c, int sys, int order = 0) const; float capWork(const Captain& c, int order) const; float capRisk(const Captain& c, int order, int sys) const; void capCost(const Captain& c, int sys, int& alloy, int& circuit, int& ember) const; bool capCan(const Captain& c, int order, int sys, std::string& why) const;
    int stock(uint8_t it) const; void spend(uint8_t it, int n); bool sendCaptain(int i, int order, int sys); void recallCaptain(int i); void lightFrom(int sys, const std::string& by); int campWorld(int sys) const; void scoutCamp(int sys); void capDone(Captain& c); void stepCaptains(float dt); void routeStop(Captain& c); void waitForCargo(Captain& c); void raidMet(int sys, bool held); int adriftHere() const; void rescueCaptain(int i); std::string capStatus(const Captain& c) const; vec2 capPos(const Captain& c, vec2& dir) const; bool capForHire(Captain& c) const; int capFee() const; bool hireCaptain(); void seeCaptain(); void uiCaptain(); vec3 capShip(int i) const; void drawCaptains(Scene& s);
    // ships: see ships.cpp
    vec4 promptBox{}, promptWas{}, goalBox{};
    // your ship's hull, and running into things: see hits.cpp
    struct Craft { vec3 p, d; float speed, size, fade; int kind, paint; bool freighter; int house = -1; }; std::vector<Craft> traffic() const; struct Flight { float per = 1, u = 0, gate = 0, size = 1; int kind = 0, paint = 0; bool in = false; }; struct Turn { float lag = 0, run = 1; vec3 off, push; }; /* how long the tower has kept a ship waiting, whether it moves, and how far its pilot has steered aside */ std::array<Turn, 20> turns; int busyShips() const; Flight flight(const SpaceBase& B, int i) const; vec3 lane(const SpaceBase& B, int i, float u) const; bool atDoor(const SpaceBase& B) const; void clearDoor(); void stepTraffic(float dt); float hullHp = 100, hullT = 99, hullCd = 0, heat = 0, cutT = 0; vec3 knock;
    void hurtShip(float d, const char* why); void mendShip(float dt); void bump(vec3 n, float closing, vec3 at, const char* why); void stepHits(vec3 from); void hitGround(float depth); float shipSize() const; float roadAhead(float far, const char** what) const; bool nearestOfBase(const SpaceBase& B, vec3 p, float reach, vec3& out) const; void crackRock(size_t i, float far); void uiHull(float x, float y);
    int hull = 0, shipTab = 0; bool cockpit = false; bool hasHull(int k) const { return !k || discovered.count(0xEB000000u + (uint32_t)k) > 0; } bool flyHull(int k); void refitPad(); bool holdNear() const; void drawCockpit(Scene& s); void preview(const ModelBatch& b, float X, float Y, float size, float yaw, float pitch); void uiHulls(float x, float y, float w, float h);
    int pace = 2; void setPace(int v) { pace = (v + 4) % 4; prefs(true); } // how fast the dark spreads: 0 not at all, 1 slowly, 2 normally, 3 fast
    int sosWho = -1; vec3 sosP; float sosT = 0; int sosKind = -1; void stepSos(float dt, Input& in); std::string sosNeeds() const, sosHave() const; // a stranded hauler now and then
    int runI = -1; float runT = 0, runIdle = 0; vec3 runPrev{1e9f}; vec3 ringAt(int i, vec3* dir = nullptr) const; void stepRun(float dt); void drawRun(Scene& s); void uiRun(); Offer wantedAt(int sys) const; // the ring run, and what each base pays double for
    float mealT = 0; void drawSkyTraffic(Scene& s); vec3 baseInSky() const; std::string starBaseName() const; // a hot meal keeps you quick for a while
    int personNear() const; void stepFolk(float dt); void keepOut(vec3& p, float dt) const; void talkTo(int i); bool seenBase() const { for (auto& l : codex) if (l.cat == "Space base") return true; return false; } int cracked() const { auto i = discovered.find(0xE7000000u); return i == discovered.end() ? 0 : (int)i->second; } bool ownBaseAt(int sys) const { for (auto& b : bases) if (b.sys == sys) return true; return false; }
    void drawBases(Scene& s); void drawBase(Scene& s, const SpaceBase& B); void drawInside(Scene& s); void addPerson(ModelBatch& b, vec3 at, float yaw, int look, float sky); void addShipIn(ModelBatch& b, const mat4& m, float sky, float glow, int paint, int kind = 0); void uiShip();
    // the second act, once the Heart burns: trade, the houses and their charters. See houses.cpp
    mutable std::vector<int> madeAt; mutable uint32_t madeFor = 0; std::vector<Market> markets; std::vector<Hauler> haulers; std::array<Rival, HOUSE_N> rivals; float rivalT = 0, bidT = 420, feudT = 5400; std::vector<News> news; std::array<int, GOOD_N> hold{}, paidFor{}, local{}; int localSys = -1, lotSize = 2, sentCrates = 0, turnover = 0, relit = 0; float warT = 0, relightT = 0, lampT = 0, slice = 0, ambush = -1, wireT = -9; bool tripAuto = false, afterNext = false; Quest advice;
    bool sees(int t) const { return creative || tech[(size_t)t]; } /* what a trader has to learn first: prices from afar, what a load will earn, the best trades */ int browsing() const { return sees(TE_WIRE) ? browse : -1; } int browseFirst() const; float learnBox(int t, float x, float y, float w);
    bool act2() const { return won > 0 && !markets.empty(); } void beginTrade(); void startAfter(); void stepTrade(float dt); void tradeMinute(); void relight(int sys, int by = -1); void addNews(int house, const std::string& t, bool say = false);
    bool openPort(int s) const { return s >= 0 && (stars[(size_t)s].lit || stars[(size_t)s].hush < 1); } bool atExchange() const { return act2() && docked() && planet.station == 1; } int makes(int s) const, wants(int s) const; float restStock(int s, int g) const, depthOf(int s, int g) const, unitPrice(int s, int g) const, brokerFee(int s) const; int forSale(int s, int g) const, roomFor(int s, int g) const, quote(int s, int g, int n, bool buy) const;
    int holdMax() const, holdOf(int kind) const, holdUsed() const; int buyGoods(int g, int n), sellGoods(int g, int n); void sellAll(); float wins(int s, float v) const; float shareGain(int s, float v) const; float deliver(int s, float v); void push(int s, int house, float x); void settle(int s); int charters(int house) const; int chartersNeeded() const { return ((int)stars.size() - 1) / 2 + 1; } int giftCost(int s) const; bool giveGift();
    struct Lead { int star = -1, hops = 0; float unit = 0; }; std::array<Lead, GOOD_N> wire; Lead haul, source; int jobHops = 0; int goodBuy(int g, int to) const; int resale(int g, int n, int cost, int& at) const; int bestLot(int g, int from, int to, int cap, int purse) const; struct Trade { int good, from, to, n, cost, gain, h1, h2; float score; }; std::vector<Trade> trades; float tradesT = -99, browseScr = 0; int browse = -1, tradeAt[3] = {-1, -1, -1}; /* prices on the star map: -1 not shown, then one kind of goods, B_CARGO what you carry, B_BEST the best trades */ static constexpr int B_CARGO = GOOD_N, B_BEST = GOOD_N + 1; void findTrades(); int cargoAt(int s, int& up) const; std::string browseTag(int s, vec4& c) const; void uiMapPrices(float x, float y, float sw, float ph); int spare(int g) const { return hold[(size_t)g] - (job.kind == 8 && job.base == g ? std::min(hold[(size_t)g], job.n) : 0); } void readWire(); Lead bestPort(int g, int from, int maxHops) const; std::vector<int> hopsFrom(int from) const; Quest tradeQuest() const; std::string tradeTip(bool counter) const; void refreshAdvice(); void pointAt();
    int haulerNext(const Hauler& h) const; void stepHaulers(float dt); void stepRival(int h, float dt); int rivalMost(int h) const; int bidOn(int s) const { for (int h = 1; h < HOUSE_N; h++) if (rivals[(size_t)h].bid && rivals[(size_t)h].aim == s) return h; return -1; } bool freeWarp() const { return act2(); } /* the light of the Heart carries you */ float tempo() const { static const float T[4] = {0, 0.6f, 1, 1.5f}; return T[pace]; } int leader() const; int holderOf(int s) const { return act2() ? markets[(size_t)s].holder : -1; }
    int capHold(const Captain& c) const; int bestLoad(const Captain& c, int from, int to, int& n, int& gain) const; int routeGain(const Captain& c, int sys) const; void tradeStop(Captain& c, int sys, int next); void loadUp(Captain& c, int from, int to); std::string moneyText(int v) const;
    void setAmbush(); void stepRaiders(float dt); int raidersHere() const { int n = 0; for (auto& w : wraiths) n += w.kind == 1; return n; } void robbed(); void uiExchange();
    // the long war: see ages.cpp
    Era era; std::vector<Happening> haps; struct Float { vec3 p; bool gone = false; }; std::vector<Float> floats; int warTab = 0; bool reshape = false; float fullT = 0; const char* hname(int h) const; const char* hbrief(int h) const; const char* htext(int h) const;
    float ask(int s, int g) const, pays(int s, int g) const, each(int s, int g, int n, bool buy) const, swing(int s, int g) const, stir(int s, int g) const; int needFor(int s, int g, int grade) const, needAll(int s) const; float grownBy(int s) const, ease(int s) const; void setNeeds(int s); void bring(int s, int g, float n, int house); void growUp(int s); std::string shrink(int s); std::string sizeName(int s) const; std::string needText(int s, int most = 9) const; bool standing(int s, int work) const { return act2() && !markets[(size_t)s].holder && (markets[(size_t)s].works >> work & 1); } int slots(int s) const { return markets[(size_t)s].grade - 1; } int worksAt(int s) const, workCost(int s, int k) const; bool build(int s, int work); int orderCost(int s) const; bool order(int s); int payOf(int s) const, payAll() const; int yards() const;
    int hapAt(int s, int kind = -1) const; void startHap(int kind, int s, int good = -1); void newHap(); void endHap(size_t i, bool met); void hapCargo(int s, int g, int n, int house); void stepLong(float d); std::string hapWord(const Happening& h) const, hapName(const Happening& h) const, hapDo(const Happening& h) const, hapLeft(const Happening& h) const; void setFloats(); void stepFloats(float dt); void drawFloats(Scene& s); void nestHit(); float waveTime() const; void litByYou(int s);
    void newSeason(); int goalHave() const; std::string goalText() const; void checkSeason(); void renownUp(float x); int rankOf(float renown) const; static float rankAt(int r) { return 5.0f * (float)(r * (r + 3)); } int perksFree() const; const char* titleOf(int rank) const; bool takePerk(int k); std::string tallyText(const Tally& t) const; std::string gossip(int who) const; enum { W_MEET, W_TAKEN, W_TOOK, W_BID, W_MANY, W_AGE }; void word(int h, int why, int star = 0); std::string helpTip() const;
    void setAge(int age); int ageHave(int kind) const; bool twist(int age) const { return era.age == age || (era.age > 6 && (era.age - 2) % 5 + 2 == age); } std::string ageName(int age) const, ageGoal() const, ageShort() const, ageStory() const, ageChange() const; void checkAge(); void uiWorks(); void warTabs(float x, float y, float w); void uiNow(float x, float y, float w, float h); void uiStanding(float x, float y, float w, float h); void uiHouses(); std::string shares(const Market& m) const; void uiMapTrade(int k, float x, float y, float sw, float ph); vec2 haulerPos(const Hauler& q, vec2& dir) const; void goodIcon(int g, float x, float y, float s, float a = 1); void shareBar(int s, float x, float y, float w, float h);
    // creative mode: everything is free, nothing hurts, double-tap Space to fly
    bool creative = false, creativeNext = false, flying = false; float tapT = 9;

    // inventory
    int count(uint8_t item) const; bool give(uint8_t item, int n, bool toast = true); bool take(uint8_t item, int n); bool canCraft(const Recipe& r) const; bool knows(const Recipe& r) const { return r.tech < 0 || creative || (r.tech == KNOWN_IN_TOWNS ? discovered.count(0xE9000001u) > 0 : (bool)tech[(size_t)r.tech]); } bool craft(int recipe, int times = 1); int have(uint8_t item) const; // backpack + vault when linked
    bool vaultLinked() const;
    // actions
    // towns: see places.cpp
    std::unordered_map<uint32_t, Place> places; TownSpec* tryTown = nullptr; /* tests ask for a place of their own */ float placeT = 0;
    int townCap(int sys, int p) const, townBorn(int sys, int p) const; float townTotal(int sys, int p) const, townWant(int sys) const; TownSpec townSpec(int sys, int p) const; Place* placeOn(int sys, int p); const Place* placeOn(int sys, int p) const; Place* placeHere() { return docked() || inSpace ? nullptr : placeOn(curSys, curPlanet); }
    void findSite(int sys, int p, const std::vector<ivec3>& sites); void scoutTowns(int sys); void stepPlaces(float dt); void regrow(const TownSpec& s); void tidyTown(); bool townLand(float x, float z) const; float townDist(vec3 p) const; bool inTown(vec3 p, float more = 0) const; std::string landText() const; static const char* bearing(float dx, float dz); /* "north west" */ std::vector<Soul> souls; uint32_t soulsFor = 0; int talkWho = -1, talkTurn = 0; float tuneAt = -1; int tuneKey = 0; /* somebody plays */ std::string talkSays; struct Ajar { ivec3 p; float t; }; std::vector<Ajar> ajar; // people: see souls.cpp
    bool upAndAbout(const Soul& q) const; void makeSouls(); void stepSouls(float dt); void sendSoul(Soul& q); bool walkTo(Soul& q, ivec3 to, bool roundYou = false); void openFor(ivec3 door); int soulNear() const; void talkSoul(int i); void drawSouls(Scene& s); void drawSoul(ModelBatch& b, const Soul& q, vec3 at, float sky, float far); std::string soulJob(const Soul& q) const; std::string smallTalk(const Soul& q, int turn) const, tellNews(const Soul& q, int turn); void uiTalk();
    std::string worldName(uint32_t id) const; Errand townJob(const Soul& q) const; void takeJob(const Errand& j, uint32_t mark); std::string askText(const Soul& q, const Errand& j) const; bool soulAsks(const Soul& q) const; void darkLamps(); int lampToLight() const; bool lightLamp(); bool lostNear() const; // errands people have for you
    std::vector<Offer> townOffers(int k) const; struct Plan { std::string name; std::array<uint8_t, 3> item{}; std::array<int, 3> n{}; float gain = 0; int pay = 0; }; Plan planOf(const Place& q, int sys, int p) const; bool givePlan(int i); int rankIn(const Place& q) const; const char* rankName(int r) const; void thank(Place& q, float x); int housePrice() const; std::vector<int> forSaleHere() const; bool buyHouse(int lot); void uiTown(); int townTab = 0; const Lot* myHouse() const; vec3 myColour() const; vec4 myInk() const; vec3 myRoof(const Lot& l) const; void drawHome(Scene& s); void homeSign(float x, float y, float r, vec4 c); void townPlan(float x, float y, float S, const std::vector<int>& sale, int hot); vec3 roof; float roofT = 0; uint32_t roofFor = 0; /* the top of your house, looked up twice a second */ float bellT = 0; void sleepInn(int price); void shipToPad(); void townWakes(int sys, bool you = true); bool seenTown() const { return discovered.count(0xE9000002u) > 0; } void drawTownLights(Scene& s); vec3 townSpot(int p) const, arriveAt(int p, vec3 at); bool padFor(ivec3& pad) const; void townLife(float dt);
    bool mine(ivec3 q) const; bool heldBack(ivec3 q); float landT = 0; // a block that belongs to somebody else, and when that was last said
    void enterPlanet(int sys, int p, vec3 at, bool flying); void leaveToSpace(); bool warp(int sys); float jumpRange() const; bool canReach(int a, int b) const;
    void boardShip(); void leaveShip(); void beginLanding(); void use(); RayHit aimUse() const; bool place(); void breakBlock(ivec3 p, bool drop); void scan(); void discover(uint32_t id, const char* cat, const std::string& name, const std::string& text, int reward);
    int postAt(int sys, int pl) const; int postNear(vec3 p, float r) const; void refreshPost(Outpost& o); bool kindle(int post); void damageSpire(int post, float d); float defence(const Outpost& o) const; float raidSize(int post) const; static float mineRate(int mode) { return mode == 3 ? 0.022f : mode == 2 ? 0.10f : 0.16f; } /* a second, with full power */ std::string mineText(const Outpost& o) const; bool aimCell(ivec3& q) const; bool rightNew = false, rightDone = false; /* the right button: a press not dealt with yet, and one that has done its work */ bool inHand(uint8_t item); bool research(int t);
    void hushStep(); void startRaid(int post); void resolveRaidAway(); void spawnShade(vec3 near, float strength, bool isRaid); void hurtPlayer(float d, const char* why); void respawn();
    void toast(const std::string& s, vec3 c = vec3(1, 0.95f, 0.85f), float life = 5); /* three ways to say something: toast() is gone in a moment, record() is written down in the log as well, and done() is for what you finished, and stays a good while */ void record(const std::string& s, vec3 c = vec3(1, 0.95f, 0.85f)) { note(s, c, false); toast(s, c, 8); } void done(const std::string& s, vec3 c = vec3(1, 0.85f, 0.5f)) { note(s, c, true); toast(s, c, 14); } void note(const std::string& s, vec3 c, bool finished); struct Noted { float when = 0; std::string text; vec3 c; bool done = false; }; std::vector<Noted> noted; float logScroll = 0; bool logDone = false; void uiLog(); void burst(vec3 p, vec3 c, int n, float sp, float life, float size, bool add, float grav = 12); Quest quest() const; int litCount() const; int darkCount() const;
    vec3 eyePos() const { return pl.pos + vec3(0, pl.eye + rideY, 0); } vec3 look() const { return vec3(sinf(pl.yaw) * cosf(pl.pitch), sinf(pl.pitch), -cosf(pl.yaw) * cosf(pl.pitch)); }
    vec3 shipFwd() const { return vec3(sinf(ship.yaw) * cosf(ship.pitch), sinf(ship.pitch), -cosf(ship.yaw) * cosf(ship.pitch)); }
    vec3 sunDir() const; float daylight() const { return smooth(-0.10f, 0.15f, sunDir().y); } int exoticOf(int biome) const { return I_EXO0 + biome; } int targetPlanet() const;
    bool collide(vec3 p, float hw, float h) const; void moveBox(vec3& p, vec3& v, float hw, float h, float dt, bool& ground, bool stepUp) const; bool captureWanted() const { return started && screen == UI_NONE; }
private:
    void addShip(ModelBatch& b, const mat4& m, float sky, float glow, bool wreck, float gear); void addFauna(ModelBatch& b, const Mob& m, vec3 rel, float sky); void addShade(ModelBatch& b, const Mob& m, vec3 rel, float sky); float skyAt(vec3 p) const; void quadBeam(std::vector<PVert>& out, vec3 a, vec3 b, float w, vec3 c, float alpha) const; void bill(std::vector<PVert>& out, vec3 p, float sz, vec3 c, float alpha) const; void titlePlanet(); int titleState = 0; vec3 camR{1, 0, 0}, camU{0, 1, 0};
    void makeGalaxy(); void stepPlayer(float dt, Input& in); void stepShip(float dt, Input& in); void stepSpace(float dt, Input& in); void stepMobs(float dt); void stepPosts(float dt); void stepHush(float dt); void stepFx(float dt); void stepSpawns(float dt);  void crash(); bool sane(); template <class F> void serialize(F& io); template <class F> void extrasIO(F& io); template <class F> void basesIO(F& io, bool bays); template <class F> void crewIO(F& io); template <class F> void tradeIO(F& io); template <class F> void townsIO(F& io); template <class F> void gadgetsIO(F& io); template <class F> void logIO(F& io); float dustT = 0, autosave = 0;
    // ui helpers
    void ringAround(float x, float y, float r, vec4 c, float w = 1.5f, float from = 0, float part = 1); int lines(const std::string& t, float w, float s) const;
    void rect(float x, float y, float w, float h, vec4 c); void grad(float x, float y, float w, float h, vec4 a, vec4 b); void frameBox(float x, float y, float w, float h, vec4 c, float t = 1); float text(float x, float y, float s, const std::string& t, vec4 c, int align = 0, int font = 0); float textW(const std::string& t, float s, int font = 0) const; float wrap(float x, float y, float w, float s, const std::string& t, vec4 c, float lh = 1.3f); void icon(int item, float x, float y, float s, float a = 1); bool button(float x, float y, float w, float h, const std::string& t, bool on = true, bool hot = false); void panel(float x, float y, float w, float h, const char* title); bool over(float x, float y, float w, float h) const; void slot(int i, float x, float y, float s, bool sel); void bar(float x, float y, float w, float h, float v, vec4 c); void line(float x0, float y0, float x1, float y1, float w, vec4 c); void disc(float x, float y, float r, vec4 c, int n = 24);
    void uiHud(); void uiTitle(); void uiJourneys(); void startNew(); void uiUpdate(); Screen asideFrom = UI_TITLE; void uiPause(); void uiInv(); void uiTech(); void uiMap(); void uiCodex(); void uiConsole(); void uiEnd(); void uiHelp(); void uiVault(); void uiIntro(); void uiThreats(); void uiRadar(); void uiWorld(); void uiTrade(); void tri(float x0, float y0, float x1, float y1, float x2, float y2, vec4 c); void uiTutorial(); void reelScene(Scene& s); void fallScene(Scene& s); void heartScene(Scene& s); void tradeScene(Scene& s); void makeScene(Scene& s); void galaxy(Scene& s, float yaw, float far, const std::function<vec4(int)>& look); void aimReel(Scene& s, vec3 f); float keyCap(float x, float y, const std::string& k, float s, vec4 c); void costRow(const std::vector<Ingr>& in, float x, float y); Input* in = nullptr; bool clickUsed = false, hudShadow = false; float invScroll = 0, codexScroll = 0; void tooltip(); void named(uint8_t item, float x, float y, float w, float h, const std::string& more = "", vec4 by = {}); float W = 0, H = 0; void prompt(const std::string& key, const std::string& what, float y); void compass(); vec2 mapPos(int i, float cx, float cy, float R) const;
};

// sound: fire-and-forget events mixed on the audio thread
enum Sfx { S_DIG, S_BREAK, S_PLACE, S_STEP, S_JUMP, S_HURT, S_PICK, S_CLICK, S_CRAFT, S_LASER, S_TURRET, S_SCAN, S_DISCOVER, S_KINDLE, S_ALARM, S_WARP, S_LAND, S_LAUNCH, S_DEATH, S_GROWL, S_CHIRP, S_SPLASH, S_DENY, S_COUNT };
void sfx(Sfx s, float vol = 1, float pitch = 1, float pan = 0);
void audioState(int biome, float night, float danger, float space, float jet, float engine, float volume, float music, float inside = 0); // called once per frame
void audioMix(float* stereo, int frames, int rate);
