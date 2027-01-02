// What is left of things: the pieces of a broken block, and creatures that fall when they are beaten. All of it is only there to be
// looked at. The rules never see it, it is never saved, and its dice are its own, so worlds and journeys come out the same.
#include "game.h"

static Rng dice(4711); static int bursts = 0;
void Game::scatter(vec3 at, vec3 c, int n, float sp, float size, vec3 push, float spread) { // n pieces of one thing, that fly up and apart; the newest are the ones worth seeing, so the oldest make room
    bursts++; if ((int)chips.size() + n > CHIP_MAX) chips.erase(chips.begin(), chips.begin() + std::min((int)chips.size(), (int)chips.size() + n - CHIP_MAX));
    for (int i = 0; i < n; i++) { Chip k; vec3 d(dice.f(-1, 1), dice.f(-1, 1), dice.f(-1, 1)); k.p = at + d * spread; k.v = push + normalize(vec3(d.x, dice.f(inSpace ? -1.0f : 0.3f, 1), d.z)) * (sp * dice.f(0.45f, 1)); k.c = c * dice.f(0.82f, 1.12f); k.size = size * dice.f(0.65f, 1.15f); k.life = dice.f(2.6f, 4.2f); k.turn = {dice.f(0, TAU), dice.f(0, TAU), dice.f(0, TAU)}; k.spin = {dice.f(-11, 11), dice.f(-7, 7), dice.f(-11, 11)}; k.of = bursts; chips.push_back(k); }
}
void Game::scatterBlock(ivec3 q, uint8_t b) { // each piece in a colour of the block's own picture
    const BlockDef& B = BLOCKS[b]; const bool plant = isPlant(b); const int n = plant ? 3 : 7; vec3 c(q.x + 0.5f, q.y + 0.5f, q.z + 0.5f);
    for (int i = 0; i < n; i++) { const uint8_t* t = nullptr; for (int tries = 0; tries < 12; tries++) { t = &ren.tex[((size_t)(i % 4 == 3 ? B.top : B.side) * TEXN * TEXN + dice.u() % (TEXN * TEXN)) * 4]; if (t[3] > 127 || B.side == TX_COUNT) break; } vec3 k(t[0] / 255.0f, t[1] / 255.0f, t[2] / 255.0f); scatter(c, k, 1, plant ? 1.8f : 4.4f, plant ? 0.045f : 0.095f, vec3(0), 0.28f); chips.back().of = bursts - i; }
}
void Game::stepChips(float dt) {
    const float g = inSpace ? 0.0f : 14.0f; auto full = [&](vec3 p) { return !inSpace && world.solid((int)floorf(p.x), (int)floorf(p.y), (int)floorf(p.z)); };
    for (auto& k : chips) {
        k.life -= dt; const float h = k.size * 0.5f; if (k.rest) { if (full(k.p - vec3(0, h + 0.05f, 0))) continue; k.rest = false; } // what it lay on may have been dug away
        if (full(k.p)) { k.life = std::min(k.life, 0.2f); k.v = {}; continue; } // somebody has built on top of it
        const bool wet = !inSpace && world.get((int)floorf(k.p.x), (int)floorf(k.p.y), (int)floorf(k.p.z)) == B_WATER; if (wet) { k.v = damp(k.v, vec3(0, -0.8f, 0), 4, dt); k.spin = k.spin * expf(-2 * dt); } else k.v.y -= g * dt;
        bool ground = false; for (int a = 0; a < 3; a++) { float& v = (&k.v.x)[a]; const float d = v * dt; if (d == 0) continue; vec3 to = k.p; (&to.x)[a] += d + (d > 0 ? h : -h); if (!full(to)) { (&k.p.x)[a] += d; continue; }
            if (a == 1 && d < 0) { ground = true; k.p.y = floorf(to.y) + 1 + h; } v *= -0.38f; for (int o = 0; o < 3; o++) if (o != a) (&k.v.x)[o] *= 0.72f; k.spin = k.spin * 0.6f; }
        if (ground && fabsf(k.v.y) < 0.9f) { k.v.y = 0; k.spin = {}; k.v.x *= 0.5f; k.v.z *= 0.5f; k.flat = true; if (hypotf(k.v.x, k.v.z) < 0.15f) { k.rest = true; k.v = {}; } }
        k.turn += k.spin * dt; if (!inSpace) { k.p.x = wrapf(k.p.x); k.p.z = wrapf(k.p.z); }
    }
    for (auto& k : chips) if (k.flat) for (int a = 0; a < 3; a += 2) { float& t = (&k.turn.x)[a]; t = damp(t, roundf(t / (PI / 2)) * (PI / 2), 16, dt); } // it settles on one of its sides
    std::erase_if(chips, [](const Chip& k) { return k.life <= 0 || k.p.y < -8; });
}
void Game::drawChips(Scene& s) {
    ModelBatch& b = s.models; int of = -1; vec3 o; for (auto& k : chips) {
        vec3 q = k.p - s.cam; if (!inSpace) { q.x = wrapd(q.x); q.z = wrapd(q.z); } if (length(q) > (inSpace ? 900.0f : 60.0f)) continue; if (k.of != of) { of = k.of; o = q; b.begin(translate(o), inSpace ? 1 : skyAt(k.p + vec3(0, 0.4f, 0)), 0); }
        float h = k.size * 0.5f * sat(k.life / 0.45f); b.box(translate(q - o) * rotY(k.turn.y) * rotX(k.turn.x) * rotZ(k.turn.z), vec3(-h), vec3(h), k.c);
    }
}

// ---- creatures that fall ------------------------------------------------------------------------------------------------------------
constexpr float FALL_TIME = 1.05f;
void Game::fallDown(const Mob& m) { if (fallen.size() >= 24) fallen.erase(fallen.begin()); Fallen f; f.m = m; f.m.hurt = 0; f.m.think = 0; f.m.vel = m.vel * 0.35f; f.side = dice.chance(0.5f) ? 1.0f : -1.0f; fallen.push_back(f); }
void Game::stepFallen2(float dt) {
    for (auto& f : fallen) { f.t += dt; Mob& m = f.m; const float bs = m.kind == M_FAUNA ? 0.32f * m.size : m.kind == M_BRUTE ? 0.62f : 0.36f; m.vel.x = damp(m.vel.x, 0, 4, dt); m.vel.z = damp(m.vel.z, 0, 4, dt); m.vel.y -= 14 * dt; moveBox(m.pos, m.vel, bs, 0.8f * std::min(m.size, 1.2f), dt, m.ground, false);
        if (f.t < FALL_TIME) continue; const bool shade = m.kind != M_FAUNA; const vec3 A = shade ? vec3(0.24f, 0.15f, 0.40f) : spec(m).a, B = shade ? vec3(0.36f, 0.22f, 0.58f) : spec(m).b; vec3 at = m.pos + vec3(cosf(m.yaw), 0, sinf(m.yaw)) * (f.side * 0.5f * m.size) + vec3(0, 0.25f * m.size + 0.1f, 0); const float z = clampf(0.13f * m.size, 0.07f, 0.24f);
        scatter(at, A, 5, 2.4f, z, vec3(0), 0.22f * m.size); scatter(at, B, 4, 2.4f, z * 0.8f, vec3(0), 0.22f * m.size); burst(at, shade ? vec3(0.5f, 0.3f, 0.8f) : A, 14, 3, 0.7f, 0.12f, shade); }
    std::erase_if(fallen, [](const Fallen& f) { return f.t >= FALL_TIME; });
}
void Game::drawFallen(Scene& s) { // drawn as it was in life, then turned over the side it falls on
    ModelBatch& b = s.models; for (auto& f : fallen) { const Mob& m = f.m; vec3 q(wrapd(m.pos.x - s.cam.x), m.pos.y - s.cam.y, wrapd(m.pos.z - s.cam.z)); if (length(q) > MOB_SIGHT) continue; b.gone = leaving(length(q), MOB_SIGHT);
        size_t from = b.d.size(); const float sky = skyAt(m.pos + vec3(0, 1, 0)); if (m.kind == M_FAUNA) addFauna(b, m, q, sky); else addShade(b, m, q, sky);
        const float k = sat(f.t / 0.62f), a = f.side * -1.48f * (k * k * (k < 1 ? 1.0f : 1.0f)), wide = 0.26f * m.size * f.side; mat4 over = translate(q) * rotY(-m.yaw) * translate({wide, 0, 0}) * rotZ(a) * translate({-wide, 0, 0}) * rotY(m.yaw) * translate(q * -1.0f); for (size_t i = from; i < b.d.size(); i++) b.d[i].u.model = over * b.d[i].u.model;
        patch(s, m.pos, m.yaw, 0.55f * m.size, 0.55f * m.size); } b.gone = 0;
}

// ---- the soft dark patch under whatever stands or hovers -----------------------------------------------------------------------------
void Game::patch(Scene& s, vec3 at, float yaw, float rx, float rz, float reach) { // drawn block by block, so that it lies on the ground and never hangs over an edge
    vec3 q(wrapd(at.x - s.cam.x), at.y - s.cam.y, wrapd(at.z - s.cam.z)); const float far = length(q), near = 1 - smooth(28, 46, far); if (near <= 0) return;
    const int ax = (int)floorf(at.x), az = (int)floorf(at.z); int y = (int)floorf(at.y + 0.3f); const int low = y - (int)ceilf(reach) - 1; if (world.solid(ax, y, az)) return; while (y > low && y > 1 && !world.solid(ax, y - 1, az)) y--; const float high = std::max(0.0f, at.y - (float)y); if (y <= low || high > reach) return;
    const float up = 1 - high / reach, grow = 1 + 0.5f * high / reach, dark = 0.92f * up * near * (1 - 0.35f * daylight() * (world.lightAt(ax, y, az) ? 1.0f : 0.0f)); rx *= grow; rz *= grow; const float r = std::max(rx, rz), cs = cosf(yaw), sn = sinf(yaw), lift = 0.012f + 0.0018f * far; const uint8_t a = (uint8_t)(sat(dark) * 255);
    for (int z = (int)floorf(at.z - r); z <= (int)floorf(at.z + r); z++) for (int x = (int)floorf(at.x - r); x <= (int)floorf(at.x + r); x++) { if (world.solid(x, y, z) || !world.solid(x, y - 1, z) || world.get(x, y, z) == B_WATER) continue;
        static const int C[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}}; for (auto& c : C) { float dx = (float)(x + c[0]) - at.x, dz = (float)(z + c[1]) - at.z, u = (dx * cs + dz * sn) / rx, v = (dz * cs - dx * sn) / rz; s.shade.push_back({q.x + dx, (float)y - s.cam.y + lift, q.z + dz, u * 0.5f + 0.5f, v * 0.5f + 0.5f, 0, 0, 0, a}); } }
}
