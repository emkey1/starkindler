// Game state and rules: player, inventory, ship, creatures, outposts, galaxy and the Hush.
#pragma once
#include <array>
#include <functional>
#include "platform.h"
#include "render.h"

struct Slot { uint8_t item = 0; int n = 0; };
constexpr int INV = 36, HOT = 9, STACK = 99;

struct Tech { const char* name; const char* desc; int cost; int pre; int branch; }; // branch 0 explorer, 1 builder, 2 warden
enum { TE_JET, TE_SUIT, TE_SCAN, TE_HEART, TE_JUMP, TE_REFINE, TE_DRILL, TE_BEAM, TE_SOLAR, TE_WARD, TE_TURRET, TE_SPIRE, TE_LANCE, TE_BOOST, TECH_N };
extern const Tech TECHS[TECH_N];

struct StarSys {
    std::string name; vec2 pos; uint32_t seed = 0; vec3 col; int nPlanets = 0; uint32_t pseed[5] = {}; int pbiome[5] = {}; std::string pname[5];
    bool visited = false, known = false, lit = false, core = false; float hush = 0; bool source = false; std::vector<int> links; int raids = 0;
};
struct Mach { uint8_t type; ivec3 p; int mode = 0; float cd = 0, yaw = 0, pitch = 0; };
struct Outpost {
    int sys = 0, planet = 0; ivec3 spire; bool kindled = false; float hp = 100, maxHp = 100; std::vector<Mach> m; std::string name;
    float supply = 0, demand = 0, eff = 1, acc[8] = {}; int count(uint8_t t) const { int n = 0; for (auto& q : m) n += q.type == t; return n; }
};
struct Raid { bool active = false; int outpost = -1; float eta = 0; float strength = 0; int wave = 0, toSpawn = 0; float spawnCd = 0; bool live = false; };
enum MobKind { M_FAUNA, M_CRAWLER, M_WISP, M_BRUTE };
struct Mob { int kind = 0, species = 0; vec3 pos, vel, target; float yaw = 0, hp = 10, maxHp = 10, t = 0, hurt = 0, cd = 0, think = 0, size = 1; bool ground = false, flee = false, angry = false, raid = false, dead = false, hunt = false, pet = false; int stuck = 0; };
struct Part { vec3 p, v; vec3 c; float life, max, size, grav; bool add; };
struct Beam { vec3 a, b; vec3 c; float life, w; };
struct Toast { std::string s; vec3 c; float t; };
struct Marker { vec3 p; std::string s; vec3 c; float t; };

struct Player {
    vec3 pos, vel; float yaw = 0, pitch = 0, hp = 100, suit = 100, jet = 1, eye = 1.62f, walk = 0, hurtT = 99, step = 0, safe = 0, lastHit = 0, hitYaw = 0, hitT = 9; bool ground = false, water = false, headWater = false, jetting = false, lamp = false, sprint = false;
    std::array<Slot, INV> inv; int sel = 0; float mine = 0, cool = 0, fallV = 0; ivec3 mineAt; bool mining = false; float swing = 0;
};
enum ShipMode { SH_PARKED, SH_FLY, SH_SPACE };
struct Ship { int sys = 0, planet = 0; vec3 pos; float yaw = 0, pitch = 0, roll = 0, throttle = 0, speed = 0; vec3 vel; bool boost = false; int landing = 0; float gear = 1; bool ok = false; float lift = 0; };
enum Screen { UI_NONE, UI_TITLE, UI_PAUSE, UI_INV, UI_TECH, UI_MAP, UI_CODEX, UI_CONSOLE, UI_END, UI_HELP, UI_VAULT, UI_INTRO, UI_WORLD, UI_TRADE, UI_SHIP, UI_CREW, UI_JOURNEYS, UI_UPDATE };
enum ShipMod { MOD_BURN, MOD_LASER, MOD_SCOOP, MOD_RANGE, MOD_N };
extern const char* MOD_NAME[MOD_N]; extern const char* MOD_TEXT[MOD_N]; extern const int MOD_COST[MOD_N]; extern const Ingr MOD_ALSO[MOD_N];
constexpr int PAINT_N = 6; struct Paint { const char* name; vec3 hull, trim, glass; }; extern const Paint PAINTS[PAINT_N];
enum HullKind { HU_WAYFARER, HU_KESTREL, HU_DROVER, HU_BASTION, HULL_N };
struct HullDef { const char *name, *kind, *text; int cost; float speed, turn, laser, armour, range, scoop; vec3 eng, seat; }; extern const HullDef HULLS[HULL_N]; // the ships you can fly: see ships.cpp
enum Trait { TR_QUICK, TR_CAREFUL, TR_STRONG, TR_LAMP, TR_EYE, TRAIT_N }; extern const char* TRAIT_NAME[TRAIT_N]; extern const char* TRAIT_TEXT[TRAIT_N];
enum Order { OR_NONE, OR_LIGHT, OR_HAUL, OR_SURVEY, OR_GUARD, ORDER_N }; extern const char* ORDER_NAME[ORDER_N];
enum CapState { CA_IDLE, CA_OUT, CA_WORK, CA_BACK, CA_GUARD, CA_REPAIR, CA_ADRIFT };
struct Captain { std::string name; uint32_t seed = 0; int trait = 0, rank = 0, paint = 1, home = 1, target = -1, order = 0, state = 0, trips = 0, paid = 0; float t = 0, span = 1, risk = 0; bool failed = false, hurt = false; std::vector<int> way; }; // a pilot who flies for you: see captains.cpp
struct SpaceBase { vec3 pos; int kind = 1; uint32_t seed = 0; std::string name; int index = 0; vec3 mouth() const { return pos + (kind == 3 ? vec3(0, 3, -24) : vec3(0, 5, -40)); } };
struct OwnBase { int sys = 0; vec3 pos; uint32_t seed = 0; std::string name; int bays = 0; };
struct Wraith { vec3 p, v; float hp = 40, maxHp = 40, t = 0, cd = 3, hurt = 0, yaw = 0, pitch = 0; };
struct Bolt { vec3 p, v; float life = 5; };
struct Rock { vec3 p; float r = 8, hp = 40, spin = 0; int ore = 0; float gone = 0; };
constexpr int AT_BASE = 100; // curPlanet at or above this means you are inside a space base
struct Offer { uint8_t a = 0; int an = 0; uint8_t b = 0; int bn = 0, cost = 0, gain = 0, gear = 0; bool hot = false; }; // give a for b, or for Lumen, or pay Lumen; gear 1..3, 9 = chart
struct Errand { int kind = 0, poi = -1, target = -1, n = 0, base = 0, lumen = 0; uint8_t item = 0, gift = 0; int giftN = 0; uint32_t world = 0; vec3 at; }; // 1 bring goods, 2 visit a landmark, 3 record creatures, 4 burn Shades, 5 carry a parcel to another star's base, 6 crack asteroids, 7 set foot on a world
enum Gear { G_BOOTS, G_LENS, G_CLOAK, GEAR_N };
extern const char* GEAR_NAME[GEAR_N]; extern const char* GEAR_TEXT[GEAR_N]; extern const int GEAR_COST[GEAR_N];

struct BodySpace { vec3 pos; float radius; int planet; };
struct Quest { std::string title, hint; float progress = -1; };

class Game {
public:
    Game();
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
    uint32_t seed = 1; float time = 0, tod = 0.10f, playTime = 0; bool started = false; Screen screen = UI_TITLE; int viewDist = 12;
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
    bool skipIntro = false, lampAuto = true; int foes = 1; void setFoes(int v); void prefs(bool write); float foeDmg() const { return foes == 1 ? 0.45f : 1; } // enemies: 0 off, 1 gentle, 2 fierce
    std::string killer; float introT = 0, wakeT = 0, black = 0, cardT = 99; std::string cardA, cardB;
    int tut = TUT_N; float tutT = 0, tutOk = 0, tutA = 0; vec3 tutMark; bool tutHas = false; uint32_t tips = 0; struct TipCard { std::string title, body; float t; }; std::vector<TipCard> tipQ;
    enum { TUT_LOOK, TUT_MOVE, TUT_JET, TUT_SCAN, TUT_MINE, TUT_FIBER, TUT_PACK, TUT_CRAFT, TUT_PLACE, TUT_GOAL, TUT_N };
    enum { TIP_NIGHT, TIP_SPIRE, TIP_KINDLED, TIP_RAID, TIP_FLY, TIP_SPACE, TIP_HAZARD, TIP_MAP, TIP_RESEARCH, TIP_PLANETMAP, TIP_ANIMAL, TIP_TRADER, TIP_BUNK, TIP_BASE, TIP_ORBIT, TIP_STARS, TIP_CAPTAIN, TIP_HULL };
    void endIntro(); void stepTutorial(float dt, Input& in); void tip(int id, const char* title, const char* body); void placeCard(const std::string& a, const std::string& b) { cardA = a; cardB = b; cardT = 0; }

    // exploring: what you have seen of each world, and a waypoint
    std::unordered_map<uint32_t, std::array<uint8_t, 512>> seen; bool mapDirty = true, wayOn = false; uint32_t mapFor = 0, wayWorld = 0; vec3 way; float mapZoom = 1, exploreT = 0;
    void reveal(vec3 at, float r); bool isSeen(float x, float z) const; void paintMap(); void stepExplore(float dt);
    // a companion: one creature that follows, fights and carries you
    bool petHave = false, riding = false; uint32_t petSeed = 0; int petBiome = 0, petKind = 0; float petSize = 1, rideY = 0; Species petSp; const Species& spec(const Mob& m) const { return m.pet ? petSp : planet.fauna[(size_t)m.species]; }
    void clearExtras(); void stepPets(float dt); void stepPet(Mob& m, float dt); int petTarget() const; void befriend(int i); bool luring() const { return !aboard && !inSpace && pl.inv[(size_t)pl.sel].item == I_FIBER; }
    // waystations, gear, doors and beds
    std::vector<std::pair<ivec3, uint8_t>> unfold; size_t unfoldAt = 0; void kitCells(uint8_t kit, ivec3& o, int& dir, std::vector<std::pair<ivec3, uint8_t>>& out) const; bool placeKit(); void stepUnfold(); // prefab buildings
    int tradePoi = -1; std::unordered_map<uint32_t, int> sold; std::vector<Offer> offers(int poi) const; bool trade(int poi, int i); std::string postName(int poi) const; bool charted() const { return discovered.count(hash2((int)planet.seed, 77, 0xC4A27)) > 0; }
    bool owns(int g) const { return discovered.count(0xE2000000u + (uint32_t)g) > 0; } float reach() const { return owns(G_LENS) ? 8.5f : 5.5f; }
    Errand job; Errand jobAt(int poi) const; std::string jobText(const Errand& j) const; bool jobReady() const; void finishJob(); void stepJob(); int creaturesKnown() const { int n = 0; for (auto& l : codex) n += l.cat == "Creature"; return n; }
    // now and then a star shard comes down within walking distance
    float starT = 200, fallT = 0, fallenT = 0; vec3 fallAt; vec3 fallPos() const { return fallAt + vec3(-70, 120, -46) * (fallT / 4.0f); } void stepFallen(float dt);
    bool homeSet = false; int homeSys = 0, homePlanet = 0; vec3 homePos; bool useExtras(const RayHit& h); void sleepAt(ivec3 p);

    // space bases: see bases.cpp
    std::vector<SpaceBase> spaceBases; std::vector<OwnBase> bases; std::vector<Rock> rocks; float dockT = 0, launchT = 0; int dockAt = -1; vec3 dockP[4]; int paint = 0; bool ownShip = true; float laserT = 0; int aimRock = -1; struct Block3 { vec3 p; vec3 c; float em; float w; }; std::vector<Block3> shell; uint32_t shellFor = 0;
    bool docked() const { return !inSpace && curPlanet >= AT_BASE; } bool sealed() const { return docked() && planet.station != 3; } bool hasMod(int m) const { return discovered.count(0xE4000000u + (uint32_t)m) > 0; } bool hasPaint(int m) const { return !m || discovered.count(0xE5000000u + (uint32_t)m) > 0; }
    void setupSpace(); void setupBases(); int nearBase(float& dist) const; void startDock(int i); void stepDock(float dt); void enterBase(int index, bool arriving); void leaveBase(); void stepLaunch(float dt); bool deployBase(); void stepRocks(float dt, Input& in); void buildShell(const SpaceBase& B);
    std::vector<Wraith> wraiths; std::vector<Bolt> bolts; float wraithT = 25, bayT = 0; int bayTurn = 0; void stepWraiths(float dt, Input& in); void drawWraiths(Scene& s); void uiSpaceThreats(); void towHome(const char* why = nullptr); void stepBays(float dt); OwnBase* hereBase() { int i = curPlanet - AT_BASE - 1; return docked() && i >= 0 && i < (int)bases.size() ? &bases[(size_t)i] : nullptr; }
    bool shuttleTo(int sys); bool shuttleOk(int sys) const { return sealed() && planet.station == 1 && sys != curSys && stars[(size_t)sys].visited && (stars[(size_t)sys].lit || ownBaseAt(sys)); }
    int wardens() const { auto i = discovered.find(0xE8000000u); return i == discovered.end() ? 0 : (int)i->second; }
    // finding your way between stars: see guide.cpp
    int course = -1, trip = -1, aimStar = -1; float warpT = 0; struct Mark { int at, to; bool gold; }; std::vector<int> routeTo(int t) const; int goingTo() const; std::vector<Mark> marks() const; std::string markText(const Mark& m) const; // the next star to light, a star you asked to be shown, and the way to each
    vec3 starDir(int i, bool ground = false) const; bool starShown(int i) const; bool starHidden(vec3 d) const; std::string starState(int i) const; int nextStar() const; int emberFor(int sys) const; Quest lightQuest(int t) const; void stepGuide(float dt, Input& in); void drawStars(Scene& s); void uiStars(); void mapFrame(float& left, float& cx, float& cy, float& R) const;
    // captains: see captains.cpp
    std::vector<Captain> caps; int capSel = -1; int capMax() const; bool captainFor(int sys) const; float guardAt(int sys) const; std::vector<int> starPath(int a, int b, float& len, int& darks) const; float capTravel(const Captain& c, int sys) const; float capWork(const Captain& c, int order) const; float capRisk(const Captain& c, int order, int sys) const; void capCost(const Captain& c, int sys, int& alloy, int& circuit, int& ember) const; bool capCan(const Captain& c, int order, int sys, std::string& why) const;
    int stock(uint8_t it) const; void spend(uint8_t it, int n); bool sendCaptain(int i, int order, int sys); void recallCaptain(int i); void lightFrom(int sys, const std::string& by); int campWorld(int sys) const; void scoutCamp(int sys); void capDone(Captain& c); void stepCaptains(float dt); void raidMet(int sys, bool held); int adriftHere() const; void rescueCaptain(int i); std::string capStatus(const Captain& c) const; vec2 capPos(const Captain& c, vec2& dir) const; bool capForHire(Captain& c) const; int capFee() const; bool hireCaptain(); void seeCaptain(); void uiCaptain(); vec3 capShip(int i) const; void drawCaptains(Scene& s);
    // ships: see ships.cpp
    vec4 promptBox{}, promptWas{};
    // your ship's hull, and running into things: see hits.cpp
    struct Craft { vec3 p, d; float speed, size, fade; int kind, paint; bool freighter; }; std::vector<Craft> traffic() const; float hullHp = 100, hullT = 99, hullCd = 0, heat = 0, cutT = 0; vec3 knock;
    void hurtShip(float d, const char* why); void mendShip(float dt); void bump(vec3 n, float closing, vec3 at, const char* why); void stepHits(vec3 from); void hitGround(float depth); float shipSize() const; float roadAhead(float far, const char** what) const; bool nearestOfBase(const SpaceBase& B, vec3 p, float reach, vec3& out) const; void crackRock(size_t i, float far); void uiHull(float x, float y);
    int hull = 0, shipTab = 0; bool cockpit = false; bool hasHull(int k) const { return !k || discovered.count(0xEB000000u + (uint32_t)k) > 0; } bool flyHull(int k); void refitPad(); bool holdNear() const; void drawCockpit(Scene& s); void preview(const ModelBatch& b, float X, float Y, float size, float yaw, float pitch); void uiHulls(float x, float y, float w, float h);
    int pace = 2; void setPace(int v) { pace = (v + 4) % 4; prefs(true); } // how fast the dark spreads: 0 not at all, 1 slowly, 2 normally, 3 fast
    int sosWho = -1; vec3 sosP; float sosT = 0; int sosKind = -1; void stepSos(float dt, Input& in); std::string sosNeeds() const, sosHave() const; // a stranded hauler now and then
    int runI = -1; float runT = 0, runIdle = 0; vec3 runPrev{1e9f}; vec3 ringAt(int i, vec3* dir = nullptr) const; void stepRun(float dt); void drawRun(Scene& s); void uiRun(); Offer wantedAt(int sys) const; // the ring run, and what each base pays double for
    float mealT = 0; void drawSkyTraffic(Scene& s); vec3 baseInSky() const; std::string starBaseName() const; // a hot meal keeps you quick for a while
    int personNear() const; void stepFolk(float dt); void keepOut(vec3& p, float dt) const; void talkTo(int i); bool seenBase() const { for (auto& l : codex) if (l.cat == "Space base") return true; return false; } int cracked() const { auto i = discovered.find(0xE7000000u); return i == discovered.end() ? 0 : (int)i->second; } bool ownBaseAt(int sys) const { for (auto& b : bases) if (b.sys == sys) return true; return false; }
    void drawBases(Scene& s); void drawBase(Scene& s, const SpaceBase& B); void drawInside(Scene& s); void addPerson(ModelBatch& b, vec3 at, float yaw, int look, float sky); void addShipIn(ModelBatch& b, const mat4& m, float sky, float glow, int paint, int kind = 0); void uiShip();
    // creative mode: everything is free, nothing hurts, double-tap Space to fly
    bool creative = false, creativeNext = false, flying = false; float tapT = 9;

    // inventory
    int count(uint8_t item) const; bool give(uint8_t item, int n, bool toast = true); bool take(uint8_t item, int n); bool canCraft(const Recipe& r) const; bool craft(int recipe, int times = 1); int have(uint8_t item) const; // backpack + vault when linked
    bool vaultLinked() const;
    // actions
    void enterPlanet(int sys, int p, vec3 at, bool flying); void leaveToSpace(); bool warp(int sys); float jumpRange() const; bool canReach(int a, int b) const;
    void boardShip(); void leaveShip(); void beginLanding(); void use(); RayHit aimUse() const; bool place(); void breakBlock(ivec3 p, bool drop); void scan(); void discover(uint32_t id, const char* cat, const std::string& name, const std::string& text, int reward);
    int postAt(int sys, int pl) const; int postNear(vec3 p, float r) const; void refreshPost(Outpost& o); bool kindle(int post); void damageSpire(int post, float d); float defence(const Outpost& o) const; float raidSize(int post) const; static float mineRate(int mode) { return mode == 3 ? 0.022f : mode == 2 ? 0.10f : 0.16f; } /* a second, with full power */ std::string mineText(const Outpost& o) const; bool aimCell(ivec3& q) const; bool rightNew = false, rightDone = false; /* the right button: a press not dealt with yet, and one that has done its work */ bool inHand(uint8_t item); bool research(int t);
    void hushStep(); void startRaid(int post); void resolveRaidAway(); void spawnShade(vec3 near, float strength, bool isRaid); void hurtPlayer(float d, const char* why); void respawn();
    void toast(const std::string& s, vec3 c = vec3(1, 0.95f, 0.85f)); void burst(vec3 p, vec3 c, int n, float sp, float life, float size, bool add, float grav = 12); Quest quest() const; int litCount() const; int darkCount() const;
    vec3 eyePos() const { return pl.pos + vec3(0, pl.eye + rideY, 0); } vec3 look() const { return vec3(sinf(pl.yaw) * cosf(pl.pitch), sinf(pl.pitch), -cosf(pl.yaw) * cosf(pl.pitch)); }
    vec3 shipFwd() const { return vec3(sinf(ship.yaw) * cosf(ship.pitch), sinf(ship.pitch), -cosf(ship.yaw) * cosf(ship.pitch)); }
    vec3 sunDir() const; float daylight() const { return smooth(-0.10f, 0.15f, sunDir().y); } int exoticOf(int biome) const { return I_EXO0 + biome; } int targetPlanet() const;
    bool collide(vec3 p, float hw, float h) const; void moveBox(vec3& p, vec3& v, float hw, float h, float dt, bool& ground, bool stepUp) const; bool captureWanted() const { return started && screen == UI_NONE; }
private:
    void addShip(ModelBatch& b, const mat4& m, float sky, float glow, bool wreck, float gear); void addFauna(ModelBatch& b, const Mob& m, vec3 rel, float sky); void addShade(ModelBatch& b, const Mob& m, vec3 rel, float sky); float skyAt(vec3 p) const; void quadBeam(std::vector<PVert>& out, vec3 a, vec3 b, float w, vec3 c, float alpha) const; void bill(std::vector<PVert>& out, vec3 p, float sz, vec3 c, float alpha) const; void titlePlanet(); int titleState = 0; vec3 camR{1, 0, 0}, camU{0, 1, 0};
    void makeGalaxy(); void stepPlayer(float dt, Input& in); void stepShip(float dt, Input& in); void stepSpace(float dt, Input& in); void stepMobs(float dt); void stepPosts(float dt); void stepHush(float dt); void stepFx(float dt); void stepSpawns(float dt);  void crash(); bool sane(); template <class F> void serialize(F& io); template <class F> void extrasIO(F& io); template <class F> void basesIO(F& io, bool bays); template <class F> void crewIO(F& io); float dustT = 0, autosave = 0;
    // ui helpers
    void ringAround(float x, float y, float r, vec4 c, float w = 1.5f, float from = 0, float part = 1); int lines(const std::string& t, float w, float s) const;
    void rect(float x, float y, float w, float h, vec4 c); void grad(float x, float y, float w, float h, vec4 a, vec4 b); void frameBox(float x, float y, float w, float h, vec4 c, float t = 1); float text(float x, float y, float s, const std::string& t, vec4 c, int align = 0, int font = 0); float textW(const std::string& t, float s, int font = 0) const; float wrap(float x, float y, float w, float s, const std::string& t, vec4 c, float lh = 1.3f); void icon(int item, float x, float y, float s, float a = 1); bool button(float x, float y, float w, float h, const std::string& t, bool on = true, bool hot = false); void panel(float x, float y, float w, float h, const char* title); bool over(float x, float y, float w, float h) const; void slot(int i, float x, float y, float s, bool sel); void bar(float x, float y, float w, float h, float v, vec4 c); void line(float x0, float y0, float x1, float y1, float w, vec4 c); void disc(float x, float y, float r, vec4 c, int n = 24);
    void uiHud(); void uiTitle(); void uiJourneys(); void startNew(); void uiUpdate(); Screen asideFrom = UI_TITLE; void uiPause(); void uiInv(); void uiTech(); void uiMap(); void uiCodex(); void uiConsole(); void uiEnd(); void uiHelp(); void uiVault(); void uiIntro(); void uiThreats(); void uiRadar(); void uiWorld(); void uiTrade(); void tri(float x0, float y0, float x1, float y1, float x2, float y2, vec4 c); void uiTutorial(); void introScene(Scene& s); float keyCap(float x, float y, const std::string& k, float s, vec4 c); void costRow(const std::vector<Ingr>& in, float x, float y); Input* in = nullptr; bool clickUsed = false, hudShadow = false; float invScroll = 0, codexScroll = 0; void tooltip(); void named(uint8_t item, float x, float y, float w, float h, const std::string& more = "", vec4 by = {}); float W = 0, H = 0; void prompt(const std::string& key, const std::string& what, float y); void compass(); vec2 mapPos(int i, float cx, float cy, float R) const;
};

// sound: fire-and-forget events mixed on the audio thread
enum Sfx { S_DIG, S_BREAK, S_PLACE, S_STEP, S_JUMP, S_HURT, S_PICK, S_CLICK, S_CRAFT, S_LASER, S_TURRET, S_SCAN, S_DISCOVER, S_KINDLE, S_ALARM, S_WARP, S_LAND, S_LAUNCH, S_DEATH, S_GROWL, S_CHIRP, S_SPLASH, S_DENY, S_COUNT };
void sfx(Sfx s, float vol = 1, float pitch = 1, float pan = 0);
void audioState(int biome, float night, float danger, float space, float jet, float engine, float volume, float music, float inside = 0); // called once per frame
void audioMix(float* stereo, int frames, int rate);
