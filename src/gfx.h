// Thin rendering interface. Two back ends implement it: Metal (the Mac game) and OpenGL
// (headless play-testing on Linux). Both draw exactly the same command stream.
#pragma once
#include <cstddef>
#include "math.h"

struct TVert {            // terrain vertex, 16 bytes
    int16_t x, y, z;      // block units * 32, chunk-local
    uint8_t n, ao;        // normal index 0..5 (6 = plant), ambient occlusion 0..255
    uint8_t u, v, layer, emis; // uv * 16, texture layer, emissive 0..255
    uint8_t r, g, b, light;    // tint, sky (high nibble) and block (low nibble) light
};
struct EVert {            // model vertex, 20 bytes
    float x, y, z;
    int8_t nx, ny, nz; uint8_t emis; // emissive 0..127
    uint8_t r, g, b, a;
};
struct PVert { float x, y, z, u, v; uint8_t r, g, b, a; };           // particle, 24 bytes
struct UVert { float x, y, u, v; uint8_t r, g, b, a; float mode; };  // UI, 24 bytes: 0 solid, 1 text, 2 icon, 3 map

constexpr int MAX_BODIES = 6;
struct Frame {            // std140-compatible: only vec4 and mat4
    mat4 vp, invVP, shadowVP;
    vec4 camPos;          // xyz world, w time
    vec4 sunDir;          // xyz key light direction, w shadow strength
    vec4 sunCol;          // rgb, w daylight 0..1
    vec4 ambCol;          // rgb, w cloud brightness
    vec4 zenith;          // rgb, w star visibility
    vec4 horizon;         // rgb, w cloud cover
    vec4 fog;             // rgb, w 1 with fine shadows
    vec4 fogP;            // start, end, curvature, height fade
    vec4 water;           // rgb, w alpha
    vec4 misc;            // underwater, far-terrain cut radius, hush, exposure
    vec4 trueSun;         // xyz direction to the star, w angular size
    vec4 starCol;         // rgb, w glow
    vec4 view;            // width, height, bloom, flash
    vec4 lamp;            // rgb, w radius
    vec4 nebA, nebB;      // nebula colours, nebA.w strength
    vec4 bodyPos[MAX_BODIES], bodyA[MAX_BODIES], bodyB[MAX_BODIES], bodyC[MAX_BODIES];
    mat4 shadowVP2;       // the ground close by, while fog.w is 1
    vec4 fx;              // 1 or 0: light through leaves, shine, the sky in the water, soft shadows
    vec4 gradeA, gradeB;  // tint of the dark parts and how rich colours are; tint of the bright parts and contrast
    vec4 relief;          // x 1 or 0
    vec4 gloss[24];       // for each texture layer, four to a vec4: above 0 how much it shines, -1 lets the sun through
};
struct DrawU { mat4 model; vec4 a, b; };

namespace gfx {
enum Pipe { P_TERRAIN, P_CUTOUT, P_WATER, P_ENTITY, P_GHOST, P_XRAY, P_OUTLINE, P_FAR, P_SKY, P_PADD, P_PALPHA, P_UI, P_SH_TERRAIN, P_SH_ENTITY, P_SH_CUTOUT, P_BRIGHT, P_BLUR, P_FINAL, P_SMOOTH, P_RAYS, P_COUNT };
// T_RA and T_RB are for the rays of the sun, a quarter of the size; T_RB has the glow in it as well. T_LDR holds the finished picture before its edges are smoothed; it is only there while gPlat.smooth is on, as they are for gPlat.rays
enum Target { T_SHADOW, T_SCENE, T_B0A, T_B0B, T_B1A, T_B1B, T_RA, T_RB, T_LDR, T_BACK, T_COUNT };
typedef uint32_t Buf;
Buf newBuf(const void* data, size_t bytes);
void freeBuf(Buf b);
void setTerrainTex(int size, int layers, const uint8_t* rgba);
void setUITex(int slot, int w, int h, const uint8_t* rgba); // 0 font, 1 icons, 2 planet map
bool begin(const Frame& f);
void target(Target t);
void shadowPart(int i);                               // after target(T_SHADOW), with gPlat.fineShadows: 0 the wide half, 1 the one close by
void quads(Pipe p, Buf vb, int firstQuad, int nQuads, const DrawU& d);
void quadsTemp(Pipe p, const void* verts, size_t stride, int nQuads, const DrawU& d);
void fullscreen(Pipe p, const DrawU& d, Target src0, Target src1, Target src2);
void end();
const char* deviceName();
void requestCapture();                                // the next frame goes to memory instead of the screen
bool takeCapture(int& w, int& h, uint8_t*& rgba);     // malloc'ed; caller frees
constexpr int SHADOW_SIZE = 2048;
}
