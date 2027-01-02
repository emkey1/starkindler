// OpenGL without a window, for automated play-testing. The drawing itself is in src/gfx_gl.inc, which the browser version shares.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#define GLF(T, n) static T n;
#define FUNCS(X) X(PFNGLGENBUFFERSPROC, glGenBuffers) X(PFNGLBINDBUFFERPROC, glBindBuffer) X(PFNGLBUFFERDATAPROC, glBufferData) X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
 X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase) X(PFNGLCREATESHADERPROC, glCreateShader) X(PFNGLSHADERSOURCEPROC, glShaderSource) X(PFNGLCOMPILESHADERPROC, glCompileShader) X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
 X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLATTACHSHADERPROC, glAttachShader) X(PFNGLLINKPROGRAMPROC, glLinkProgram) X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
 X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) X(PFNGLUSEPROGRAMPROC, glUseProgram) X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) X(PFNGLUNIFORM4FVPROC, glUniform4fv) \
 X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray) \
 X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) X(PFNGLGENTEXTURESPROC, glGenTextures) X(PFNGLBINDTEXTUREPROC, glBindTexture) X(PFNGLACTIVETEXTUREPROC, glActiveTexture) X(PFNGLTEXIMAGE2DPROC, glTexImage2D) \
 X(PFNGLTEXIMAGE3DPROC, glTexImage3D) X(PFNGLTEXSUBIMAGE3DPROC, glTexSubImage3D) X(PFNGLDELETESHADERPROC, glDeleteShader) X(PFNGLTEXPARAMETERIPROC, glTexParameteri) X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
 X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) X(PFNGLVIEWPORTPROC, glViewport) X(PFNGLCLEARPROC, glClear) X(PFNGLCLEARCOLORPROC, glClearColor) \
 X(PFNGLENABLEPROC, glEnable) X(PFNGLDISABLEPROC, glDisable) X(PFNGLDEPTHFUNCPROC, glDepthFunc) X(PFNGLDEPTHMASKPROC, glDepthMask) X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate) X(PFNGLCULLFACEPROC, glCullFace) X(PFNGLFRONTFACEPROC, glFrontFace) \
 X(PFNGLDRAWELEMENTSPROC, glDrawElements) X(PFNGLDRAWARRAYSPROC, glDrawArrays) X(PFNGLREADPIXELSPROC, glReadPixels) X(PFNGLGETERRORPROC, glGetError) X(PFNGLCLIPCONTROLPROC, glClipControl) X(PFNGLDRAWBUFFERSPROC, glDrawBuffers) \
 X(PFNGLREADBUFFERPROC, glReadBuffer) X(PFNGLPOLYGONOFFSETPROC, glPolygonOffset) X(PFNGLGETSTRINGPROC, glGetString) X(PFNGLFINISHPROC, glFinish) \
 X(PFNGLGETUNIFORMBLOCKINDEXPROC, glGetUniformBlockIndex) X(PFNGLUNIFORMBLOCKBINDINGPROC, glUniformBlockBinding) X(PFNGLUNIFORM1IPROC, glUniform1i) X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays)
FUNCS(GLF)
#define GL_FACING GL_CCW
#include "../src/gfx_gl.inc"
bool glInitHeadless() {
    auto gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay d = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr); if (!eglInitialize(d, nullptr, nullptr)) return false; eglBindAPI(EGL_OPENGL_API);
    EGLint ca[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE}; EGLConfig c; EGLint n; eglChooseConfig(d, ca, &c, 1, &n);
    EGLint xa[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
    EGLContext x = eglCreateContext(d, n ? c : (EGLConfig)0, EGL_NO_CONTEXT, xa); if (!x || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x)) return false;
#define LD(T, n) n = (T)eglGetProcAddress(#n); if (!n) { fprintf(stderr, "missing %s\n", #n); return false; }
    FUNCS(LD)
    glClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE); glSetup(); return true;
}
namespace gfx { void requestCapture() {} bool takeCapture(int&, int&, uint8_t*&) { return false; } }
void glReadBack(std::vector<uint8_t>& out) { out.resize((size_t)gPlat.pxW * gPlat.pxH * 4); glBindFramebuffer(GL_FRAMEBUFFER, fbo[gfx::T_BACK]); glReadBuffer(GL_COLOR_ATTACHMENT0); glReadPixels(0, 0, gPlat.pxW, gPlat.pxH, GL_RGBA, GL_UNSIGNED_BYTE, out.data()); }
size_t glBufferBytes() { return gBytes; }
