// Scene rendering: camera, sun and sky, shadow map, terrain, models, particles, post effects.
#pragma once
#include "world.h"

struct Body { vec3 pos; float radius; vec3 a, b, c; float seed, ring, sea; }; // camera-relative planet or moon
inline float leaving(float dist, float end) { return sat((dist - end * 0.8f) / (end * 0.2f)); } // for ModelBatch::gone: what ends at this distance dissolves over the last fifth of the way, so that it is never simply there or not there
struct ModelDraw { int first, count; DrawU u; bool shadow, ghost; uint8_t mode = 0; bool late = false; }; // mode: 0 normal, 1 outline shell, 2 silhouette through walls
struct ModelBatch {     // boxes collected each frame for creatures, ships, machines...
    std::vector<EVert> v; std::vector<ModelDraw> d;
    float gone = 0; // how much of the next boxes has dissolved, 0 to 1: what comes into sight or leaves it does so bit by bit
    float inflate = 0; vec3 shell; float shellGlow = 0; // while inflate > 0, boxes grow and take the shell colour
    void clear() { v.clear(); d.clear(); gone = 0; }
    void begin(const mat4& m, float sky, float blk, float flash = 0, float alpha = 1, vec3 tint = vec3(1), bool shadow = true);
    void box(vec3 a, vec3 b, vec3 col, float emis = 0, float alpha = 1);
    void box(const mat4& m, vec3 a, vec3 b, vec3 col, float emis = 0, float alpha = 1);
};
struct Scene {
    const Planet* planet = nullptr; World* world = nullptr; // null in open space
    vec3 cam, fwd{0, 0, -1}, up{0, 1, 0}; float fov = 1.2f, time = 0, tod = 0.15f;
    vec3 starCol{1, 0.96f, 0.88f}; float starSize = 0.045f, starDist = 1e6f; vec3 starFace{-1, 0, 0}; float starGlow = 1; /* how the sun's own disc looks, when it differs from the light it gives */ vec3 sunDir{0, 1, 0};
    std::vector<Body> bodies; vec3 nebA, nebB; float hush = 0, storm = 0;
    int viewDist = 10; float altitude = 0, flash = 0, exposure = 1; bool lamp = false, underwater = false; float hurt = 0; vec3 hurtCol{0.6f, 0.05f, 0.02f};
    ModelBatch models; std::vector<PVert> padd, palpha, shade; // shade: soft dark patches on the ground
};
class Renderer {
public:
    void setPlanet(const Planet* p); void setTown(const Planet* p); // the second one again after a place has grown     // builds textures and the distant terrain
    void draw(Scene& s, const std::vector<UVert>& ui);
    mat4 vp; vec3 camRel(vec3 w, vec3 cam) const { return {wrapd(w.x - cam.x), w.y - cam.y, wrapd(w.z - cam.z)}; }
    std::vector<uint8_t> tex; int drawn = 0, farDrawn = 0; float reach = 0; /* how far the detailed land goes now */ float curv = 0;
    bool project(vec3 rel, float w, float h, float& x, float& y) const;
private:
    bool feedRays(const Scene& s, Frame& f); // src/trace.cpp: false where there is no ray tracing
    struct RaySlot { int chunk = -1; bool empty = true; std::shared_ptr<const ChunkData> data, light; } raySlots[gfx::RT_SIDE * gfx::RT_SIDE]; bool rayOk = false, rayFed = false; int gathers = 0; vec3 gatherLow; // what the rays know of each chunk round you
    float lastT = 0; gfx::Buf farVb = 0, townVb = 0; bool farOk = false; int townN = 0; vec3 townAt;
};
