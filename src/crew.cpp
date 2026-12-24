// Getting about inside a space base: where there is room to walk, routes around things, and the crew and cargo drones that use them.
#include <algorithm>
#include <queue>
#include "game.h"

static float flat(vec3 a, vec3 b) { return hypotf(a.x - b.x, a.z - b.z); }

// ---- the floor map --------------------------------------------------------------------------------------------------------------------------
void FloorMap::addHull(const Hull& h) { // the same outline the model has: a long body, and wings behind the middle
    mat4 m = rotY(h.turn); vec3 u = m.dir({1, 0, 0}), v = m.dir({0, 0, 1}); slabs.push_back({h.at + v * -0.85f, u, v, 0.95f, 4.15f, 2.3f}); slabs.push_back({h.at + v * 0.6f, u, v, 3.95f, 1.5f, 1.75f});
}
bool FloorMap::clear(vec3 p, float r) const { // is a circle of this size on the floor free of blocks, ships and anybody standing still?
    float x = p.x - X0, z = p.z - Z0;
    for (int bz = (int)floorf(z - r); bz <= (int)floorf(z + r); bz++) for (int bx = (int)floorf(x - r); bx <= (int)floorf(x + r); bx++) {
        if (bx < 0 || bz < 0 || bx >= BW || bz >= BH) return false; if (!solid[(size_t)(bz * BW + bx)]) continue;
        float dx = std::max({(float)bx - x, 0.0f, x - (float)(bx + 1)}), dz = std::max({(float)bz - z, 0.0f, z - (float)(bz + 1)}); if (dx * dx + dz * dz < r * r) return false;
    }
    for (auto& s : slabs) { vec3 e = p - s.c; e.y = 0; float du = std::max(fabsf(dot(e, s.u)) - s.hu, 0.0f), dv = std::max(fabsf(dot(e, s.v)) - s.hv, 0.0f); if (du * du + dv * dv < r * r) return false; }
    for (auto& q : posts) if (flat(p, q) < r + 0.32f) return false;
    return true;
}
void FloorMap::build(vec3 hub) { // only floor that can be reached from the hub counts, so any two places on the map have a way between them
    const int N = W * H; std::vector<uint8_t> room((size_t)N); for (int c = 0; c < N; c++) room[(size_t)c] = clear(mid(c), 0.55f); open.assign((size_t)N, 0); tight.assign((size_t)N, 0);
    std::vector<int> todo{cell(hub)}; if (room[(size_t)todo[0]]) open[(size_t)todo[0]] = 1; else todo.clear();
    while (!todo.empty()) { int c = todo.back(); todo.pop_back(); for (int k = 0; k < 4; k++) { int x = c % W + (k == 0) - (k == 1), z = c / W + (k == 2) - (k == 3); if (x < 0 || z < 0 || x >= W || z >= H) continue; int n = z * W + x; if (room[(size_t)n] && !open[(size_t)n]) { open[(size_t)n] = 1; todo.push_back(n); } } }
    for (int z = 1; z < H - 1; z++) for (int x = 1; x < W - 1; x++) for (int k = 0; k < 9; k++) if (!open[(size_t)((z + k / 3 - 1) * W + x + k % 3 - 1)]) tight[(size_t)(z * W + x)] = 1;
}
vec3 FloorMap::nearest(vec3 p) const { float best = 1e9f; vec3 q = p; for (int c = 0; c < W * H; c++) if (open[(size_t)c]) { float d = flat(p, mid(c)); if (d < best) { best = d; q = mid(c); } } return q; }
std::vector<vec3> FloorMap::route(vec3 a, vec3 b, const std::vector<Berth>& avoid) const { // shortest way from a to b that keeps clear of everything; as near as it can get if somebody is standing on b
    std::vector<float> keep; for (auto& q : avoid) keep.push_back(std::min(q.r, flat(a, q.p)) - 0.02f); // from inside that distance, any step away is allowed
    auto apart = [&](vec3 p) { for (size_t i = 0; i < avoid.size(); i++) if (flat(p, avoid[i].p) < keep[i]) return false; return true; };
    const int N = W * H; int s = cell(a), g = cell(nearest(b)); if (!open[(size_t)s]) s = cell(nearest(a)); vec3 goal = mid(g);
    std::vector<float> cost((size_t)N, 1e9f); std::vector<int> from((size_t)N, -1); std::vector<uint8_t> done((size_t)N, 0); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> next;
    cost[(size_t)s] = 0; next.push({flat(mid(s), goal), s}); int best = s; float bestLeft = flat(mid(s), goal);
    while (!next.empty()) {
        int c = next.top().second; next.pop(); if (done[(size_t)c]) continue; done[(size_t)c] = 1; float left = flat(mid(c), goal); if (left < bestLeft) { bestLeft = left; best = c; } if (c == g) break; int x = c % W, z = c / W;
        for (int k = 0; k < 9; k++) {
            int dx = k % 3 - 1, dz = k / 3 - 1, X = x + dx, Z = z + dz; if ((!dx && !dz) || X < 0 || Z < 0 || X >= W || Z >= H) continue; int n = Z * W + X; if (done[(size_t)n] || !open[(size_t)n] || (dx && dz && (!open[(size_t)(z * W + X)] || !open[(size_t)(Z * W + x)])) || !apart(mid(n))) continue;
            float w = cost[(size_t)c] + (dx && dz ? 0.7071f : 0.5f) * (tight[(size_t)n] ? 1.5f : 1.0f); if (w < cost[(size_t)n]) { cost[(size_t)n] = w; from[(size_t)n] = c; next.push({w + flat(mid(n), goal), n}); }
        }
    }
    std::vector<vec3> P; for (int c = best; c != -1; c = from[(size_t)c]) P.push_back(mid(c)); std::reverse(P.begin(), P.end()); if (P.size() < 2) return {};
    if (clear(a, 0.5f)) P[0] = a; else P.insert(P.begin(), a);
    auto sees = [&](vec3 p, vec3 q) { float l = flat(p, q); int n = std::max(1, (int)(l * 10)); for (int i = 1; i <= n; i++) if (!open[(size_t)cell(lerp(p, q, (float)i / n))]) return false; for (int i = 1; i <= n; i++) { vec3 t = lerp(p, q, (float)i / n); if (!clear(t, 0.5f) || !apart(t)) return false; } return true; };
    std::vector<vec3> way; for (size_t i = 0; i + 1 < P.size();) { size_t j = P.size() - 1; while (j > i + 1 && !sees(P[i], P[j])) j--; way.push_back(P[j]); i = j; } return way; // pulled tight, so they walk in straight lines and not along the grid
}

// ---- the crew and the cargo drones ----------------------------------------------------------------------------------------------------------
void Game::stepFolk(float dt) {
    if (!docked() || planet.floor.open.empty()) return; auto& F = planet.folk; const FloorMap& M = planet.floor;
    for (size_t i = 0; i < F.size(); i++) {
        Person& f = F[i]; if (f.speed <= 0) continue; bool drone = (f.look & 15) >= 8;
        if (!f.begun) { // somewhere along the way when you walk in, not lined up at the start
            f.begun = true; f.way = M.route(f.p, f.b, {}); f.leg = 0; float all = 0; vec3 o = f.p; for (auto& q : f.way) { all += flat(o, q); o = q; } float go = all * h01(hash3((int)planet.seed, (int)i, (int)(playTime * 7), 0x5E7)); vec3 p = f.p; size_t leg = 0;
            while (leg < f.way.size() && go > 0) { float l = flat(p, f.way[leg]); if (l > go) { p = lerp(p, f.way[leg], go / l); go = 0; } else { go -= l; p = f.way[leg++]; } } bool room = flat(p, pl.pos) > 2.5f; for (size_t j = 0; j < F.size(); j++) if (j != i && F[j].speed > 0 && flat(p, F[j].p) < 1.5f) room = false; if (room) { f.p = p; f.leg = leg; } if (f.leg < f.way.size()) { vec3 d = f.way[f.leg] - f.p; f.yaw = atan2f(d.x, -d.z); }
        }
        f.beep -= dt; if (f.wait > 0) { f.wait -= dt; f.pace = 0; continue; }
        vec3 goal = f.home ? f.a : f.b; if (f.leg >= f.way.size()) { if (flat(f.p, goal) < 1.2f) { f.home = !f.home; goal = f.home ? f.a : f.b; } f.way = M.route(f.p, goal, {}); f.leg = 0; if (f.way.empty()) { f.wait = 1; continue; } }
        vec3 to = f.way[f.leg] - f.p; to.y = 0; float l = length(to); if (l < 0.05f) { if (++f.leg >= f.way.size()) f.wait = drone ? 1.4f : 2.2f; continue; } vec3 d = to / l;
        // would the next step or two bring them up against somebody?
        std::vector<Berth> others; bool held = false, mine = true, you = false; auto meet = [&](vec3 q, bool giveWay, float room = 0.95f) { others.push_back({q, room}); float now = flat(f.p, q); for (float s : {0.2f, 0.5f}) { float then = flat(f.p + d * std::min(s, l), q); if (then < room - 0.1f && then < now - 0.01f) { held = true; if (!giveWay) mine = false; return; } } };
        if (fabsf(pl.pos.y - f.p.y) < 1.8f) meet(pl.pos, true, 1.2f); you = held; for (auto& m : mobs) if (!m.dead && fabsf(m.pos.y - f.p.y) < 1.5f) meet(m.pos, true); for (size_t j = 0; j < F.size(); j++) if (j != i && F[j].speed > 0) meet(F[j].p, j < i);
        float turn = remainderf(atan2f(d.x, -d.z) - f.yaw, TAU); f.yaw += clampf(turn, -5 * dt, 5 * dt); f.pace = damp(f.pace, held ? 0.0f : sat(1.3f - fabsf(turn) * 0.8f), held ? 14 : 6, dt); if (held) { // wait a moment, then go around; of two that meet, only one steps aside
            if (you && drone && f.beep <= 0) { f.beep = 9; sfx(S_CHIRP, 0.25f, 1.9f); } f.held += dt; f.jam += dt; if (f.held > (mine ? 0.45f : 2.5f)) { f.held = 0; auto w = M.route(f.p, goal, others); if (!w.empty()) { f.way = w; f.leg = 0; } }
            if (f.jam > (you ? 9 : 6)) { f.jam = 0; f.home = !f.home; f.way.clear(); f.leg = 0; } if (f.pace < 0.05f) continue; // no way past each other: turn back
        } else { f.held = 0; f.jam = std::max(0.0f, f.jam - dt); }
        f.p += d * std::min(l, f.speed * f.pace * dt); f.p.y = 41;
    }
}
void Game::keepOut(vec3& p, float dt) const { // parked ships and people are solid to you as well: ease out sideways, unless a wall is in the way
    auto shove = [&](vec3 by) { float l = length(by), most = 12 * dt; vec3 q = p + (l > most ? by * (most / l) : by); if (!collide(q, 0.3f, 1.78f)) p = q; }; float up = p.y - 41; if (up < -0.5f) return;
    for (auto& s : planet.floor.slabs) { if (up > s.top) continue; vec3 e = p - s.c; float u = dot(e, s.u), v = dot(e, s.v), du = s.hu + 0.3f - fabsf(u), dv = s.hv + 0.3f - fabsf(v); if (du <= 0 || dv <= 0) continue; if (du < dv) shove(s.u * (u < 0 ? -du : du)); else shove(s.v * (v < 0 ? -dv : dv)); }
    if (up < 1.6f) for (auto& f : planet.folk) { float l = flat(p, f.p); if (l < 0.58f && l > 0.001f) shove(vec3(p.x - f.p.x, 0, p.z - f.p.z) * ((0.58f - l) / l)); }
}
