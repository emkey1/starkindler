// Kits next to, on and into what is already built.  ./build/lin/sk 777 overlap
static int overlaptest(uint32_t seed) {
    wipe(); g = new Game; Game& G = *g; G.skipIntro = true; G.foes = 0; G.viewDist = 6; frames(2); G.newGame(seed); G.tut = Game::TUT_N; G.tips = ~0u; G.ship.ok = true; G.cardT = 99; frames(2);
    vec3 at = G.pl.pos; at.x = floorf(at.x) + 60.5f; at.z = floorf(at.z) + 0.5f; G.world.finishAll(at, 6); const int Y = 60, X = (int)floorf(at.x), Z = (int)floorf(at.z); typedef std::vector<std::pair<ivec3, uint8_t>> Cells;
    auto clear = [&] { for (int z = -30; z <= 30; z++) for (int x = -30; x <= 30; x++) { for (int y = Y - 3; y < Y + 16; y++) { int c = (wrapi(Z + z) / CS) * NC + wrapi(X + x) / CS; G.world.set(X + x, y, Z + z, y < Y ? B_STONE : B_AIR); if (y < Y) G.world.edits[c].erase((uint16_t)Planet::idx(wrapi(X + x) % CS, y, wrapi(Z + z) % CS)); } } };
    auto stand = [&](int x, int y, int z, int d, uint8_t kit) { G.pl.pos = vec3(X + x + 0.5f, Y + y + 0.02f, Z + z + 0.5f); G.pl.vel = {}; G.pl.yaw = (float)d * PI / 2; G.pl.pitch = 0; G.pl.inv[0] = {kit, 1}; G.pl.sel = 0; Cells c; ivec3 o; int dir; G.kitCells(kit, o, dir, c); return c; };
    auto look = [&](const Cells& c) { std::vector<uint8_t> v; for (auto& q : c) v.push_back(G.world.get(q.first.x, q.first.y, q.first.z)); return v; };
    auto wrong = [&](const Cells& c) { int n = 0; for (auto& q : c) n += G.world.get(q.first.x, q.first.y, q.first.z) != q.second; return n; };
    auto unfold = [&] { bool ok = G.place(); for (int t = 0; t < 400 && !G.unfold.empty(); t++) step(1); return ok; };
    auto refused = [&](const Cells& all, const char* what) { auto was = look(all); bool ok = unfold(); CHECK(!ok && G.pl.inv[0].n == 1 && was == look(all) && G.cannot.find("No room") == 0, "%s is refused, costs nothing and changes nothing: %s", what, G.cannot.c_str()); };
    for (int d = 0; d < 4; d++) { // a cabin into a dome, as it was reported
        clear(); static const int F[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; int fx = F[d][0], fz = F[d][1]; Cells dome = stand(0, 0, 0, d, I_DOME); CHECK(unfold() && !wrong(dome), "a dome facing %d stands whole", d);
        stand(-fz * 8, 0, fx * 8, d, I_CABIN); refused(dome, "a cabin into its side"); stand(0, 0, 0, (d + 2) % 4, I_CABIN); CHECK(unfold() && !wrong(dome), "a cabin with its back to it is fine");
    }
    clear(); Cells dome = stand(0, 0, 0, 0, I_DOME); unfold(); stand(8, 0, 0, 0, I_CABIN); G.tod = 0.2f; render("overlap_red"); in.mpressed[1] = in.mdown[1] = true; frames(1); in.mdown[1] = false; frames(3); bool told = false; for (auto& t : G.toasts) told |= t.s.find("No room for the Cabin Kit") != std::string::npos; CHECK(told && G.count(I_CABIN) == 1, "the right button says why, and the kit is still there");
    stand(12, 0, 0, 0, I_CABIN); render("overlap_blue"); CHECK(unfold() && !wrong(dome), "further along there is room");
    // a dome that a cabin has already cut into, as an older version did it
    clear(); dome = stand(0, 0, 0, 0, I_DOME); unfold(); Cells cabin = stand(8, 0, 0, 0, I_CABIN); for (auto& q : cabin) G.world.set(q.first.x, q.first.y, q.first.z, q.second); int hurt = wrong(dome); stand(0, 0, 0, 0, I_DOME); refused(dome, "a new dome over the two"); { Cells c; ivec3 o; int dir; G.kitCells(I_DOME, o, dir, c); auto red = G.kitClash(c, o.y - 1); for (auto& q : red) G.world.set(q.x, q.y, q.z, B_AIR); CHECK(hurt > 0 && unfold() && !wrong(dome), "with the %d red blocks dug out it mends the dome, which had %d wrong", (int)red.size(), hurt); }
    stand(0, 0, 0, 0, I_DOME); CHECK(!unfold() && G.pl.inv[0].n == 1 && G.cannot.find("change nothing") != std::string::npos, "a whole one needs no mending");
    G.world.set(X, Y, Z - 3, B_DOOR_O); G.world.set(X, Y + 1, Z - 3, B_DOOR_O); CHECK(!unfold(), "nor does one with its door open");
    // what is meant to join
    clear(); Cells deck = stand(0, 0, 10, 0, I_DECK); CHECK(unfold(), "a deck"); Cells b1 = stand(0, 0, -1, 0, I_BRIDGE); CHECK(unfold() && !wrong(b1), "a bridge goes on from its edge"); stand(0, 0, -17, 0, I_BRIDGE); CHECK(unfold(), "and another from two steps back on the first"); stand(0, 0, 9, 0, I_CABIN); CHECK(unfold(), "a cabin stands on a deck");
    clear(); dome = stand(0, 0, 0, 0, I_DOME); unfold(); Cells lock = stand(0, 0, 5, 0, I_AIRLOCK); CHECK(unfold() && !wrong(lock) && !wrong(dome), "an airlock fits right up to the dome's door"); Cells post = stand(3, 0, -6, 0, I_WATCH); CHECK(unfold() && !wrong(post), "a watch post goes up inside a dome");
    clear(); Cells lift = stand(0, 0, 0, 0, I_LIFTKIT); unfold(); Cells up = stand(0, 7, -8, 0, I_BRIDGE); CHECK(unfold() && !wrong(lift) && !wrong(up), "a bridge goes on from the top of a lift");
    // ground, trees and walls
    clear(); for (int y = 0; y < 3; y++) for (int x = -5; x <= 5; x++) { int c = (wrapi(Z - 5) / CS) * NC + wrapi(X + x) / CS; G.world.set(X + x, Y + y, Z - 5, B_STONE); G.world.edits[c].erase((uint16_t)Planet::idx(wrapi(X + x) % CS, Y + y, wrapi(Z - 5) % CS)); } stand(0, 0, 0, 0, I_CABIN); CHECK(unfold(), "a kit still clears a hillside");
    clear(); for (int x = -5; x <= 5; x++) G.world.set(X + x, Y, Z - 5, B_STONE); Cells c = stand(0, 0, 0, 0, I_CABIN); refused(c, "a cabin over a stone wall you built"); clear(); G.world.set(X, Y, Z - 5, B_CRATE); refused(c, "a cabin over a Vault"); clear(); G.world.set(X, Y - 1, Z - 5, B_WIREPLATE); refused(c, "a cabin over wiring in the floor");
    G.creative = true; refused(c, "and the same in creative"); printf("%s: %d failures\n", fails ? "OVERLAP TEST FAILED" : "OVERLAP TEST PASSED", fails); return fails;
}
