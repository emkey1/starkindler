// OpenGL back end used for automated play-testing (no window; renders to textures).
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "../src/gfx.h"
#include "../src/platform.h"
#include "../src/shaders.h"
#define GLF(T, n) static T n;
#define FUNCS(X) X(PFNGLGENBUFFERSPROC, glGenBuffers) X(PFNGLBINDBUFFERPROC, glBindBuffer) X(PFNGLBUFFERDATAPROC, glBufferData) X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
 X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase) X(PFNGLCREATESHADERPROC, glCreateShader) X(PFNGLSHADERSOURCEPROC, glShaderSource) X(PFNGLCOMPILESHADERPROC, glCompileShader) X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
 X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLATTACHSHADERPROC, glAttachShader) X(PFNGLLINKPROGRAMPROC, glLinkProgram) X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
 X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) X(PFNGLUSEPROGRAMPROC, glUseProgram) X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) X(PFNGLUNIFORM4FVPROC, glUniform4fv) \
 X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray) \
 X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) X(PFNGLGENTEXTURESPROC, glGenTextures) X(PFNGLBINDTEXTUREPROC, glBindTexture) X(PFNGLACTIVETEXTUREPROC, glActiveTexture) X(PFNGLTEXIMAGE2DPROC, glTexImage2D) \
 X(PFNGLTEXIMAGE3DPROC, glTexImage3D) X(PFNGLTEXPARAMETERIPROC, glTexParameteri) X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
 X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) X(PFNGLVIEWPORTPROC, glViewport) X(PFNGLCLEARPROC, glClear) X(PFNGLCLEARCOLORPROC, glClearColor) \
 X(PFNGLENABLEPROC, glEnable) X(PFNGLDISABLEPROC, glDisable) X(PFNGLDEPTHFUNCPROC, glDepthFunc) X(PFNGLDEPTHMASKPROC, glDepthMask) X(PFNGLBLENDFUNCPROC, glBlendFunc) X(PFNGLCULLFACEPROC, glCullFace) X(PFNGLFRONTFACEPROC, glFrontFace) \
 X(PFNGLDRAWELEMENTSPROC, glDrawElements) X(PFNGLDRAWARRAYSPROC, glDrawArrays) X(PFNGLREADPIXELSPROC, glReadPixels) X(PFNGLGETERRORPROC, glGetError) X(PFNGLCLIPCONTROLPROC, glClipControl) X(PFNGLDRAWBUFFERPROC, glDrawBuffer) \
 X(PFNGLREADBUFFERPROC, glReadBuffer) X(PFNGLPOLYGONOFFSETPROC, glPolygonOffset) X(PFNGLGETSTRINGPROC, glGetString) X(PFNGLFINISHPROC, glFinish)
FUNCS(GLF)
struct Prog { GLuint id; GLint m, a, b; };
static Prog prog[gfx::P_COUNT]; static GLuint ubo, ibo, vao, tmpVbo, texT, texUI[3], fbo[gfx::T_COUNT], col[gfx::T_COUNT], dep[gfx::T_COUNT]; static int tw[gfx::T_COUNT], th[gfx::T_COUNT];
static size_t gBytes; static std::vector<size_t> bufSize;
static GLuint sh(GLenum t, const std::string& s) {
    GLuint h = glCreateShader(t); const char* p = s.c_str(); glShaderSource(h, 1, &p, nullptr); glCompileShader(h); GLint ok; glGetShaderiv(h, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[4096]; glGetShaderInfoLog(h, 4096, nullptr, log); fprintf(stderr, "shader error:\n%s\n", log); exit(1); } return h;
}
static void mk(gfx::Pipe p, const char* vs, const char* fs, bool common = true) {
    std::string H = SH_GLSL_HEAD; if (common) H += SH_COMMON; else H += "float hash1(vec3 p) { return 0.0; }\n";
    GLuint g = glCreateProgram(); glAttachShader(g, sh(GL_VERTEX_SHADER, std::string(SH_GLSL_HEAD) + vs)); if (fs) glAttachShader(g, sh(GL_FRAGMENT_SHADER, H + fs)); glLinkProgram(g);
    GLint ok; glGetProgramiv(g, GL_LINK_STATUS, &ok); if (!ok) { char log[4096]; glGetProgramInfoLog(g, 4096, nullptr, log); fprintf(stderr, "link error %d:\n%s\n", p, log); exit(1); }
    prog[p] = {g, glGetUniformLocation(g, "uModel"), glGetUniformLocation(g, "uA"), glGetUniformLocation(g, "uB")};
}
static void mkTarget(gfx::Target t, int w, int h, GLenum cf, bool depth) {
    if (tw[t] == w && th[t] == h) return; tw[t] = w; th[t] = h;
    if (!fbo[t]) { glGenFramebuffers(1, &fbo[t]); glGenTextures(1, &col[t]); glGenTextures(1, &dep[t]); }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[t]); glActiveTexture(GL_TEXTURE15);
    if (cf) { glBindTexture(GL_TEXTURE_2D, col[t]); glTexImage2D(GL_TEXTURE_2D, 0, cf, w, h, 0, GL_RGBA, cf == GL_RGBA8 ? GL_UNSIGNED_BYTE : GL_FLOAT, nullptr); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, col[t], 0); }
    else { glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE); }
    if (depth) { glBindTexture(GL_TEXTURE_2D, dep[t]); glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (t == gfx::T_SHADOW) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); } glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, dep[t], 0); }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { fprintf(stderr, "fbo %d incomplete\n", t); exit(1); }
}
bool glInitHeadless() {
    auto gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay d = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr); if (!eglInitialize(d, nullptr, nullptr)) return false; eglBindAPI(EGL_OPENGL_API);
    EGLint ca[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE}; EGLConfig c; EGLint n; eglChooseConfig(d, ca, &c, 1, &n);
    EGLint xa[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
    EGLContext x = eglCreateContext(d, n ? c : (EGLConfig)0, EGL_NO_CONTEXT, xa); if (!x || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x)) return false;
#define LD(T, n) n = (T)eglGetProcAddress(#n); if (!n) { fprintf(stderr, "missing %s\n", #n); return false; }
    FUNCS(LD)
    glClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE); glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    mk(gfx::P_TERRAIN, GL_TERRAIN_VS, GL_TERRAIN_FS); mk(gfx::P_CUTOUT, GL_TERRAIN_VS, GL_TERRAIN_FS); mk(gfx::P_WATER, GL_TERRAIN_VS, GL_WATER_FS); mk(gfx::P_ENTITY, GL_ENTITY_VS, GL_ENTITY_FS); mk(gfx::P_GHOST, GL_ENTITY_VS, GL_ENTITY_FS); mk(gfx::P_XRAY, GL_ENTITY_VS, GL_XRAY_FS); mk(gfx::P_OUTLINE, GL_ENTITY_VS, GL_ENTITY_FS);
    mk(gfx::P_FAR, GL_ENTITY_VS, GL_FAR_FS); mk(gfx::P_SKY, GL_FULL_VS, GL_SKY_FS); mk(gfx::P_PADD, GL_PART_VS, GL_PART_FS); mk(gfx::P_PALPHA, GL_PART_VS, GL_PART_FS); mk(gfx::P_UI, GL_UI_VS, GL_UI_FS);
    mk(gfx::P_SH_TERRAIN, "layout(location=0) in vec3 p; void main(){ gl_Position = F.shadowVP * vec4(p/32.0+uA.xyz,1.0); }", "void main(){}", false);
    mk(gfx::P_SH_ENTITY, "layout(location=0) in vec3 p; void main(){ gl_Position = F.shadowVP * vec4((uModel*vec4(p,1.0)).xyz,1.0); }", "void main(){}", false);
    mk(gfx::P_BRIGHT, GL_FULL_VS, GL_BRIGHT_FS); mk(gfx::P_BLUR, GL_FULL_VS, GL_BLUR_FS); mk(gfx::P_FINAL, GL_FULL_VS, GL_FINAL_FS);
    glGenBuffers(1, &ubo); glGenBuffers(1, &ibo); glGenBuffers(1, &tmpVbo);
    std::vector<uint32_t> ix; for (uint32_t q = 0; q < 200000; q++) for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) ix.push_back(q * 4 + k);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ix.size() * 4, ix.data(), GL_STATIC_DRAW);
    glGenTextures(1, &texT); glGenTextures(3, texUI); return true;
}
namespace gfx {
void requestCapture() {}
bool takeCapture(int&, int&, uint8_t*&) { return false; }
const char* deviceName() { return (const char*)glGetString(GL_RENDERER); }
Buf newBuf(const void* p, size_t n) { GLuint b; glGenBuffers(1, &b); glBindBuffer(GL_ARRAY_BUFFER, b); glBufferData(GL_ARRAY_BUFFER, n, p, GL_STATIC_DRAW); if (bufSize.size() <= b) bufSize.resize(b + 256); bufSize[b] = n; gBytes += n; return b; }
void freeBuf(Buf b) { if (b) { GLuint x = b; gBytes -= bufSize[b]; glDeleteBuffers(1, &x); } }
void setTerrainTex(int s, int layers, const uint8_t* p) {
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, texT); glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, s, s, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}
void setUITex(int slot, int w, int h, const uint8_t* p) { glActiveTexture(slot < 2 ? GL_TEXTURE2 + slot : GL_TEXTURE8); glBindTexture(GL_TEXTURE_2D, texUI[slot]); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); }
bool gSkipDraw = false; // tests skip drawing the frames nobody looks at
bool begin(const Frame& f) {
    if (gSkipDraw) return false;
    int w = gPlat.pxW, h = gPlat.pxH;
    mkTarget(T_SHADOW, SHADOW_SIZE, SHADOW_SIZE, 0, true); mkTarget(T_SCENE, w, h, GL_RGBA16F, true); mkTarget(T_B0A, w / 4, h / 4, GL_RGBA16F, false); mkTarget(T_B0B, w / 4, h / 4, GL_RGBA16F, false);
    mkTarget(T_B1A, w / 16, h / 16, GL_RGBA16F, false); mkTarget(T_B1B, w / 16, h / 16, GL_RGBA16F, false); mkTarget(T_BACK, w, h, GL_RGBA8, false);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferData(GL_UNIFORM_BUFFER, sizeof f, &f, GL_STREAM_DRAW); glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo); return true;
}
void target(Target t) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[t]); glViewport(0, 0, tw[t], th[t]); glDepthMask(GL_TRUE); glClearColor(0, 0, 0, 1); if (t == T_SHADOW || t == T_SCENE) glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (t == T_SCENE) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, dep[T_SHADOW]); }
}
static void state(Pipe p, const DrawU& d) {
    glUseProgram(prog[p].id); if (prog[p].m >= 0) glUniformMatrix4fv(prog[p].m, 1, GL_FALSE, d.model.m); if (prog[p].a >= 0) glUniform4fv(prog[p].a, 1, &d.a.x); vec4 b = d.b; if (p == P_CUTOUT) b.x = 1; else if (p == P_TERRAIN) b.x = 0; if (prog[p].b >= 0) glUniform4fv(prog[p].b, 1, &b.x);
    bool post = p >= P_BRIGHT, blend = p == P_WATER || p == P_GHOST || p == P_XRAY || p == P_PADD || p == P_PALPHA || p == P_UI, depthT = !post && p != P_UI, depthW = depthT && !blend && p != P_SKY, cull = p == P_TERRAIN || p == P_ENTITY || p == P_FAR || p == P_GHOST || p == P_XRAY || p == P_OUTLINE;
    if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND); if (p == P_PADD) glBlendFunc(GL_SRC_ALPHA, GL_ONE); else glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (depthT) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); glDepthFunc(p == P_XRAY ? GL_GREATER : GL_LEQUAL); glDepthMask(depthW ? GL_TRUE : GL_FALSE);
    if (cull) { glEnable(GL_CULL_FACE); glCullFace(p == P_OUTLINE ? GL_FRONT : GL_BACK); glFrontFace(GL_CCW); } else glDisable(GL_CULL_FACE);
    if (p == P_SH_TERRAIN || p == P_SH_ENTITY) { glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2.0f); } else glDisable(GL_POLYGON_OFFSET_FILL);
}
static void attribs(Pipe p, size_t base) {
    auto A = [&](int i, int n, GLenum t, int stride, size_t off) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, t, GL_FALSE, stride, (void*)(base + off)); };
    for (int i = 0; i < 4; i++) glDisableVertexAttribArray(i);
    switch (p) {
        case P_TERRAIN: case P_CUTOUT: case P_WATER: case P_SH_TERRAIN: A(0, 3, GL_SHORT, 16, 0); A(1, 2, GL_UNSIGNED_BYTE, 16, 6); A(2, 4, GL_UNSIGNED_BYTE, 16, 8); A(3, 4, GL_UNSIGNED_BYTE, 16, 12); break;
        case P_ENTITY: case P_GHOST: case P_XRAY: case P_OUTLINE: case P_FAR: case P_SH_ENTITY: A(0, 3, GL_FLOAT, 20, 0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_BYTE, GL_FALSE, 20, (void*)(base + 12)); A(2, 4, GL_UNSIGNED_BYTE, 20, 16); break;
        case P_PADD: case P_PALPHA: A(0, 3, GL_FLOAT, 24, 0); A(1, 2, GL_FLOAT, 24, 12); A(2, 4, GL_UNSIGNED_BYTE, 24, 20); break;
        case P_UI: A(0, 2, GL_FLOAT, 24, 0); A(1, 2, GL_FLOAT, 24, 8); A(2, 4, GL_UNSIGNED_BYTE, 24, 16); A(3, 1, GL_FLOAT, 24, 20); break;
        default: break;
    }
}
void quads(Pipe p, Buf vb, int first, int n, const DrawU& d) { if (!vb || n <= 0) return; state(p, d); glBindBuffer(GL_ARRAY_BUFFER, vb); attribs(p, 0); glDrawElements(GL_TRIANGLES, n * 6, GL_UNSIGNED_INT, (void*)((size_t)first * 24)); }
void quadsTemp(Pipe p, const void* v, size_t stride, int n, const DrawU& d) { if (n <= 0) return; state(p, d); glBindBuffer(GL_ARRAY_BUFFER, tmpVbo); glBufferData(GL_ARRAY_BUFFER, stride * 4 * n, v, GL_STREAM_DRAW); attribs(p, 0); glDrawElements(GL_TRIANGLES, n * 6, GL_UNSIGNED_INT, nullptr); }
void fullscreen(Pipe p, const DrawU& d, Target a, Target b, Target c) {
    state(p, d); Target t[3] = {a, b, c}; for (int i = 0; i < 3; i++) if (t[i] != T_COUNT) { glActiveTexture(GL_TEXTURE4 + i); glBindTexture(GL_TEXTURE_2D, col[t[i]]); }
    for (int i = 0; i < 4; i++) glDisableVertexAttribArray(i); glDrawArrays(GL_TRIANGLES, 0, 3);
}
void end() { GLenum e = glGetError(); if (e) fprintf(stderr, "GL error %x\n", e); }
}
void glReadBack(std::vector<uint8_t>& out) { out.resize((size_t)gPlat.pxW * gPlat.pxH * 4); glBindFramebuffer(GL_FRAMEBUFFER, fbo[gfx::T_BACK]); glReadBuffer(GL_COLOR_ATTACHMENT0); glReadPixels(0, 0, gPlat.pxW, gPlat.pxH, GL_RGBA, GL_UNSIGNED_BYTE, out.data()); }
size_t glBufferBytes() { return gBytes; }
