// The user interface: layouts, backgrounds, clipped texts, dirty rectangles and
// the manager's stack of forms. The forms and controls are only memory with
// what the functions read; what they call is written down, with its arguments.
#include "../difftest/Difftest.h"
#include "../ee/Replace.h"

#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/GEText.h"

#define private public
#ifdef PORT
#define protected public                        // for SLOT
#endif
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GEFont.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GETexture.h"
#include "../../src/lle/ISMouse.h"
#include "../../src/lle/UIBFull.h"
#include "../../src/lle/UIButton.h"
#include "../../src/lle/UIForm.h"
#include "../../src/lle/UIFullBackground.h"
#include "../../src/lle/UIIMECandidate.h"
#include "../../src/lle/UILayoutUtility.h"
#include "../../src/lle/UIManager.h"
#include "../../src/lle/UITextLabel.h"
#include "../../src/lle/UserInterface.h"

#include <string.h>

namespace {                                     // other tests have a World, too

Test *sTest;

static void Put(const GERectangle &rectangle)
{
    sTest->Put(rectangle.GetLeft());
    sTest->Put(rectangle.GetTop());
    sTest->Put(rectangle.GetRight());
    sTest->Put(rectangle.GetBottom());
}

static GERectangle RandomRectangle(S32 size, S32 smallest = 1)
{
    S32 left = sTest->Random(0, size);
    S32 top = sTest->Random(0, size);
    S32 right = left + sTest->Random(smallest, size);
    return GERectangle(left, top, right, top + sTest->Random(smallest, size));
}

// --- what the functions call, in its place in the virtual tables

enum { kSlotCount = 80 };

class Vertices : public GEVertexArray {
public:
    virtual ~Vertices() {}
    virtual void CopyFrom(const GEVertexArray &) {}
    virtual void GetColor(GEColor &, U32) const {}
    virtual void GetNormal(GEVector &, U32) const {}
    virtual float GetOpacity(U32 index) const { return mOpacities[index]; }
    virtual void GetPoint(GE3DPoint &point, U32 index) const { point = mPoints[index]; }
    virtual U32 GetSize() const { return 4; }
    virtual void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const
    {
        coordinate = mCoordinates[index];
    }
    virtual U32 GetType() const { return 0; }
    virtual void SetColor(const GEColor &, U32) {}
    virtual void SetNormal(const GEVector &, U32) {}
    virtual void SetOpacity(float opacity, U32 index) { mOpacities[index] = opacity; }
    virtual void SetPoint(const GE3DPoint &point, U32 index) { mPoints[index] = point; }
    virtual void SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index)
    {
        mCoordinates[index] = coordinate;
    }
    virtual void SetVertex(const GEColor &, const GE3DPoint &, const GEVector &, const GETextureCoordinate &, float,
                           U32) {}
    virtual U32 SizeOf() const { return 0; }

    Vertices() { memset(mOpacities, 0, sizeof(mOpacities)); }

    GE3DPoint mPoints[4];
    GETextureCoordinate mCoordinates[4];
    float mOpacities[4];
};

struct Surface {
    U32 GetWidth() const { return mWidth; }
    U32 GetHeight() const { return mHeight; }

    void **mSlots;
    U32 mReferences;
    U32 mWidth;
    U32 mHeight;
};

struct Rasterizer {
    S32 DrawBitmap(GEBitmap *bitmap, U32 screen)
    {
        sTest->Put(1);
        sTest->Put(screen);
        sTest->Put(bitmap->mLocation.GetX());
        sTest->Put(bitmap->mLocation.GetY());
        sTest->Put(bitmap->mXScale);
        sTest->Put(bitmap->mYScale);
        const Vertices *vertices = (const Vertices *)bitmap->mVertexArray;
        for (U32 i = 0; i < 4; i++) {
            sTest->Put(vertices->mCoordinates[i].GetU());
            sTest->Put(vertices->mCoordinates[i].GetV());
            sTest->Put(vertices->mOpacities[i]);
        }
        return sTest->Random(0, 3);
    }
    S32 DrawText(GEText *text, const GERectangle &clip, GESurface *surface)
    {
        sTest->Put(2);
        sTest->Put((U32)surface);
        sTest->Put(text->GetText());
        sTest->Put(text->GetLocation().GetX());
        sTest->Put(text->GetLocation().GetY());
        Put(clip);
        return sTest->OneIn(20) ? 9 : 0;
    }
};

struct Form {                                   // a number for each
    void Say(U32 function) { sTest->Put(function); sTest->Put(((UIForm *)this)->mFormID); }
    void Activate() { Say(1); }
    void Deactivate() { Say(5); }
    void Close() { Say(14); }
    void Open() { Say(18); }
};

struct Control {
    S32 CopyData() { sTest->Put(105); return 7; }
    S32 DrawText() { sTest->Put(107); return 8; }
    void SetDirty(bool isDirty) { sTest->Put(125); sTest->Put(isDirty); }
};

// to have what's protected
struct ButtonFields : public UIButton {
    using UIButton::mTextRectangle;
    using UIButton::mCopiedBitmapLocation;
    using UIButton::mPressedBitmap;
    using UIButton::mNormalBitmap;
    using UIButton::mFocusedBitmap;
    using UIButton::mCopiedBitmap;
    using UIButton::mState;
    using UIButton::mCopiedTextRectangle;
    using UIButton::mBitmapDrawOffset;
    using UIButton::mFocusedTextColor;
    using UIButton::mText;
    using UIButton::mCopiedText;
    using UIButton::mCopiedHasText;
    using UIButton::mBorderThickness;
    using UIButton::mForm;
    using UIButton::mIsAlwaysDirty;
    using UIButton::mRectangle;
};
struct RasterizerFields : public GERasterizer {
    using GERasterizer::Screen;
    using GERasterizer::mScreens;
};
struct GridFields : public UIBFull {
    using UIBFull::mForm;
    using UIBFull::mTextureRectangle;
};
struct LabelFields : public UITextLabel {
    using UITextLabel::mCopiedDrawRectangle;
    using UITextLabel::mDrawCount;
    using UITextLabel::mForm;
    using UITextLabel::mIndex;
    using UITextLabel::mRectangle;
};
struct ScrollBarFields : public UIScrollBar {
    using UIScrollBar::mSlider;
    using UIScrollBar::mCopiedDrawRectangle;
};
struct SliderFields : public UISlider {
    using UISlider::mCurrentRangeValue;
};

static void *sRasterizerSlots[kSlotCount];
static void *sSurfaceSlots[kSlotCount];
static void *sFormSlots[kSlotCount];
static void *sControlSlots[kSlotCount];

static void SetSlots()
{
    sRasterizerSlots[SLOT(15, (S32 (GERasterizer::*)(GEText *, const GERectangle &, GESurface *))&GERasterizer::Draw)]
        = MemberAddress(&Rasterizer::DrawText);
    sRasterizerSlots[SLOT(21, (S32 (GERasterizer::*)(GEBitmap *, U32))&GERasterizer::Draw)] = MemberAddress(&Rasterizer::DrawBitmap);
    sSurfaceSlots[SLOT(12, &GESurface::GetHeight)] = MemberAddress(&Surface::GetHeight);
    sSurfaceSlots[SLOT(25, &GESurface::GetWidth)] = MemberAddress(&Surface::GetWidth);
    sFormSlots[SLOT(1, &UIForm::Activate)] = MemberAddress(&Form::Activate);
    sFormSlots[SLOT(5, &UIForm::Deactivate)] = MemberAddress(&Form::Deactivate);
    sFormSlots[SLOT(14, &UIForm::Close)] = MemberAddress(&Form::Close);
    sFormSlots[SLOT(18, &UIForm::Open)] = MemberAddress(&Form::Open);
    sControlSlots[SLOT(5, &UIControl::CopyData)] = MemberAddress(&Control::CopyData);
    sControlSlots[SLOT(7, &UIControl::DrawText)] = MemberAddress(&Control::DrawText);
    sControlSlots[SLOT(25, &UIControl::SetDirty)] = MemberAddress(&Control::SetDirty);
}

// --- the objects

template <class T>
struct Memory {                                 // zeros
    Memory() { memset(mBytes, 0, sizeof(mBytes)); }
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

    void *mBytes[(sizeof(T) + sizeof(void *) - 1) / sizeof(void *)];
};

struct AForm : public Memory<UIForm> {
    void Make(UIManager *manager, U32 id)
    {
        UIForm *form = *this;
        *(void ***)form = sFormSlots;
        new ((void *)&form->mDirtyRectangles) std::deque<UIForm::DirtyRectangle>;
        new ((void *)&form->mClipRectangles) std::vector<GERectangle>;
        new ((void *)&form->mCopiedDirtyRectangles) std::vector<GERectangle>;
        form->mManager = manager;
        form->mFormID = id;
        form->mFadeOpacity = 0.5f;
    }
    // and empties it
    void PutDirtyRectangles()
    {
        std::deque<UIForm::DirtyRectangle> &dirty = (*this)->mDirtyRectangles;
        sTest->Put((U32)dirty.size());
        while (dirty.size() > 0) {
            Put(dirty.front().mRectangle);
            sTest->Put(dirty.front().mDrawCount);
            dirty.pop_front();
        }
    }
};

struct World {
    World(Test &t)
    {
        sTest = &t;
        SetSlots();
        *(void ***)(RasterizerFields *)mRasterizer = sRasterizerSlots;
        new ((void *)&mRasterizer->mScreens) std::vector<RasterizerFields::Screen *>;
        mRasterizer->mScreens.push_back(mScreen);
        mRasterizer->mScreens.push_back(mScreen);
        mScreen->mSecondarySurface = (GESurface *)0x1234;
        mScreen->mWindow = mWindow;
        mManager->mRasterizer = mRasterizer;
        mManager->mNumberOfSurfaces = 2;
        mManager->mScreen = 1;
        mManager->mCandidateWindow = mCandidateWindow;
        mForm.Make(mManager, 7);
    }

    void SetTextureSize(U32 width, U32 height)
    {
        mSurface.mSlots = sSurfaceSlots;
        mSurface.mWidth = width;
        mSurface.mHeight = height;
        mTexture->mSurface = (GESurface *)&mSurface;
    }
    // without a constructor, whose vertices would be the renderer's
    void MakeBitmap(Memory<GEBitmap> &bitmap, Vertices &vertices)
    {
        bitmap->mVertexArray = &vertices;
        bitmap->mTextures = mTextures;
        bitmap->mTextureCount = 2;
        bitmap->mWidth = (float)mSurface.mWidth;
        bitmap->mHeight = (float)mSurface.mHeight;
        bitmap->mXScale = 1.0f;
        bitmap->mYScale = 1.0f;
        mTextures[0] = 0;
        mTextures[1] = mTexture;
    }

    Memory<RasterizerFields> mRasterizer;
    Memory<RasterizerFields::Screen> mScreen;
    Memory<GEWindow> mWindow;
    Memory<UIManager> mManager;
    Memory<UIIMECandidate> mCandidateWindow;
    Memory<GETexture> mTexture;
    GETexture *mTextures[2];
    Surface mSurface;
    AForm mForm;
};

// --- the manager's constructor

static GETexture *sLoaded;

// instead of UIManager::LoadTexture
static void __fastcall LoadTexture(OF_THIS(UIManager *manager), const UString &name, GETexture *&texture)
{
    sTest->Put((const char *)name);
    sTest->Put(manager->mTextureBitDepth);
    sTest->Put(manager->mScreen);
    texture = sLoaded;
}
// instead of GEBitmap's constructor, whose vertices would be the renderer's
static GEBitmap *__fastcall MakeBitmap(GEBitmap *bitmap)
{
    memset(bitmap, 0, sizeof(*bitmap));
    bitmap->mVertexArray = new Vertices;
    bitmap->mTextureCount = 2;
    bitmap->mTextures = new GETexture *[2];
    bitmap->mTextures[0] = 0;
    bitmap->mTextures[1] = 0;
    return bitmap;
}
struct Mouse {
    S32 GetEntity(U32 index, ISEntity *&entity)
    {
        sTest->Put(index);
        entity = (ISEntity *)(index + 1000);
        return 0;
    }

    void **mSlots;
};

DIFFTEST(MakeManager, "??0UIManager@@QAE@PAVGERasterizer@@PAVSESoundManager@@KKPAVUResourceFile@@K@Z")
{
    void (UIManager::*construct)(GERasterizer *, SESoundManager *, U32, U32, UResourceFile *, U32);
    ISMouse **mouse;
    ISEntity **buttons[3];
    void *slots[kSlotCount];
    Mouse ours;
    World world(t);
    U32 i;

    t.Function(construct);
    t.Find("gISMouse", mouse);
    t.Find("UIManager::sLMouseButton", buttons[0]);
    t.Find("UIManager::sRMouseButton", buttons[1]);
    t.Find("UIManager::sMouseWheel", buttons[2]);
    Replace(t, "UIManager::LoadTexture", (void *)LoadTexture);
    Replace(t, "??0GEBitmap@@QAE@XZ", (void *)MakeBitmap);
    for (i = 0; i < kSlotCount; i++)
        slots[i] = MemberAddress(&Mouse::GetEntity);     // the only one that is called
    ours.mSlots = slots;
    *mouse = (ISMouse *)&ours;
    sLoaded = world.mTexture;
    world.mTexture->mFrameTexture = world.mTexture;
    world.mTexture->mFrameUVSize = 1.0f;

    while (t.Case(200)) {
        Memory<UIManager> manager;

        memset(manager.mBytes, 0xcd, sizeof(manager.mBytes));
        U32 width = t.Random(1, 512);
        world.SetTextureSize(width, t.Random(1, 512));
        for (i = 0; i < 3; i++)
            *buttons[i] = (ISEntity *)t.Random(0, 1);
        SESoundManager *sound = (SESoundManager *)t.Random();
        U32 first = t.Random();
        U32 second = t.Random();
        UResourceFile *strings = (UResourceFile *)t.Random();
        (manager->*construct)(world.mRasterizer, sound, first, second,
                              strings, t.Random(0, 1));
        for (i = 0; i < 3; i++)
            t.Put((U32)*buttons[i]);
        t.Put(manager->mCriticalSection != 0 && manager->mDrawCriticalSection != 0
              && manager->mCriticalSection != manager->mDrawCriticalSection);
        t.Put((U32)(manager->mFormEventCallbacks.size() + manager->mControlEventCallbacks.size()
                    + manager->mFormStack.size() + manager->mForms.size() + manager->mVisibleForms.size()
                    + manager->mTriggeredEvents.size() + manager->mCopiedVisibleForms.size() + manager->mFonts.size()));
        t.Put((U32)manager->mMusicFileName.GetLength());
        t.Put(manager->mRasterizer == world.mRasterizer);
        t.Put((U32)manager->mSoundManager);
        t.Put(manager->mControlsTexture == sLoaded);
        for (GEBitmap **bitmap = &manager->mAlphaSortUpBitmap; bitmap <= &manager->mRadioDownOn; bitmap++) {
            const Vertices *vertices = (const Vertices *)(*bitmap)->mVertexArray;
            t.Put((*bitmap)->mTextures[manager->mScreen] == sLoaded);
            t.Put((*bitmap)->mXScale);
            t.Put((*bitmap)->mYScale);
            for (i = 0; i < 4; i++) {
                t.Put(vertices->mCoordinates[i].GetU());
                t.Put(vertices->mCoordinates[i].GetV());
                t.Put(vertices->mOpacities[i]);
            }
        }
        t.Put((U32)manager->mStringTable);
        t.Put((U32)manager->mCandidateWindow);
        t.Put(manager->mMusicSample);
        t.Put((U32)manager->mMusicInstance);
        t.Put(manager->mMusicVolume);
        t.Put(manager->mNumberOfSurfaces);
        t.Put(manager->mScreen);
        t.Put(manager->mTextureBitDepth);
        t.Put(manager->mShowCandidateWindow);
        t.Put(manager->mDrawCandidateWindow);
        t.Put(manager->mStopMusic);
        t.Put(manager->mStartMusic);
        t.Put(manager->mForceUpdate);
    }
}

// --- layouts

DIFFTEST(HorizontalPoint, "UILayoutUtility::GetHorizontalPoint")
{
    FloatResult (UILayoutUtility::*getPoint)(const GERectangle &, U32, float) const;
    sTest = &t;
    t.Function(getPoint);
    while (t.Case(100000)) {
        UILayoutUtility layout;
        layout.mLeft = t.RandomFloat(-1000.0f, 1000.0f);
        layout.mLeftType = t.Random(0, 4);
        GERectangle container = RandomRectangle(2000);
        U32 type = t.Random(0, 7);
        t.PutFloat((layout.*getPoint)(container, type, t.OneIn(2) ? t.RandomFloat(-2.0f, 2.0f) : (float)t.Random(-999, 999)));
    }
}

DIFFTEST(VerticalPoint, "UILayoutUtility::GetVerticalPoint")
{
    FloatResult (UILayoutUtility::*getPoint)(const GERectangle &, U32, float) const;
    sTest = &t;
    t.Function(getPoint);
    while (t.Case(100000)) {
        UILayoutUtility layout;
        layout.mTop = t.RandomFloat(-1000.0f, 1000.0f);
        layout.mTopType = t.Random(0, 4);
        GERectangle container = RandomRectangle(2000);
        U32 type = t.Random(0, 7);
        t.PutFloat((layout.*getPoint)(container, type, t.OneIn(2) ? t.RandomFloat(-2.0f, 2.0f) : (float)t.Random(-999, 999)));
    }
}

DIFFTEST(ToolTipShadow, "UIForm::GetToolTipShadowRectangle")
{
    void (UIForm::*getShadow)(const GERectangle &, GERectangle &);
    World world(t);
    t.Function(getShadow);
    while (t.Case(100000)) {
        float left = t.RandomFloat();
        float top = t.RandomFloat();
        float right = t.RandomFloat(-3000.0f, 3000.0f);
        GERectangle rectangle(left, top, right, t.RandomFloat());
        GERectangle shadow;
        (world.mForm->*getShadow)(rectangle, shadow);
        Put(shadow);
    }
}

// --- backgrounds

DIFFTEST(StretchedCoordinates, "GEBitmap::ComputeStretchedCoordsAndScale")
{
    void (GEBitmap::*compute)(const GERectangle &, const GERectangle &, const GERectangle &, U32);
    World world(t);
    Vertices vertices;
    Memory<GEBitmap> bitmap;
    t.Function(compute);
    while (t.Case(100000)) {
        U32 width = 1 << t.Random(0, 9);
        world.SetTextureSize(width, t.Random(1, 512));
        world.MakeBitmap(bitmap, vertices);
        GERectangle whole = RandomRectangle(800, 0);
        GERectangle part = RandomRectangle(800, 0);
        GERectangle texture = RandomRectangle(256, 0);
        (bitmap->*compute)(whole, part, texture, 1);
        ((Rasterizer *)0)->DrawBitmap(bitmap, 1);
    }
}

DIFFTEST(TiledBackground, "?DrawBackground@UIForm@@QAEJPAVGEBitmap@@ABVGERectangle@@11@Z")
{
    S32 (UIForm::*draw)(GEBitmap *, const GERectangle &, const GERectangle &, const GERectangle &);
    World world(t);
    Vertices vertices;
    Memory<GEBitmap> bitmap;
    t.Function(draw);
    while (t.Case(10000)) {
        U32 width = 1 << t.Random(3, 9);
        world.SetTextureSize(width, 1 << t.Random(3, 9));
        world.MakeBitmap(bitmap, vertices);
        GERectangle whole = RandomRectangle(600);
        GERectangle rectangle = RandomRectangle(600, 0);
        GERectangle texture = RandomRectangle(200, 40);
        t.Put((world.mForm->*draw)(bitmap, rectangle, texture, whole));
    }
}

enum { kGridSize = 3 };

struct Grid {
    void Make(World &world)
    {
        for (U32 i = 0; i < kGridSize * kGridSize; i++) {
            world.MakeBitmap(mBitmaps[i], mVertices[i]);
            mPointers[i] = mBitmaps[i];
        }
    }

    Memory<GEBitmap> mBitmaps[kGridSize * kGridSize];
    Vertices mVertices[kGridSize * kGridSize];
    GEBitmap *mPointers[kGridSize * kGridSize];
};

DIFFTEST(GridBackground, "UIBFull::DrawBackground")
{
    S32 (UIBFull::*draw)(const GERectangle &);
    World world(t);
    Grid grid;
    Memory<GridFields> background;
    t.Function(draw);
    while (t.Case(10000)) {
        U32 width = 1 << t.Random(5, 9);
        world.SetTextureSize(width, 1 << t.Random(5, 9));
        grid.Make(world);
        world.mForm->mRectangle = RandomRectangle(1000);
        background->mForm = world.mForm;
        background->mBitmaps = grid.mPointers;
        background->mNumberColumns = t.Random(1, kGridSize);
        background->mNumberRows = t.Random(1, kGridSize);
        background->mTextureRectangle = RandomRectangle(800, 50);
        t.Put((background->*draw)(RandomRectangle(1000, 0)));
    }
}

DIFFTEST(FullBackground, "UIFullBackground::DrawBackground")
{
    S32 (UIFullBackground::*draw)(const GERectangle &);
    World world(t);
    Grid grid;
    Memory<UIFullBackground> background;
    t.Function(draw);
    while (t.Case(10000)) {
        U32 width = 1 << t.Random(5, 9);
        world.SetTextureSize(width, 1 << t.Random(5, 9));
        grid.Make(world);
        world.mWindow->mWidth = t.Random(1, 4) * 400;
        world.mWindow->mHeight = t.Random(1, 4) * 300;
        background->mForm = world.mForm;
        background->mBitmaps = grid.mPointers;
        background->mNumberColumns = t.Random(1, kGridSize);
        background->mNumberRows = t.Random(1, kGridSize);
        background->mDesignedWidth = t.Random(1, 3) * 400;
        background->mDesignedHeight = t.Random(1, 3) * 300;
        t.Put((background->*draw)(RandomRectangle(1000, 0)));
    }
}

// --- texts

struct ALabel : public Memory<LabelFields> {
    void Make(World &world, U32 index)
    {
        LabelFields *label = *this;
        *(void ***)label = sControlSlots;
        label->mForm = world.mForm;
        label->mIndex = index;
    }
};

DIFFTEST(ClippedText, "UIForm::DrawClippedText")
{
    S32 (UIForm::*draw)(const GERectangle &, GEText *, UIControl *);
    World world(t);
    GEFont *font = new GEFont(UString("Arial"), 12, 0, 0);
    font->Reference();
    GEText text(font);
    ALabel labels[2];
    UIControl *controls[2];
    t.Function(draw);
    for (U32 i = 0; i < 2; i++) {
        labels[i].Make(world, i);
        controls[i] = (LabelFields *)labels[i];
    }
    world.mForm->mControls = controls;
    world.mForm->mControlCount = 2;
    while (t.Case(20000)) {
        std::vector<GERectangle> &clips = world.mForm->mClipRectangles;
        clips.clear();
        for (S32 count = t.OneIn(2) ? t.Random(1, 4) : 0; count > 0; count--)
            clips.push_back(RandomRectangle(100));
        world.mManager->mDrawCandidateWindow = t.OneIn(2);
        world.mCandidateWindow->mCopiedRectangle = RandomRectangle(100);
        labels[1]->mRectangle = RandomRectangle(100);
        labels[1]->mCopiedDrawRectangle = t.OneIn(2) ? labels[1]->mRectangle : RandomRectangle(100);
        world.mForm->mCopiedPopup = t.OneIn(2) ? controls[1] : 0;
        S32 control = t.Random(0, 2);
        t.Put((world.mForm->*draw)(RandomRectangle(100), &text, control < 2 ? controls[control] : 0));
    }
}

struct ScrollBar {
    void Make()
    {
        *(void ***)(ScrollBarFields *)mScrollBar = sControlSlots;
        mScrollBar->mSlider = mSlider;
        mScrollBar->mCopiedDrawRectangle = GERectangle(10, 0, 30 + sTest->Random(0, 9), 100);
        mSlider->mCurrentRangeValue = sTest->Random(0, 2);
    }

    Memory<ScrollBarFields> mScrollBar;
    Memory<SliderFields> mSlider;
};

DIFFTEST(LabelText, "?DrawTextA@UITextLabel@@UAEJXZ")
{
    S32 (UITextLabel::*draw)();
    World world(t);
    GEFont *font = new GEFont(UString("Arial"), 12, 0, 0);
    font->Reference();
    GEText text(font);
    UWideString lines[4];
    ALabel label;
    ScrollBar scrollBar;
    t.Function(draw);
    label.Make(world, 0);
    label->mCopiedText = &text;
    label->mCopiedLines = lines;
    while (t.Case(4000)) {
        char line[24];
        scrollBar.Make();
        for (U32 i = 0; i < 4; i++) {
            t.RandomText(line, 20, "abcdefghijkl MWi");
            lines[i] = line;
        }
        label->mStyle = t.Random(0, 1);
        label->mAlignment = t.Random(0, 2);
        label->mFitRectToText = t.OneIn(2);
        label->mDrawCount = t.Random(0, 3);
        label->mCopiedLastLine = t.Random(-1, 3);
        label->mScrollBar = t.OneIn(2) ? (UIScrollBar *)(ScrollBarFields *)scrollBar.mScrollBar : 0;
        label->mCopiedHasScrollBar = label->mScrollBar != 0;
        label->mRectangle = RandomRectangle(500);
        label->mCopiedDrawRectangle = RandomRectangle(500);
        label->mCopiedTextRectangle = RandomRectangle(500);
        t.Put((label->*draw)());
        t.Put(label->mDrawCount);
    }
}

DIFFTEST(LabelCopy, "UITextLabel::CopyData")
{
    S32 (UITextLabel::*copy)();
    World world(t);
    GEFont *font = new GEFont(UString("Arial"), 12, 0, 0);
    font->Reference();
    GEText text(font);
    GEText copied(font);
    UWideString copiedLines[4];
    UWideString lines[6];
    ALabel label;
    ScrollBar scrollBar;
    t.Function(copy);
    label.Make(world, 0);
    label->mText = &text;
    label->mCopiedText = &copied;
    label->mCopiedLines = copiedLines;
    new ((void *)&label->mLines) std::vector<UWideString *>;
    while (t.Case(4000)) {
        char line[24];
        U32 i;
        scrollBar.Make();
        label->mStyle = t.Random(0, 1);
        label->mScrollBar = t.OneIn(2) ? (UIScrollBar *)(ScrollBarFields *)scrollBar.mScrollBar : 0;
        label->mLines.clear();
        for (S32 count = label->mScrollBar != 0 ? 6 : t.Random(0, 4); count > 0; count--) {
            t.RandomText(line, 20, "abcdefghijkl MWi");
            lines[count - 1] = line;
            label->mLines.push_back(&lines[count - 1]);
        }
        label->mNumberLinesDisplayed = 4;
        label->mAlignment = t.Random(0, 2);
        label->mFitRectToText = t.OneIn(2);
        label->mTextRectangle = RandomRectangle(500);
        t.Put((label->*copy)());
        t.Put(copied.GetText());
        t.Put(copied.GetLocation().GetX());
        t.Put(copied.GetLocation().GetY());
        t.Put(label->mCopiedLastLine);
        t.Put(label->mCopiedHasScrollBar);
        t.Put(label->mDrawCount);
        for (i = 0; i < 4; i++)
            t.Put(copiedLines[i]);
        Put(label->mCopiedTextRectangle);
    }
}

DIFFTEST(ButtonCopy, "UIButton::CopyData")
{
    S32 (UIButton::*copy)();
    World world(t);
    GEFont *font = new GEFont(UString("Arial"), 12, 0, 0);
    font->Reference();
    GEText text(font);
    GEText copied(font);
    Memory<ButtonFields> button;
    Memory<GEBitmap> bitmaps[3];
    U32 i;
    t.Function(copy);
    *(void ***)(ButtonFields *)button = sControlSlots;
    for (i = 0; i < 3; i++) {
        for (U32 j = 0; j < 100000; j++)
            bitmaps[i]->Reference();
    }
    button->mForm = world.mForm;
    button->mCopiedText = &copied;
    while (t.Case(8000)) {
        char line[24];
        t.RandomText(line, 20, "abcdefghijkl MWi");
        text.SetText(UWideString(line));
        text.SetFgColor(GEColor(t.RandomFloat(0.0f, 1.0f), 0.5f, 0.25f));
        button->mFocusedTextColor = GEColor(0.0f, t.RandomFloat(0.0f, 1.0f), 1.0f);
        button->mText = t.OneIn(4) ? 0 : &text;
        button->mPressedBitmap = bitmaps[0];
        button->mNormalBitmap = t.OneIn(4) ? 0 : (GEBitmap *)bitmaps[1];
        button->mFocusedBitmap = t.OneIn(2) ? 0 : (GEBitmap *)bitmaps[2];
        button->mState = t.Random(0, 3);
        button->mBorderThickness = t.Random(0, 5);
        button->mIsAlwaysDirty = t.OneIn(3);
        S32 offsetX = t.Random(-9, 9);
        button->mBitmapDrawOffset = GE2DPoint(offsetX, t.Random(-9, 9));
        button->mRectangle = RandomRectangle(300);
        button->mTextRectangle = RandomRectangle(300);
        t.Put((button->*copy)());
        for (i = 0; i < 3; i++)
            t.Put(button->mCopiedBitmap == bitmaps[i]);
        t.Put(button->mCopiedBitmapLocation.GetX());
        t.Put(button->mCopiedBitmapLocation.GetY());
        t.Put(button->mCopiedHasText);
        Put(button->mCopiedTextRectangle);
        t.Put(copied.GetText());
        t.Put(copied.GetFgColor().GetRed());
        t.Put(copied.GetFgColor().GetGreen());
        t.Put(copied.GetFgColor().GetBlue());
    }
}

DIFFTEST(StringCutOff, "UIGetStringCutOffIndex")
{
    U32 (*getIndex)(const UWideString &, GEFont *, U32, bool, bool);
    GEFont *font = new GEFont(UString("Arial"), 12, 0, 0);
    font->Reference();
    t.Function(getIndex);
    while (t.Case(2000)) {
        char line[32];
        t.RandomText(line, 30, "abcM\t\r\n  i");
        U32 width = t.Random(0, 200);
        bool cutsAtSpaces = t.OneIn(2);
        bool cutsAtNewLines = t.OneIn(2);
        t.Put(getIndex(UWideString(line), font, width, cutsAtSpaces, cutsAtNewLines));
    }
}

// --- dirty rectangles, and the stack of forms

DIFFTEST(FormDirtyRectangle, "UIForm::AddDirtyRectangle")
{
    void (UIForm::*add)(const GERectangle &);
    World world(t);
    ALabel popup;
    t.Function(add);
    popup.Make(world, 0);
    while (t.Case(20000)) {
        world.mForm->mPopup = t.OneIn(2) ? (UIControl *)(LabelFields *)popup : 0;
        popup->mRectangle = RandomRectangle(6);
        for (S32 count = t.Random(1, 6); count > 0; count--) {
            world.mManager->mNumberOfSurfaces = t.OneIn(4) ? 3 : 2;
            (world.mForm->*add)(RandomRectangle(6));
        }
        world.mForm.PutDirtyRectangles();
    }
}

enum { kFormCount = 6 };

// some forms, from the bottom to the top, and those of them that are visible
struct Stack {
    Stack(World &world) : mWorld(world)
    {
        new ((void *)&world.mManager->mFormStack) std::vector<UIForm *>;
        new ((void *)&world.mManager->mVisibleForms) std::vector<UIForm *>;
        new ((void *)&world.mManager->mCopiedVisibleForms) std::vector<UIForm *>;
        for (U32 i = 0; i < kFormCount; i++)
            mForms[i].Make(world.mManager, i);
    }

    void Make(U32 count)
    {
        UIManager *manager = mWorld.mManager;
        manager->mFormStack.clear();
        manager->mVisibleForms.clear();
        U32 i;
        for (i = 0; i < kFormCount; i++)
            mForms[i]->mRectangle = RandomRectangle(4);
        for (i = 0; i < count; i++) {
            manager->mFormStack.push_back(mForms[i]);
            if (i + 1 == count || sTest->OneIn(2))
                manager->mVisibleForms.push_back(mForms[i]);
        }
    }
    void PutAll()
    {
        UIManager *manager = mWorld.mManager;
        U32 i;
        sTest->Put((U32)manager->mFormStack.size());
        for (i = 0; i < manager->mFormStack.size(); i++)
            sTest->Put(manager->mFormStack[i]->mFormID);
        sTest->Put((U32)manager->mVisibleForms.size());
        for (i = 0; i < manager->mVisibleForms.size(); i++)
            sTest->Put(manager->mVisibleForms[i]->mFormID);
        for (i = 0; i < kFormCount; i++) {
            std::vector<GERectangle> &clips = mForms[i]->mClipRectangles;
            sTest->Put((U32)clips.size());
            for (U32 j = 0; j < clips.size(); j++)
                Put(clips[j]);
            clips.clear();
            mForms[i].PutDirtyRectangles();
        }
    }

    World &mWorld;
    AForm mForms[kFormCount];
};

DIFFTEST(ManagerDirtyRectangle, "UIManager::AddDirtyRectangle")
{
    void (UIManager::*add)(const GERectangle &, UIForm *);
    World world(t);
    Stack stack(world);
    t.Function(add);
    while (t.Case(20000)) {
        stack.Make(t.Random(0, kFormCount - 1));
        GERectangle dirty = RandomRectangle(4);
        (world.mManager->*add)(dirty, stack.mForms[t.Random(0, kFormCount - 1)]);
        stack.PutAll();
    }
}

DIFFTEST(VisibleForms, "UIManager::AddToVisibleForms")
{
    U32 (UIManager::*add)(UIForm *);
    World world(t);
    Stack stack(world);
    t.Function(add);
    while (t.Case(20000)) {
        U32 count = t.Random(1, kFormCount);
        stack.Make(count);
        U32 which = t.Random(0, count - 1);
        // the top one isn't always visible. Now and then none is: for the top
        // one it looks at what is before the first, for others it goes too far
        std::vector<UIForm *> &visible = world.mManager->mVisibleForms;
        if (visible.size() > 1 && t.OneIn(3))
            visible.pop_back();
        else if (which == count - 1 && t.OneIn(4))
            visible.clear();
        t.Put((world.mManager->*add)(stack.mForms[which]));
        stack.PutAll();
    }
}

DIFFTEST(ClippedForms, "UIManager::AddClippedForms")
{
    void (UIManager::*add)(U32);
    World world(t);
    Stack stack(world);
    t.Function(add);
    while (t.Case(20000)) {
        stack.Make(t.Random(1, kFormCount));
        (world.mManager->*add)(t.Random(0, world.mManager->mVisibleForms.size() - 1));
        stack.PutAll();
    }
}

DIFFTEST(PushForm, "UIManager::Push")
{
    S32 (UIManager::*push)(UIForm *);
    void (TSCriticalSection::*construct)();
    World world(t);
    Stack stack(world);
    Memory<TSCriticalSection> first;
    Memory<TSCriticalSection> second;
    t.Function(push);
    t.Find("??0TSCriticalSection@@AAE@XZ", construct);
    (first->*construct)();
    (second->*construct)();
    world.mManager->mCriticalSection = first;
    world.mManager->mDrawCriticalSection = second;
    while (t.Case(20000)) {
        U32 count = t.Random(0, kFormCount - 1);
        stack.Make(count);
        t.Put((world.mManager->*push)(stack.mForms[t.OneIn(4) ? t.Random(0, count) : count]));
        t.Put(first->mCount);
        t.Put(second->mCount);
        stack.PutAll();
    }
}

}
