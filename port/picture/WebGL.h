// OpenGL for a page: a browser lets one thread only have a WebGL context, and the game draws on several. So the calls are
// written down, with what they point to, and made together on the page's own thread: a frame's when the browser wants
// one, others when somebody waits for an answer. Whoever calls these has the device's lock.
#ifndef TD_PICTURE_WEBGL_H
#define TD_PICTURE_WEBGL_H

#include <GLES3/gl3.h>
#include <new>
#include <stddef.h>
#include <string.h>
#include <type_traits>

bool WebGLStart(const char *canvas);        // makes the context; false if there is no WebGL 2
void WebGLShow();                           // the frame is whole. Waits while the one before isn't shown yet

// a place for a call and as much data behind it
void *WebGLPut(void (*run)(void *call), size_t size, size_t data);
void WebGLWait(void (*run)(void *call), void *call);        // makes it, and all before, now

template <class Call> void WebGLQueue(const Call &call, const void *data = NULL, size_t size = 0)
{
    static_assert(std::is_trivially_copyable<Call>::value && alignof(Call) <= 8, "it's moved as bytes");
    char *at = (char *)WebGLPut([](void *put) { Call &made = *(Call *)put; made((const char *)put + ((sizeof(Call) + 7) & ~7)); },
                                (sizeof(Call) + 7) & ~7, size);
    new (at) Call(call);
    if (size != 0)
        memcpy(at + ((sizeof(Call) + 7) & ~7), data, size);
}

// A call that only takes numbers is queued, one with a result is waited for. Those that point to something are below
template <auto Function> struct WebGL;
template <class... Values, void (*Function)(Values...)> struct WebGL<Function> {
    static void Call(Values... values) { WebGLQueue([=](const char *) { Function(values...); }); }
};
template <class Result, class... Values, Result (*Function)(Values...)> struct WebGL<Function> {
    static Result Call(Values... values)
    {
        Result result;
        auto call = [&]() { result = Function(values...); };
        WebGLWait([](void *made) { (*(decltype(call) *)made)(); }, &call);
        return result;
    }
};

#define WAITED(name, parameters, values) \
    template <> struct WebGL<&name> { \
        static void Call parameters \
        { \
            auto call = [&]() { name values; }; \
            WebGLWait([](void *made) { (*(decltype(call) *)made)(); }, &call); \
        } \
    };
WAITED(glGenTextures, (GLsizei count, GLuint *made), (count, made))
WAITED(glGenBuffers, (GLsizei count, GLuint *made), (count, made))
WAITED(glGenFramebuffers, (GLsizei count, GLuint *made), (count, made))
WAITED(glGenRenderbuffers, (GLsizei count, GLuint *made), (count, made))
WAITED(glGenVertexArrays, (GLsizei count, GLuint *made), (count, made))
WAITED(glGetIntegerv, (GLenum what, GLint *value), (what, value))
WAITED(glGetProgramiv, (GLuint of, GLenum what, GLint *value), (of, what, value))
WAITED(glGetShaderiv, (GLuint of, GLenum what, GLint *value), (of, what, value))
WAITED(glGetProgramInfoLog, (GLuint of, GLsizei size, GLsizei *length, GLchar *text), (of, size, length, text))
WAITED(glGetShaderInfoLog, (GLuint of, GLsizei size, GLsizei *length, GLchar *text), (of, size, length, text))
WAITED(glShaderSource, (GLuint of, GLsizei count, const GLchar *const *texts, const GLint *lengths), (of, count, texts, lengths))
WAITED(glReadPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels),
       (x, y, width, height, format, type, pixels))
#undef WAITED

#define DELETED(name) \
    template <> struct WebGL<&name> { \
        static void Call(GLsizei count, const GLuint *which) \
        { \
            WebGLQueue([=](const char *data) { name(count, (const GLuint *)data); }, which, count * sizeof(GLuint)); \
        } \
    };
DELETED(glDeleteTextures)
DELETED(glDeleteFramebuffers)
DELETED(glDeleteRenderbuffers)
#undef DELETED

template <> struct WebGL<&glDrawBuffers> {
    static void Call(GLsizei count, const GLenum *which)
    {
        WebGLQueue([=](const char *data) { glDrawBuffers(count, (const GLenum *)data); }, which, count * sizeof(GLenum));
    }
};

#define VALUES(name, type, each) \
    template <> struct WebGL<&name> { \
        static void Call(GLint at, GLsizei count, const type *values) \
        { \
            WebGLQueue([=](const char *data) { name(at, count, (const type *)data); }, values, count * each * sizeof(type)); \
        } \
    };
VALUES(glUniform3fv, GLfloat, 3)
VALUES(glUniform4fv, GLfloat, 4)
VALUES(glUniform4iv, GLint, 4)
#undef VALUES

template <> struct WebGL<&glUniformMatrix4fv> {
    static void Call(GLint at, GLsizei count, GLboolean isTurned, const GLfloat *values)
    {
        WebGLQueue([=](const char *data) { glUniformMatrix4fv(at, count, isTurned, (const GLfloat *)data); }, values,
                   count * 16 * sizeof(GLfloat));
    }
};
template <> struct WebGL<&glBufferSubData> {
    static void Call(GLenum target, GLintptr at, GLsizeiptr size, const void *values)
    {
        WebGLQueue([=](const char *data) { glBufferSubData(target, at, size, data); }, values, size);
    }
};
// always four bytes for a texel
template <> struct WebGL<&glTexImage2D> {
    static void Call(GLenum target, GLint level, GLint inside, GLsizei width, GLsizei height, GLint border, GLenum format,
                     GLenum type, const void *pixels)
    {
        bool hasPixels = pixels != NULL;
        WebGLQueue([=](const char *data) {
            glTexImage2D(target, level, inside, width, height, border, format, type, hasPixels ? data : NULL);
        }, pixels, hasPixels ? (size_t)width * height * 4 : 0);
    }
};

#endif
