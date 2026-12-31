// What happens when your ship runs into something: asteroids, bases, other ships, wraiths, the sun and the ground.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- the hull ---------------------------------------------------------------------------------------------------------------------
void Game::hurtShip(float d, const char* why) {
    if (creative || won < 0 || d <= 0 || hullHp <= 0 || pl.safe > 0) return; float was = hullHp; hullHp = std::max(0.0f, hullHp - d); if (d > 1) { hullT = 0; shake = std::max(shake, std::min(0.6f, 0.12f + d * 0.016f)); sfx(S_HURT, 0.6f, 0.7f); }
    if (hullHp < 30 && was >= 30) { toast(fmt("Hull at %.0f%%. It mends itself if you stop hitting things, and at once when you dock.", hullHp), {1, 0.55f, 0.40f}); sfx(S_ALARM, 0.7f, 1.2f); } if (hullHp > 0) return;
    sfx(S_DEATH); if (inSpace) { towHome(why); return; } toast(std::string(why) + " Your ship is putting itself down.", {1, 0.5f, 0.4f}); hullHp = 12; beginLanding();
}
void Game::mendShip(float dt) { // slow in flight, quicker standing on the ground, at once in dock
    hullT += dt; hullCd = std::max(0.0f, hullCd - dt); if (docked()) { if (planet.station != 2) hullHp = 100; return; } if (hullHp >= 100) return; bool parked = !aboard && !inSpace; if (parked || hullT > 6) hullHp = std::min(100.0f, hullHp + (parked ? 4.0f : 2.5f) * dt);
    static Rng r(12); if ((aboard || inSpace) && hullHp < 45 && r.chance(dt * (hullHp < 25 ? 34 : 15))) { vec3 rt(cosf(ship.yaw), 0, sinf(ship.yaw)), at = ship.pos - shipFwd() * 1.6f + rt * r.f(-1.2f, 1.2f) + vec3(0, 0.9f, 0); parts.push_back({at, ship.vel * 0.55f + vec3(r.f(-1, 1), r.f(0.5f, 2), r.f(-1, 1)), vec3(0.16f, 0.15f, 0.16f), 1.3f, 1.3f, 0.55f, 0, false}); if (r.chance(0.3f)) parts.push_back({at, ship.vel * 0.8f + vec3(r.f(-6, 6), r.f(-6, 6), r.f(-6, 6)), {1, 0.7f, 0.35f}, 0.4f, 0.4f, 0.12f, 0, true}); }
}
void Game::bump(vec3 n, float closing, vec3 at, const char* why) { // n points from it to you; the harder you hit it, the more it costs
    knock += n * std::min(60.0f, std::max(4.0f, closing * 0.45f)); ship.speed *= closing > 14 ? 0.35f : 0.8f; if (closing < 14 || hullCd > 0) { if (closing > 6 && hullCd <= 0) { sfx(S_LAND, 0.4f, 1.5f); hullCd = 0.3f; } return; }
    hullCd = 0.6f; ship.boost = false; ship.roll += dot(n, vec3(cosf(ship.yaw), 0, sinf(ship.yaw))) * 0.9f; burst(at, {1, 0.78f, 0.45f}, 40, 24, 0.7f, 0.35f, true); burst(at, {0.45f, 0.42f, 0.40f}, 18, 14, 1.2f, 0.6f, false, 0); scatter(at, PAINTS[paint].hull, 7, 11, 0.42f, n * 4.0f, 0.6f); sfx(S_BREAK, 1.0f, 0.55f);
    float d = std::min(65.0f, (closing - 14) * 0.42f) * HULLS[hull].armour * (foes == 2 ? 1.0f : 0.7f); tip(TIP_HULL, "Your hull", "Running into things hurts your ship, and the faster you go the worse it is. The hull mends itself slowly, and at once when you dock. At zero, a tug takes you to the nearest base."); hurtShip(d, why);
}

// ---- everything out there that is solid --------------------------------------------------------------------------------------------------
static float ringTurn(const SpaceBase& B, float t) { return t * (B.kind == 2 ? 0.004f : 0.035f); } // as drawn in bases.cpp
static const float BASE_BOX[8][6] = {{-25, -9, -41, 25, 23, 44}, {-11, 21, 4, 11, 40, 26}, {-1.2f, 40, 13.8f, 1.2f, 74, 16.2f}, {-1.2f, -60, 13.8f, 1.2f, -7, 16.2f}, {-7.3f, -40, 7.7f, 7.3f, -28, 22.3f}, {-2, 2, 44, 2, 6, 92}, {-74, 3.2f, 54, -3, 4.5f, 93.2f}, {3, 3.2f, 54, 74, 4.5f, 93.2f}};
static vec3 inBox(vec3 p, vec3 a, vec3 b) { return {clampf(p.x, a.x, b.x), clampf(p.y, a.y, b.y), clampf(p.z, a.z, b.z)}; }
bool Game::nearestOfBase(const SpaceBase& B, vec3 p, float reach, vec3& out) const { // the point of a base closest to p, if it is within reach
    float best = reach * reach; bool any = false; auto offer = [&](vec3 q) { vec3 e = p - q; float d = dot(e, e); if (d < best) { best = d; out = q; any = true; } }; vec3 l = p - B.pos;
    if (B.kind == 3) { if (shellFor == B.seed && !shell.empty()) { for (auto& k : shell) offer(B.pos + inBox(l, k.p, k.p + vec3(k.w, 1, 1))); return any; } vec3 n = normalize(l); offer(B.pos + n * std::min(15.0f, length(l))); return any; }
    const int grade = act2() && B.kind == 1 ? markets[(size_t)curSys].grade : 2; static const float TOWER[4][6] = {{-23.8f, 21, -31.8f, -12.2f, 52, -20.2f}, {11.2f, 21, -35.8f, 22.8f, 66, -24.2f}, {-20.8f, 21, 26.2f, -11.2f, 45, 36.8f}, {10.2f, 21, 24.2f, 20.8f, 59, 35.8f}}; if (grade >= 4) for (auto& b : TOWER) offer(B.pos + inBox(l, {b[0], b[1], b[2]}, {b[3], b[4], b[5]}));
    for (auto& b : BASE_BOX) offer(B.pos + inBox(l, {b[0], b[1], b[2]}, {b[3], b[4], b[5]}));
    vec3 q = l - vec3(0, 7, 6); float rho = hypotf(q.x, q.y), w = ringTurn(B, time); if (rho < 1) return any; float a = atan2f(q.y, q.x) - w, seg = TAU / 32; int i = (int)floorf(a / seg + 0.5f); i = ((i % 32) + 32) % 32; // the wheel, with its gaps when the base is a wreck, and the four spokes
    if (grade >= 3) for (int k = 0; k < (grade >= 5 ? 2 : 1); k++) { float r = k ? clampf(rho, 126.6f, 138.4f) : clampf(rho, 57.6f, 68), z = k ? clampf(q.z, -7.4f, 7.4f) : clampf(q.z, -6.4f, 6.4f); offer(B.pos + vec3(q.x / rho * r, 7 + q.y / rho * r, 6 + z)); } // the wheels of a town and of a capital
    if ((B.kind != 2 && grade > 1) || (i % 11 != 3 && i % 11 != 4)) { float r = clampf(rho, 90.6f, 103.5f), z = clampf(q.z, -9.4f, 9.4f); offer(B.pos + vec3(q.x / rho * r, 7 + q.y / rho * r, 6 + z)); }
    float s = floorf((a - PI / 4) / (PI / 2) + 0.5f) * (PI / 2) + PI / 4 + w; vec3 u(cosf(s), sinf(s), 0), v(-sinf(s), cosf(s), 0); float x = clampf(dot(q, u), 24, grade >= 5 ? 128.0f : 92.0f), y = clampf(dot(q, v), -2.6f, 2.6f), z = clampf(q.z, -2.6f, 2.6f); offer(B.pos + vec3(0, 7, 6) + u * x + v * y + vec3(0, 0, z)); return any;
}
// Ships that call at a base keep a timetable, and three rules. The middle of the door is yours: they come in on the left and leave on the right, both above you. While you
// are at the door, or on your way through it, the ones that want in wait in a queue outside and the ones that want out wait inside. And everywhere else their pilots steer round you.
int Game::busyShips() const { static const int BUSY[GRADES + 1] = {6, 3, 6, 9, 13, 17}; return BUSY[act2() ? markets[(size_t)curSys].grade : 0]; }
Game::Flight Game::flight(const SpaceBase& B, int i) const { // where ship i is on its way: u is 0 inside the bay and 1 far away, and it waits at u = gate
    Rng r(hash2((int)B.seed, i, 0x7AF)); Flight f; f.per = r.f(38, 70); float a = (time - turns[(size_t)i].lag) / f.per + r.f(); a -= floorf(a); f.in = i & 1; f.u = f.in ? 1 - a : a; f.gate = 3.7f / f.per; f.size = 1.2f + 0.8f * r.f(); f.paint = 1 + r.i(0, PAINT_N - 2); f.kind = (i * 3 + f.paint) % HULL_N; return f;
}
vec3 Game::lane(const SpaceBase& B, int i, float u) const { // out of the door, to a place of its own in the queue, and away
    Rng r(hash2((int)B.seed, i, 0x7B1)); float s = i & 1 ? -1.0f : 1.0f; int j = i / 2; vec3 m = B.mouth(), D = normalize(vec3(s * 0.55f, 0.30f, -0.78f)), H = m + vec3(s * (44 + 14.0f * (float)(j % 3)), 26 + 15.0f * (float)(j / 3 % 3), -92 - 9.0f * (float)(j % 3)), F = B.pos + vec3(s * r.f(260, 950), r.f(-40, 300), -r.f(650, 1500)); float gate = flight(B, i).gate; u = sat(u);
    auto bow = [](vec3 a, vec3 b, vec3 c, vec3 d, float t) { float w = 1 - t; return a * (w * w * w) + b * (3 * w * w * t) + c * (3 * w * t * t) + d * (t * t * t); }; if (u < gate) return bow(m + vec3(s * 5, 1, 40), m + vec3(s * 6, 2, -20), H - D * 44.0f, H, u / gate); float t = (u - gate) / (1 - gate); return bow(H, H + D * (44.0f * (1 - gate) / gate), lerp(H, F, 0.66f), F, t);
}
bool Game::atDoor(const SpaceBase& B) const { vec3 q = ship.pos - B.mouth(); return dockT > 0 || (fabsf(q.x) < 34 && fabsf(q.y) < 30 && q.z > -230 && q.z < 26); }
void Game::clearDoor() { // just before you come out: whoever is on the last stretch is sent back to the queue, or has not left yet
    if (spaceBases.empty() || !atDoor(spaceBases[0])) return; for (int i = 0; i < busyShips(); i++) { Flight f = flight(spaceBases[0], i); if (f.u > f.gate * 1.2f) continue; Turn& q = turns[(size_t)i]; q.run = 0; q.lag += (f.in ? f.gate + 0.004f - f.u : f.u) * f.per; }
    for (int k = 0; k < 3; k++) for (int i = 1; i < busyShips(); i++) for (int j = 0; j < i; j++) { const SpaceBase& B = spaceBases[0]; Flight f = flight(B, i), g = flight(B, j); if (length(lane(B, i, f.u) - lane(B, j, g.u)) < 3 * (f.size + g.size) + 6) turns[(size_t)i].lag += 2.5f; } // and no two in the same place
}
void Game::stepTraffic(float dt) {
    if (spaceBases.empty() || spaceBases[0].kind != 1) return; const SpaceBase& B = spaceBases[0]; const bool door = atDoor(B); const int n = busyShips(); const float R = shipSize(); std::array<Flight, 20> fl; std::array<vec3, 20> at; bool shut[2] = {door, door}; int next[2] = {-1, -1}; float best[2] = {9, 9};
    auto left = [](const Flight& f) { return f.in ? (f.u - f.gate) * f.per : 0.5f - f.u * f.per; }; // seconds until it starts through the door. It can wait there for its turn: they go one at a time, each way
    for (int i = 0; i < n; i++) { Flight f = fl[(size_t)i] = flight(B, i); at[(size_t)i] = lane(B, i, f.u) + turns[(size_t)i].off; float s = left(f); if (s < 0 && s > -1.5f) shut[f.in] = true; else if (s >= 0 && s < 1.4f && s < best[f.in]) { best[f.in] = s; next[f.in] = i; } }
    for (int i = 0; i < n; i++) { Turn& q = turns[(size_t)i]; const Flight& f = fl[(size_t)i]; float s = left(f); bool held = door && f.in && f.u < f.gate && f.u > f.gate * 0.45f, wait = held || (s >= 0 && s < 1.4f && (shut[f.in] || next[f.in] != i)); /* on its way in when you turn up: it holds where it is, off to the side */ q.run = wait && !f.in ? 0 : approach(q.run, wait ? 0.0f : 1.0f, dt * (held ? 3.5f : 1.7f)); q.lag += dt * (1 - q.run); if (q.lag > f.per) q.lag -= f.per;
        vec3 p = at[(size_t)i], v = (lane(B, i, f.u + (f.in ? -0.003f : 0.003f)) + q.off - p) / (0.003f * f.per) * q.run, e = p - ship.pos, w = v - ship.vel, want(0); float t = clampf(-dot(e, w) / std::max(1.0f, dot(w, w)), 0, 2.4f), safe = 3 * f.size + R + 9; vec3 c = e + w * t; float l = length(c); // how near it will come to you
        if (length(e) < 420 && l < safe) { vec3 k = l > 0.5f ? c / l : normalize(cross(w, vec3(0.1f, 1, 0.2f))); want = k * (34 * (0.35f + 0.65f * (1 - l / safe))); } else if (length(e) > 90) want = q.off * -0.35f;
        for (int j = 0; j < n; j++) { vec3 d = p - at[(size_t)j]; float m = length(d), far = 3 * (f.size + fl[(size_t)j].size) + 6; if (j != i && m < far && m > 0.01f) want += d / m * (16 * (1 - m / far)); } // and they keep clear of each other
        q.push = damp(q.push, want * smooth(0.4f, 1, f.u / f.gate), 5, dt); q.off += q.push * dt; if (length(q.off) > 60) q.off = normalize(q.off) * 60.0f; }
}
std::vector<Game::Craft> Game::traffic() const { // ships coming and going around a trading base, and one long freighter
    std::vector<Craft> v; if (spaceBases.empty() || spaceBases[0].kind != 1) return v; const SpaceBase& B = spaceBases[0];
    for (int i = 0; i < busyShips(); i++) { Flight f = flight(B, i); const Turn& q = turns[(size_t)i]; float du = f.in ? -0.003f : 0.003f; vec3 p = lane(B, i, f.u), p2 = lane(B, i, f.u + du); if (f.u + du < 0 || f.u + du > 1) { p2 = p * 2.0f - lane(B, i, f.u - du); } vec3 d = p2 - p; v.push_back({p + q.off, normalize(d), length(d) / (0.003f * f.per) * q.run, f.size, std::min(sat((1 - f.u) * 14), sat((12 - (p.z - B.mouth().z)) / 12)), f.kind, f.paint, false}); }
    Rng r(B.seed + 9); float a = time * 0.012f + r.f(0, TAU); v.push_back({B.pos + vec3(cosf(a) * 620, 170 + 20 * sinf(a * 2), sinf(a) * 620), vec3(-sinf(a), 0, cosf(a)), 7.4f, 1, 1, 0, 0, true, act2() ? markets[(size_t)curSys].holder : -1}); if (!act2()) return v;
    int n = 0; for (auto& q : haulers) if (q.to < 0 && q.at == curSys && n < 4) { float el = q.t + slice * tempo(), left = q.wait - slice * tempo(), b = time * 0.010f + (float)n * 1.9f + (float)(B.seed % 97), R = 800 + 130.0f * (float)n; vec3 t(-sinf(b), 0, cosf(b)); float far = tempo() <= 0 ? 0 : -(1 - smooth(0, 1, el / 10)) * 2600 + (1 - smooth(0, 1, left / 8)) * 3200; v.push_back({B.pos + vec3(cosf(b) * R, 210 + 55.0f * (float)n, sinf(b) * R) + t * far, t, fabsf(far) > 1 ? 260.0f : 8.0f, 1, 1, 0, 0, true, q.house}); n++; } return v; // rivals that are in port, coming in or on their way out
}
float Game::shipSize() const { return hull == HU_KESTREL ? 2.7f : hull == HU_WAYFARER ? 3.0f : 3.7f; }
void Game::stepHits(vec3 from) { // called once the ship has moved, with where it was before
    if (!inSpace || dockT > 0) return; float R = shipSize(); vec3 to = ship.pos, move = to - from; int n = clampi((int)ceilf(length(move) / 3), 1, 24); auto craft = traffic();
    for (int k = 1; k <= n; k++) { ship.pos = from + move * ((float)k / n); bool hit = false; auto touch = [&](vec3 p, vec3 v, const char* why) { vec3 e = ship.pos - p; float l = length(e); if (l >= R) return false; vec3 m = l > 0.05f ? e / l : shipFwd() * -1.0f; ship.pos = p + m * (R + 0.05f); float closing = -dot(ship.vel - v, m); bump(m, closing, p, why); hit = true; return true; }; // p is the nearest point of whatever it is, v how fast that is moving
        for (size_t i = 0; i < rocks.size(); i++) { Rock& q = rocks[i]; if (q.gone > 0) continue; vec3 e = ship.pos - q.p; float l = length(e), r = q.r * 0.86f; if (l > r + R) continue; float closing = -dot(ship.vel, l > 0.05f ? e / l : shipFwd() * -1.0f); if (touch(q.p + (l > 0.05f ? e / l : shipFwd() * -1.0f) * std::min(r, l), {}, "You hit an asteroid.")) { if (closing > 14) { q.hp -= closing * 0.9f; if (q.hp <= 0) crackRock(i, 0); } } if (!inSpace) return; }
        for (auto& B : spaceBases) { vec3 p; if (length(ship.pos - B.pos) < 160 && nearestOfBase(B, ship.pos, R, p) && touch(p, {}, "You flew into the base.") && !inSpace) return; }
        for (auto& c : craft) { vec3 e = ship.pos - c.p; if (length(e) > 110 || c.fade < 0.2f) continue; vec3 p = c.p + normalize(e) * std::min(length(e), 3.0f * c.size); if (c.freighter) { vec3 s(-c.d.z, 0, c.d.x), l(dot(e, s), e.y, dot(e, c.d)); l = inBox(l, {-24, -8, -78}, {24, 20, 78}); p = c.p + s * l.x + vec3(0, l.y, 0) + c.d * l.z; } if (touch(p, c.d * c.speed, c.freighter ? "You flew into a freighter." : "You hit another ship.") && !inSpace) return; }
        for (size_t i = 0; i < caps.size(); i++) if (caps[i].target == curSys && (caps[i].state == CA_GUARD || caps[i].state == CA_WORK)) { vec3 q = capShip((int)i), e = ship.pos - q; if (touch(q + normalize(e) * std::min(length(e), 3.0f), {}, "You hit your own captain.") && !inSpace) return; }
        if (sosKind >= 0) { vec3 e = ship.pos - sosP; if (touch(sosP + normalize(e) * std::min(length(e), 9.0f), {}, "You hit the ship you came to help.") && !inSpace) return; }
        for (auto& w : wraiths) { vec3 e = ship.pos - w.p; if (length(e) > 14 + R) continue; float hp = hullHp; if (touch(w.p + normalize(e) * std::min(length(e), 9.0f), w.v, w.kind ? "You rammed a raider." : "You rammed a wraith.")) { if (hullHp < hp) { w.hp -= 26; w.hurt = 0.3f; } w.v = normalize(e) * -70.0f; } if (!inSpace) return; }
        if (hit) return; }
}
float Game::roadAhead(float far, const char** what) const { // how far to the first thing in the way
    vec3 f = shipFwd(), o = ship.pos; float best = far, R = shipSize() + 3; auto see = [&](vec3 c, float r, const char* n) { vec3 e = c - o; float t = dot(e, f); if (t < 0 || t - r > best || length(e - f * t) > r + R) return; best = std::max(0.0f, t - r); if (what) *what = n; };
    for (auto& k : rocks) if (k.gone <= 0) see(k.p, k.r * 0.9f, "Asteroid"); for (auto& c : traffic()) see(c.p, c.freighter ? 34.0f : 3.0f * c.size, c.freighter ? "Freighter" : "Ship"); if (sosKind >= 0) see(sosP, 9, "Ship");
    for (auto& B : spaceBases) { vec3 e = B.pos - o; float t = dot(e, f); if (t < -150 || t > best + 150 || length(e - f * t) > 152) continue; for (float s = std::max(0.0f, t - 155); s < std::min(best, t + 155); s += 5) { vec3 p; if (nearestOfBase(B, o + f * s, R, p)) { best = s; if (what) *what = "Base"; break; } } } return best;
}

// ---- the ground --------------------------------------------------------------------------------------------------------------------------
void Game::hitGround(float depth) { // the autopilot carries you over hills; clipping a cliff or a treetop at speed is another matter
    float v = ship.speed; if (depth < 1.8f || v < 45 || hullCd > 0) return; hullCd = 0.8f; float d = std::min(45.0f, (v - 30) * 0.36f) * HULLS[hull].armour * (foes == 2 ? 1.0f : 0.7f); burst(ship.pos - vec3(0, 1, 0), planet.pal.sub, 26, 9, 0.9f, 0.25f, false, 6); scatter(ship.pos + vec3(0, 0.6f, 0), planet.pal.sub, 10, 7, 0.24f, vec3(0, 3, 0), 1.2f); burst(ship.pos, {1, 0.78f, 0.45f}, 18, 10, 0.5f, 0.14f, true); sfx(S_BREAK, 0.9f, 0.6f); ship.speed *= 0.6f; ship.boost = false; hurtShip(d, "You clipped the ground.");
}

// ---- telling you about it -------------------------------------------------------------------------------------------------------------------
void Game::uiHull(float x, float y) {
    float h = hullHp / 100, on = hullHp < 30 ? 0.65f + 0.35f * sinf(time * 8) : 1; vec4 c = hullHp < 30 ? RED : hullHp < 60 ? AMB : vec4(0.45f, 0.82f, 0.95f, 1); text(x, y, 13, "HULL", DIM); bar(x, y + 18, 130, 9, h, al(c, on)); text(x + 138, y + 13, 14, fmt("%.0f%%", hullHp), hullHp < 30 ? RED : INK); if (hullCd > 0.35f) { float a = (hullCd - 0.35f) * 3; frameBox(x - 6, y - 4, 190, 38, al(RED, sat(a)), 2); }
    if (!inSpace || ship.speed < 30 || dockT > 0) return; const char* what = nullptr; float d = roadAhead(ship.speed * 2.4f, &what); if (heat > 0.05f) { std::string t = "Too close to the star. Turn away"; float w = textW(t, 17) + 30; rect(W / 2 - w / 2, H * 0.30f, w, 28, {0.34f, 0.10f, 0.02f, 0.80f}); text(W / 2, H * 0.30f + 5, 17, t, {1, 0.85f, 0.6f, 1}, 1); return; }
    if (!what) return; std::string t = std::string(what) + " ahead"; float w = textW(t, 17) + 30, a = 0.7f + 0.3f * sinf(time * 14); rect(W / 2 - w / 2, H * 0.30f, w, 28, {0.32f, 0.12f, 0.02f, 0.78f * a}); hudShadow = false; frameBox(W / 2 - w / 2, H * 0.30f, w, 28, al(AMB, 0.9f), 1.5f); hudShadow = true; text(W / 2, H * 0.30f + 5, 17, t, {1, 0.90f, 0.72f, 1}, 1); (void)d;
}
