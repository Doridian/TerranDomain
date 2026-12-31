// first, as the game has macros that these headers trip over: min and max
#include <GLES3/gl3.h>
#include <SDL3/SDL.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <stddef.h>
#include <stdio.h>
#include <vector>

#include "OpenGL.h"
#ifdef __EMSCRIPTEN__
#include "WebGL.h"
#endif

#include "../platform/PixelFormats.h"
#include "../render/Device.h"
#include "../render/Surface.h"

#include "../../src/common/Look.h"
#include "../../src/lle/GEPixelFormat.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GETexture.h"

// OpenGL's functions, which the driver is asked for: a program that is linked with them starts on fewer systems.
#define FUNCTIONS(F) \
    F(ActiveTexture) F(AttachShader) F(BindBuffer) F(BindFramebuffer) F(BindRenderbuffer) F(BindTexture) \
    F(BindVertexArray) F(BlendFunc) F(BlitFramebuffer) F(BufferData) F(BufferSubData) F(CheckFramebufferStatus) \
    F(Clear) F(ClearColor) F(ClearDepthf) F(ColorMask) F(CompileShader) F(CreateProgram) F(CreateShader) F(CullFace) \
    F(DeleteFramebuffers) F(DeleteRenderbuffers) F(DeleteTextures) F(DepthFunc) F(DepthMask) F(DepthRangef) F(Disable) \
    F(DrawArrays) F(DrawBuffers) F(DrawElements) F(Enable) F(EnableVertexAttribArray) F(FramebufferRenderbuffer) \
    F(FramebufferTexture2D) F(FrontFace) F(GenBuffers) F(GenFramebuffers) F(GenRenderbuffers) F(GenTextures) \
    F(GenVertexArrays) F(GetIntegerv) F(GetProgramInfoLog) F(GetProgramiv) F(GetShaderInfoLog) F(GetShaderiv) F(GetString) \
    F(GetUniformLocation) F(LinkProgram) F(PixelStorei) F(PolygonOffset) F(ReadBuffer) F(ReadPixels) F(RenderbufferStorage) \
    F(RenderbufferStorageMultisample) F(Scissor) \
    F(ShaderSource) F(TexImage2D) F(TexParameteri) F(Uniform1f) F(Uniform1i) F(Uniform2f) F(Uniform3fv) F(Uniform4fv) \
    F(Uniform4iv) F(UniformMatrix4fv) F(UseProgram) F(VertexAttribPointer) F(Viewport)

struct Functions {
#define DECLARE(name) decltype(&gl##name) name;
    FUNCTIONS(DECLARE)
#undef DECLARE
};

static Functions gl;

// Direct3D's pixels have their middle at whole numbers, OpenGL's between them; rows go down in Direct3D, and so they do
// here in the picture's memory, so y is turned over.
static bool sIsES = true;            // or OpenGL 3.3, whose shaders only begin with another line

static const char kVertexShader[] = R"(precision highp float;
layout(location = 0) in vec3 aPoint;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aColor;                    // blue, green, red, alpha
layout(location = 3) in vec2 aCoordinate;
uniform mat4 uWorld, uView, uProjection;
uniform vec2 uPixel;                                    // 1 / the view's size
uniform bool uIsLit, uIsMaterialUsed, uIsFine;          // fine: the other shader does it, for each pixel
uniform vec3 uAmbient;
uniform vec4 uMaterial;
uniform vec4 uLights[8];                                // the place or the way to it, and 1 for a place; 2 for none
uniform vec3 uLightColors[8];
uniform vec4 uAttenuations[8];                          // and the range
uniform vec2 uFog;                                      // where it ends, and 1 / its length
uniform mat4 uToShadow;                                 // from the camera's space
uniform vec4 uShadow;                                   // 1 for shadows, what is left of the color in them, how far they
out vec4 vColor;                                        // go, the width of their edges
out vec3 vDark;                                         // the color in a shadow
out vec4 vShadow;                                       // the place in their picture, and the distance
out vec3 vPlace;                                        // in the camera's space
out vec3 vNormal;                                       // in the world
out vec2 vCoordinate;
out float vClear;                                       // of fog

void main()
{
    vec4 world = uWorld * vec4(aPoint, 1.0);
    vec4 view = uView * world;
    vec4 place = uProjection * view;
    gl_Position = vec4(place.x + uPixel.x * place.w, -place.y + uPixel.y * place.w, 2.0 * place.z - place.w, place.w);
    gl_PointSize = 1.0;
    vCoordinate = aCoordinate;
    vClear = clamp((uFog.x - view.z) * uFog.y, 0.0, 1.0);
    vColor = aColor.bgra;
    if (uIsLit) {
        vec4 material = uIsMaterialUsed ? uMaterial : vColor;
        mat3 turn = mat3(cross(uWorld[1].xyz, uWorld[2].xyz), cross(uWorld[2].xyz, uWorld[0].xyz),
                         cross(uWorld[0].xyz, uWorld[1].xyz));
        vec3 normal = turn * aNormal;
        if (dot(normal, normal) > 0.0)
            normal = normalize(normal) * sign(dot(uWorld[0].xyz, turn[0]));
        vNormal = normal;
        vec3 light = uAmbient;
        for (int i = 0; i < 8 && !uIsFine; i++) {
            vec3 way = uLights[i].xyz;
            float amount = 1.0;
            if (uLights[i].w > 1.5)
                continue;
            if (uLights[i].w > 0.5) {
                way -= world.xyz;
                float far = length(way);
                if (far > uAttenuations[i].w)
                    continue;
                amount = 1.0 / dot(uAttenuations[i].xyz, vec3(1.0, far, far * far));
                way /= max(far, 1e-6);
            } else
                way = normalize(way);
            light += uLightColors[i] * (amount * max(dot(normal, way), 0.0));
        }
        vColor = uIsFine ? material : clamp(vec4(material.rgb * light, material.a), 0.0, 1.0);
        vDark = clamp(material.rgb * uAmbient, 0.0, 1.0);
    } else {
        vDark = vColor.rgb * uShadow.y;
        vNormal = vec3(0.0);
    }
    vPlace = view.xyz;
    vec4 shadow = uToShadow * view;
    vShadow = vec4(shadow.x * 0.5 + 0.5, 0.5 - shadow.y * 0.5, shadow.z, view.z);
}
)";

static const char kFragmentShader[] = R"(precision highp float;
uniform sampler2D uTexture;
uniform ivec4 uStage;                                   // textured, color mode, alpha mode, keyed
uniform ivec4 uAlphaTest;                               // the comparison, the number
uniform float uBias;
uniform vec3 uFogColor;
uniform bool uHasFog;
uniform highp sampler2DShadow uShadows;
uniform vec4 uShadow;
uniform bool uIsFine;
uniform vec3 uAmbient;
uniform vec4 uLights[8];
uniform vec3 uLightColors[8];
in vec3 vNormal;
in vec4 vColor;
in vec3 vDark;
in vec4 vShadow;
in vec2 vCoordinate;
in float vClear;
in vec3 vPlace;
uniform mat4 uFromView;                                 // from the camera's space to the world
uniform vec4 uWater[4];                                 // the way to the light, and the time, or less than 0 for what
                                                        // isn't water; the light's color, the horizon's and the sky's
out vec4 oColor;

// Waves go in these directions, each shorter than the last one. Those shorter than a pixel, or nearly, would only flicker
vec2 GetSlope(vec2 place, float time)
{
    vec2 slope = vec2(0.0);
    vec2 way = vec2(0.8, 0.6);
    float often = 1.3;
    float steep = 0.035;
    float pixel = length(fwidth(place));
    for (int i = 0; i < 9; i++) {
        float seen = 1.0 - smoothstep(0.6, 2.0, pixel * often);
        float phase = dot(way, place) * often + time * sqrt(often) * 1.6 + float(i) * 1.7;
        vec2 wave = way * (cos(phase + 1.5 * sin(dot(way.yx, place) * often * 0.37)) * steep * seen);
        slope += wave;
        place += wave * 1.5;
        way = mat2(-0.55, 0.835, -0.835, -0.55) * way;
        often *= 1.53;
        steep *= 1.12;
    }
    return slope;
}

vec4 GetWater(vec4 color, float light)
{
    vec3 place = (uFromView * vec4(vPlace, 1.0)).xyz;
    vec3 toEye = normalize(uFromView[3].xyz - place);
    vec3 normal = normalize(vec3(-GetSlope(place.xy, uWater[0].w), 1.0));
    // those waves that turn away hide behind others, so that nothing is a mirror altogether
    float facing = max(dot(normal, toEye), 0.0) * 0.8 + 0.2;
    float mirrored = 0.04 + 1.6 * pow(1.0 - facing, 5.0);
    vec3 way = reflect(-toEye, normal);
    vec3 sky = mix(uWater[2].rgb, uWater[3].rgb, clamp(way.z * 1.6, 0.0, 1.0));
    float glitter = pow(max(dot(way, uWater[0].xyz), 0.0), 180.0) * light;
    // where nobody looks now it's darker, as its color is
    float seen = clamp(max(max(vColor.r, vColor.g), vColor.b) * 1.3, 0.0, 1.0);
    color.rgb *= 1.0 + dot(normal.xy, uWater[0].xy) * 2.5;
    color.rgb = mix(color.rgb, sky * seen, mirrored) + uWater[1].rgb * (glitter * seen);
    color.a = clamp(max(color.a, mirrored) + glitter, 0.0, 1.0) * step(0.004, color.a);
    return color;
}

// the share of the light that gets here
float GetLight()
{
    vec3 off = abs(vShadow.xyz - 0.5) * 2.0;
    float end = max(max(off.x, off.y), max(off.z, vShadow.w / uShadow.z));
    if (end >= 1.0)
        return 1.0;
    float light = 0.0;
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++)
            light += textureLod(uShadows, vShadow.xyz + vec3(float(x), float(y), 0.0) * uShadow.w, 0.0);
    }
    return mix(light / 9.0, 1.0, smoothstep(0.85, 1.0, end));
}

void main()
{
    vec4 color = vColor;
    float light = uShadow.x != 0.0 ? GetLight() : 1.0;
    if (uIsFine) {
        vec3 normal = dot(vNormal, vNormal) > 0.0 ? normalize(vNormal) : vec3(0.0);
        vec3 all = uAmbient * (0.95 + 0.15 * normal.z);         // more of it comes from above
        for (int i = 0; i < 8; i++) {
            if (uLights[i].w == 0.0)
                all += uLightColors[i] * (light * max(dot(normal, normalize(uLights[i].xyz)), 0.0));
        }
        color = clamp(vec4(vColor.rgb * all, vColor.a), 0.0, 1.0);
    } else if (light < 1.0)
        color.rgb = mix(vDark, vColor.rgb, light);
    vec4 lit = color;
    if (uStage.x != 0) {
        vec4 texel = texture(uTexture, vCoordinate, uBias);
        if (uStage.w != 0 && texel.a < 0.5)
            discard;
        color.rgb = uStage.y == 0 ? lit.rgb : uStage.y == 1 ? texel.rgb : lit.rgb * texel.rgb;
        color.a = uStage.w != 0 || uStage.z == 0 ? vColor.a : uStage.z == 1 ? texel.a : vColor.a * texel.a;
    }
    int alpha = int(color.a * 255.0 + 0.5);
    int wanted = uAlphaTest.y;
    if (uAlphaTest.x == 0 || uAlphaTest.x == 1 && alpha >= wanted || uAlphaTest.x == 2 && alpha > wanted
        || uAlphaTest.x == 3 && alpha != wanted || uAlphaTest.x == 4 && alpha == wanted
        || uAlphaTest.x == 5 && alpha < wanted || uAlphaTest.x == 6 && alpha <= wanted)
        discard;
    if (uWater[0].w >= 0.0)
        color = GetWater(color, light);
    if (uHasFog)
        color.rgb = mix(uFogColor, color.rgb, vClear);
    oColor = color;
}
)";

// a picture as it is, onto another of the same size
static const char kCopyVertexShader[] = R"(void main()
{
    gl_Position = vec4(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0, 0.0, 1.0);
}
)";

static const char kCopyFragmentShader[] = R"(precision highp float;
uniform sampler2D uTexture;
out vec4 oColor;

void main()
{
    oColor = texelFetch(uTexture, ivec2(gl_FragCoord.xy), 0);
}
)";

static const GLenum kMaxAnisotropy = 0x84ff;            // of an extension that everything has, so not in the header
static const GLenum kAnisotropy = 0x84fe;
static const GLint kMostShadowPixels = 4096;            // of the shadows' picture, on each side
#ifdef __EMSCRIPTEN__
static const GLint kShadowPixels = 2048;
#else
static const GLint kShadowPixels = kMostShadowPixels;
#endif
static const U32 kLeastSmoothed = 256;                  // smaller pictures aren't the game's window

static std::atomic<U32> gShownWidth(1024), gShownHeight(768), gShown(0);

unsigned int OpenGLGetShown() { return gShown; }

// A picture that somebody waits for.
static std::mutex gWantedAccess;
static std::condition_variable gWantedDone;
static const char *gWanted;
static U32 gShownSince;

class OpenGLDevice : public RenderDevice {
public:
    OpenGLDevice(SDL_Window *window, SDL_GLContext context) : mWindow(window), mContext(context), mDepth(0) {}

    bool Start();

    virtual void Enter();
    virtual void Leave();
    virtual U32 BeginShadows();
    virtual void Draw(const RenderState &state, U32 kind, const RenderVertex *vertices, U32 vertexCount,
                      const U16 *indices, U32 indexCount);
    virtual void Clear(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, const float *color);
    virtual void ClearDepth(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, float depth);
    virtual void Read(RenderSurface *surface);
    virtual void Exchange(RenderSurface *first, RenderSurface *second);
    virtual void Show(RenderSurface *surface, bool waitsForVSync);
    virtual void Forget(RenderSurface *surface);

private:
    // What the device has for a surface. Its texture is made again when the surface's memory has changed.
    struct Picture {
        GLuint mTexture = 0;
        GLuint mFramebuffer = 0;
        GLuint mDepth = 0;
        // The same with several samples for a pixel, of the color and the depth. What is flat goes to the picture
        // itself, as edges between two pixels would become half transparent here
        GLuint mSampledFramebuffer = 0;
        GLuint mSampled[2] = { 0, 0 };
        bool mIsSampled = false;        // the samples are what counts now
        U32 mChanges = 0;
        bool mIsKeyed = false;
    };

    void MakeCurrent(bool isMine);
    void Upload(RenderSurface *surface, Picture &picture, bool isKeyed);
    void UseTarget(RenderSurface *target, bool isSampled = false);
    void BeginSamples(RenderSurface *target);
    void EndSamples(RenderSurface *target, Picture &picture);
    void UseScissor(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom);
    void SetStates(const RenderState &state);
    void UseShadows(GLuint texture);
    GLuint MakeShadows(GLint size);
    void SaveWanted(RenderSurface *surface);
    GLuint MakeProgram(const char *vertexShader, const char *fragmentShader);
    bool Compile(GLuint program, GLenum kind, const char *source);
    GLint At(const char *name) { return gl.GetUniformLocation(mProgram, name); }

    SDL_Window *mWindow;
    SDL_GLContext mContext;
    std::recursive_mutex mAccess;       // whoever has it has the context
    U32 mDepth;
    std::map<RenderSurface *, Picture> mPictures;
    std::mutex mForgottenAccess;
    std::vector<RenderSurface *> mForgotten;
    std::vector<unsigned char> mPixels;
    GLuint mProgram, mCopyProgram;
    GLuint mArray, mCopyArray;
    GLint mSamples, mAnisotropy;        // 0 or 1: none
    GLuint mShadows, mNoShadows, mShadowFramebuffer;    // the picture, one of a pixel for when it's drawn, 0 without
    GLint mShadowPixels;
    GLuint mUsedShadows;
    GLuint mBuffers[2];
    U32 mUsed[2];                       // of the buffers, in bytes
    struct {
        GLint mWorld, mView, mProjection, mPixel, mIsLit, mIsMaterialUsed, mAmbient, mMaterial, mLights, mLightColors,
            mAttenuations, mFog, mStage, mAlphaTest, mBias, mFogColor, mHasFog,
            mToShadow, mShadow, mFromView, mWater, mIsFine;
    } mAt;
};

static const U32 kBufferSizes[2] = { 4 << 20, 1 << 20 };

// Only one thread at a time has the context. In a browser it's always the page's (WebGL.h)
void OpenGLDevice::MakeCurrent(bool isMine)
{
#ifndef __EMSCRIPTEN__
    SDL_GL_MakeCurrent(mWindow, isMine ? mContext : NULL);
#endif
}

void OpenGLDevice::Enter()
{
    mAccess.lock();
    if (mDepth++ == 0)
        MakeCurrent(true);
    std::vector<RenderSurface *> forgotten;
    {
        std::lock_guard<std::mutex> lock(mForgottenAccess);
        forgotten.swap(mForgotten);
    }
    // each time, as another surface may be made where one was
    for (RenderSurface *surface : forgotten) {
        std::map<RenderSurface *, Picture>::iterator found = mPictures.find(surface);
        if (found == mPictures.end())
            continue;
        gl.DeleteTextures(1, &found->second.mTexture);
        gl.DeleteFramebuffers(1, &found->second.mFramebuffer);
        gl.DeleteRenderbuffers(1, &found->second.mDepth);
        gl.DeleteFramebuffers(1, &found->second.mSampledFramebuffer);
        gl.DeleteRenderbuffers(2, found->second.mSampled);
        mPictures.erase(found);
    }
}

void OpenGLDevice::Leave()
{
    if (--mDepth == 0)
        MakeCurrent(false);
    mAccess.unlock();
}

bool OpenGLDevice::Compile(GLuint program, GLenum kind, const char *source)
{
    GLuint shader = gl.CreateShader(kind);
    GLint isFine;
    const char *sources[] = { sIsES ? "#version 300 es\n" : "#version 330 core\n", source };
    gl.ShaderSource(shader, 2, sources, NULL);
    gl.CompileShader(shader);
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &isFine);
    if (!isFine) {
        char text[2000];
        gl.GetShaderInfoLog(shader, sizeof(text), NULL, text);
        fprintf(stderr, "OpenGL: a shader isn't compiled: %s\n", text);
        return false;
    }
    gl.AttachShader(program, shader);
    return true;
}

GLuint OpenGLDevice::MakeProgram(const char *vertexShader, const char *fragmentShader)
{
    GLint isFine;
    GLuint program = gl.CreateProgram();
    if (!Compile(program, GL_VERTEX_SHADER, vertexShader) || !Compile(program, GL_FRAGMENT_SHADER, fragmentShader))
        return 0;
    gl.LinkProgram(program);
    gl.GetProgramiv(program, GL_LINK_STATUS, &isFine);
    if (!isFine) {
        char text[2000];
        gl.GetProgramInfoLog(program, sizeof(text), NULL, text);
        fprintf(stderr, "OpenGL: the shaders aren't linked: %s\n", text);
        return 0;
    }
    return program;
}

bool OpenGLDevice::Start()
{
    mProgram = MakeProgram(kVertexShader, kFragmentShader);
    mCopyProgram = MakeProgram(kCopyVertexShader, kCopyFragmentShader);
    if (mProgram == 0 || mCopyProgram == 0)
        return false;
    gl.UseProgram(mProgram);
    mAt = { At("uWorld"), At("uView"), At("uProjection"), At("uPixel"), At("uIsLit"), At("uIsMaterialUsed"),
            At("uAmbient"), At("uMaterial"), At("uLights"), At("uLightColors"), At("uAttenuations"), At("uFog"),
            At("uStage"), At("uAlphaTest"), At("uBias"), At("uFogColor"), At("uHasFog"),
            At("uToShadow"), At("uShadow"), At("uFromView"), At("uWater"), At("uIsFine") };
    gl.Uniform1i(At("uShadows"), 1);
    mShadows = mShadowFramebuffer = 0;
    mNoShadows = MakeShadows(1);
    mUsedShadows = 0;
    UseShadows(mNoShadows);
    mSamples = mAnisotropy = 0;
    if (gLook.mHasSmoothEdges)
        gl.GetIntegerv(GL_MAX_SAMPLES, &mSamples);
    if (gLook.mIsSharp)
        gl.GetIntegerv(kMaxAnisotropy, &mAnisotropy);
    mSamples = min(mSamples, 4);
    mAnisotropy = min(mAnisotropy, 8);
    gl.GenVertexArrays(1, &mCopyArray);
    gl.GenVertexArrays(1, &mArray);
    gl.BindVertexArray(mArray);
    gl.GenBuffers(2, mBuffers);
    gl.BindBuffer(GL_ARRAY_BUFFER, mBuffers[0]);
    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, mBuffers[1]);
    mUsed[0] = kBufferSizes[0];
    mUsed[1] = kBufferSizes[1];
    for (U32 i = 0; i < 4; i++)
        gl.EnableVertexAttribArray(i);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gl.FrontFace(GL_CCW);                       // clockwise as one sees it, as y is turned over
    return true;
}

// Every format as 32 bits; a transparent texel has no alpha, and any other all of it.
void OpenGLDevice::Upload(RenderSurface *surface, Picture &picture, bool isKeyed)
{
    U32 level = 0;
    if (picture.mTexture == 0)
        gl.GenTextures(1, &picture.mTexture);
    gl.BindTexture(GL_TEXTURE_2D, picture.mTexture);
    for (RenderSurface *each = surface; each != NULL; level++) {
        U32 width = each->GetWidth();
        U32 height = each->GetHeight();
        U32 format = each->GetPixelFormat();
        const Channel *channels = kChannels[format < 8 ? format : 0];
        U32 key, mask;
        surface->GetKey(format, key, mask);
        const unsigned char *pixels = NULL;
        if (each->HasMemory()) {
            mPixels.resize((size_t)width * height * 4);
            unsigned char *to = mPixels.data();
            if (format <= kPixelFormatX8R8G8B8 && !isKeyed) {
                U32 opaque = format == kPixelFormatX8R8G8B8 ? 0xff000000 : 0;
                for (U32 y = 0; y < height; y++) {
                    const U32 *from = (const U32 *)(each->GetMemoryAddress() + (size_t)y * each->GetBytesPerRow());
                    for (U32 x = 0; x < width; x++, to += 4) {
                        U32 pixel = from[x] | opaque;
                        pixel = (pixel & 0xff00ff00) | (pixel >> 16 & 0xff) | (pixel & 0xff) << 16;
                        memcpy(to, &pixel, 4);
                    }
                }
            } else for (U32 y = 0; y < height; y++) {
                for (U32 x = 0; x < width; x++, to += 4) {
                    U32 pixel = each->GetPixel(x, y);
                    for (U32 i = 0; i < 4; i++)
                        to[i] = ExpandChannel(pixel, channels[i]);
                    if (isKeyed)
                        to[3] = (pixel & mask) == key ? 0 : 255;
                }
            }
            pixels = mPixels.data();
        }
        gl.TexImage2D(GL_TEXTURE_2D, level, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        each = surface->GetType() == kSurfaceMipMappedTexture && each->GetAttachedSurfaceCount() > 0
            ? (RenderSurface *)each->GetAttachedSurface(0) : NULL;
    }
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, level - 1);
    picture.mChanges = surface->GetChanges();
    picture.mIsKeyed = isKeyed;
}

// What the picture has becomes what all of its samples have; the depths aren't kept, as this is when they are cleared.
void OpenGLDevice::BeginSamples(RenderSurface *target)
{
    U32 width = target->GetWidth();
    U32 height = target->GetHeight();
    UseTarget(target);                  // its texture is there now, and as it should be
    Picture &picture = mPictures[target];
    if (picture.mSampledFramebuffer == 0) {
        static const GLenum kFormats[2] = { GL_RGBA8, GL_DEPTH_COMPONENT24 };
        static const GLenum kPlaces[2] = { GL_COLOR_ATTACHMENT0, GL_DEPTH_ATTACHMENT };
        gl.GenFramebuffers(1, &picture.mSampledFramebuffer);
        gl.BindFramebuffer(GL_FRAMEBUFFER, picture.mSampledFramebuffer);
        gl.GenRenderbuffers(2, picture.mSampled);
        for (U32 i = 0; i < 2; i++) {
            gl.BindRenderbuffer(GL_RENDERBUFFER, picture.mSampled[i]);
            gl.RenderbufferStorageMultisample(GL_RENDERBUFFER, mSamples, kFormats[i], width, height);
            gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, kPlaces[i], GL_RENDERBUFFER, picture.mSampled[i]);
        }
        if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "OpenGL: no samples for a surface of %u x %u\n", width, height);
            mSamples = 0;
            return;
        }
    }
    gl.BindFramebuffer(GL_FRAMEBUFFER, picture.mSampledFramebuffer);
    gl.Disable(GL_BLEND);
    gl.Disable(GL_DEPTH_TEST);
    gl.Disable(GL_CULL_FACE);
    gl.Disable(GL_SCISSOR_TEST);
    gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl.Viewport(0, 0, width, height);
    gl.BindTexture(GL_TEXTURE_2D, picture.mTexture);
    gl.UseProgram(mCopyProgram);
    gl.BindVertexArray(mCopyArray);
    gl.DrawArrays(GL_TRIANGLES, 0, 3);
    gl.BindVertexArray(mArray);
    gl.UseProgram(mProgram);
    picture.mIsSampled = true;
}

void OpenGLDevice::EndSamples(RenderSurface *target, Picture &picture)
{
    U32 width = target->GetWidth();
    U32 height = target->GetHeight();
    gl.Disable(GL_SCISSOR_TEST);
    gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl.DepthMask(GL_TRUE);
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, picture.mSampledFramebuffer);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, picture.mFramebuffer);
    gl.BlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    picture.mIsSampled = false;
}

void OpenGLDevice::UseTarget(RenderSurface *target, bool isSampled)
{
    Picture &picture = mPictures[target];
    if (picture.mIsSampled) {
        if (isSampled && picture.mChanges == target->GetChanges()) {
            gl.BindFramebuffer(GL_FRAMEBUFFER, picture.mSampledFramebuffer);
            return;
        }
        EndSamples(target, picture);
    }
    bool isNew = picture.mTexture == 0;
    if (isNew || picture.mChanges != target->GetChanges())
        Upload(target, picture, false);
    if (picture.mFramebuffer == 0) {
        gl.GenFramebuffers(1, &picture.mFramebuffer);
        gl.BindFramebuffer(GL_FRAMEBUFFER, picture.mFramebuffer);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture.mTexture, 0);
        gl.GenRenderbuffers(1, &picture.mDepth);
        gl.BindRenderbuffer(GL_RENDERBUFFER, picture.mDepth);
        gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, target->GetWidth(), target->GetHeight());
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, picture.mDepth);
        if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            fprintf(stderr, "OpenGL: can't draw on a surface of %u x %u\n", target->GetWidth(), target->GetHeight());
    } else {
        gl.BindFramebuffer(GL_FRAMEBUFFER, picture.mFramebuffer);
        if (isNew)          // its first one was exchanged for none
            gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture.mTexture, 0);
    }
}

void OpenGLDevice::UseScissor(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom)
{
    left = max(left, 0);
    top = max(top, 0);
    right = min(right, (S32)target->GetWidth());
    bottom = min(bottom, (S32)target->GetHeight());
    gl.Enable(GL_SCISSOR_TEST);
    gl.Scissor(left, top, max(right - left, 0), max(bottom - top, 0));
}

void OpenGLDevice::Clear(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, const float *color)
{
    UseTarget(target);
    UseScissor(target, left, top, right, bottom);
    gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl.ClearColor(color[0], color[1], color[2], 1.0f);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    gl.Disable(GL_SCISSOR_TEST);
    target->SetDrawn();
}

void OpenGLDevice::ClearDepth(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, float depth)
{
    if (mSamples > 1 && !mPictures[target].mIsSampled && target->GetWidth() >= kLeastSmoothed && target->GetHeight() >= kLeastSmoothed)
        BeginSamples(target);
    UseTarget(target, true);
    UseScissor(target, left, top, right, bottom);
    gl.DepthMask(GL_TRUE);
    gl.ClearDepthf(depth);
    gl.Clear(GL_DEPTH_BUFFER_BIT);
    gl.Disable(GL_SCISSOR_TEST);
}

// --- shadows: a picture of depths, which the shader compares with

GLuint OpenGLDevice::MakeShadows(GLint size)
{
    GLuint texture;
    gl.GenTextures(1, &texture);
    gl.BindTexture(GL_TEXTURE_2D, texture);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    return texture;
}

// The one that the shader looks at. It can't be the one that is drawn on
void OpenGLDevice::UseShadows(GLuint texture)
{
    if (texture == mUsedShadows)
        return;
    gl.ActiveTexture(GL_TEXTURE1);
    gl.BindTexture(GL_TEXTURE_2D, texture);
    gl.ActiveTexture(GL_TEXTURE0);
    mUsedShadows = texture;
}

U32 OpenGLDevice::BeginShadows()
{
    static const GLenum kNone = GL_NONE;
    if (mShadowFramebuffer == 0) {
        gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &mShadowPixels);
        mShadowPixels = min(mShadowPixels, kShadowPixels);
        mShadows = MakeShadows(mShadowPixels);
        gl.GenFramebuffers(1, &mShadowFramebuffer);
        gl.BindFramebuffer(GL_FRAMEBUFFER, mShadowFramebuffer);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, mShadows, 0);
        gl.DrawBuffers(1, &kNone);
        gl.ReadBuffer(GL_NONE);
        if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "OpenGL: no shadows, of %d pixels\n", mShadowPixels);
            mShadowPixels = 0;
        }
    }
    if (mShadowPixels == 0)
        return 0;
    UseShadows(mNoShadows);
    gl.BindFramebuffer(GL_FRAMEBUFFER, mShadowFramebuffer);
    gl.Disable(GL_SCISSOR_TEST);
    gl.DepthMask(GL_TRUE);
    gl.ClearDepthf(1.0f);
    gl.Clear(GL_DEPTH_BUFFER_BIT);
    return mShadowPixels;
}

static void Switch(GLenum what, bool isOn)
{
    if (isOn)
        gl.Enable(what);
    else
        gl.Disable(what);
}

void OpenGLDevice::SetStates(const RenderState &state)
{
    static const GLenum kCompares[8] = { GL_NEVER, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_NOTEQUAL, GL_GEQUAL, GL_GREATER, GL_ALWAYS };
    static const GLenum kFactors[11] = { GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA,
                                         GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR,
                                         GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA_SATURATE };
    U32 source = state.mBlendingSource;
    U32 destination = state.mBlendingDestination;
    if (source == kBlendBothSourceAlpha || source == kBlendBothInverseSourceAlpha) {
        destination = source == kBlendBothSourceAlpha ? kBlendInverseSourceAlpha : kBlendSourceAlpha;
        source = source == kBlendBothSourceAlpha ? kBlendSourceAlpha : kBlendInverseSourceAlpha;
    }
    gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);      // the pictures drawn on have no alpha
    Switch(GL_BLEND, source != kBlendOne || destination != kBlendZero);
    gl.BlendFunc(kFactors[min(source, 10u)], kFactors[min(destination, 10u)]);
    Switch(GL_DEPTH_TEST, state.mZBuffer != 0);
    gl.DepthMask((state.mZBuffer & kZBufferWrite) != 0);
    gl.DepthFunc(kCompares[state.mZCompare & 7]);
    Switch(GL_CULL_FACE, state.mCulling == kCullClockwise || state.mCulling == kCullCounterclockwise);
    gl.CullFace(state.mCulling == kCullClockwise ? GL_FRONT : GL_BACK);
    if (state.mShadow == kShadowCast) {
        gl.Viewport(0, 0, mShadowPixels, mShadowPixels);
        gl.PolygonOffset(2.0f, 4.0f);           // or things would shade themselves
        gl.Enable(GL_POLYGON_OFFSET_FILL);
    } else {
        gl.Viewport(state.mViewport[0], state.mViewport[1], state.mViewport[2], state.mViewport[3]);
        gl.Disable(GL_POLYGON_OFFSET_FILL);
    }
    float shadow[4] = { state.mShadow == kShadowReceive ? 1.0f : 0.0f, state.mShadowRest, state.mShadowEnd, state.mShadowBlur };
    gl.Uniform4fv(mAt.mShadow, 1, shadow);
    float water[4][4] = {};
    water[0][3] = -1.0f;
    if (state.mIsWater) {
        for (U32 i = 0; i < 3; i++) {
            water[0][i] = state.mToSun[i];
            water[1][i] = state.mSunColor[i];
            water[2][i] = state.mSkyColors[0][i];
            water[3][i] = state.mSkyColors[1][i];
        }
        water[0][3] = state.mSeconds;
        gl.UniformMatrix4fv(mAt.mFromView, 1, GL_FALSE, state.mFromView.mElements);
    }
    gl.Uniform4fv(mAt.mWater, state.mIsWater ? 4 : 1, water[0]);
    if (state.mShadow == kShadowReceive) {
        UseShadows(mShadows);
        gl.UniformMatrix4fv(mAt.mToShadow, 1, GL_FALSE, state.mToShadow.mElements);
    }
    gl.DepthRangef(state.mDepths[0], state.mDepths[1]);
    gl.UniformMatrix4fv(mAt.mWorld, 1, GL_FALSE, state.mWorld.mElements);
    gl.UniformMatrix4fv(mAt.mView, 1, GL_FALSE, state.mView.mElements);
    gl.UniformMatrix4fv(mAt.mProjection, 1, GL_FALSE, state.mProjection.mElements);
    gl.Uniform2f(mAt.mPixel, 1.0f / state.mViewport[2], 1.0f / state.mViewport[3]);
    gl.Uniform1i(mAt.mIsLit, state.mIsLit);
    bool isFine = state.mIsLitFinely && state.mShadow != kShadowCast;
    if (state.mIsLit) {
        float lights[kRenderLights][4], colors[kRenderLights][3], attenuations[kRenderLights][4];
        for (U32 i = 0; i < kRenderLights; i++) {
            const RenderLight &light = state.mLights[i];
            for (U32 j = 0; j < 3; j++) {
                lights[i][j] = light.mIsDirectional ? light.mToLight[j] : light.mPosition[j];
                colors[i][j] = light.mColor[j];
                attenuations[i][j] = light.mAttenuation[j];
            }
            if (light.mIsOn && !light.mIsDirectional)
                isFine = false;                 // the other shader has those
            lights[i][3] = !light.mIsOn ? 2.0f : light.mIsDirectional ? 0.0f : 1.0f;
            attenuations[i][3] = light.mRange;
        }
        gl.Uniform1i(mAt.mIsMaterialUsed, state.mIsMaterialUsed);
        gl.Uniform3fv(mAt.mAmbient, 1, state.mAmbient);
        gl.Uniform4fv(mAt.mMaterial, 1, state.mMaterial);
        gl.Uniform4fv(mAt.mLights, kRenderLights, lights[0]);
        gl.Uniform3fv(mAt.mLightColors, kRenderLights, colors[0]);
        gl.Uniform4fv(mAt.mAttenuations, kRenderLights, attenuations[0]);
    }
    gl.Uniform1i(mAt.mIsFine, isFine);
    gl.Uniform1i(mAt.mHasFog, state.mHasFog);
    gl.Uniform2f(mAt.mFog, state.mFogEnd, state.mFogEnd != state.mFogStart ? 1.0f / (state.mFogEnd - state.mFogStart) : 0.0f);
    gl.Uniform3fv(mAt.mFogColor, 1, state.mFogColor);
    GLint alphaTest[4] = { state.mIsAlphaTested ? (GLint)min(state.mAlphaCompare, 7u) : 7,
                           (GLint)(state.mAlphaReference * 255.0f), 0, 0 };
    gl.Uniform4iv(mAt.mAlphaTest, 1, alphaTest);
}

void OpenGLDevice::Draw(const RenderState &state, U32 kind, const RenderVertex *vertices, U32 vertexCount,
                        const U16 *indices, U32 indexCount)
{
    static const GLenum kKinds[3] = { GL_TRIANGLES, GL_LINES, GL_POINTS };
    static const GLenum kAddressings[3] = { GL_CLAMP_TO_EDGE, GL_MIRRORED_REPEAT, GL_REPEAT };
    bool isKeyed = state.mTexture != NULL && state.mIsKeyed && state.mTexture->GetIsTransparencyEnabled();
    GLint stage[4] = { state.mTexture != NULL, (GLint)state.mColorMode, (GLint)state.mAlphaMode, isKeyed };
    bool isCasting = state.mShadow == kShadowCast;
    bool isInPerspective = state.mProjection.mElements[15] == 0.0f;
    if (isCasting) {
        UseShadows(mNoShadows);
        gl.BindFramebuffer(GL_FRAMEBUFFER, mShadowFramebuffer);
    } else {
        UseTarget(state.mTarget, isInPerspective);
        state.mTarget->SetDrawn();
    }
    if (state.mTexture != NULL) {
        Picture &picture = mPictures[state.mTexture];
        if (picture.mIsSampled) {
            EndSamples(state.mTexture, picture);
            if (isCasting)
                gl.BindFramebuffer(GL_FRAMEBUFFER, mShadowFramebuffer);
            else
                UseTarget(state.mTarget, isInPerspective);
        }
        if (picture.mTexture == 0 || picture.mChanges != state.mTexture->GetChanges() || picture.mIsKeyed != isKeyed)
            Upload(state.mTexture, picture, isKeyed);
        else
            gl.BindTexture(GL_TEXTURE_2D, picture.mTexture);
        bool isPoint = state.mMinFilter == kFilterPoint;
        GLenum smaller = state.mMipFilter == kFilterPoint ? (isPoint ? GL_NEAREST : GL_LINEAR)
            : state.mMipFilter == kFilterLinear ? (isPoint ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_NEAREST)
            : (isPoint ? GL_NEAREST_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_LINEAR);
        GLenum addressing = kAddressings[min(state.mAddressing, 2u)];
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smaller);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, state.mMagFilter == kFilterPoint ? GL_NEAREST : GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, addressing);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, addressing);
        if (mAnisotropy > 1)
            gl.TexParameteri(GL_TEXTURE_2D, kAnisotropy, isPoint || state.mMipFilter == kFilterPoint ? 1 : mAnisotropy);
        gl.Uniform1f(mAt.mBias, state.mMipBias);
    }
    gl.Uniform4iv(mAt.mStage, 1, stage);
    SetStates(state);
    // the buffers are filled one call after the other, and given up when they're full
    U32 sizes[2] = { vertexCount * (U32)sizeof(RenderVertex), (indexCount * (U32)sizeof(U16) + 3) & ~3u };
    const void *from[2] = { vertices, indices };
    static const GLenum kTargets[2] = { GL_ARRAY_BUFFER, GL_ELEMENT_ARRAY_BUFFER };
    for (U32 i = 0; i < (indices != NULL ? 2u : 1u); i++) {
        if (mUsed[i] + sizes[i] > kBufferSizes[i]) {
            gl.BufferData(kTargets[i], max(kBufferSizes[i], sizes[i]), NULL, GL_STREAM_DRAW);
            mUsed[i] = 0;
        }
        gl.BufferSubData(kTargets[i], mUsed[i], i == 0 ? sizes[0] : indexCount * sizeof(U16), from[i]);
    }
    // where the vertices are: OpenGL ES 3.0 has no base to add to the indices
    size_t at = mUsed[0];
    gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void *)(at + offsetof(RenderVertex, mX)));
    gl.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void *)(at + offsetof(RenderVertex, mNormalX)));
    gl.VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(RenderVertex), (void *)(at + offsetof(RenderVertex, mColor)));
    gl.VertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void *)(at + offsetof(RenderVertex, mU)));
    if (indices != NULL) {
        gl.DrawElements(kKinds[kind], indexCount, GL_UNSIGNED_SHORT, (void *)(size_t)mUsed[1]);
        mUsed[1] += sizes[1];
    } else
        gl.DrawArrays(kKinds[kind], 0, vertexCount);
    mUsed[0] += sizes[0];
}

void OpenGLDevice::Read(RenderSurface *surface)
{
    UseTarget(surface);
    mPixels.resize((size_t)surface->GetWidth() * surface->GetHeight() * 4);
    gl.ReadPixels(0, 0, surface->GetWidth(), surface->GetHeight(), GL_RGBA, GL_UNSIGNED_BYTE, mPixels.data());
    surface->Store(mPixels.data());
}

void OpenGLDevice::SaveWanted(RenderSurface *surface)
{
    std::lock_guard<std::mutex> lock(gWantedAccess);
    if (gWanted == NULL || ++gShownSince < 2)           // the first one may have begun before
        return;
    U32 width = surface->GetWidth();
    U32 height = surface->GetHeight();
    mPixels.resize((size_t)width * height * 4);
    gl.ReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, mPixels.data());
    // through SDL: fopen() is the game's here, which knows its own directories only
    SDL_IOStream *file = SDL_IOFromFile(gWanted, "wb");
    if (file != NULL) {
        std::vector<unsigned char> rows;
        for (size_t i = 0; i < (size_t)width * height; i++)
            rows.insert(rows.end(), &mPixels[i * 4], &mPixels[i * 4 + 3]);
        SDL_IOprintf(file, "P6 %u %u 255\n", width, height);
        SDL_WriteIO(file, rows.data(), rows.size());
        SDL_CloseIO(file);
    } else
        fprintf(stderr, "OpenGL: %s\n", SDL_GetError());
    gWanted = NULL;
    gWantedDone.notify_all();
}

bool OpenGLSavePicture(const char *file)
{
    std::unique_lock<std::mutex> lock(gWantedAccess);
    gWanted = file;
    gShownSince = 0;
    bool isDone = gWantedDone.wait_for(lock, std::chrono::seconds(20), []() { return gWanted == NULL; });
    gWanted = NULL;
    return isDone;
}

void OpenGLDevice::Show(RenderSurface *surface, bool waitsForVSync)
{
    int width, height;
    UseTarget(surface);
    SaveWanted(surface);
    gShownWidth = surface->GetWidth();
    gShownHeight = surface->GetHeight();
    SDL_GetWindowSizeInPixels(mWindow, &width, &height);
    PicturePlace place = OpenGLGetPlace(mWindow);
    GLint left = (GLint)place.mLeft;
    GLint top = (GLint)place.mTop;
    GLint right = (GLint)(place.mLeft + place.mWidth);
    GLint bottom = (GLint)(place.mTop + place.mHeight);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    gl.BlitFramebuffer(0, 0, surface->GetWidth(), surface->GetHeight(), left, height - top, right, height - bottom,
                       GL_COLOR_BUFFER_BIT, place.mWidth == surface->GetWidth() ? GL_NEAREST : GL_LINEAR);
#ifdef __EMSCRIPTEN__
    WebGLShow();
#else
    SDL_GL_SetSwapInterval(waitsForVSync ? 1 : 0);
    SDL_GL_SwapWindow(mWindow);
#endif
    gShown++;
}

void OpenGLDevice::Exchange(RenderSurface *first, RenderSurface *second)
{
    Enter();
    Picture *pictures[2] = { &mPictures[first], &mPictures[second] };
    if (pictures[0]->mIsSampled)
        EndSamples(first, *pictures[0]);
    if (pictures[1]->mIsSampled)
        EndSamples(second, *pictures[1]);
    std::swap(pictures[0]->mTexture, pictures[1]->mTexture);
    std::swap(pictures[0]->mChanges, pictures[1]->mChanges);
    std::swap(pictures[0]->mIsKeyed, pictures[1]->mIsKeyed);
    for (Picture *picture : pictures) {
        if (picture->mFramebuffer != 0) {
            gl.BindFramebuffer(GL_FRAMEBUFFER, picture->mFramebuffer);
            gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture->mTexture, 0);
        }
    }
    Leave();
}

PicturePlace OpenGLGetPlace(SDL_Window *window)
{
    int width, height;
    PicturePlace place;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    place.mOwnWidth = (float)gShownWidth;
    place.mOwnHeight = (float)gShownHeight;
    float scale = min(width / place.mOwnWidth, height / place.mOwnHeight);
    place.mWidth = SDL_floorf(place.mOwnWidth * scale + 0.5f);
    place.mHeight = SDL_floorf(place.mOwnHeight * scale + 0.5f);
    place.mLeft = SDL_floorf((width - place.mWidth) * 0.5f);
    place.mTop = SDL_floorf((height - place.mHeight) * 0.5f);
    return place;
}

void OpenGLDevice::Forget(RenderSurface *surface)
{
    std::lock_guard<std::mutex> lock(mForgottenAccess);
    mForgotten.push_back(surface);
}

void OpenGLPrepare(bool isES)
{
    sIsES = isES;
#ifndef _WIN32                       // where the drivers have OpenGL ES, but not EGL
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, isES ? "1" : "0");
    SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, isES ? "1" : "0");
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, isES ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, isES ? 0 : 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
}

bool OpenGLStart(SDL_Window *window)
{
#ifdef __EMSCRIPTEN__
    SDL_GLContext context = NULL;
    if (!WebGLStart("#canvas")) {
        fprintf(stderr, "OpenGL: this browser has no WebGL 2\n");
        return false;
    }
#define LOAD(name) gl.name = WebGL<&gl##name>::Call;
#else
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (context == NULL) {
        fprintf(stderr, "OpenGL: no OpenGL %s: %s\n", sIsES ? "ES 3.0" : "3.3", SDL_GetError());
        return false;
    }
#define LOAD(name) \
    gl.name = (decltype(gl.name))SDL_GL_GetProcAddress("gl" #name); \
    if (gl.name == NULL) { \
        fprintf(stderr, "OpenGL: the driver has no gl" #name "\n"); \
        return false; \
    }
#endif
    FUNCTIONS(LOAD)
#undef LOAD
    OpenGLDevice *device = new OpenGLDevice(window, context);
    device->Enter();
    fprintf(stderr, "OpenGL%s: %s\n", sIsES ? "" : " 3.3", (const char *)gl.GetString(GL_RENDERER));
    bool isFine = device->Start();
    device->Leave();
    if (isFine)
        gRenderDevice = device;
    return isFine;
}
