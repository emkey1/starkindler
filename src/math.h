// Small vector/matrix library. Right-handed, column-major, clip-space z in [0,1].
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstring>

struct vec2 { float x = 0, y = 0; };
struct vec3 {
    float x = 0, y = 0, z = 0;
    vec3() = default;
    constexpr vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    explicit constexpr vec3(float a) : x(a), y(a), z(a) {}
    vec3 operator+(vec3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    vec3 operator-(vec3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    vec3 operator*(vec3 b) const { return {x * b.x, y * b.y, z * b.z}; }
    vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    vec3 operator-() const { return {-x, -y, -z}; }
    vec3& operator+=(vec3 b) { x += b.x; y += b.y; z += b.z; return *this; }
    vec3& operator-=(vec3 b) { x -= b.x; y -= b.y; z -= b.z; return *this; }
    vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};
struct vec4 {
    float x = 0, y = 0, z = 0, w = 0;
    vec4() = default;
    constexpr vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    constexpr vec4(vec3 v, float d) : x(v.x), y(v.y), z(v.z), w(d) {}
};
struct ivec3 { int x = 0, y = 0, z = 0; bool operator==(const ivec3& o) const { return x == o.x && y == o.y && z == o.z; } };

inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(vec3 a) { return std::sqrt(dot(a, a)); }
inline vec3 normalize(vec3 a) { float l = length(a); return l > 1e-8f ? a / l : vec3(0, 1, 0); }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clampf(x, 0, 1); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float approach(float a, float b, float d) { return a < b ? std::min(a + d, b) : std::max(a - d, b); }
inline float damp(float a, float b, float k, float dt) { return b + (a - b) * std::exp(-k * dt); }
inline vec3 damp(vec3 a, vec3 b, float k, float dt) { return b + (a - b) * std::exp(-k * dt); }
constexpr float PI = 3.14159265f, TAU = 6.2831853f;

struct mat4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    mat4 operator*(const mat4& b) const {
        mat4 r;
        for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) {
            float s = 0; for (int k = 0; k < 4; k++) s += m[k * 4 + i] * b.m[c * 4 + k];
            r.m[c * 4 + i] = s;
        }
        return r;
    }
    vec4 mul(vec4 v) const {
        return {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * v.w, m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * v.w,
                m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * v.w, m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * v.w};
    }
    vec3 point(vec3 v) const { vec4 r = mul({v, 1}); return {r.x, r.y, r.z}; }
    vec3 dir(vec3 v) const { vec4 r = mul({v, 0}); return {r.x, r.y, r.z}; }
};
inline mat4 translate(vec3 t) { mat4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
inline mat4 scale(vec3 s) { mat4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
inline mat4 rotX(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
inline mat4 rotY(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
inline mat4 rotZ(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
inline mat4 basis(vec3 x, vec3 y, vec3 z) { mat4 r; r.m[0] = x.x; r.m[1] = x.y; r.m[2] = x.z; r.m[4] = y.x; r.m[5] = y.y; r.m[6] = y.z; r.m[8] = z.x; r.m[9] = z.y; r.m[10] = z.z; return r; }
inline mat4 perspective(float fovy, float aspect, float zn, float zf) {
    mat4 r; float f = 1 / tanf(fovy / 2);
    r.m[0] = f / aspect; r.m[5] = f; r.m[10] = zf / (zn - zf); r.m[11] = -1; r.m[14] = zn * zf / (zn - zf); r.m[15] = 0; return r;
}
inline mat4 ortho(float w, float h, float zn, float zf) { mat4 r; r.m[0] = 2 / w; r.m[5] = 2 / h; r.m[10] = 1 / (zn - zf); r.m[14] = zn / (zn - zf); return r; }
inline mat4 viewDir(vec3 fwd, vec3 up) { // camera at the origin
    vec3 f = normalize(fwd), s = normalize(cross(f, up)), u = cross(s, f);
    mat4 r; r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z; r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z; r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; return r;
}
inline mat4 inverse(const mat4& a) {
    const float* m = a.m; float inv[16];
    inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
    inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
    inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
    inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
    inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
    inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
    inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
    inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
    inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
    inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
    inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
    inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
    inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
    inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
    inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
    inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
    float d = m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12]; mat4 r; d = d != 0 ? 1/d : 0;
    for (int i = 0; i < 16; i++) r.m[i] = inv[i]*d; return r;
}
struct Frustum {
    vec4 p[6];
    explicit Frustum(const mat4& vp) {
        auto row = [&](int i) { return vec4(vp.m[i], vp.m[4 + i], vp.m[8 + i], vp.m[12 + i]); };
        vec4 a = row(0), b = row(1), c = row(2), d = row(3);
        auto add = [](vec4 u, vec4 v, float s) { return vec4(u.x + v.x * s, u.y + v.y * s, u.z + v.z * s, u.w + v.w * s); };
        p[0] = add(d, a, 1); p[1] = add(d, a, -1); p[2] = add(d, b, 1); p[3] = add(d, b, -1); p[4] = c; p[5] = add(d, c, -1);
    }
    bool box(vec3 lo, vec3 hi) const {
        for (auto& q : p) if (q.x * (q.x > 0 ? hi.x : lo.x) + q.y * (q.y > 0 ? hi.y : lo.y) + q.z * (q.z > 0 ? hi.z : lo.z) + q.w < 0) return false;
        return true;
    }
};

// ---- hashing, random numbers and tileable noise -------------------------------------------
inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline uint32_t hash2(int a, int b, uint32_t s) { return hash32((uint32_t)a * 0x9E3779B1u ^ hash32((uint32_t)b * 0x85EBCA77u ^ s)); }
inline uint32_t hash3(int a, int b, int c, uint32_t s) { return hash32((uint32_t)a * 0x9E3779B1u ^ hash32((uint32_t)b * 0x85EBCA77u ^ hash32((uint32_t)c * 0xC2B2AE3Du ^ s))); }
inline float h01(uint32_t h) { return (h >> 8) * (1.0f / 16777216.0f); }
inline vec3 hsv(float h, float s, float v) { h = h - floorf(h); float r = fabsf(h * 6 - 3) - 1, g = 2 - fabsf(h * 6 - 2), b = 2 - fabsf(h * 6 - 4); return vec3(lerp(1, sat(r), s), lerp(1, sat(g), s), lerp(1, sat(b), s)) * v; }
struct Rng {
    uint32_t s; explicit Rng(uint32_t seed = 1) : s(hash32(seed) | 1) {}
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (u() >> 8) * (1.0f / 16777216.0f); }
    float f(float a, float b) { return a + (b - a) * f(); }
    int i(int a, int b) { return a + (int)(u() % (uint32_t)(b - a + 1)); }
    bool chance(float p) { return f() < p; }
};
inline float fadeq(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
// Gradient noise on a lattice that repeats every `per` cells (per must be a power of two).
inline float gnoise2(float x, float z, int per, uint32_t seed) {
    int xi = (int)floorf(x), zi = (int)floorf(z); float fx = x - xi, fz = z - zi; int m = per - 1;
    auto g = [&](int ix, int iz, float dx, float dz) {
        uint32_t h = hash2(ix & m, iz & m, seed); float a = (h & 1023) * (TAU / 1024); (void)a;
        static const float G[16][2] = {{1,0},{.924f,.383f},{.707f,.707f},{.383f,.924f},{0,1},{-.383f,.924f},{-.707f,.707f},{-.924f,.383f},{-1,0},{-.924f,-.383f},{-.707f,-.707f},{-.383f,-.924f},{0,-1},{.383f,-.924f},{.707f,-.707f},{.924f,-.383f}};
        const float* q = G[h & 15]; return q[0] * dx + q[1] * dz; };
    float u = fadeq(fx), v = fadeq(fz);
    return 1.5f * lerp(lerp(g(xi, zi, fx, fz), g(xi + 1, zi, fx - 1, fz), u), lerp(g(xi, zi + 1, fx, fz - 1), g(xi + 1, zi + 1, fx - 1, fz - 1), u), v);
}
inline float gnoise3(float x, float y, float z, int per, uint32_t seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(z); float fx = x - xi, fy = y - yi, fz = z - zi; int m = per - 1;
    auto g = [&](int ix, int iy, int iz, float a, float b, float c) {
        uint32_t h = hash3(ix & m, iy, iz & m, seed) & 15; float u = h < 8 ? a : b, v = h < 4 ? b : (h == 12 || h == 14) ? a : c;
        return ((h & 1) ? -u : u) + ((h & 2) ? -v : v); };
    float u = fadeq(fx), v = fadeq(fy), w = fadeq(fz);
    return lerp(lerp(lerp(g(xi, yi, zi, fx, fy, fz), g(xi + 1, yi, zi, fx - 1, fy, fz), u), lerp(g(xi, yi + 1, zi, fx, fy - 1, fz), g(xi + 1, yi + 1, zi, fx - 1, fy - 1, fz), u), v),
                lerp(lerp(g(xi, yi, zi + 1, fx, fy, fz - 1), g(xi + 1, yi, zi + 1, fx - 1, fy, fz - 1), u), lerp(g(xi, yi + 1, zi + 1, fx, fy - 1, fz - 1), g(xi + 1, yi + 1, zi + 1, fx - 1, fy - 1, fz - 1), u), v), w);
}
