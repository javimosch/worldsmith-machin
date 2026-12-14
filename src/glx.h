// The GL calls raylib does not cover (cubemap targets, MRT, float readback). Thin: no logic here.
#ifndef GLX_H
#define GLX_H
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

static inline int gx_finish_program(int p) {
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (ok) return p;
    char log[4096]; GLuint sh[2]; GLsizei n = 0;
    glGetAttachedShaders(p, 2, &n, sh);
    for (int i = 0; i < n; i++) { glGetShaderiv(sh[i], GL_COMPILE_STATUS, &ok); if (!ok) { glGetShaderInfoLog(sh[i], sizeof log, NULL, log); fprintf(stderr, "shader: %s\n", log); } }
    glGetProgramInfoLog(p, sizeof log, NULL, log); fprintf(stderr, "link: %s\n", log);
    return 0;
}
// Mesa compiles inside the calling thread (seconds for the elevation shader), so programs are built on a worker
// thread with its own context that shares objects with the window's. GLFW is inside libraylib.a; only these
// prototypes are needed.
typedef struct GLFWwindow GLFWwindow;
extern GLFWwindow* glfwGetCurrentContext(void);
extern void glfwWindowHint(int hint, int value);
extern GLFWwindow* glfwCreateWindow(int w, int h, const char* title, void* monitor, GLFWwindow* share);
extern void glfwMakeContextCurrent(GLFWwindow* window);
static struct { pthread_t thread; GLFWwindow* ctx; char* vs; char* fs; int program; int done; } gx_job;
static void* gx_compile_thread(void* arg) {
    (void)arg;
    if (gx_job.ctx) glfwMakeContextCurrent(gx_job.ctx);
    const char* src[2] = { gx_job.vs, gx_job.fs };
    static const GLenum kind[2] = { GL_VERTEX_SHADER, GL_FRAGMENT_SHADER };
    GLuint p = glCreateProgram();
    for (int i = 0; i < 2; i++) {
        GLuint s = glCreateShader(kind[i]);
        glShaderSource(s, 1, &src[i], NULL);
        glCompileShader(s);
        glAttachShader(p, s);
        glDeleteShader(s);
    }
    glLinkProgram(p);
    gx_job.program = gx_finish_program((int)p);
    glFinish();
    if (gx_job.ctx) glfwMakeContextCurrent(NULL);
    __atomic_store_n(&gx_job.done, 1, __ATOMIC_RELEASE);
    return NULL;
}
static inline void gx_compile_start(const char* vs, const char* fs) {
    if (!gx_job.ctx) {
        GLFWwindow* main_window = glfwGetCurrentContext();
        glfwWindowHint(0x00020004 /* GLFW_VISIBLE */, 0);
        gx_job.ctx = glfwCreateWindow(1, 1, "", NULL, main_window);
        glfwMakeContextCurrent(main_window);
    }
    gx_job.vs = strdup(vs); gx_job.fs = strdup(fs); gx_job.done = 0;
    // without a second context the thread would have none: build here instead
    if (!gx_job.ctx || pthread_create(&gx_job.thread, NULL, gx_compile_thread, NULL)) { gx_job.thread = 0; gx_compile_thread(NULL); }
}
static inline int gx_compile_done(void) { return __atomic_load_n(&gx_job.done, __ATOMIC_ACQUIRE); }
static inline int gx_compile_result(void) {
    if (gx_job.thread) pthread_join(gx_job.thread, NULL);
    gx_job.thread = 0;
    free(gx_job.vs); free(gx_job.fs);
    return gx_job.program;
}
static inline int gx_program(const char* vs, const char* fs) { gx_compile_start(vs, fs); return gx_compile_result(); }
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
// ---- generic targets for upstream's passes. fmt: 0 rgba32f, 1 rgba16f, 2 r32f, 3 rgba8
static inline int gx_texf(int size, int fmt) {
    static const GLenum in[4] = { GL_RGBA32F, GL_RGBA16F, GL_R32F, GL_RGBA8 };
    int t = gx_cube(size);
    for (int i = 0; i < 6; i++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, in[fmt], size, size, 0, fmt == 2 ? GL_RED : GL_RGBA, fmt == 3 ? GL_UNSIGNED_BYTE : GL_FLOAT, NULL);
    return t;
}
static inline void gx_upload_rgba(int tex, int face, int size, const void* data) {
    glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
    glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, 0, 0, size, size, GL_RGBA, GL_FLOAT, data);
}
static inline int gx_tex2d(int w, int h, const void* data) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, w, h, 0, GL_RGBA, GL_FLOAT, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return (int)t;
}
static inline void gx_drop(int tex) { GLuint t = tex; glDeleteTextures(1, &t); }
// colour targets of one cube face; unused slots are 0
static inline int gx_faces(int fbo, int face, int size, int n, int t0, int t1, int t2, int t3, int t4, int t5) {
    int t[6] = { t0, t1, t2, t3, t4, t5 };
    GLenum bufs[6];
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    for (int i = 0; i < 6; i++) {
        bufs[i] = GL_COLOR_ATTACHMENT0 + i;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, i < n ? t[i] : 0, 0);
    }
    glDrawBuffers(n, bufs);
    glViewport(0, 0, size, size);
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}
// heavy shaders are drawn in tiles so that no single draw stalls the GPU
static inline void gx_draw_tiled(int vao, int size, int tile) {
    glEnable(GL_SCISSOR_TEST);
    glBindVertexArray(vao);
    for (int y = 0; y < size; y += tile)
        for (int x = 0; x < size; x += tile) { glScissor(x, y, tile, tile); glDrawArrays(GL_TRIANGLES, 0, 3); glFlush(); }
    glDisable(GL_SCISSOR_TEST);
}
static inline void gx_read_r(int size, void* out) { glReadBuffer(GL_COLOR_ATTACHMENT0); glReadPixels(0, 0, size, size, GL_RED, GL_FLOAT, out); }
static inline void gx_u1ui(int p, const char* n, long long x) { glUniform1ui(glGetUniformLocation(p, n), (GLuint)x); }
static inline void gx_u2f(int p, const char* n, double x, double y) { glUniform2f(glGetUniformLocation(p, n), (float)x, (float)y); }
static inline void gx_u4f(int p, const char* n, double x, double y, double z, double w) { glUniform4f(glGetUniformLocation(p, n), (float)x, (float)y, (float)z, (float)w); }
static inline void gx_bind_2d(int unit, int tex) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_2D, tex); }
// ---- instanced segment quads (rivers): a and b are count*4 floats
static inline int gx_segments(const void* a, const void* b, int count) {
    static const float quad[8] = { -1, -1, 1, -1, -1, 1, 1, 1 };
    static GLuint vao, vbo[3];
    if (!vao) { glGenVertexArrays(1, &vao); glGenBuffers(3, vbo); }
    glBindVertexArray(vao);
    const void* data[3] = { quad, a, b };
    for (int i = 0; i < 3; i++) {
        glBindBuffer(GL_ARRAY_BUFFER, vbo[i]);
        glBufferData(GL_ARRAY_BUFFER, i ? (GLsizeiptr)count * 16 : (GLsizeiptr)sizeof quad, data[i], GL_STATIC_DRAW);
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, i ? 4 : 2, GL_FLOAT, GL_FALSE, 0, 0);
        glVertexAttribDivisor(i, i ? 1 : 0);
    }
    glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER, 0);
    return (int)vao;
}
static inline void gx_draw_segments(int vao, int count) {
    glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND); glBlendEquation(GL_MAX); glBlendFunc(GL_ONE, GL_ONE);
    glBindVertexArray(vao);
    if (count > 0) glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
    glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_BLEND);
}
static inline int gx_error(void) { return (int)glGetError(); }
static inline const char* gx_renderer(void) { return (const char*)glGetString(GL_RENDERER); }
#endif
