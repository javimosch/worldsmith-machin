// The GL calls raylib does not cover (cubemap targets, MRT, float readback). Thin: no logic here.
#ifndef GLX_H
#define GLX_H
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <stdint.h>

static inline int gx_shader(int kind, const char* src) {
    GLuint s = glCreateShader(kind);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[4096]; glGetShaderInfoLog(s, sizeof log, NULL, log); fprintf(stderr, "shader: %s\n", log); return 0; }
    return (int)s;
}
static inline int gx_program(const char* vs, const char* fs) {
    int v = gx_shader(GL_VERTEX_SHADER, vs), f = gx_shader(GL_FRAGMENT_SHADER, fs);
    if (!v || !f) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(p, sizeof log, NULL, log); fprintf(stderr, "link: %s\n", log); return 0; }
    glDeleteShader(v); glDeleteShader(f);
    return (int)p;
}
static inline int gx_vao(void) { GLuint v; glGenVertexArrays(1, &v); return (int)v; }
static inline int gx_fbo(void) { GLuint f; glGenFramebuffers(1, &f); return (int)f; }
static inline int gx_cube(int size) {
    GLuint t; glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_CUBE_MAP, t);
    for (int i = 0; i < 6; i++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA32F, size, size, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    return (int)t;
}
static inline int gx_cube_r(int size) {
    int t = gx_cube(size);   // sets filtering and wrapping
    for (int i = 0; i < 6; i++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_R32F, size, size, 0, GL_RED, GL_FLOAT, NULL);
    return t;
}
static inline void gx_upload_r(int tex, int face, int size, const void* data) {
    glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
    glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, 0, 0, size, size, GL_RED, GL_FLOAT, data);
}
// bind one face of two cubemaps as the two colour targets; returns 1 when complete
static inline int gx_target(int fbo, int t0, int t1, int face, int size) {
    static const GLenum bufs[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, bufs[0], GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, t0, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, bufs[1], GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, t1, 0);
    glDrawBuffers(2, bufs);
    glViewport(0, 0, size, size);
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}
static inline void gx_screen(int w, int h) { glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, w, h); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); }
static inline void gx_read(int size, void* out) { glReadBuffer(GL_COLOR_ATTACHMENT0); glReadPixels(0, 0, size, size, GL_RGBA, GL_FLOAT, out); }
static inline void gx_use(int p) { glUseProgram(p); }
static inline void gx_u1i(int p, const char* n, int x) { glUniform1i(glGetUniformLocation(p, n), x); }
static inline void gx_u1f(int p, const char* n, double x) { glUniform1f(glGetUniformLocation(p, n), (float)x); }
static inline void gx_u3f(int p, const char* n, double x, double y, double z) { glUniform3f(glGetUniformLocation(p, n), (float)x, (float)y, (float)z); }
static inline void gx_bind_cube(int unit, int tex) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_CUBE_MAP, tex); }
static inline void gx_draw(int vao) { glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES, 0, 3); }
// hand the context back to raylib
static inline void gx_end(void) { glBindVertexArray(0); glUseProgram(0); glActiveTexture(GL_TEXTURE0); glEnable(GL_BLEND); }
static inline void gx_finish(void) { glFinish(); }
static inline int gx_error(void) { return (int)glGetError(); }
static inline const char* gx_renderer(void) { return (const char*)glGetString(GL_RENDERER); }
#endif
