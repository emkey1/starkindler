// WebGL 2 for the drawing code in src/gfx_gl.inc: each gl function is one the page provides (see page.js).
#include <cstdint>
#include <cstring>
typedef unsigned int GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei; typedef unsigned char GLboolean; typedef long GLsizeiptr;
#define GL(name) __attribute__((import_module("gl"), import_name(#name)))
extern "C" {
GL(glGenBuffers) void glGenBuffers(GLsizei n, GLuint* out);
GL(glBindBuffer) void glBindBuffer(GLenum t, GLuint b);
GL(glBufferData) void glBufferData(GLenum t, GLsizeiptr n, const void* p, GLenum use);
GL(glDeleteBuffers) void glDeleteBuffers(GLsizei n, const GLuint* b);
GL(glBindBufferBase) void glBindBufferBase(GLenum t, GLuint i, GLuint b);
GL(glCreateShader) GLuint glCreateShader(GLenum t);
GL(glShaderSource) void glShaderSource(GLuint s, GLsizei n, const char* const* src, const GLint* len);
GL(glCompileShader) void glCompileShader(GLuint s);
GL(glGetShaderiv) void glGetShaderiv(GLuint s, GLenum what, GLint* out);
GL(glGetShaderInfoLog) void glGetShaderInfoLog(GLuint s, GLsizei max, GLsizei* len, char* out);
GL(glCreateProgram) GLuint glCreateProgram();
GL(glAttachShader) void glAttachShader(GLuint p, GLuint s);
GL(glLinkProgram) void glLinkProgram(GLuint p);
GL(glGetProgramiv) void glGetProgramiv(GLuint p, GLenum what, GLint* out);
GL(glGetProgramInfoLog) void glGetProgramInfoLog(GLuint p, GLsizei max, GLsizei* len, char* out);
GL(glUseProgram) void glUseProgram(GLuint p);
GL(glGetUniformLocation) GLint glGetUniformLocation(GLuint p, const char* name);
GL(glGetUniformBlockIndex) GLuint glGetUniformBlockIndex(GLuint p, const char* name);
GL(glUniformBlockBinding) void glUniformBlockBinding(GLuint p, GLuint block, GLuint slot);
GL(glUniform1i) void glUniform1i(GLint l, GLint v);
GL(glUniformMatrix4fv) void glUniformMatrix4fv(GLint l, GLsizei n, GLboolean flip, const float* m);
GL(glUniform4fv) void glUniform4fv(GLint l, GLsizei n, const float* v);
GL(glGenVertexArrays) void glGenVertexArrays(GLsizei n, GLuint* out);
GL(glBindVertexArray) void glBindVertexArray(GLuint v);
GL(glDeleteVertexArrays) void glDeleteVertexArrays(GLsizei n, const GLuint* v);
GL(glEnableVertexAttribArray) void glEnableVertexAttribArray(GLuint i);
GL(glVertexAttribPointer) void glVertexAttribPointer(GLuint i, GLint n, GLenum t, GLboolean norm, GLsizei stride, const void* off);
GL(glGenTextures) void glGenTextures(GLsizei n, GLuint* out);
GL(glBindTexture) void glBindTexture(GLenum t, GLuint x);
GL(glActiveTexture) void glActiveTexture(GLenum t);
GL(glTexImage2D) void glTexImage2D(GLenum t, GLint level, GLint kind, GLsizei w, GLsizei h, GLint border, GLenum form, GLenum type, const void* p);
GL(glTexImage3D) void glTexImage3D(GLenum t, GLint level, GLint kind, GLsizei w, GLsizei h, GLsizei d, GLint border, GLenum form, GLenum type, const void* p);
GL(glTexSubImage3D) void glTexSubImage3D(GLenum t, GLint level, GLint x, GLint y, GLint z, GLsizei w, GLsizei h, GLsizei d, GLenum form, GLenum type, const void* p);
GL(glDeleteShader) void glDeleteShader(GLuint s);
GL(glTexParameteri) void glTexParameteri(GLenum t, GLenum what, GLint v);
GL(glGenerateMipmap) void glGenerateMipmap(GLenum t);
GL(glGenFramebuffers) void glGenFramebuffers(GLsizei n, GLuint* out);
GL(glBindFramebuffer) void glBindFramebuffer(GLenum t, GLuint f);
GL(glFramebufferTexture2D) void glFramebufferTexture2D(GLenum t, GLenum at, GLenum kind, GLuint x, GLint level);
GL(glCheckFramebufferStatus) GLenum glCheckFramebufferStatus(GLenum t);
GL(glDrawBuffers) void glDrawBuffers(GLsizei n, const GLenum* b);
GL(glReadBuffer) void glReadBuffer(GLenum b);
GL(glViewport) void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
GL(glClear) void glClear(GLbitfield m);
GL(glClearColor) void glClearColor(float r, float g, float b, float a);
GL(glEnable) void glEnable(GLenum c);
GL(glDisable) void glDisable(GLenum c);
GL(glDepthFunc) void glDepthFunc(GLenum f);
GL(glDepthMask) void glDepthMask(GLboolean on);
GL(glBlendFuncSeparate) void glBlendFuncSeparate(GLenum a, GLenum b, GLenum c, GLenum d);
GL(glCullFace) void glCullFace(GLenum f);
GL(glFrontFace) void glFrontFace(GLenum f);
GL(glPolygonOffset) void glPolygonOffset(float f, float u);
GL(glDrawElements) void glDrawElements(GLenum m, GLsizei n, GLenum t, const void* off);
GL(glDrawArrays) void glDrawArrays(GLenum m, GLint first, GLsizei n);
}
static const unsigned char* glGetString(GLenum) { return (const unsigned char*)"WebGL 2"; }
enum : GLenum { GL_DEPTH_BUFFER_BIT = 0x100, GL_COLOR_BUFFER_BIT = 0x4000, GL_TRIANGLES = 4, GL_LEQUAL = 0x203, GL_GREATER = 0x204, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA = 0x303, GL_ZERO = 0, GL_ONE = 1, GL_NONE = 0, GL_FRONT = 0x404, GL_BACK = 0x405,
    GL_CW = 0x900, GL_CCW = 0x901, GL_CULL_FACE = 0xB44, GL_DEPTH_TEST = 0xB71, GL_BLEND = 0xBE2, GL_TEXTURE_2D = 0xDE1, GL_BYTE = 0x1400, GL_UNSIGNED_BYTE = 0x1401, GL_SHORT = 0x1402, GL_UNSIGNED_INT = 0x1405, GL_FLOAT = 0x1406, GL_HALF_FLOAT = 0x140B,
    GL_DEPTH_COMPONENT = 0x1902, GL_RGBA = 0x1908, GL_RENDERER = 0x1F01, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_LINEAR_MIPMAP_LINEAR = 0x2703, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803,
    GL_POLYGON_OFFSET_FILL = 0x8037, GL_RGBA8 = 0x8058, GL_CLAMP_TO_EDGE = 0x812F, GL_TEXTURE0 = 0x84C0, GL_TEXTURE1 = 0x84C1, GL_TEXTURE2 = 0x84C2, GL_TEXTURE4 = 0x84C4, GL_TEXTURE8 = 0x84C8, GL_TEXTURE9 = 0x84C9, GL_TEXTURE10 = 0x84CA, GL_TEXTURE11 = 0x84CB, GL_TEXTURE12 = 0x84CC, GL_TEXTURE15 = 0x84CF, GL_TEXTURE_3D = 0x806F, GL_RGBA8UI = 0x8D7C, GL_R8UI = 0x8232, GL_RGBA_INTEGER = 0x8D99, GL_RED_INTEGER = 0x8D94, GL_RGBA16F = 0x881A, GL_TEXTURE_COMPARE_MODE = 0x884C, GL_TEXTURE_COMPARE_FUNC = 0x884D, GL_COMPARE_REF_TO_TEXTURE = 0x884E,
    GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER = 0x8893, GL_STREAM_DRAW = 0x88E0, GL_STATIC_DRAW = 0x88E4, GL_UNIFORM_BUFFER = 0x8A11, GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER = 0x8B31, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82,
    GL_TEXTURE_2D_ARRAY = 0x8C1A, GL_DEPTH_COMPONENT32F = 0x8CAC, GL_FRAMEBUFFER_COMPLETE = 0x8CD5, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00, GL_FRAMEBUFFER = 0x8D40, GL_INVALID_INDEX = 0xFFFFFFFFu };
constexpr GLboolean GL_FALSE = 0, GL_TRUE = 1;
#define GL_ES_PAGE 1
#define GL_FACING GL_CW // turning the picture over (see vertexSource) turns the triangles round as well
#include "../src/gfx_gl.inc"
__attribute__((export_name("drawSetup"), used)) extern "C" void drawSetup() { glSetup(); }
namespace gfx { void requestCapture() {} bool takeCapture(int&, int&, uint8_t*&) { return false; } }
