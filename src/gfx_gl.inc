// OpenGL drawing, shared by the browser version (WebGL 2) and the headless test player. Whoever
// includes this file declares the gl functions first and supplies two things: GL_ES_PAGE when the
// target is WebGL, and glPresent(), which is where the finished picture goes.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "gfx.h"
#include "platform.h"
#include "shaders.h"

#ifdef GL_ES_PAGE
static const char* GL_HEAD = SH_ESSL_HEAD;
#else
static const char* GL_HEAD = SH_GLSL_HEAD;
#endif
struct Prog { GLuint id; GLint m, a, b; };
struct GlBuf { GLuint id = 0, vao = 0; size_t bytes = 0; };
static Prog prog[gfx::P_COUNT], traced[gfx::P_COUNT]; static GLuint texVox, texShape, texInfo; static int traceState = 0; /* 0 not tried, 1 ready, 2 cannot be done */ static bool tracing = false; static GLuint ubo, ibo, vaoTemp[4], vaoNone, tmpVbo, texT, texUI[3], fbo[gfx::T_COUNT], col[gfx::T_COUNT], dep[gfx::T_COUNT]; static int tw[gfx::T_COUNT], th[gfx::T_COUNT];
static size_t gBytes; static std::vector<GlBuf> bufs(1); static std::vector<uint32_t> freeIds; static gfx::Pipe curPipe = gfx::P_COUNT;

static GLuint tryCompile(GLenum t, const std::string& s) {
    GLuint h = glCreateShader(t); const char* p = s.c_str(); glShaderSource(h, 1, &p, nullptr); glCompileShader(h); GLint ok; glGetShaderiv(h, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[4096]; glGetShaderInfoLog(h, 4096, nullptr, log); fprintf(stderr, "shader error:\n%s\n", log); glDeleteShader(h); return 0; } return h;
}
static GLuint compile(GLenum t, const std::string& s) { GLuint h = tryCompile(t, s); if (!h) exit(1); return h; }
// Clip space here follows Metal: y points up and z runs from 0 to 1, with the first row of a target at the top. Desktop GL can be told so.
// WebGL cannot, so there the vertex shaders end by moving z to GL's range and, for everything but the page itself, turning the picture over.
static std::string vertexSource(gfx::Pipe p, const char* vs) {
#ifdef GL_ES_PAGE
    bool page = p == gfx::P_FINAL || p == gfx::P_SMOOTH || p == gfx::P_UI; return std::string(GL_HEAD) + "\n#define main main_\n" + vs + "\n#undef main\nvoid main() { main_(); gl_Position = vec4(gl_Position.x, " + (page ? "" : "-") + "gl_Position.y, 2.0 * gl_Position.z - gl_Position.w, gl_Position.w); }\n";
#else
    (void)p; return std::string(GL_HEAD) + vs;
#endif
}
static Prog place(GLuint g);
static void mk(gfx::Pipe p, const char* vs, const char* fs, bool common = true) {
    std::string H = GL_HEAD; if (common) H += SH_COMMON; else H += "float hash1(vec3 p) { return 0.0; }\n";
    GLuint g = glCreateProgram(); glAttachShader(g, compile(GL_VERTEX_SHADER, vertexSource(p, vs))); glAttachShader(g, compile(GL_FRAGMENT_SHADER, H + fs)); glLinkProgram(g);
    GLint ok; glGetProgramiv(g, GL_LINK_STATUS, &ok); if (!ok) { char log[4096]; glGetProgramInfoLog(g, 4096, nullptr, log); fprintf(stderr, "link error %d:\n%s\n", p, log); exit(1); }
    prog[p] = place(g);
}
static Prog place(GLuint g) {
    glUseProgram(g); GLuint block = glGetUniformBlockIndex(g, "FrameBlock"); if (block != GL_INVALID_INDEX) glUniformBlockBinding(g, block, 0);
    static const struct { const char* n; int unit; } S[] = {{"tex", 0}, {"shm", 1}, {"font", 2}, {"icons", 3}, {"s0", 4}, {"s1", 5}, {"s2", 6}, {"pmap", 8}, {"pic", 0}, {"vox", 9}, {"shp", 10}, {"inf", 11}, {"bnc", 12}}; for (auto& s : S) { GLint l = glGetUniformLocation(g, s.n); if (l >= 0) glUniform1i(l, s.unit); }
    return {g, glGetUniformLocation(g, "uModel"), glGetUniformLocation(g, "uA"), glGetUniformLocation(g, "uB")};
}
static void clampTex(GLenum filter) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
static void mkTarget(gfx::Target t, int w, int h, GLenum cf, bool depth) {
    w = w < 1 ? 1 : w; h = h < 1 ? 1 : h; if (tw[t] == w && th[t] == h) return; tw[t] = w; th[t] = h;
    if (!fbo[t]) { glGenFramebuffers(1, &fbo[t]); glGenTextures(1, &col[t]); glGenTextures(1, &dep[t]); }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[t]); glActiveTexture(GL_TEXTURE15);
    if (cf) { glBindTexture(GL_TEXTURE_2D, col[t]); glTexImage2D(GL_TEXTURE_2D, 0, (GLint)cf, w, h, 0, GL_RGBA, cf == GL_RGBA8 ? GL_UNSIGNED_BYTE : GL_HALF_FLOAT, nullptr); clampTex(GL_LINEAR); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, col[t], 0); }
    else { GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE); }
    if (depth) { glBindTexture(GL_TEXTURE_2D, dep[t]); glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr); clampTex(t == gfx::T_SHADOW ? GL_LINEAR : GL_NEAREST);
        if (t == gfx::T_SHADOW) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); } glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, dep[t], 0); }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { fprintf(stderr, "fbo %d incomplete\n", t); exit(1); }
}
// four vertex layouts: terrain, models, particles, interface
static int layoutOf(gfx::Pipe p) { return p == gfx::P_TERRAIN || p == gfx::P_FADE || p == gfx::P_CUTOUT || p == gfx::P_WATER || p == gfx::P_SH_TERRAIN || p == gfx::P_SH_CUTOUT ? 0 : p == gfx::P_PADD || p == gfx::P_PALPHA ? 2 : p == gfx::P_UI ? 3 : 1; }
static GLuint newLayout(int k, GLuint vbo) {
    GLuint v; glGenVertexArrays(1, &v); glBindVertexArray(v); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBindBuffer(GL_ARRAY_BUFFER, vbo); auto A = [&](GLuint i, int n, GLenum t, int stride, size_t off) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, t, GL_FALSE, stride, (void*)off); };
    if (k == 0) { A(0, 3, GL_SHORT, 16, 0); A(1, 2, GL_UNSIGNED_BYTE, 16, 6); A(2, 4, GL_UNSIGNED_BYTE, 16, 8); A(3, 4, GL_UNSIGNED_BYTE, 16, 12); }
    else if (k == 1) { A(0, 3, GL_FLOAT, 20, 0); A(1, 4, GL_BYTE, 20, 12); A(2, 4, GL_UNSIGNED_BYTE, 20, 16); }
    else if (k == 2) { A(0, 3, GL_FLOAT, 24, 0); A(1, 2, GL_FLOAT, 24, 12); A(2, 4, GL_UNSIGNED_BYTE, 24, 20); }
    else { A(0, 2, GL_FLOAT, 24, 0); A(1, 2, GL_FLOAT, 24, 8); A(2, 4, GL_UNSIGNED_BYTE, 24, 16); A(3, 1, GL_FLOAT, 24, 20); } return v;
}
static void glSetup() {
    using namespace gfx; const char *shT = "layout(location=0) in vec3 p; void main(){ gl_Position = (uB.w > 0.5 ? F.shadowVP2 : F.shadowVP) * vec4(p/32.0+uA.xyz,1.0); }", *shE = "layout(location=0) in vec3 p; void main(){ gl_Position = (uB.w > 0.5 ? F.shadowVP2 : F.shadowVP) * vec4((uModel*vec4(p,1.0)).xyz,1.0); }";
    mk(P_TERRAIN, GL_TERRAIN_VS, GL_TERRAIN_FS); prog[P_FADE] = prog[P_TERRAIN]; mk(P_CUTOUT, GL_TERRAIN_VS, GL_TERRAIN_FS); mk(P_WATER, GL_TERRAIN_VS, GL_WATER_FS); mk(P_ENTITY, GL_ENTITY_VS, GL_ENTITY_FS); mk(P_GHOST, GL_ENTITY_VS, GL_ENTITY_FS); mk(P_XRAY, GL_ENTITY_VS, GL_XRAY_FS); mk(P_OUTLINE, GL_ENTITY_VS, GL_ENTITY_FS);
    mk(P_FAR, GL_ENTITY_VS, GL_FAR_FS); mk(P_SKY, GL_FULL_VS, GL_SKY_FS); mk(P_PADD, GL_PART_VS, GL_PART_FS); mk(P_PALPHA, GL_PART_VS, GL_PART_FS); mk(P_UI, GL_UI_VS, GL_UI_FS); mk(P_SH_TERRAIN, shT, "void main(){}", false); mk(P_SH_ENTITY, shE, "void main(){}", false); mk(P_SH_CUTOUT, GL_SHCUT_VS, GL_SHCUT_FS);
    mk(P_BRIGHT, GL_FULL_VS, GL_BRIGHT_FS); mk(P_BLUR, GL_FULL_VS, GL_BLUR_FS); mk(P_FINAL, GL_FULL_VS, GL_FINAL_FS); mk(P_SMOOTH, GL_FULL_VS, GL_SMOOTH_FS); mk(P_RAYS, GL_FULL_VS, GL_RAYS_FS); glGenBuffers(1, &ubo); glGenBuffers(1, &ibo); glGenBuffers(1, &tmpVbo); glGenVertexArrays(1, &vaoNone);
    std::vector<uint32_t> ix; ix.reserve(200000 * 6); for (uint32_t q = 0; q < 200000; q++) for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) ix.push_back(q * 4 + k);
    glBindVertexArray(vaoNone); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ix.size() * 4, ix.data(), GL_STATIC_DRAW); for (int k = 0; k < 4; k++) vaoTemp[k] = newLayout(k, tmpVbo);
    glGenTextures(1, &texT); glGenTextures(3, texUI);
}
namespace gfx {
const char* deviceName() { return (const char*)glGetString(GL_RENDERER); }
Buf newBuf(const void* p, size_t n) {
    if (!n) return 0; GlBuf b; glGenBuffers(1, &b.id); glBindBuffer(GL_ARRAY_BUFFER, b.id); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)n, p, GL_STATIC_DRAW); b.bytes = n; gBytes += n;
    if (!freeIds.empty()) { uint32_t i = freeIds.back(); freeIds.pop_back(); bufs[i] = b; return i; } bufs.push_back(b); return (Buf)bufs.size() - 1;
}
void freeBuf(Buf i) { if (!i || !bufs[i].id) return; GlBuf& b = bufs[i]; gBytes -= b.bytes; glDeleteBuffers(1, &b.id); if (b.vao) glDeleteVertexArrays(1, &b.vao); b = GlBuf(); freeIds.push_back(i); }
void setTerrainTex(int s, int layers, const uint8_t* p) {
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, texT); glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, s, s, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}
void setUITex(int slot, int w, int h, const uint8_t* p) { glActiveTexture(slot < 2 ? GL_TEXTURE2 + (GLenum)slot : GL_TEXTURE8); glBindTexture(GL_TEXTURE_2D, texUI[slot]); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); }
// The pieces that a ray can reach get a second program each, made the first time somebody turns ray tracing on, so that nobody else pays for it.
static bool mkTraced(Pipe p, const char* vs, const char* fs) {
    std::string H = std::string(GL_HEAD) + SH_COMMON + fs; H.insert(H.find('\n') + 1, "#define RAYTRACE 1\n"); GLuint a = tryCompile(GL_VERTEX_SHADER, vertexSource(p, vs)), b = a ? tryCompile(GL_FRAGMENT_SHADER, H) : 0; if (!b) return false; GLuint g = glCreateProgram(); glAttachShader(g, a); glAttachShader(g, b); glLinkProgram(g);
    GLint ok; glGetProgramiv(g, GL_LINK_STATUS, &ok); if (!ok) { char log[4096]; glGetProgramInfoLog(g, 4096, nullptr, log); fprintf(stderr, "ray tracing, link error %d:\n%s\n", p, log); return false; } traced[p] = place(g); return true;
}
static void exact(GLenum kind) { glTexParameteri(kind, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(kind, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glTexParameteri(kind, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(kind, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
bool traceReady(const uint8_t* shapes, const uint8_t* info) {
    if (traceState) return traceState == 1; traceState = 2;
    if (!mkTraced(P_TERRAIN, GL_TERRAIN_VS, GL_TERRAIN_FS) || !mkTraced(P_CUTOUT, GL_TERRAIN_VS, GL_TERRAIN_FS) || !mkTraced(P_WATER, GL_TERRAIN_VS, GL_WATER_FS) || !mkTraced(P_ENTITY, GL_ENTITY_VS, GL_ENTITY_FS) || !mkTraced(P_GHOST, GL_ENTITY_VS, GL_ENTITY_FS) || !mkTraced(P_BOUNCE, GL_FULL_VS, GL_BOUNCE_FS)) return false;
    glGenTextures(1, &texVox); glGenTextures(1, &texShape); glGenTextures(1, &texInfo); std::vector<uint8_t> none((size_t)RT_SIDE * RT_SIDE * RT_CHUNK);
    glActiveTexture(GL_TEXTURE9); glBindTexture(GL_TEXTURE_3D, texVox); glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8UI, RT_SIDE * 16, RT_SIDE * 16, 128, 0, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, none.data()); exact(GL_TEXTURE_3D);
    glActiveTexture(GL_TEXTURE10); glBindTexture(GL_TEXTURE_3D, texShape); glTexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, 256, 256, 16, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, shapes); exact(GL_TEXTURE_3D);
    glActiveTexture(GL_TEXTURE11); glBindTexture(GL_TEXTURE_2D, texInfo); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8UI, 256, 2, 0, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, info); exact(GL_TEXTURE_2D); traced[P_FADE] = traced[P_TERRAIN]; traceState = 1; return true;
}
bool traceWorks() { return traceState != 2; }
void traceChunk(int cx, int cz, const uint8_t* b) { static const std::vector<uint8_t> none(RT_CHUNK); glActiveTexture(GL_TEXTURE9); glBindTexture(GL_TEXTURE_3D, texVox); glTexSubImage3D(GL_TEXTURE_3D, 0, (cx & (RT_SIDE - 1)) * 16, (cz & (RT_SIDE - 1)) * 16, 0, 16, 16, 128, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, b ? b : none.data()); }
#ifndef GL_ES_PAGE
bool gSkipDraw = false; // tests skip drawing the frames nobody looks at
#endif
bool begin(const Frame& f) {
#ifndef GL_ES_PAGE
    if (gSkipDraw) return false;
#endif
    int w = gPlat.pxW, h = gPlat.pxH;
    mkTarget(T_SHADOW, SHADOW_SIZE * (gPlat.nearShadows() ? 2 : 1), SHADOW_SIZE, 0, true); mkTarget(T_SCENE, w, h, GL_RGBA16F, true); mkTarget(T_B0A, w / 4, h / 4, GL_RGBA16F, false); mkTarget(T_B0B, w / 4, h / 4, GL_RGBA16F, false);
    mkTarget(T_B1A, w / 16, h / 16, GL_RGBA16F, false); mkTarget(T_B1B, w / 16, h / 16, GL_RGBA16F, false); if (gPlat.smooth) mkTarget(T_LDR, w, h, GL_RGBA8, false); if (gPlat.rays) { mkTarget(T_RA, w / 4, h / 4, GL_RGBA16F, false); mkTarget(T_RB, w / 4, h / 4, GL_RGBA16F, false); }
    if (f.rt.z > 0.5f) { mkTarget(T_GA, GATHER_W, GATHER_H, GL_RGBA16F, false); mkTarget(T_GB, GATHER_W, GATHER_H, GL_RGBA16F, false); }
#ifdef GL_ES_PAGE
    tw[T_BACK] = w; th[T_BACK] = h; // the page's own canvas
#else
    mkTarget(T_BACK, w, h, GL_RGBA8, false);
#endif
    glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferData(GL_UNIFORM_BUFFER, sizeof f, &f, GL_STREAM_DRAW); glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo); curPipe = P_COUNT; tracing = f.rt.x > 0.5f && traceState == 1; return true;
}
void target(Target t) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[t]); glViewport(0, 0, tw[t], th[t]); glDepthMask(GL_TRUE); curPipe = P_COUNT; if (t == T_SHADOW) glClear(GL_DEPTH_BUFFER_BIT); else if (t == T_SCENE) { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
    if (t == T_SHADOW) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0); } if (t == T_SCENE || t == T_GA || t == T_GB) { glActiveTexture(GL_TEXTURE12); glBindTexture(GL_TEXTURE_2D, 0); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, dep[T_SHADOW]); }
}
void gathered(Target t) { glActiveTexture(GL_TEXTURE12); glBindTexture(GL_TEXTURE_2D, col[t]); }
void shadowPart(int i) { glViewport(i * SHADOW_SIZE, 0, SHADOW_SIZE, SHADOW_SIZE); }
static void state(Pipe p, const DrawU& d) {
    const Prog& g = tracing && traced[p].id ? traced[p] : prog[p]; if (p != curPipe) { // everything that is the same for a whole run of draws
        glUseProgram(g.id); bool post = p >= P_BRIGHT, blend = p == P_WATER || p == P_GHOST || p == P_XRAY || p == P_PADD || p == P_PALPHA || p == P_UI, depthT = !post && p != P_UI, depthW = depthT && !blend && p != P_SKY, cull = p == P_TERRAIN || p == P_FADE || p == P_ENTITY || p == P_FAR || p == P_GHOST || p == P_XRAY || p == P_OUTLINE;
        if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, p == P_PADD ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); /* alpha says what is sky, and what you can see through leaves it alone */
        if (depthT) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); glDepthFunc(p == P_XRAY ? GL_GREATER : GL_LEQUAL); glDepthMask(depthW ? GL_TRUE : GL_FALSE);
        if (cull) { glEnable(GL_CULL_FACE); glCullFace(p == P_OUTLINE ? GL_FRONT : GL_BACK); glFrontFace(GL_FACING); } else glDisable(GL_CULL_FACE);
        if (p == P_SH_TERRAIN || p == P_SH_ENTITY || p == P_SH_CUTOUT) { glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2.0f); } else glDisable(GL_POLYGON_OFFSET_FILL); curPipe = p;
    }
    if (g.m >= 0) glUniformMatrix4fv(g.m, 1, GL_FALSE, d.model.m); if (g.a >= 0) glUniform4fv(g.a, 1, &d.a.x); vec4 b = d.b; if (p == P_CUTOUT) b.x = 1; else if (p == P_TERRAIN || p == P_FADE) b.x = 0; if (g.b >= 0) glUniform4fv(g.b, 1, &b.x);
}
void quads(Pipe p, Buf vb, int first, int n, const DrawU& d) { if (!vb || n <= 0) return; state(p, d); GlBuf& b = bufs[vb]; if (!b.vao) b.vao = newLayout(layoutOf(p), b.id); else glBindVertexArray(b.vao); glDrawElements(GL_TRIANGLES, n * 6, GL_UNSIGNED_INT, (void*)((size_t)first * 24)); }
void quadsTemp(Pipe p, const void* v, size_t stride, int n, const DrawU& d) { if (n <= 0 || n > 200000) return; state(p, d); glBindVertexArray(vaoTemp[layoutOf(p)]); glBindBuffer(GL_ARRAY_BUFFER, tmpVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(stride * 4 * (size_t)n), v, GL_STREAM_DRAW); glDrawElements(GL_TRIANGLES, n * 6, GL_UNSIGNED_INT, nullptr); }
void fullscreen(Pipe p, const DrawU& d, Target a, Target b, Target c) {
    state(p, d); Target t[3] = {a, b, c}; for (int i = 0; i < 3; i++) if (t[i] != T_COUNT) { glActiveTexture(GL_TEXTURE4 + (GLenum)i); glBindTexture(GL_TEXTURE_2D, col[t[i]]); }
    glBindVertexArray(vaoNone); glDrawArrays(GL_TRIANGLES, 0, 3);
}
void end() {
#ifndef GL_ES_PAGE
    GLenum e = glGetError(); if (e) fprintf(stderr, "GL error %x\n", e);
#endif
}
}
