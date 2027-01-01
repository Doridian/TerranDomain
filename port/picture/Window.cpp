// first, as the game has macros that the standard headers trip over: min and max
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif

#include <string>
#include <thread>
#include <vector>

#include "Window.h"

#include "OpenGL.h"

#include "../platform/Input.h"
#include "../../src/common/Look.h"

#include <dinput.h>

static SDL_Window *gWindow;

static const struct {
    SDL_Scancode mCode;
    unsigned char mKey;
} kKeys[] = {
    { SDL_SCANCODE_ESCAPE, DIK_ESCAPE }, { SDL_SCANCODE_1, DIK_1 }, { SDL_SCANCODE_2, DIK_2 }, { SDL_SCANCODE_3, DIK_3 },
    { SDL_SCANCODE_4, DIK_4 }, { SDL_SCANCODE_5, DIK_5 }, { SDL_SCANCODE_6, DIK_6 }, { SDL_SCANCODE_7, DIK_7 },
    { SDL_SCANCODE_8, DIK_8 }, { SDL_SCANCODE_9, DIK_9 }, { SDL_SCANCODE_0, DIK_0 }, { SDL_SCANCODE_MINUS, DIK_MINUS },
    { SDL_SCANCODE_EQUALS, DIK_EQUALS }, { SDL_SCANCODE_BACKSPACE, DIK_BACK }, { SDL_SCANCODE_TAB, DIK_TAB },
    { SDL_SCANCODE_A, DIK_A }, { SDL_SCANCODE_B, DIK_B }, { SDL_SCANCODE_C, DIK_C }, { SDL_SCANCODE_D, DIK_D },
    { SDL_SCANCODE_E, DIK_E }, { SDL_SCANCODE_F, DIK_F }, { SDL_SCANCODE_G, DIK_G }, { SDL_SCANCODE_H, DIK_H },
    { SDL_SCANCODE_I, DIK_I }, { SDL_SCANCODE_J, DIK_J }, { SDL_SCANCODE_K, DIK_K }, { SDL_SCANCODE_L, DIK_L },
    { SDL_SCANCODE_M, DIK_M }, { SDL_SCANCODE_N, DIK_N }, { SDL_SCANCODE_O, DIK_O }, { SDL_SCANCODE_P, DIK_P },
    { SDL_SCANCODE_Q, DIK_Q }, { SDL_SCANCODE_R, DIK_R }, { SDL_SCANCODE_S, DIK_S }, { SDL_SCANCODE_T, DIK_T },
    { SDL_SCANCODE_U, DIK_U }, { SDL_SCANCODE_V, DIK_V }, { SDL_SCANCODE_W, DIK_W }, { SDL_SCANCODE_X, DIK_X },
    { SDL_SCANCODE_Y, DIK_Y }, { SDL_SCANCODE_Z, DIK_Z }, { SDL_SCANCODE_LEFTBRACKET, DIK_LBRACKET },
    { SDL_SCANCODE_RIGHTBRACKET, DIK_RBRACKET }, { SDL_SCANCODE_RETURN, DIK_RETURN }, { SDL_SCANCODE_LCTRL, DIK_LCONTROL },
    { SDL_SCANCODE_SEMICOLON, DIK_SEMICOLON }, { SDL_SCANCODE_APOSTROPHE, DIK_APOSTROPHE }, { SDL_SCANCODE_GRAVE, DIK_GRAVE },
    { SDL_SCANCODE_LSHIFT, DIK_LSHIFT }, { SDL_SCANCODE_BACKSLASH, DIK_BACKSLASH }, { SDL_SCANCODE_COMMA, DIK_COMMA },
    { SDL_SCANCODE_PERIOD, DIK_PERIOD }, { SDL_SCANCODE_SLASH, DIK_SLASH }, { SDL_SCANCODE_RSHIFT, DIK_RSHIFT },
    { SDL_SCANCODE_KP_MULTIPLY, DIK_MULTIPLY }, { SDL_SCANCODE_LALT, DIK_LMENU }, { SDL_SCANCODE_SPACE, DIK_SPACE },
    { SDL_SCANCODE_CAPSLOCK, DIK_CAPITAL }, { SDL_SCANCODE_F1, DIK_F1 }, { SDL_SCANCODE_F2, DIK_F2 },
    { SDL_SCANCODE_F3, DIK_F3 }, { SDL_SCANCODE_F4, DIK_F4 }, { SDL_SCANCODE_F5, DIK_F5 }, { SDL_SCANCODE_F6, DIK_F6 },
    { SDL_SCANCODE_F7, DIK_F7 }, { SDL_SCANCODE_F8, DIK_F8 }, { SDL_SCANCODE_F9, DIK_F9 }, { SDL_SCANCODE_F10, DIK_F10 },
    { SDL_SCANCODE_F11, DIK_F11 }, { SDL_SCANCODE_F12, DIK_F12 }, { SDL_SCANCODE_NUMLOCKCLEAR, DIK_NUMLOCK },
    { SDL_SCANCODE_SCROLLLOCK, DIK_SCROLL }, { SDL_SCANCODE_KP_7, DIK_NUMPAD7 }, { SDL_SCANCODE_KP_8, DIK_NUMPAD8 },
    { SDL_SCANCODE_KP_9, DIK_NUMPAD9 }, { SDL_SCANCODE_KP_MINUS, DIK_SUBTRACT }, { SDL_SCANCODE_KP_4, DIK_NUMPAD4 },
    { SDL_SCANCODE_KP_5, DIK_NUMPAD5 }, { SDL_SCANCODE_KP_6, DIK_NUMPAD6 }, { SDL_SCANCODE_KP_PLUS, DIK_ADD },
    { SDL_SCANCODE_KP_1, DIK_NUMPAD1 }, { SDL_SCANCODE_KP_2, DIK_NUMPAD2 }, { SDL_SCANCODE_KP_3, DIK_NUMPAD3 },
    { SDL_SCANCODE_KP_0, DIK_NUMPAD0 }, { SDL_SCANCODE_KP_PERIOD, DIK_DECIMAL }, { SDL_SCANCODE_KP_ENTER, DIK_NUMPADENTER },
    { SDL_SCANCODE_RCTRL, DIK_RCONTROL }, { SDL_SCANCODE_KP_DIVIDE, DIK_DIVIDE }, { SDL_SCANCODE_PRINTSCREEN, DIK_SYSRQ },
    { SDL_SCANCODE_RALT, DIK_RMENU }, { SDL_SCANCODE_PAUSE, DIK_PAUSE }, { SDL_SCANCODE_HOME, DIK_HOME },
    { SDL_SCANCODE_UP, DIK_UP }, { SDL_SCANCODE_PAGEUP, DIK_PRIOR }, { SDL_SCANCODE_LEFT, DIK_LEFT },
    { SDL_SCANCODE_RIGHT, DIK_RIGHT }, { SDL_SCANCODE_END, DIK_END }, { SDL_SCANCODE_DOWN, DIK_DOWN },
    { SDL_SCANCODE_PAGEDOWN, DIK_NEXT }, { SDL_SCANCODE_INSERT, DIK_INSERT }, { SDL_SCANCODE_DELETE, DIK_DELETE },
    { SDL_SCANCODE_LGUI, DIK_LWIN }, { SDL_SCANCODE_RGUI, DIK_RWIN }, { SDL_SCANCODE_APPLICATION, DIK_APPS },
};

static void TellKey(const SDL_KeyboardEvent &event)
{
    if (event.repeat)
        return;
    for (const auto &key : kKeys) {
        if (key.mCode == event.scancode)
            InputKey(key.mKey, event.down);
    }
    // the game's window looks at these two, not to take Ctrl and a letter for text
    WPARAM kind = event.scancode == SDL_SCANCODE_LCTRL || event.scancode == SDL_SCANCODE_RCTRL ? VK_CONTROL
        : event.scancode == SDL_SCANCODE_RALT || event.scancode == SDL_SCANCODE_LALT ? VK_MENU : 0;
    if (kind != 0)
        PlatformSendToWindow(event.down ? WM_KEYDOWN : WM_KEYUP, kind, 1);
}

// A character a message, whose UTF-8 the game takes from the number's bytes.
static void TellText(const char *text)
{
    while (*text != 0) {
        WPARAM character = 0;
        unsigned int length = 1;
        while (length < 4 && ((unsigned char)text[length] & 0xc0) == 0x80)
            length++;
        for (unsigned int i = 0; i < length; i++)
            character |= (WPARAM)(unsigned char)text[i] << 8 * i;
        PlatformSendToWindow(WM_CHAR, character, 1);
        text += length;
    }
}

static float gPointer[2];               // in the picture, as the game was told
static float gPictureSize[2];           // as it was then

static void TellPointer(float x, float y, const PicturePlace &place)
{
    gPointer[0] = max(0.0f, min(x, place.mOwnWidth - 1.0f));
    gPointer[1] = max(0.0f, min(y, place.mOwnHeight - 1.0f));
    gPictureSize[0] = place.mOwnWidth;
    gPictureSize[1] = place.mOwnHeight;
    InputSetPointer(gPointer[0], gPointer[1]);
}

static void TellMotion(const SDL_MouseMotionEvent &event)
{
    PicturePlace place = OpenGLGetPlace(gWindow);
    float density = SDL_GetWindowPixelDensity(gWindow);
    float scale = place.mOwnWidth / place.mWidth;
    if (!InputIsPointerHeld())
        TellPointer((event.x * density - place.mLeft) * scale, (event.y * density - place.mTop) * scale, place);
    InputMove((LONG)SDL_roundf(event.xrel * density * scale), (LONG)SDL_roundf(event.yrel * density * scale));
}

static void Tell(const SDL_Event &event)
{
    static const DWORD kButtons[6] = { 4, 0, 2, 1, 3, 4 };      // SDL's are left, middle, right and two more
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        TellKey(event.key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        TellText(event.text.text);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        TellMotion(event.motion);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        InputButton(kButtons[event.button.button < 5 ? event.button.button : 5], event.button.down);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        InputWheel((LONG)SDL_roundf(event.wheel.y * 120.0f));
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        InputReleaseAll();
        PlatformSendToWindow(WM_KEYUP, VK_CONTROL, 1);
        PlatformSendToWindow(WM_KEYUP, VK_MENU, 1);
        break;
    case SDL_EVENT_WINDOW_MINIMIZED:
        PlatformSendToWindow(WM_SIZE, SIZE_MINIMIZED, 0);       // without sound, then
        break;
    case SDL_EVENT_WINDOW_RESTORED:
        PlatformSendToWindow(WM_SIZE, SIZE_RESTORED, 0);
        break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    case SDL_EVENT_QUIT:
        PlatformSendToWindow(WM_CLOSE, 0, 0);
        break;
    }
}

static void Pump()
{
    SDL_Event event;
    if (!SDL_IsMainThread())
        return;
#ifdef __EMSCRIPTEN__
    emscripten_current_thread_process_queued_calls();        // SDL's own, from the page's thread
#endif
    if (SDL_GetWindowRelativeMouseMode(gWindow) != InputIsPointerHeld())
        SDL_SetWindowRelativeMouseMode(gWindow, InputIsPointerHeld());
    while (SDL_PollEvent(&event))
        Tell(event);
    // A picture of another size: the pointer's old place in it can be beyond its edge, where the game scrolls. Until the
    // mouse moves, it's where it was, as a part of the picture
    PicturePlace place = OpenGLGetPlace(gWindow);
    if (gPictureSize[0] != 0 && !InputIsPointerHeld() && (place.mOwnWidth != gPictureSize[0] || place.mOwnHeight != gPictureSize[1]))
        TellPointer(gPointer[0] * place.mOwnWidth / gPictureSize[0], gPointer[1] * place.mOwnHeight / gPictureSize[1], place);
}

static void GetWindowSize(U32 &width, U32 &height)
{
    int size[2] = { 0, 0 };
    SDL_GetWindowSizeInPixels(gWindow, &size[0], &size[1]);
    width = (U32)size[0];
    height = (U32)size[1];
}

bool WindowOpen(const WindowOptions &options)
{
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)     // there it needs EGL, or isn't
    if (!options.mIsShown)
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
#endif
    SDL_SetAppMetadata("TerranDomain", NULL, "terrandomain");
    if (!options.mIsShown)
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");        // nor is it heard, unless $SDL_AUDIO_DRIVER says how
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "window: %s\n", SDL_GetError());
        return false;
    }
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#ifdef __EMSCRIPTEN__
    // the page's canvas, which follows the page's size only if it's resizable; WebGL.h has the context
    flags = SDL_WINDOW_FILL_DOCUMENT | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#endif
    if (options.mIsFullScreen)
        flags |= SDL_WINDOW_FULLSCREEN;
    if (!options.mIsShown)
        flags |= SDL_WINDOW_HIDDEN;
    for (int i = 0; i < 2; i++) {
        OpenGLPrepare(i == 0);
        gWindow = SDL_CreateWindow("TerranDomain", options.mWidth, options.mHeight, flags);
        if (gWindow != NULL && OpenGLStart(gWindow))
            break;
        fprintf(stderr, "window: %s\n", SDL_GetError());
        if (gWindow != NULL)
            SDL_DestroyWindow(gWindow);
        gWindow = NULL;
    }
    if (gWindow == NULL)
        return false;
    SDL_HideCursor();                       // the game draws its own
    SDL_StartTextInput(gWindow);
    gPlatformPump = Pump;
    gLook.mGetWindowSize = GetWindowSize;
    return true;
}

// --- a script in place of somebody

static void Push(SDL_Event &event) { SDL_PushEvent(&event); }

static void PushMotion(float x, float y)
{
    static float sLast[2];
    PicturePlace place = OpenGLGetPlace(gWindow);
    float density = SDL_GetWindowPixelDensity(gWindow);
    SDL_Event event = {};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = (x * place.mWidth / place.mOwnWidth + place.mLeft) / density;
    event.motion.y = (y * place.mHeight / place.mOwnHeight + place.mTop) / density;
    event.motion.xrel = event.motion.x - sLast[0];
    event.motion.yrel = event.motion.y - sLast[1];
    sLast[0] = event.motion.x;
    sLast[1] = event.motion.y;
    Push(event);
}

static void PushButton(int button, bool isDown)
{
    SDL_Event event = {};
    event.type = isDown ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = (Uint8)button;
    event.button.down = isDown;
    Push(event);
}

static void PushKey(const char *name, bool isDown)
{
    SDL_Event event = {};
    event.type = isDown ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = SDL_GetScancodeFromName(name);
    event.key.down = isDown;
    if (event.key.scancode == SDL_SCANCODE_UNKNOWN)
        fprintf(stderr, "script: no key is called %s\n", name);
    Push(event);
}

static void PlayLine(const std::string &line)
{
    static std::vector<std::string> sTexts;                     // SDL keeps no copy of them
    size_t space = line.find(' ');
    std::string what = line.substr(0, space);
    std::string rest = space == std::string::npos ? "" : line.substr(space + 1);
    float x = 0, y = 0;
    int button = 1;
    if (what == "wait")
        SDL_Delay((Uint32)atoi(rest.c_str()));
    else if (what == "move" || what == "click") {
        SDL_sscanf(rest.c_str(), "%f %f %d", &x, &y, &button);
        PushMotion(x, y);
        SDL_Delay(200);
        if (what == "click") {
            PushButton(button, true);
            SDL_Delay(100);
            PushButton(button, false);
            SDL_Delay(200);
        }
    } else if (what == "down" || what == "up")
        PushButton(atoi(rest.c_str()), what == "down");
    else if (what == "wheel") {
        SDL_Event event = {};
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.y = (float)atof(rest.c_str());
        Push(event);
    } else if (what == "key") {
        PushKey(rest.c_str(), true);
        SDL_Delay(100);
        PushKey(rest.c_str(), false);
        SDL_Delay(100);
    } else if (what == "hold" || what == "release")
        PushKey(rest.c_str(), what == "hold");
    else if (what == "type") {
        sTexts.reserve(1000);
        sTexts.push_back(rest);
        SDL_Event event = {};
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.text = sTexts.back().c_str();
        Push(event);
        SDL_Delay(100);
    } else if (what == "picture") {
        if (!OpenGLSavePicture(rest.c_str()))
            fprintf(stderr, "script: nothing was drawn for %s\n", rest.c_str());
    } else if (what == "size") {
        SDL_sscanf(rest.c_str(), "%f %f", &x, &y);
        SDL_RunOnMainThread([](void *size) { SDL_SetWindowSize(gWindow, (int)((float *)size)[0], (int)((float *)size)[1]); },
                            std::vector<float>{ x, y }.data(), true);
    } else if (what == "speed") {
        unsigned int before = OpenGLGetShown();
        Uint64 start = SDL_GetTicksNS();
        SDL_Delay((Uint32)atoi(rest.c_str()));
        fprintf(stderr, "script: %.0f frames a second\n", (OpenGLGetShown() - before) * 1e9 / (SDL_GetTicksNS() - start));
    } else if (what == "quit") {
        SDL_Event event = {};
        event.type = SDL_EVENT_QUIT;
        Push(event);
    } else if (!what.empty() && what[0] != '#')
        fprintf(stderr, "script: what is %s?\n", what.c_str());
}

bool WindowPlayScript(const char *file)
{
    size_t size;
    char *data = (char *)SDL_LoadFile(file, &size);
    if (data == NULL) {
        fprintf(stderr, "script: %s\n", SDL_GetError());
        return false;
    }
    std::string text(data, size);
    SDL_free(data);
    std::thread([text]() {
        for (size_t at = 0; at < text.size();) {
            size_t end = min(text.find('\n', at), text.size());
            PlayLine(text.substr(at, end - at));
            at = end + 1;
        }
    }).detach();
    return true;
}
