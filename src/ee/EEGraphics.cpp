#include "EEGraphics.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GE3DLine.h"
#include "../lle/GE3DPlane.h"
#include "../lle/GEOrientation.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UIManager.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEMap.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSMousePointer.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Graphics Thread\\EEGraphics.cpp"

// The world is shown between these lines of a screen of 1600 by 1200 units
const float kViewLeft = 0.0f;
const float kViewRight = 1600.0f;
const float kViewTop = 35.0f;
const float kViewBottom = 1085.0f;

// whether the renderer can draw only what changed of the interface
inline bool HasDirtyRectangles()
{
    U32 screen = DAT_00919428;

    return DAT_00919794->GetDirtyRectangleSupport(screen);
}

EEGraphics::EEGraphics(GERasterizer *rasterizer, U32 screen, RTSMouse *mouse, UIManager *uiManager,
                       S32 inThreadPriority)
    : RTSGraphics(rasterizer, screen, mouse, uiManager, rasterizer->GetScreen(screen)->GetIsFullScreen(),
                  inThreadPriority)
{
    mLockMode = kLockWhileBuilding;
    ES_VERIFY_AT(EE_FILE, 73, TSScheduler::CreateEvent(this->mMessageQueueDone) == keseOK);
}

EEGraphics::~EEGraphics()
{
    EERenderObject::FUN_005042fe();
    TSScheduler::DestroyEvent(mMessageQueueDone);
}

void EEGraphics::FUN_0050fdf0()
{
    if (gUIManager != NULL && gUIManager->GetCurrentForm() != NULL
        && (DAT_00919468 || !HasDirtyRectangles()))
        gUIManager->RedrawAll();
    if (mLockMode != kLockWhileBuilding && mLockMode != kLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->WriteLock();
    } else {
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
    }
    DAT_009128ca = false;
    DAT_009128cc = false;
    RTSGraphics::FUN_0050fdf0();
    if (mLockMode == kLockWhileBuilding) {
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
    } else if (mLockMode == kWriteLockWhileBuilding) {
        EEWorld::DAT_00918300.mLock->WriteUnlock();
    }
}

void EEGraphics::FUN_0050ff22(U32 message, void *first, void *second)
{
    switch (message) {
    case kGraphicsUnknown501:
        break;
    case kGraphicsFadeIn:
        EERenderObject::FUN_00504442((U32)first);
        break;
    case kGraphicsFadeOut:
        EERenderObject::FUN_0050448b((U32)first);
        break;
    case kGraphicsShowBars:
        EERenderObject::FUN_0050086f((U32)first);
        break;
    case kGraphicsHideBars:
        EERenderObject::FUN_00500823((U32)first);
        break;
    case kGraphicsMakeLists:
        EERenderObject::FUN_00500379();
        break;
    case kGraphicsFreeLists:
        EERenderObject::FUN_005042fe();
        break;
    case kGraphicsRedrawInterface:
        if (gUIManager != NULL) {
            gUIManager->LockUIForCopyData();
            gUIManager->RedrawAll();
            gUIManager->UnlockUIForCopyData();
        }
        break;
    case kGraphicsScreenshot:
        FUN_004ff00f((EEScreenshot *)first);
        break;
    case kGraphicsSetLockMode:
        mLockMode = (U32)first;
        break;
    case kGraphicsSync:
        mMessageQueueDone->Set();
        break;
    default:
        RTSGraphics::FUN_0050ff22(message, first, second);
        break;
    }
}

S32 EEGraphics::FUN_00510144()
{
    bool wasShown = gMousePointerThread->mIsShown;
    S32 result = RTSGraphics::FUN_00510144();

    if (result == keseOK) {
        gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        EEWorld::DAT_00918300.mLock->WriteLock();
        gUIManager->RedrawAll();
        FUN_004ffd64();
        FUN_004ffd64();
        gMouse->FUN_00510c6e();
        gMouse->FUN_00510abc(DAT_00919794->GetScreen(DAT_00919428));
        gMouse->FUN_004ffe39();
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        if (wasShown)
            gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
    }
    return result;
}

void EEGraphics::FUN_0051033c()
{
    RTSGraphics::FUN_0051033c();
}

void EEGraphics::FUN_00510363()
{
    RTSGraphics::FUN_00510363();
}

void EEGraphics::FUN_0051039e()
{
    RTSGraphics::FUN_0051039e();
    if (mLockMode == kLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
    } else if (mLockMode == kWriteLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->WriteUnlock();
    }
}

void EEGraphics::FUN_004ff00f(EEScreenshot *screenshot)
{
    FSFileSpec file;
    UString name;
    UString extension;
    U32 number = 0;
    TMTime time;

    TMGetTimeOfDay(time);
    if (!DAT_00919467 && !screenshot->mIsOfPostGame)
        sprintf(extension, ".%s", "bmp");
    else
        sprintf(extension, ".%s", "jpg");
    do {
        if (screenshot->mIsOfPostGame) {
            sprintf(name, "%u-%u-%u-%.3u", time.mMonth + 1, time.mDay, time.mYear, number);
            file.SetFile(UString("EEPostGame-") + name + extension);
        } else {
            sprintf(name, "%.3u", number);
            file.SetFile(UString("EE") + name + extension);
        }
        ++number;
    } while (file.Create() == kErrorAlreadyDone);
    FUN_004ff1c1(screenshot);
    if (!DAT_00919467 && !screenshot->mIsOfPostGame)
        screenshot->mSurface->Save(file, kImageFileBMP);
    else
        screenshot->mSurface->Save(file, kImageFileJPG);
    screenshot->mDone->Set();
}

// calls that only take from the inliner's budget, which the original had spent by there
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND20(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

// A picture of the whole map, seen from above without perspective, put together from as
// many views as it takes. Its height goes by the width that is asked for, and both are
// less if a view would be larger than the screen
void EEGraphics::FUN_004ff1c1(EEScreenshot *screenshot)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GESurfaceDescription description;
    GEViewport viewport;
    GE3DPlane frontPlane;
    GE3DPlane backPlane;
    GE3DPlane leftPlane;
    GE3DPlane rightPlane;
    GETransformation camera;
    GEOrientation orientation;
    GERectangle to;
    GERectangle from;
    GE3DPoint cameraPlace;
    GE3DLine corner;
    GE3DLine otherCorner;
    GE3DLine ray;
    GE3DPoint place;
    GE3DPoint right;
    GE3DPoint down;
    GE3DPoint oldPlace;
    GERectangle oldView;
    float oldZoom = EEWorld::DAT_00918300.mCamera.mZoom;
    U32 screen = DAT_00919428;
    bool wasOrthographic = DAT_00919461;
    S32 row = 0;
    S32 column = 0;
    bool wasOver = DAT_009128c9;
    GERectangle oldOrthographic;
    float at;

    EEWorld::DAT_00918300.mLock->ReadLock();
    DAT_009128c9 = true;
    if (screenshot->mWidth == -1) {
        FUN_0051015d(false, false);
        screenshot->mSurface = DAT_00919794->GetRenderTarget(screen);
    } else {
        U32 width;
        U32 height;

        EEWorld::DAT_00918300.mCamera.FUN_0051d56a(EEWorld::DAT_00918300.mCamera.GetProgress(), oldPlace);
        EEWorld::DAT_00918300.mCamera.FUN_0051d56a(EEWorld::DAT_00918300.mCamera.GetProgress(), cameraPlace);
        oldView = DAT_00919470.GetViewRectangle();
        oldOrthographic = DAT_00919470.GetOrthographicRectangle();
        if (!DAT_0091986c) {
            width = DAT_009193fc;
            height = DAT_009193f8;
        } else {
            width = 800;
            height = 600;
            from.SetLeft(kViewLeft * 0.5f);
            from.SetRight(kViewRight * 0.5f);
            from.SetTop(kViewTop * 0.5f);
            from.SetBottom(kViewBottom * 0.5f);
            DAT_00919470.SetViewRectangle(from);
        }
        DAT_00919461 = true;
        DAT_00919794->SetProjectionMode(0, screen);
        EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(1.0f);
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
        camera = EEWorld::DAT_00918300.mUnknown1c;
        camera.ConvertToOrientation(orientation);

        double sine = UMSin(orientation.GetPitch() * -1.0f);
        S32 tiles = map->mPlayableWidth;
        double aspect = (double)map->mPlayableHeight / tiles;

        if (aspect > 1.0)
            screenshot->mWidth = (S32)(screenshot->mWidth / (aspect * sine));

        double viewWidth = DAT_00919470.GetOrthographicRectangle().GetWidth();
        double viewHeight = DAT_00919470.GetOrthographicRectangle().GetHeight();
        double mapWidth = tiles;
        double scale = screenshot->mWidth / mapWidth;
        double partWidth = scale * viewWidth * 0.70710677f;
        double partHeight = partWidth * sine;

        while (partWidth > width || partHeight > height) {
            if (EEWorld::DAT_00918300.mCamera.GetZoom() <= 0.0f) {
                screenshot->mWidth /= 2;
                scale = screenshot->mWidth / mapWidth;
                EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(1.0f);
            } else {
                EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(EEWorld::DAT_00918300.mCamera.GetZoom() - 0.1f);
            }
            EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
            EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
            viewWidth = DAT_00919470.GetOrthographicRectangle().GetWidth();
            viewHeight = DAT_00919470.GetOrthographicRectangle().GetHeight();
            partWidth = scale * viewWidth * 0.70710677f;
            partHeight = partWidth * sine;
        }
        description.mWidth = screenshot->mWidth;
        description.mHeight = (U32)(screenshot->mWidth * aspect * sine);
        description.mType = kSurfacePlain;
        description.mPixelFormat = DAT_00919794->GetRenderTarget(screen)->GetPixelFormat();
        description.mPixelDepth = DAT_00919794->GetRenderTarget(screen)->GetPixelDepth();
        description.mVolatility = 0;
        description.mBackBufferCount = 0;
        description.mMipLevelCount = 0;
        description.mIs3DRenderable = false;
        description.mIsTransparencyEnabled = false;

        S32 theResult = DAT_00919794->GetScreen(screen)->CreateSurface(description, &screenshot->mSurface);
        ES_VERIFY_AT(EE_FILE, 789, theResult == keseOK);

        double lastColumn = description.mWidth / partWidth - (S32)(description.mWidth / partWidth);
        double lastRow = description.mHeight / partHeight - (S32)(description.mHeight / partHeight);
        float rowHeight;
        float columnWidth;

        from.SetBottom(rowHeight = (float)partHeight);
        from.SetTop(0.0f);
        from.SetRight(columnWidth = (float)partWidth);
        from.SetLeft(0.0f);
        DAT_00919470.SetViewRectangle(from);
        to.SetTop(0.0f);
        to.SetBottom(rowHeight);
        to.SetLeft(0.0f);
        to.SetRight(columnWidth);
        backPlane = map->GetTerrainMesh().GetFrontPlane();
        leftPlane = map->GetTerrainMesh().GetLeftPlane();
        leftPlane.Intersects(backPlane, corner);
        place = corner.GetStart();
        place.SetZ(0.0f);
        EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
        camera = EEWorld::DAT_00918300.mUnknown1c;
        down.SetX((float)(viewWidth * 0.5));
        down.SetZ((float)(DAT_00919470.GetYClippingPlane() * viewHeight * -0.5));
        camera.Apply(down, place);
        ray = EEWorld::DAT_00918300.mUnknown5c;
        ray.SetStart(place);
        SPEND20(EEWorld::DAT_00918300.mCamera.mWaypoints), SPEND20(EEWorld::DAT_00918300.mCamera.mWaypoints),
            SPEND20(EEWorld::DAT_00918300.mCamera.mWaypoints);
        ray.SolveForZ(0.0f, at, place);
        EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);

        S32 columns = (S32)(float)UMCeil(description.mWidth / columnWidth);
        S32 rows = (S32)(float)UMCeil(description.mHeight / rowHeight);

        right.SetX((float)viewWidth);
        do {
            do {
                DAT_009128ca = false;
                DAT_009128cb = false;
                DAT_009128cc = false;
                FUN_0051015d(false, false);
                if (to.GetBottom() > description.mHeight)
                    to.SetBottom((float)description.mHeight);
                if (to.GetRight() > description.mWidth)
                    to.SetRight((float)description.mWidth);
                DAT_00919794->GetRenderTarget(screen)->CopyTo(screenshot->mSurface, from, to, false);
                column++;
                to.SetLeft((float)(column * partWidth));
                to.SetRight((float)((column + 1) * partWidth));
                camera = EEWorld::DAT_00918300.mUnknown1c;
                camera.Apply(right, place);
                ray = EEWorld::DAT_00918300.mUnknown5c;
                ray.SetStart(place);
                ray.SolveForZ(0.0f, at, place);
                EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
                EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
                EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
                if (column + 1 == columns && lastColumn > 0.001f)
                    from.SetRight((float)(lastColumn * partWidth));
            } while (column < columns);
            row++;
            to.SetTop((float)(row * partHeight));
            column = 0;
            to.SetBottom((float)((row + 1) * partHeight));
            to.SetRight(columnWidth);
            to.SetLeft(0.0f);
            from.SetRight(columnWidth);
            from.SetLeft(0.0f);
            if (row + 1 == rows && lastRow > 0.001f)
                from.SetBottom((float)(lastRow * partHeight));
            ray = EEWorld::DAT_00918300.mUnknown5c;
            ray.SetStart(corner.GetStart());
            ray.SolveForZ(0.0f, at, place);
            EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
            EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
            down.SetZ((float)(DAT_00919470.GetYClippingPlane() * (row + 0.5) * viewHeight * -1.0));
            camera = EEWorld::DAT_00918300.mUnknown1c;
            camera.Apply(down, place);
            ray = EEWorld::DAT_00918300.mUnknown5c;
            ray.SetStart(place);
            ray.SolveForZ(0.0f, at, place);
            EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
            EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
        } while (row < rows);
        DAT_00919470.SetViewRectangle(oldView);
        DAT_00919470.SetOrthographicRectangle(oldOrthographic);
        DAT_00919461 = wasOrthographic;
        DAT_00919794->SetProjectionMode(1, screen);
        EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(oldZoom);
        EEWorld::DAT_00918300.mCamera.FUN_0051ec85(oldPlace, false, true);
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
    }
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    DAT_009128c9 = wasOver;
    EEWorld::DAT_00918300.mLock->ReadUnlock();
}

void EEGraphics::FUN_004ffd4f()
{
    mThread->Post(kGraphicsMakeLists, NULL, NULL, true);
}

void EEGraphics::FUN_004ffd64()
{
    mThread->Post(kGraphicsRedrawInterface, NULL, NULL, true);
}

void EEGraphics::FUN_004ffd79(EEScreenshot *screenshot)
{
    mThread->Post(kGraphicsScreenshot, screenshot, NULL, true);
}

void EEGraphics::FUN_004ffd92()
{
    mThread->Post(kGraphicsFreeLists, NULL, NULL, true);
}

void EEGraphics::FUN_004ffda7(U32 milliseconds)
{
    mThread->Post(kGraphicsFadeIn, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdc0(U32 milliseconds)
{
    mThread->Post(kGraphicsFadeOut, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdd9(U32 milliseconds)
{
    mThread->Post(kGraphicsShowBars, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdf2(U32 milliseconds)
{
    mThread->Post(kGraphicsHideBars, (void *)milliseconds, NULL, true);
}

S32 EEGraphics::FUN_004ffe0b()
{
    S32 result = mThread->Post(kGraphicsSync, NULL, NULL, true);

    if (result == keseOK)
        mMessageQueueDone->Wait(INFINITE);
    return result;
}
