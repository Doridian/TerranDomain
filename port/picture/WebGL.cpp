#ifdef __EMSCRIPTEN__
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/html5_webgl.h>
#include <emscripten/proxying.h>
#include <emscripten/threading.h>

#include "WebGL.h"

struct Written {
    void (*mRun)(void *call);
    size_t mSize;               // with this, in words
};

typedef std::vector<unsigned long long> Words;

static const size_t kMost = 2 << 20;        // words that are written down before they're made: 16 MB
static Words gWords;                        // of whoever has the device
static size_t gUsed;

static std::mutex gAccess;                  // for all below
static std::condition_variable gHasShown;
struct Part {
    Words mWords;
    bool mIsFrame;              // ends with a whole one
};
static std::deque<Part> gWaiting;           // in their order, for the page's thread
static std::vector<Words> gSpare;
static unsigned int gFrames, gFramesShown;

static em_proxying_queue *Queue() { return emscripten_proxy_get_system_queue(); }

// On the page's thread: all, or those of one frame. True if there are more
static bool Make(bool isAll)
{
    std::vector<Words> now;
    unsigned int frames = 0;
    {
        std::lock_guard<std::mutex> lock(gAccess);
        while (!gWaiting.empty() && (isAll || frames == 0)) {
            frames += gWaiting.front().mIsFrame;
            now.push_back(std::move(gWaiting.front().mWords));
            gWaiting.pop_front();
        }
    }
    for (Words &words : now) {
        for (size_t at = 0; at < words.size();) {
            Written &written = *(Written *)&words[at];
            written.mRun(&written + 1);
            at += written.mSize;
        }
        words.clear();
    }
    std::lock_guard<std::mutex> lock(gAccess);
    for (Words &words : now) {
        if (gSpare.size() < 3)
            gSpare.push_back(std::move(words));
    }
    gFramesShown += frames;
    gHasShown.notify_all();
    return !gWaiting.empty();
}

static bool gIsAsked;                       // whether the page has a frame to come; only for its thread

static bool MakeFrame(double, void *)
{
    gIsAsked = Make(false);
    if (gIsAsked)
        emscripten_request_animation_frame(MakeFrame, NULL);
    return false;
}

// What is written so far goes to the page's thread, behind what it has
static void Hand(bool isFrame)
{
    std::lock_guard<std::mutex> lock(gAccess);
    gWords.resize(gUsed);
    gWaiting.push_back({ std::move(gWords), isFrame });
    gWords = Words();
    if (!gSpare.empty()) {
        gWords = std::move(gSpare.back());
        gSpare.pop_back();
    }
    gUsed = 0;
    if (isFrame)
        gFrames++;
}

void *WebGLPut(void (*run)(void *call), size_t size, size_t data)
{
    size_t words = (sizeof(Written) + size + data + 7) / 8;
    if (gUsed != 0 && gUsed + words > kMost)
        WebGLWait([](void *) {}, NULL);
    if (gWords.size() < gUsed + words)
        gWords.resize(gUsed + words + gWords.size() / 2);
    Written *written = (Written *)&gWords[gUsed];
    written->mRun = run;
    written->mSize = words;
    gUsed += words;
    return written + 1;
}

void WebGLWait(void (*run)(void *call), void *call)
{
    struct Asked {
        void (*mRun)(void *call);
        void *mCall;
    } asked = { run, call };
    Hand(false);
    emscripten_proxy_sync(Queue(), emscripten_main_runtime_thread_id(), [](void *what) {
        Make(true);
        ((Asked *)what)->mRun(((Asked *)what)->mCall);
    }, &asked);
}

void WebGLShow()
{
    Hand(true);
    emscripten_proxy_async(Queue(), emscripten_main_runtime_thread_id(), [](void *) {
        if (!gIsAsked)
            emscripten_request_animation_frame(MakeFrame, NULL);
        gIsAsked = true;
    }, NULL);
    std::unique_lock<std::mutex> lock(gAccess);
    // a page that isn't seen gets no frames: the game goes on, but slowly
    if (!gHasShown.wait_for(lock, std::chrono::milliseconds(250), []() { return gFrames - gFramesShown < 2; })) {
        lock.unlock();
        WebGLWait([](void *) {}, NULL);
    }
}

bool WebGLStart(const char *canvas)
{
    struct Asked {
        const char *mCanvas;
        bool mIsFine;
    } asked = { canvas, false };
    WebGLWait([](void *what) {
        EmscriptenWebGLContextAttributes wanted;
        emscripten_webgl_init_context_attributes(&wanted);
        wanted.majorVersion = 2;
        wanted.alpha = wanted.depth = wanted.stencil = wanted.antialias = false;
        wanted.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
        EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context = emscripten_webgl_create_context(((Asked *)what)->mCanvas, &wanted);
        ((Asked *)what)->mIsFine = context > 0 && emscripten_webgl_make_context_current(context) == EMSCRIPTEN_RESULT_SUCCESS;
    }, &asked);
    return asked.mIsFine;
}
#endif
