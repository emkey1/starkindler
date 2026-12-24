// Everything you hear is synthesised here: effects, engine, wind and a generative score.
#include <atomic>
#include <cmath>
#include <cstring>
#include "game.h"

namespace {
struct Ev { Sfx s; float v, p, pan; };
Ev q[128]; std::atomic<uint32_t> qh{0}, qt{0};
struct St { std::atomic<int> biome{0}; std::atomic<float> night{0}, danger{0}, space{0}, jet{0}, engine{0}, vol{0.8f}, music{0.8f}, inside{0}; } st;
struct Voice { bool on = false; Sfx s; float t, dur, v, p, l, r, ph[4], lp; uint32_t rng; };
Voice vo[28];
struct Pad { float f, ph[3], a, target; } pad[4];
struct Bell { float f, t, ph, mph, v, pan; bool on = false; } bell[6];
float dl[4][8192], wetL, wetR; int dp; const int DL[4] = {4801, 5639, 6469, 7411};
float nz(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(int32_t)s * (1.0f / 2147483648.0f); }
float midi(float n) { return 440 * powf(2, (n - 69) / 12); }
uint32_t mr = 12345; float rnd() { return (nz(mr) + 1) * 0.5f; }
float chordT = 0, bellT = 2, sm[8]; int chordI = 0; float beat = 0;
const float DUR[S_COUNT] = {0.07f, 0.24f, 0.12f, 0.07f, 0.16f, 0.26f, 0.14f, 0.03f, 0.55f, 0.12f, 0.16f, 0.9f, 1.3f, 4.2f, 1.9f, 3.0f, 0.3f, 2.2f, 1.6f, 0.45f, 0.5f, 0.4f, 0.22f};
// chords as semitone offsets from a root, one set for calm worlds and one for hostile ones
const int CH[2][4][4] = {{{0, 7, 16, 23}, {-4, 8, 12, 19}, {-7, 5, 12, 21}, {-2, 5, 14, 17}}, {{0, 7, 15, 22}, {-4, 8, 15, 20}, {-5, 7, 14, 19}, {-9, 3, 10, 19}}};
const int PENTA[2][6] = {{0, 2, 4, 7, 9, 14}, {0, 3, 5, 7, 10, 15}};
const float ROOT[BIOME_COUNT] = {50, 48, 53, 43, 45, 52, 47, 51};
float voice(Voice& V, float dt) {
    float t = V.t, d = V.dur, x = t / d, p = V.p, o = 0; auto osc = [&](int i, float f) { V.ph[i] += f * dt; V.ph[i] -= floorf(V.ph[i]); return sinf(V.ph[i] * TAU); }; auto saw = [&](int i, float f) { V.ph[i] += f * dt; V.ph[i] -= floorf(V.ph[i]); return V.ph[i] * 2 - 1; }; auto noise = [&](float k) { V.lp += (nz(V.rng) - V.lp) * k; return V.lp; }; float e = expf(-x * 5);
    switch (V.s) {
        case S_DIG: o = noise(0.35f * p) * e * 1.6f; break; case S_BREAK: o = noise(0.22f * p) * e * 2.2f + osc(0, 120 * p * (1 - x * 0.5f)) * expf(-x * 9) * 0.7f; break;
        case S_PLACE: o = osc(0, 210 * p * (1 - 0.6f * x)) * expf(-x * 6) + noise(0.5f) * expf(-x * 22) * 0.8f; break; case S_STEP: o = noise(0.16f * p) * e * 1.6f; break; case S_JUMP: o = noise(0.1f + 0.2f * x) * sinf(x * PI) * 1.1f; break;
        case S_HURT: o = (saw(0, 290 * p * (1 - 0.6f * x)) * 0.5f + noise(0.4f) * 0.4f) * e; break; case S_PICK: o = osc(0, (x < 0.4f ? 660 : 990) * p) * e * 0.55f; break; case S_CLICK: o = osc(0, 1800) * expf(-x * 7) * 0.35f; break;
        case S_CRAFT: { float a = osc(0, 523 * p + 180 * osc(1, 1470 * p) * e), b = x > 0.25f ? osc(2, 784 * p + 200 * osc(3, 2190 * p) * e) * expf(-(x - 0.25f) * 6) : 0; o = a * e * 0.4f + b * 0.4f; break; }
        case S_LASER: o = (saw(0, 118 * p) * 0.35f + saw(1, 119.7f * p) * 0.35f + noise(0.5f) * 0.25f) * sinf(x * PI); V.lp *= 0.98f; break; case S_TURRET: o = osc(0, 220 * p + 1100 * expf(-x * 7)) * e * 0.6f + noise(0.7f) * expf(-x * 14) * 0.5f; break;
        case S_SCAN: o = osc(0, 380 + 900 * x * x) * sinf(x * PI) * 0.35f + osc(1, 760 + 1800 * x * x) * sinf(x * PI) * 0.12f; break;
        case S_DISCOVER: { static const float N[4] = {0, 4, 7, 12}; int k = std::min(3, (int)(x * 6)); float lt = x * 6 - k; o = osc(0, 587 * powf(2, N[k] / 12) * p + 120 * osc(1, 1760 * p) * expf(-lt * 3)) * expf(-lt * (k == 3 ? 1.2f : 2.6f)) * 0.42f; break; }
        case S_KINDLE: { float a = std::min(1.0f, t * 1.4f) * std::min(1.0f, (d - t) * 0.7f); o = (saw(0, 73.4f) + saw(1, 110.3f) + osc(2, 220 + 1.5f * sinf(t * 5)) * 1.6f + osc(3, 329.6f + 220 * x) * 1.2f) * 0.20f * a; V.lp += (o - V.lp) * (0.02f + 0.2f * x); o = V.lp * 1.7f; break; }
        case S_ALARM: { float g = fmodf(t, 0.95f) < 0.55f ? 1.0f : 0; V.lp += ((saw(0, 98) + saw(1, 98.8f) + saw(2, 146.8f) * 0.7f) * 0.35f * g - V.lp) * 0.08f; o = V.lp * 1.6f; break; }
        case S_WARP: o = (noise(0.02f + 0.35f * x * x) * 1.6f + osc(0, 60 + 700 * x * x * x) * 0.5f) * sinf(std::min(1.0f, x * 1.1f) * PI); break; case S_LAND: o = osc(0, 95 * (1 - 0.5f * x)) * e + noise(0.12f) * e * 1.2f; break;
        case S_LAUNCH: o = noise(0.05f + 0.05f * x) * sinf(powf(x, 0.5f) * PI) * 3.0f * p + osc(0, 48 + 40 * x) * sinf(x * PI) * 0.4f; break; case S_DEATH: o = (saw(0, 160 * (1 - 0.7f * x)) + saw(1, 107 * (1 - 0.7f * x))) * 0.3f * (1 - x); V.lp += (o - V.lp) * 0.1f; o = V.lp * 1.4f; break;
        case S_GROWL: o = osc(0, 78 * p + 60 * osc(1, 31 * p)) * sinf(x * PI) * 0.8f + noise(0.12f) * sinf(x * PI) * 0.9f; break; case S_CHIRP: { float g = fmodf(x * 3, 1.0f); o = osc(0, 900 * p + 500 * p * sinf(g * PI) + 90 * osc(1, 60)) * sinf(g * PI) * (1 - x) * 0.4f; break; }
        case S_SPLASH: o = noise(0.3f * (1 - x) + 0.03f) * e * 2; break; case S_DENY: o = saw(0, x < 0.45f ? 160 : 118) * (fmodf(x, 0.5f) < 0.36f ? 0.28f : 0); break; default: break;
    }
    return o * V.v;
}
}
void sfx(Sfx s, float v, float p, float pan) { uint32_t h = qh.load(std::memory_order_relaxed); if (h - qt.load(std::memory_order_acquire) >= 127) return; q[h & 127] = {s, v, p, pan}; qh.store(h + 1, std::memory_order_release); }
void audioState(int b, float n, float d, float s, float j, float e, float v, float m, float in) { st.biome = b; st.inside = in; st.night = n; st.danger = d; st.space = s; st.jet = j; st.engine = e; st.vol = v; st.music = m; }
void audioMix(float* out, int frames, int rate) {
    float dt = 1.0f / rate; uint32_t t = qt.load(std::memory_order_relaxed), h = qh.load(std::memory_order_acquire);
    while (t != h) { Ev& e = q[t & 127]; int best = 0; float bt = -1; for (int i = 0; i < 28; i++) { if (!vo[i].on) { best = i; break; } if (vo[i].t / vo[i].dur > bt) { bt = vo[i].t / vo[i].dur; best = i; } } Voice& V = vo[best]; V = Voice(); V.on = true; V.s = e.s; V.t = 0; V.dur = DUR[e.s]; V.v = e.v * 0.55f; V.p = e.p; V.l = sqrtf(0.5f - e.pan * 0.4f); V.r = sqrtf(0.5f + e.pan * 0.4f); memset(V.ph, 0, sizeof V.ph); V.lp = 0; V.rng = 777 + t * 7919; t++; } qt.store(t, std::memory_order_release);
    float tg[8] = {st.night, st.danger, st.space, st.jet, st.engine, st.vol, st.inside, st.music}; static float vent = 0, vent2 = 0, hum = 0, hum2 = 0; int biome = st.biome; static float wl = 0, wr = 0, jl = 0, el = 0, eph = 0, eph2 = 0, wmod = 0, plp = 0; static uint32_t nr = 99;
    for (int i = 0; i < frames; i++) {
        for (int k = 0; k < 8; k++) sm[k] += (tg[k] - sm[k]) * dt * 2.2f; float night = sm[0], danger = sm[1], space = sm[2]; int mood = (night > 0.6f || danger > 0.3f || biome == VOLCANIC || biome == TOXIC) ? 1 : 0;
        chordT -= dt; if (chordT <= 0) { chordT = 9.5f; chordI = (chordI + 1 + (rnd() > 0.7f)) & 3; float root = ROOT[biome] - (space > 0.5f ? 5 : 0); for (int k = 0; k < 4; k++) pad[k].target = midi(root + CH[mood][chordI][k]); }
        bellT -= dt; if (bellT <= 0) { bellT = 1.1f + rnd() * (space > 0.5f ? 5.5f : 3.6f); if (danger < 0.5f) for (auto& b : bell) if (!b.on) { b.on = true; b.t = 0; b.ph = b.mph = 0; b.f = midi(ROOT[biome] + 24 + PENTA[mood][(int)(rnd() * 5.99f)] + (rnd() > 0.7f ? 12 : 0)); b.v = 0.05f + 0.05f * rnd(); b.pan = rnd() * 1.4f - 0.7f; break; } }
        float P = 0; for (int k = 0; k < 4; k++) { Pad& p = pad[k]; if (p.f < 10) p.f = p.target; if (fabsf(p.f - p.target) > 0.5f) { p.a -= dt * 0.55f; if (p.a <= 0) { p.a = 0; p.f = p.target; } } else p.a = std::min(1.0f, p.a + dt * 0.35f); for (int j = 0; j < 3; j++) { p.ph[j] += p.f * (1 + (j - 1) * 0.0031f) * dt; p.ph[j] -= floorf(p.ph[j]); float x = p.ph[j]; P += (fabsf(x * 4 - 2) - 1) * p.a * (k == 0 ? 0.05f : 0.034f); } } plp += (P - plp) * (0.045f + 0.05f * (1 - night)); float L = plp, R = plp, send = plp * 0.5f; // the score first, at its own volume
        for (auto& b : bell) if (b.on) { b.t += dt; b.mph += b.f * 3.01f * dt; b.ph += (b.f + b.f * 1.4f * sinf(b.mph * TAU) * expf(-b.t * 5)) * dt; b.ph -= floorf(b.ph); b.mph -= floorf(b.mph); float o = sinf(b.ph * TAU) * expf(-b.t * 1.9f) * b.v; L += o * (0.7f - b.pan * 0.5f); R += o * (0.7f + b.pan * 0.5f); send += o * 0.9f; if (b.t > 3.5f) b.on = false; }
        if (danger > 0.05f) { beat += dt * (1.3f + danger); beat -= floorf(beat); float x = beat < 0.5f ? beat : beat - 0.28f; if (beat < 0.28f || (beat > 0.28f && beat < 0.6f)) { float k = beat < 0.28f ? beat : beat - 0.28f; float o = sinf(k * 0.55f * TAU * (62 - 60 * k)) * expf(-k * 13) * danger * 0.42f; L += o; R += o; } (void)x; }
        float ML = L * sm[7], MR = R * sm[7]; send *= sm[7]; L = R = 0; float out2 = 0; // then the world: wind, machines, engines and every effect
        wmod += dt * 0.11f; float w = (0.5f + 0.5f * sinf(wmod * TAU)) * 0.6f + 0.4f, wv = (1 - space) * (1 - sm[6]) * (biome == BARREN ? 0.0f : biome == FROZEN || biome == ARID ? 0.055f : 0.026f); wl += (nz(nr) - wl) * 0.018f; wr += (nz(nr) - wr) * 0.018f; L += wl * w * wv * 9; R += wr * w * wv * 9;
        if (sm[6] > 0.01f) { vent += (nz(nr) - vent) * 0.03f; vent2 += (vent - vent2) * 0.03f; hum += 55 * dt; hum -= floorf(hum); hum2 += 82.6f * dt; hum2 -= floorf(hum2); float o = (vent2 * 0.75f + (sinf(hum * TAU) * 0.020f + sinf(hum2 * TAU) * 0.012f) * (0.8f + 0.2f * sinf(wmod * TAU * 1.7f))) * sm[6]; L += o; R += o; } // air handlers and a low hum aboard a base
        jl += (nz(nr) - jl) * 0.12f; L += jl * sm[3] * 0.30f; R += jl * sm[3] * 0.30f; if (sm[4] > 0.01f) { eph += (38 + 46 * sm[4]) * dt; eph -= floorf(eph); eph2 += (57.3f + 70 * sm[4]) * dt; eph2 -= floorf(eph2); el += ((eph * 2 - 1) * 0.5f + (eph2 * 2 - 1) * 0.35f + nz(nr) * 0.5f - el) * 0.05f; L += el * sm[4] * 0.26f; R += el * sm[4] * 0.26f; }
        for (auto& V : vo) if (V.on) { float o = voice(V, dt); V.t += dt; if (V.t >= V.dur) V.on = false; L += o * V.l; R += o * V.r; if (V.s == S_DISCOVER || V.s == S_KINDLE || V.s == S_SCAN || V.s == S_CRAFT || V.s == S_WARP || V.s == S_CHIRP) out2 += o * 0.45f; } L = L * sm[5] + ML; R = R * sm[5] + MR; send += out2 * sm[5];
        float d[4]; for (int k = 0; k < 4; k++) d[k] = dl[k][(dp - DL[k] + 8192 * 2) & 8191]; float s = (d[0] + d[1] + d[2] + d[3]) * 0.5f; for (int k = 0; k < 4; k++) dl[k][dp & 8191] = send * 0.6f + (d[k] - s) * 0.80f; dp = (dp + 1) & 8191; wetL += ((d[0] + d[2]) - wetL) * 0.35f; wetR += ((d[1] + d[3]) - wetR) * 0.35f; L += wetL * 0.42f; R += wetR * 0.42f;
        out[i * 2] = tanhf(L * 1.25f); out[i * 2 + 1] = tanhf(R * 1.25f);
    }
}
