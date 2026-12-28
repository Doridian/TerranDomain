// The interface played by a list of steps (docs/INTERFACE.md): in place of the keyboard and the mouse
// it gives the game's own reading of them events, waits until nothing changes any more, and writes down
// what every control of the open forms shows. tools/drive.py drives it with environment variables:
//   TD_STEPS         the steps, a line each; the replay harness reads the same file for a game's seed and orders
//   TD_STEPS_OUT     what was there after each step
//   TD_STEPS_FOLLOW  1: at the end of the steps, wait for more to be written there

#include <deque>
#include <map>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <windows.h>

// what the controls show is in fields that nobody else needs
#define private public
#define protected public
// and the probe below is a member of its class
#define FUN_00661889() FUN_00661889(); void drive_turn()
#include "../../src/ee/EEUserInterface.h"
#undef FUN_00661889
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EEUICChatLine.h"
#include "../../src/ee/EEUIFMainGame.h"
#include "../../src/ee/EEUIFScenarioEditor.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitPicker.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/EEPhysics.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/lle/DirectInput.h"
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GEText.h"
#include "../../src/lle/ISKeyboard.h"
#include "../../src/lle/ISMouse.h"
#include "../../src/lle/InputSystem.h"
#include "../../src/lle/NESynchronousServer.h"
#include "../../src/lle/TMTimer.h"
#include "../../src/lle/UIButton.h"
#include "../../src/lle/UICheckBox.h"
#include "../../src/lle/UIComboBox.h"
#include "../../src/lle/UIEditBox.h"
#include "../../src/lle/UIForm.h"
#include "../../src/lle/UIGraph.h"
#include "../../src/lle/UILBString.h"
#include "../../src/lle/UIManager.h"
#include "../../src/lle/UIRadioButton.h"
#include "../../src/lle/UIScrollBar.h"
#include "../../src/lle/UISlider.h"
#include "../../src/lle/UIStatusBar.h"
#include "../../src/lle/UITextLabel.h"
#include "../../src/lle/UITriStateCheckBox.h"
#undef private
#undef protected

#include "../hook.h"
#include "drive.h"

extern "C" {                        // Windows NT 4's, which VC6's headers leave out if nobody asks for it
__declspec(dllimport) void WINAPI SwitchToFiber(LPVOID);
__declspec(dllimport) LPVOID WINAPI CreateFiber(DWORD, void (WINAPI *)(LPVOID), LPVOID);
__declspec(dllimport) LPVOID WINAPI ConvertThreadToFiber(LPVOID);
}

// --- devices that say what the steps want ---

const U32 kQueued = 32;

static DIDEVICEOBJECTDATA g_keys[kQueued], g_buttons[kQueued];
static U32 g_keyCount, g_buttonCount;
static bool g_moves;

// What the game calls of IDirectInputDevice, by hand: a class would bring a vtable, and only the original's may be here
struct Device {
    const void **mMethods;
    bool mIsMouse;
};

static HRESULT WINAPI fine(Device *) { return DI_OK; }          // Acquire, Unacquire
static HRESULT WINAPI set(Device *, const void *, DWORD) { return DI_OK; }      // SetProperty, SetCooperativeLevel

static HRESULT WINAPI get_state(Device *device, DWORD size, void *state)
{
    ZeroMemory(state, size);
    if (device->mIsMouse && g_moves)
        ((DIMOUSESTATE *)state)->lX = ((DIMOUSESTATE *)state)->lY = 1;
    return DI_OK;
}

static HRESULT WINAPI get_data(Device *device, DWORD, DIDEVICEOBJECTDATA *data, DWORD *count, DWORD)
{
    U32 &queued = device->mIsMouse ? g_buttonCount : g_keyCount;
    if (data)
        CopyMemory(data, device->mIsMouse ? g_buttons : g_keys, queued * sizeof(*data));
    *count = data ? queued : 0;
    queued = 0;
    return DI_OK;
}

static const void *g_methods[18] = { NULL, NULL, NULL, NULL, NULL, NULL, set, fine, fine, get_state, get_data, NULL, NULL, set };
static Device g_mouse = { g_methods, true }, g_keyboard = { g_methods, false };

// --- the steps ---

static char g_path[MAX_PATH];
static bool g_follow, g_loaded, g_active;
static HANDLE g_output = INVALID_HANDLE_VALUE;
static LPVOID g_loop, g_script;     // the fibers: the game's loop, and the steps
static volatile U32 g_limit;        // the simulation may go as far as this tick
static volatile U32 g_frames;       // drawn
const U32 kRoundTrip = 2;
static volatile U32 g_sent, g_executed;     // the server's communications ticks
static char g_text[0x40000];        // a dump
static char g_before[0x40000];      // and the one of the step before
static U32 g_size;
static U32 g_step;
static U32 g_player, g_kind;        // the unit that a step chose last

bool drive_on()
{
    if (!g_loaded) {
        char value[8];
        g_loaded = true;
        g_active = GetEnvironmentVariableA("TD_STEPS", g_path, sizeof g_path) != 0;
        g_follow = GetEnvironmentVariableA("TD_STEPS_FOLLOW", value, sizeof value) && value[0] == '1';
    }
    return g_active;
}

// What the last ticks made the computer players order, and a click the player, goes to the server and comes back
// with the communications tick after those that are under way already. Time stands until it has: else it would be
// chance on which tick it is executed
unsigned drive_ticks(unsigned ticks, unsigned done, unsigned sent, unsigned executed)
{
    static U32 awaited;
    static bool isAwaiting;
    static U32 given, before;
    if (!isAwaiting || sent + kRoundTrip < awaited)     // or of a new game
        awaited = sent + kRoundTrip;
    isAwaiting = true;
    g_sent = sent;
    g_executed = executed;
    if (given && done == before && g_limit > done)      // the game is over: its clock runs on, but nothing counts them
        g_limit = max(g_limit - given, done);
    given = 0;
    if (done >= g_limit || (S32)(executed - awaited) < 0)
        return 0;
    isAwaiting = false;
    before = done;
    return given = min(ticks, g_limit - done);
}

static unsigned char g_order[0x240];
static volatile bool g_hasOrder;

unsigned char *drive_order()
{
    static unsigned char bytes[sizeof g_order];
    if (!g_hasOrder)
        return NULL;
    CopyMemory(bytes, g_order, sizeof bytes);
    bytes[4] = static_cast<EEServer *>(DAT_0091984c)->mOwnSelectionSerial;      // else it's dropped as too late
    g_hasOrder = false;
    return bytes;
}

// A frame empties the list of what the mouse can hit (EEUnitPicker) and fills it again, and
// the forms' thread doesn't wait for that: a click in between misses, in the original too. So
// the frames wait here for as long as a click takes
static volatile bool g_wantsPause, g_isPaused;

void drive_frame()
{
    g_frames++;
    if (!g_wantsPause)
        return;
    g_isPaused = true;
    // not for ever: a click that changes the forms may wait for this thread
    for (DWORD begun = GetTickCount(); g_wantsPause && GetTickCount() - begun < 400;)
        Sleep(1);
    g_isPaused = false;
}

static void write_part(const char *text, U32 size)
{
    DWORD n;
    if (g_output != INVALID_HANDLE_VALUE)
        WriteFile(g_output, text, size, &n, NULL);
}

static void write_out(const char *text) { write_part(text, lstrlenA(text)); }

static void add(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int n = _vsnprintf(g_text + g_size, sizeof g_text - g_size - 1, format, arguments);
    va_end(arguments);
    if (n > 0)
        g_size += n;
    g_text[g_size] = 0;
}

// a text on one line
static void add_text(const char *text)
{
    add(" \"");
    for (; text && *text && g_size < sizeof g_text - 8; text++) {
        unsigned char c = *text;
        if (c == '\n' || c == '\r' || c == '\t' || c == '\\' || c == '"')
            add("\\%c", c == '\n' ? 'n' : c == '\r' ? 'r' : c == '\t' ? 't' : c);
        else
            g_text[g_size++] = c;
    }
    g_text[g_size] = 0;
    add("\"");
}

// --- what the controls show ---

const U32 kEditorProgress = 2, kFormLoading = 23;

static U32 real_time()
{
    LARGE_INTEGER count, second;
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&second);
    return (U32)(count.QuadPart * 1000 / second.QuadPart);
}

// In place of the engine's TMGetTime. The scenario editor takes it to seed what is random in it
// (plants, a map without a number), so there it stands still for the thread of the forms
static DWORD g_thread;

static U32 game_time()
{
    if (GetCurrentThreadId() == g_thread && gUIManager && gUIManager->mFormStack.size()
        && dynamic_cast<EEUIFScenarioEditor *>(gUIManager->mFormStack.back()))
        return 1000000;
    return real_time();
}

static void take_over(void *at)
{
    DWORD old;
    if (!at || !VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old))
        return;
    *(BYTE *)at = 0xe9;
    *(DWORD *)((BYTE *)at + 1) = (DWORD)game_time - ((DWORD)at + 5);
    VirtualProtect(at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
}

static int whole(float x) { return (int)(x + (x < 0 ? -0.5f : 0.5f)); }

static void add_rectangle(const GERectangle &r)
{
    add("%d,%d-%d,%d", whole(r.mLeft), whole(r.mTop), whole(r.mRight), whole(r.mBottom));
}

static void add_picture(GEBitmap *bitmap)
{
    if (!bitmap) {
        add(" no picture");
        return;
    }
    GETextureCoordinate a, b, c, d;
    bitmap->GetTextureCoordinatesPerVertex(a, b, c, d);
    add(" picture %dx%d", whole(bitmap->GetWidth()), whole(bitmap->GetHeight()));
    const float *p = (const float *)&a, *q = (const float *)&d;
    add(" of %d,%d-%d,%d", whole(p[0] * 4096), whole(p[1] * 4096), whole(q[0] * 4096), whole(q[1] * 4096));
}

static void add_color(const GEColor &color)
{
    const float *p = (const float *)&color;
    add(" color %d,%d,%d", whole(p[0] * 255), whole(p[1] * 255), whole(p[2] * 255));
}

static void add_background(UIControl *control)      // a player's color, most of all
{
    GEColor color;
    control->GetBgColor(color);
    const float *p = (const float *)&color;
    if (p[0] != 1.0f || p[1] != 1.0f || p[2] != 1.0f)
        add(" on %d,%d,%d", whole(p[0] * 255), whole(p[1] * 255), whole(p[2] * 255));
}

static void add_label(const UITextLabel *label)
{
    if (!label)
        return;
    for (U32 i = 0; i < label->mLines.size(); i++)
        add_text(*label->mLines[i]);
    if (label->mText)
        add_color(label->mText->GetFgColor());
}

static void add_scroll(const UIScrollBar *bar)
{
    if (bar)
        add(" scrolled %ld of %ld-%ld", bar->mSlider->mCurrentRangeValue, bar->mSlider->mMinRange, bar->mSlider->mMaxRange);
}

static void add_list(UIControl *control)
{
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)control;       // the fields are the same in all of them
    add(" lines %lu height %lu shown %lu", list->GetNumLines(), list->mLineHeight, list->mNumberLinesDisplayed);
    if (list->mHasSelection)
        add(" selected %lu", list->mSelectedIndex);
    add_scroll(list->mScrollBar);
    if (dynamic_cast<UIListBox<UWideString> *>(control))
        for (U32 i = 0; i < list->mLines.size(); i++)
            add_text(list->mLines[i]);
}

static void add_edit(UIEditBox *box)
{
    add(" at %lu,%ld", box->mCaretLine, box->mCaretIndex);
    if (box->mIsTextSelected)
        add(" selected from %lu,%ld", box->mSelectionLine, box->mSelectionIndex);
    if (box->mHasScrollBar)
        add_scroll(box->mScrollBar);
    for (U32 i = 0; i < box->mLines.size(); i++)
        add_text(box->mLines[i]);
}

// By RTTI: the name of its class, as MSVC decorates it (.?AVUIButton@@)
static void add_class(const void *object)
{
    struct TypeDescriptor { void *mVtable; void *mSpare; char mName[1]; };
    struct Locator { U32 mSignature, mOffset, mConstructorOffset; TypeDescriptor *mType; };
    const char *name = (*(Locator ***)object)[-1]->mType->mName + 4;
    const char *end = strstr(name, "@@");
    add(" %.*s", end ? end - name : 40, name);
}

static bool is_off(UIForm *of, UIControl *control)
{
    bool isIn = false;                      // it may be in several groups, as the editor's brushes are
    for (U32 g = 0; g < of->mControlGroupCount; g++)
        for (U32 n = 0; n < of->mEntityGroups[g]->GetEntityCount(); n++)
            if (of->mEntityGroups[g]->GetEntity(n) == control) {
                if (of->mEntityGroups[g]->GetIsEnabled())
                    return false;
                isIn = true;
            }
    return isIn;
}

static void add_control(UIForm *form, U32 index, UIControl *control)
{
    add("%lu", index);
    add_class(control);
    if (control->mID != index)
        add(" id %lu", control->mID);
    if (is_off(form, control))
        add(" off");
    if (control->mDisplayMode == kDisplayHidden) {  // its place and text are what they last were, if it ever showed
        add(" hidden\n");
        return;
    }
    if (control->mDisplayMode != kDisplayShown)
        add(" mode %lu", control->mDisplayMode);
    add(" ");
    add_rectangle(control->mRectangle);
    add_background(control);
    if (control->mStringTableID)
        add(" help %lu", control->mStringTableID);
    if (control->mIsLeftMouseButtonDown || control->mIsRightMouseButtonDown)
        add(" held");
    U32 type = control->GetType();
    if (dynamic_cast<UIButton *>(control)) {
        UIButton *button = (UIButton *)control;
        const char *states[] = { "", " focused", " pressed" };
        add("%s", button->mState <= 2 ? states[button->mState] : " state?");
        if (button->mText && button->mText->GetText().GetLength())
            add_text(button->mText->GetText());
        if (type == kControlButton)
            add_picture(button->GetCurrentBitmap());
        if (dynamic_cast<UICheckBox *>(control)) {
            add(((UICheckBox *)control)->mIsChecked ? " checked" : " unchecked");
            if (((UICheckBox *)control)->mIsDisabled)
                add(" disabled");
            add_label(((UICheckBox *)control)->mTextLabel);
        } else if (dynamic_cast<UIRadioButton *>(control)) {
            add(((UIRadioButton *)control)->mIsChecked ? " checked" : " unchecked");
            add_label(((UIRadioButton *)control)->mTextLabel);
        } else if (dynamic_cast<UITriStateCheckBox *>(control)) {
            add(" check %lu", ((UITriStateCheckBox *)control)->mCheckState);
            add_label(((UITriStateCheckBox *)control)->mTextLabel);
        }
    } else if (dynamic_cast<UITextLabel *>(control)) {
        add_label((UITextLabel *)control);
        if (!((UITextLabel *)control)->mIsScrollBarHidden)
            add_scroll(((UITextLabel *)control)->mScrollBar);
    } else if (dynamic_cast<UIEditBox *>(control))
        add_edit((UIEditBox *)control);
    else if (dynamic_cast<UIComboBox *>(control)) {
        UIComboBox *box = (UIComboBox *)control;
        add(" chosen %ld%s", box->mCurrentSelection, box->mIsListBoxOpen ? " open" : "");
        add_label(box->mTextLabel);
        if (box->mEditBox)
            add_edit(box->mEditBox);
        add_list(box->mListBox);
    } else if (dynamic_cast<UISlider *>(control))
        add(" at %ld of %ld-%ld", ((UISlider *)control)->mCurrentRangeValue, ((UISlider *)control)->mMinRange,
            ((UISlider *)control)->mMaxRange);
    else if (dynamic_cast<UIScrollBar *>(control))
        add_scroll((UIScrollBar *)control);
    else if (dynamic_cast<UIStatusBar *>(control)) {
        UIStatusBar *bar = (UIStatusBar *)control;
        add(" at %ld of %ld-%ld", bar->mCurrentRangeValue, bar->mMinRange, bar->mMaxRange);
        if (bar->mText)
            add_text(bar->mText->GetText());
    } else if (dynamic_cast<UIGraph *>(control)) {
        UGraph &graph = ((UIGraph *)control)->mGraph;
        add(" graph %ld-%ld,%ld-%ld series %lu", graph.GetMinX(), graph.GetMaxX(), graph.GetMinY(), graph.GetMaxY(),
            graph.GetSeriesCount());
    } else if (type == kControlListBox)
        add_list(control);
    add("\n");
}

static S32 index_of(UIForm *form, UIControl *control)
{
    for (U32 i = 0; control && i < form->mControlCount; i++)
        if (form->mControls[i] == control)
            return i;
    return -1;
}

static void dump()
{
    g_size = 0;
    U32 count = gUIManager->mFormStack.size();
    add("forms");
    for (U32 i = 0; i < count; i++)
        add(" %lu", gUIManager->mFormStack[i]->mFormID);
    add("\n");
    if (!count)
        return;
    if (EEWorld::DAT_00918300.GetMap()) {
        GE3DPoint place;
        EEWorld::DAT_00918300.GetCamera().GetPlace(place);
        add("camera %.2f,%.2f zoom %.3f\n", place.GetX(), place.GetY(), EEWorld::DAT_00918300.GetCamera().GetZoom());
    }
    UIForm *form = gUIManager->mFormStack.back();
    add("form %lu", form->mFormID);
    add_class(form);
    add(" ");
    add_rectangle(form->mRectangle);
    if (form->mIsTabbingOn)
        add(" tab stop %lu", form->mTabStop);
    if (form->mKeyboardCaptured)
        add(" keyboard %ld", index_of(form, form->mKeyboardCaptured));
    if (form->mMouseCaptured)
        add(" mouse %ld", index_of(form, form->mMouseCaptured));
    if (form->mMouseOverControl)
        add(" over %ld", index_of(form, form->mMouseOverControl));
    if (form->mPopup)
        add(" popup %ld", index_of(form, form->mPopup));
    add("\n");
    for (U32 c = 0; c < form->mControlCount; c++)
        // the editor's second line says how far a thread is with loading
        // and the lines of the chat are there for some seconds
        if (form->mControls[c] && !dynamic_cast<EEUICChatLine *>(form->mControls[c]) && !(c == kEditorProgress && dynamic_cast<EEUIFScenarioEditor *>(form)))
            add_control(form, c, form->mControls[c]);
}

// What of the dump is new: whole lines, by what they begin with, and the controls that are gone
static const char *line_of(const char *text, const char *head, U32 size)
{
    for (; *text; text = strchr(text, '\n') + 1)
        if (!strncmp(text, head, size))
            return text;
    return NULL;
}

static void write_changes()
{
    char head[32];
    const char *p, *old;
    U32 n;
    for (p = g_text; *p; p = strchr(p, '\n') + 1) {
        U32 size = strchr(p, '\n') + 1 - p;
        for (n = 0; p[n] != ' ' && n < 30; n++)
            ;
        old = line_of(g_before, p, n + 1);
        if (old && !strncmp(old, p, size))
            continue;
        write_part(p, size);
    }
    for (p = g_before; *p; p = strchr(p, '\n') + 1) {
        for (n = 0; p[n] != ' ' && n < 30; n++)
            head[n] = p[n];
        head[n] = 0;
        if (!line_of(g_text, p, n + 1)) {
            write_part("gone ", 5);
            write_part(head, n);
            write_part("\n", 1);
        }
    }
    lstrcpyA(g_before, g_text);
}

// --- playing ---

static void turn() { SwitchToFiber(g_loop); }       // the game's loop goes round once

static jmp_buf g_next;

static void fail(const char *why)       // by hand, the next step may do better
{
    write_out(g_follow ? "# failed: " : "failed ");
    write_out(why);
    write_out("\n");
    if (g_follow)
        longjmp(g_next, 1);
    hook_finish();
}

static U32 hash_text()
{
    U32 h = 2166136261;
    for (U32 i = 0; i < g_size; i++)
        h = (h ^ (unsigned char)g_text[i]) * 16777619;
    return h;
}

// What the set-up of a game shows goes to the server first, also to one on this machine, and comes back
// with its next communications tick: not after 350 ms but soon
static void hurry()
{
    const U32 kSoon = 15;
    if (DAT_0091984c && !gPhysicsThread->mIsRunning && DAT_0091984c->IsServer()
        && ((NESynchronousServer *)DAT_0091984c)->mSendInterval != kSoon)
        ((NESynchronousServer *)DAT_0091984c)->SetSendInterval(kSoon);
}

// Until what is shown hasn't changed for a while, and is drawn
static UIForm *form() { return gUIManager->mFormStack.size() ? gUIManager->mFormStack.back() : NULL; }

static void settle()
{
    const U32 kQuiet = 160, kMost = 4000;       // ms
    U32 begun = real_time(), since = begun, frames = g_frames, last = 0, sent = g_sent;
    for (;;) {
        // a help text comes at once, or it would be there or not as the machine is busy
        if (gUIManager->mFormStack.size()) {
            UIForm *top = gUIManager->mFormStack.back();
            top->SetHelpTextTimeDelay(1);
            if (dynamic_cast<EEUIFMainGame *>(top))     // else its panels look for changes five times a second
                ((EEUIFMainGame *)top)->mUnknown504->SetTimeDelay(10);
        }
        hurry();
        turn();
        dump();
        U32 now = real_time(), h = hash_text();
        // what a click orders has to go to the server and come back
        bool isUnderWay = gPhysicsThread->mIsRunning && g_sent >= sent && g_executed < sent + kRoundTrip + 1;
        bool isLoading = form() && form()->mFormID == kFormLoading;
        if (isLoading && now - begun < 60000)
            begun = now - kMost / 2;            // that's no step's end, however long it takes
        // the pause of a form that has closed ends when the server says so. The player's own lasts
        bool isPaused = now - begun < 1500 && form() && dynamic_cast<EEUIFMainGame *>(form()) && DAT_0091984c
                        && DAT_0091984c->GetIsGamePaused();
        if (h != last || isUnderWay || isLoading || isPaused) {
            last = h;
            since = now;
            frames = g_frames;
        } else if (now - since > kQuiet && (g_frames - frames > 2 || now - since > 1000))
            return;
        if (now - begun > kMost) {
            write_out("# still changing\n");
            return;
        }
    }
}

// The mouse is put there, and says that it moved by 1 both ways. RTSMousePointer's thread reads it, too, and
// would add that once more now and then: so nobody adds it
static void place(float x, float y)
{
    gMouse->mInputLock->Enter();
    bool stays = gMouse->mUnknowna4;        // while it turns the camera
    if (!stays)                             // the middle of a pixel: at its edge, rounding would choose which
        gMouse->SetPosition(GE2DPoint((float)(int)x + 0.5f, (float)(int)y + 0.5f));
    gMouse->mUnknowna4 = true;
    g_moves = true;
    gMouse->mInputLock->Leave();
    ZeroMemory(&g_buttons[g_buttonCount], sizeof g_buttons[0]);
    g_buttons[g_buttonCount++].dwOfs = DIMOFS_X;
    turn();
    gMouse->mInputLock->Enter();
    g_moves = false;
    gISMouse->RefreshXY();
    gMouse->mUnknowna4 = stays;
    gMouse->mInputLock->Leave();
}

static void pause_frames()
{
    g_wantsPause = true;
    for (U32 begun = real_time(); !g_isPaused && real_time() - begun < 300;)
        turn();
}

static void button(U32 number, bool isDown)
{
    pause_frames();
    ZeroMemory(&g_buttons[g_buttonCount], sizeof g_buttons[0]);
    g_buttons[g_buttonCount].dwOfs = DIMOFS_BUTTON0 + number;
    g_buttons[g_buttonCount++].dwData = isDown ? 0x80 : 0;
    turn();
    g_wantsPause = false;
}

static void key(U32 code, bool isDown)
{
    ZeroMemory(&g_keys[g_keyCount], sizeof g_keys[0]);
    g_keys[g_keyCount].dwOfs = code;
    g_keys[g_keyCount++].dwData = isDown ? 0x80 : 0;
    turn();
}

static void press(U32 number, bool isDouble)
{
    const U32 kNever = 0, kAlways = 0x7fffffff;
    for (U32 i = 0; i < (isDouble ? 2 : 1); i++) {
        gDoublePressTimeDelta = i ? kAlways : kNever;
        button(number, true);
        turn();
        button(number, false);
        turn();
    }
    gDoublePressTimeDelta = kNever;
}

struct Key {
    const char *mName;
    U32 mCode;
};

static const Key g_names[] = {
    { "escape", DIK_ESCAPE }, { "return", DIK_RETURN }, { "enter", DIK_NUMPADENTER }, { "tab", DIK_TAB },
    { "space", DIK_SPACE }, { "backspace", DIK_BACK }, { "delete", DIK_DELETE }, { "insert", DIK_INSERT },
    { "home", DIK_HOME }, { "end", DIK_END }, { "pageup", DIK_PRIOR }, { "pagedown", DIK_NEXT },
    { "up", DIK_UP }, { "down", DIK_DOWN }, { "left", DIK_LEFT }, { "right", DIK_RIGHT },
    { "shift", DIK_LSHIFT }, { "ctrl", DIK_LCONTROL }, { "alt", DIK_LMENU }, { "pause", DIK_PAUSE },
    { "f1", DIK_F1 }, { "f2", DIK_F2 }, { "f3", DIK_F3 }, { "f4", DIK_F4 }, { "f5", DIK_F5 }, { "f6", DIK_F6 },
    { "f7", DIK_F7 }, { "f8", DIK_F8 }, { "f9", DIK_F9 }, { "f10", DIK_F10 }, { "f11", DIK_F11 }, { "f12", DIK_F12 },
    { "plus", DIK_ADD }, { "minus", DIK_SUBTRACT }, { "comma", DIK_COMMA }, { "period", DIK_PERIOD },
    { "bracketleft", DIK_LBRACKET }, { "bracketright", DIK_RBRACKET }, { "grave", DIK_GRAVE }, { "slash", DIK_SLASH },
    { "hyphen", DIK_MINUS }, { "equals", DIK_EQUALS }, { "semicolon", DIK_SEMICOLON }, { "apostrophe", DIK_APOSTROPHE }
};

static U32 key_of(const char *name)         // 0 for none
{
    static const char kRows[] = "1234567890\0\0\0\0\0qwertyuiop\0\0\0\0asdfghjkl\0\0\0\0\0zxcvbnm";
    if (name[0] && !name[1]) {
        char c = name[0] >= 'A' && name[0] <= 'Z' ? name[0] | 32 : name[0];
        for (U32 i = 0; i < sizeof kRows - 1; i++)
            if (kRows[i] == c)
                return DIK_1 + i;
    }
    for (U32 i = 0; i < sizeof g_names / sizeof g_names[0]; i++)
        if (!lstrcmpiA(g_names[i].mName, name))
            return g_names[i].mCode;
    return 0;
}

// "ctrl+shift+s": those held, then the last one
static void chord(char *names, bool isDown, bool isUp, bool isDouble)
{
    U32 codes[8], count = 0;
    for (char *p = names; p && *p && count < 8;) {
        char *next = strchr(p, '+');
        if (next)
            *next++ = 0;
        codes[count] = key_of(p);
        if (!codes[count++])
            fail("no such key");
        p = next;
    }
    U32 i;
    gDoublePressTimeDelta = 0;
    for (i = 0; isDown && i < count; i++)
        key(codes[i], true);
    turn();
    if (isDouble) {
        key(codes[count - 1], false);
        gDoublePressTimeDelta = 0x7fffff00;
        key(codes[count - 1], true);
        gDoublePressTimeDelta = 0;
    }
    for (i = count; isUp && i > 0; i--)
        key(codes[i - 1], false);
}

static void type(const char *text)
{
    for (; *text; text++) {
        char name[2] = { *text == ' ' ? 0 : *text, 0 };
        U32 code = *text == ' ' ? DIK_SPACE : key_of(name);
        if (code)
            key(code, true);
        PostMessageA(gISMouse->mWindow, WM_CHAR, (unsigned char)*text, 1);
        turn();
        turn();
        if (code)
            key(code, false);
    }
}


static UIControl *control_of(const char *word)
{
    U32 index = atoi(word);
    if (!form() || index >= form()->mControlCount || !form()->mControls[index]) {
        fail("no such control");
        return NULL;
    }
    if (form()->mControls[index]->mDisplayMode == kDisplayHidden || is_off(form(), form()->mControls[index]))
        fail("it isn't shown");
    return form()->mControls[index];
}

static void go_to(UIControl *control, float x, float y)     // parts of it
{
    const GERectangle &r = control->mRectangle;
    place(r.mLeft + (r.mRight - r.mLeft) * x, r.mTop + (r.mBottom - r.mTop) * y);
}

// a line of a list or of a combo box's
static void pick(UIControl *control, U32 line, bool isDouble)
{
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)control;
    if (dynamic_cast<UIComboBox *>(control)) {
        go_to(control, 0.5f, 0.5f);
        press(0, false);
        for (U32 i = 0; i < 20; i++)
            turn();
        if (!((UIComboBox *)control)->mIsListBoxOpen)
            write_out("# the list didn't open\n");
        list = ((UIComboBox *)control)->mListBox;
    }
    if (line >= list->GetNumLines()) {
        write_out("# no such line\n");
        return;
    }
    U32 first = list->mScrollBar ? list->mScrollBar->mSlider->mCurrentRangeValue : 0;
    if (list->mScrollBar && (line < first || line >= first + list->mNumberLinesDisplayed)) {
        list->mScrollBar->SetCurrentRangeValue(line);
        first = list->mScrollBar->mSlider->mCurrentRangeValue;
        turn();
    }
    const GERectangle &r = list->mTextRectangle;
    place(r.mLeft + 6, r.mTop + (line - first + 0.5f) * list->mLineHeight);
    press(0, isDouble);
}

static void look(float x, float y)          // the camera, at a tile
{
    EECameraControl &camera = EEWorld::DAT_00918300.GetCamera();
    camera.FUN_0051ee1d();
    camera.FUN_0051ec85(GE3DPoint(x, y, 0.0f), true, true);
}

// The simulation gives it on the tick it is held at
static void send(const char *hex)
{
    U32 size = 0;
    ZeroMemory(g_order, sizeof g_order);
    for (; hex[0] > ' ' && hex[1] > ' ' && size < sizeof g_order; hex += 2) {
        char pair[3] = { hex[0], hex[1], 0 };
        g_order[size++] = (unsigned char)strtoul(pair, NULL, 16);
    }
    g_hasOrder = true;
    for (U32 begun = real_time(); g_hasOrder; turn())
        if (real_time() - begun > 10000)
            fail("no game to give an order in");
}

// Of a player's units, by the number of their class
static EEUnit *find_unit(U32 player, U32 kind, U32 which, bool lists)
{
    EEUnit *found = NULL;
    U32 seen = 0;
    RTSPlayer *owner = player < 16 ? EEWorld::DAT_00918300.mPlayers[player] : NULL;
    if (!owner)
        fail("no such player");
    EEWorld::DAT_00918300.mLock->ReadLock();
    for (RTSUnit *u = owner->mFirstUnit; u && !found; u = u->mNext) {
        EEUnit *unit = (EEUnit *)u;
        U32 number = unit->mClass ? unit->mClass->GetIndex() : 0;
        if (lists) {
            char line[100];
            wsprintfA(line, "unit %08lx kind %lu at %ld,%ld\n", unit->mUnitID, number, unit->mTileX, unit->mTileY);
            write_out(line);
        } else if (number == kind && seen++ == which)
            found = unit;
    }
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    return found;
}

// The camera goes there, so that it's in the middle of what is seen
static void go_to_unit(U32 player, U32 kind, U32 which)
{
    EEUnit *u = find_unit(player, kind, which, false);
    if (!u)
        fail("no such unit");
    look(u->mTileX + 0.5f, u->mTileY + 0.5f);
    settle();
    U32 frames = g_frames;                      // drawn there, as what the mouse is over goes by the picture
    for (U32 begun = real_time(); g_frames - frames < 3 && real_time() - begun < 3000;)
        turn();
    // the nearest point to the middle where it is what a click takes: trees and buildings stand before it
    const float x = gMouse->mBounds.GetWidth() * 0.5f, y = gMouse->mBounds.GetHeight() * 0.467f;
    pause_frames();
    for (S32 ring = 0; ring < 16; ring++)
        for (S32 i = -ring; i <= ring; i++)
            for (S32 j = -ring; j <= ring; j += i == -ring || i == ring || !ring ? 1 : 2 * ring) {
                GE2DPoint at(x + 8 * j, y + 8 * i);
                EEUnit *there = EEUnitPicker::DAT_009125d8.FUN_0050ec37(at, 0);
                if (there)
                    there->FUN_004fcad3();
                if (there == u) {
                    g_wantsPause = false;
                    place(at.GetX(), at.GetY());
                    return;
                }
            }
    g_wantsPause = false;
    write_out("# it can't be seen\n");
    place(x, y);
}

static bool exists(const char *path) { return GetFileAttributesA(path) != 0xffffffff; }

// The tool takes it, and says so by a file
static void take_picture(const char *name)
{
    char line[MAX_PATH + 40], taken[MAX_PATH + 40];
    settle();
    lstrcpyA(taken, g_path);
    _snprintf(line, sizeof line, "picture %s\n", name);
    write_out(line);
    GetEnvironmentVariableA("TD_STEPS_OUT", taken, MAX_PATH);
    lstrcatA(taken, ".taken");
    for (U32 begun = real_time(); !exists(taken) && real_time() - begun < 30000;)
        turn();
    DeleteFileA(taken);
}

static void wait_frames(U32 count)
{
    U32 begun = real_time(), first = g_frames;
    turn();
    while (g_frames - first < count && real_time() - begun < 1000)
        turn();
}

static void look_again(const char *what, U32 index)       // within a step
{
    char line[80];
    settle();
    _snprintf(line, sizeof line, "- %s %lu\n", what, index);
    write_out(line);
    write_changes();
}


// Every control that can be used from the first to the last: its help text, and each thing it can
// be set to. Buttons aren't pressed: they lead elsewhere
static void sweep(U32 first, U32 last, U32 lines)
{
    UIForm *swept = form();
    for (U32 i = first; form() == swept && i <= last && i < swept->mControlCount; i++) {
        UIControl *control = swept->mControls[i];
        if (!control || control->mDisplayMode == kDisplayHidden || dynamic_cast<EEUICChatLine *>(control))
            continue;
        U32 type = control->GetType();
        if (is_off(swept, control) || type == kControlTextLabel && !control->mStringTableID)
            continue;
        go_to(control, 0.5f, 0.5f);
        look_again("over", i);
        U32 n;
        if (type == kControlCheckBox || type == kControlRadioButton)
            for (n = 0; n < (type == kControlCheckBox ? 2 : 1); n++) {
                go_to(control, 0.1f, 0.5f);
                press(0, false);
                look_again("click", i);
            }
        else if (type == kControlTriStateCheckBox)
            for (n = 0; n < 3; n++) {
                press(0, false);
                look_again("click", i);
            }
        else if (type == kControlSlider) {
            for (n = 0; n < 3; n++) {
                go_to(control, n == 0 ? 0.97f : n == 1 ? 0.03f : 0.4f, 0.5f);
                press(0, false);
                look_again("click", i);
            }
            const GERectangle &thumb = ((UISlider *)control)->mThumbRectangle, &r = control->mRectangle;
            float y = (thumb.mTop + thumb.mBottom) / 2;
            place((thumb.mLeft + thumb.mRight) / 2, y);
            button(0, true);
            place(r.mLeft + (r.mRight - r.mLeft) * 0.3f, y);
            turn();
            place(r.mLeft + (r.mRight - r.mLeft) * 0.7f, y);
            turn();
            button(0, false);
            look_again("drag", i);
        } else if (type == kControlListBox || type == kControlComboBox) {
            UIListBox<UWideString> *list = type == kControlListBox ? (UIListBox<UWideString> *)control
                                                                   : ((UIComboBox *)control)->mListBox;
            for (n = 0; form() == swept && n < min(list->GetNumLines(), lines); n++) {
                pick(control, n, false);
                look_again("pick", i);
            }
        }
    }
}

static void run_ticks(U32 count)            // of the simulation
{
    g_limit = replay_ticks() + count;
    U32 last = 0;
    for (U32 since = real_time(); replay_ticks() < g_limit; turn()) {
        if (replay_ticks() != last) {
            last = replay_ticks();
            since = real_time();
        }
        if (real_time() - since > 8000) {
            write_out("# no time passes\n");
            g_limit = replay_ticks();
        }
    }
}

static bool is_shown(U32 index)
{
    UIForm *top = form();
    return index < top->mControlCount && top->mControls[index] && top->mControls[index]->mDisplayMode != kDisplayHidden
        && !dynamic_cast<EEUICChatLine *>(top->mControls[index]);
}

// Presses each button of the chosen unit's panel, and chooses the unit again when a button has
// changed what the panel shows, or the next one of its kind when it's gone
static void press_buttons(U32 first, U32 last, U32 player, U32 kind)
{
    UIForm *game = form();
    bool shown[512];
    U32 i, n;
    for (i = first; i <= last && i < 512; i++)
        shown[i] = is_shown(i);
    for (i = first; i <= last && i < 512; i++) {
        if (!shown[i])
            continue;
        bool isSame = true;
        for (n = first; n <= last; n++)
            isSame = isSame && shown[n] == is_shown(n);
        if (!isSame) {
            if (!find_unit(player, kind, 0, false))
                return;
            go_to_unit(player, kind, 0);
            settle();
            press(0, false);
            look_again("unit", i);
        }
        if (!is_shown(i) || is_off(game, game->mControls[i]))
            continue;
        go_to(game->mControls[i], 0.5f, 0.5f);
        press(0, false);
        look_again("press", i);
        run_ticks(2);
        look_again("ticks", 2);
        for (n = 0; n < 3 && (form() != game || ((EEUIFMainGame *)game)->mUnknown5c0); n++) {
            char escape[] = "escape";
            chord(escape, true, true, false);
            look_again("escape", i);
        }
        if (form() != game)
            return;
    }
}

static bool step(char *line)                // false: nothing to look at after it
{
    char *words[8];
    U32 count = 0;
    char text[1024];
    lstrcpynA(text, line, sizeof text);
    for (char *p = strtok(text, " \t"); p && count < 8; p = strtok(NULL, " \t"))
        words[count++] = p;
    while (count && words[count - 1][0] == '#')
        count--;
    U32 n;
    for (n = 0; n < count; n++)
        if (words[n][0] == '#')
            count = n;
    if (!count)
        return false;
    U32 number = 0;                         // the button
    bool isDouble = false;
    for (n = 1; n < count; n++) {
        if (!strcmp(words[n], "right"))
            number = 1;
        if (!strcmp(words[n], "middle"))
            number = 2;
        if (!strcmp(words[n], "double"))
            isDouble = true;
    }
    const char *what = words[0], *first = count > 1 ? words[1] : "", *second = count > 2 ? words[2] : "";
    if (!strcmp(what, "form")) {
        U32 id = atoi(first), most = (count > 2 ? atoi(second) : 30) * 1000;
        for (U32 begun = real_time(); !form() || form()->mFormID != id; turn())
            if (real_time() - begun > most) {
                settle();
                write_out(g_text);
                fail("another form");
            }
    } else if (!strcmp(what, "wait")) {
        for (U32 begun = real_time(), time = atoi(first); real_time() - begun < time;)
            turn();
    } else if (!strcmp(what, "loaded")) {       // the scenario editor, what it reads by itself
        for (U32 since = real_time(), begun = since; real_time() - since < 700 && real_time() - begun < 60000; turn())
            if (form()->mControls[kEditorProgress]->mDisplayMode != kDisplayHidden)
                since = real_time();
    } else if (!strcmp(what, "ticks")) {
        run_ticks(atoi(first));
    } else if (!strcmp(what, "click")) {
        UIControl *control = control_of(first);
        float x = 0.5f, y = 0.5f;
        if (count > 3 && (second[0] == '.' || second[0] == '0')) {
            x = (float)atof(second);
            y = (float)atof(words[3]);
        }
        go_to(control, x, y);
        press(number, isDouble);
    } else if (!strcmp(what, "over"))
        go_to(control_of(first), 0.5f, 0.5f);
    else if (!strcmp(what, "at")) {
        place((float)atoi(first), (float)atoi(second));
        wait_frames(4);         // the editor puts down what the last frames have shown under the mouse
        press(number, isDouble);
    } else if (!strcmp(what, "move"))
        place((float)atoi(first), (float)atoi(second));
    else if (!strcmp(what, "drag") && count > 4) {
        float x = (float)atoi(first), y = (float)atoi(second), x2 = (float)atoi(words[3]), y2 = (float)atoi(words[4]);
        place(x, y);
        button(number, true);
        for (n = 1; n <= 8; n++) {
            place(x + (x2 - x) * n / 8, y + (y2 - y) * n / 8);
            wait_frames(1);
        }
        wait_frames(2);                     // what a rectangle holds is found as it's drawn
        button(number, false);
    } else if (!strcmp(what, "wheel")) {
        ZeroMemory(&g_buttons[g_buttonCount], sizeof g_buttons[0]);
        g_buttons[g_buttonCount].dwOfs = DIMOFS_Z;
        g_buttons[g_buttonCount++].dwData = atoi(first) * 120;
        turn();
    } else if (!strcmp(what, "pick"))
        pick(control_of(first), atoi(second), isDouble);
    else if (!strcmp(what, "key"))
        chord(words[1], true, true, isDouble);
    else if (!strcmp(what, "hold"))
        chord(words[1], true, false, false);
    else if (!strcmp(what, "release"))
        chord(words[1], false, true, false);
    else if (!strcmp(what, "type"))
        type(strstr(line, "type") + 5);
    else if (!strcmp(what, "sweep"))
        sweep(atoi(first), count > 2 ? atoi(second) : 10000, count > 3 ? atoi(words[3]) : 24);
    else if (!strcmp(what, "look"))
        look((float)atof(first), (float)atof(second));
    else if (!strcmp(what, "send"))
        send(first);
    else if (!strcmp(what, "units")) {
        find_unit(atoi(first), 0, 0, true);
        return false;
    } else if (!strcmp(what, "unit")) {
        go_to_unit(atoi(first), atoi(second), count > 3 ? atoi(words[3]) : 0);
        settle();
        press(number, isDouble);
        g_player = atoi(first);
        g_kind = atoi(second);
    } else if (!strcmp(what, "buttons"))
        press_buttons(atoi(first), atoi(second), g_player, g_kind);
    else if (!strcmp(what, "picture")) {
        take_picture(first);
        return false;
    } else if (!strcmp(what, "end")) {
        write_out("end\n");
        hook_finish();
    } else
        return false;                       // a line of the recording's
    return true;
}

static void CALLBACK play_steps(void *)
{
    char path[MAX_PATH];
    static char lines[0x20000];
    if (GetEnvironmentVariableA("TD_STEPS_OUT", path, sizeof path))
        g_output = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, 0, NULL);
    // a thing of chance in the menus goes by these
    srand(1);
    U32 begun = 0;
    settle();
    for (;;) {
        // the whole file each time: more may have been written behind what is done
        DWORD size = 0;
        HANDLE f = CreateFileA(g_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        ReadFile(f, lines, sizeof lines - 1, &size, NULL);
        CloseHandle(f);
        lines[size] = 0;
        char *end = strchr(lines + begun, '\n');
        if (!end) {
            if (!g_follow)
                step("end");
            turn();
            Sleep(20);
            continue;
        }
        *end = 0;
        char *line = lines + begun, *back = strchr(line, '\r');
        begun = end + 1 - lines;
        if (back)
            *back = 0;
        char head[1100];
        g_step++;
        if (!line[0] || line[0] == '#')
            continue;
        _snprintf(head, sizeof head, "step %lu %s\n", g_step, line);
        write_out(head);
        srand(g_step);
        if (gPhysicsThread && !gPhysicsThread->mIsRunning)      // the simulation's, which the editor draws from
            gPhysicsThread->mRandom.SetSeed(g_step);
        if (setjmp(g_next) == 0 && step(line)) {
            settle();
            write_changes();
        }
        write_out("done\n");
    }
}

// In place of the loop's call of 00661889, which reads the keyboard and the mouse and tells the forms
void EEUserInterface::drive_turn()
{
    if (drive_on()) {
        if (!g_loop) {
            gISMouse->mDevice = (IDirectInputDeviceA *)&g_mouse;
            gISKeyboard->mDevice = (IDirectInputDeviceA *)&g_keyboard;
            g_thread = GetCurrentThreadId();
            mSeed = 1;                          // of a random map for a game
            take_over(GetProcAddress(GetModuleHandleA("Low-Level Engine.dll"), "?TMGetTime@@YAIXZ"));
            take_over((void *)TMGetTime);
            g_loop = ConvertThreadToFiber(NULL);
            g_script = CreateFiber(0x40000, play_steps, NULL);
        }
        SwitchToFiber(g_script);
    }
    FUN_00661889();
}

// WON's lobby has a loop of its own, and its servers are gone: the form for a game without them opens
bool FUN_0067f2a5(bool isStarted);

bool drive_lobby(bool isStarted)
{
    return !drive_on() && FUN_0067f2a5(isStarted);
}
