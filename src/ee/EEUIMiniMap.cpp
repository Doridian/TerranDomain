#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUIMiniMap.h"

#include "../common/Spend.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEViewport.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/TSLocks.h"
#include "../lle/UString.h"
#include "Class_0052aa81.h"
#include "EEAMiniMap.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMiniMap.h"
#include "EEMouse.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Look.h"
#endif

// The pictures have a pixel for each on a screen of 800 to 600 (our names)
#define kPerScreenWidth (float)(1.0f / 800.0f)
#define kPerScreenHeight (float)(1.0f / 600.0f)

GERectangle EEUIMiniMap::DAT_009432d0;                        // where the map is on its picture: what can be clicked
static GEColor DAT_009432c0(1.0f, 0.0f, 0.0f);
static GEColor DAT_009432b0(1.0f, 1.0f, 1.0f);

GEBitmap *EEUIMiniMap::DAT_009432e0;
GEBitmap *EEUIMiniMap::DAT_009432e4;
GEBitmap *EEUIMiniMap::DAT_009432e8;

inline U32 ScreenIndex()                                // (our name)
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    return screen;
}

EEUIMiniMap::EEUIMiniMap(const GERectangle &rectangle, UIForm *form, U32 index, U32 id, U32 borderThickness)
    : UIControl(0, id, rectangle, form, index, borderThickness)
{
    mAction = new EEAMiniMap;
    mOrigin.SetX(rectangle.GetLeft() + borderThickness);
    mOrigin.SetY(rectangle.GetTop() + borderThickness);
    mUnknowndc[0] = false;
    mUnknowndc[1] = false;
    mUnknowndc[2] = false;
    mUnknowndc[3] = false;
    mShowsEvent = false;
    mIsRed = true;
}

EEUIMiniMap::~EEUIMiniMap()
{
    if (mAction != NULL)
        mAction->Dereference();
}

// Has the whole form drawn when the flare is over the edge of the control, as only that is drawn anew otherwise
#define REDRAW_AROUND_FLARE \
    size = DAT_009432e8->GetWidth() * (float)(4.0f / 3.0f); \
    rectangle = mRectangle; \
    rectangle.SetLeft(rectangle.GetLeft() + size); \
    rectangle.SetRight(rectangle.GetRight() - size); \
    rectangle.SetTop(rectangle.GetTop() + size); \
    rectangle.SetBottom(rectangle.GetBottom() - size); \
    if (!rectangle.Contains(DAT_009432e8->GetLocation())) \
        gUIManager->RedrawAll()

S32 EEUIMiniMap::CopyData()
{
    GERectangle rectangle;
    float left = mRectangle.GetLeft();
    float top = mRectangle.GetTop();
    GEColor color;
    GE2DPoint topLeft;
    GE2DPoint topRight;
    GE2DPoint bottomLeft;
    GE2DPoint bottomRight;
    GE2DPoint flare;
#ifdef PORT
    float xScale = LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight()) * kPerScreenWidth;
#else
    float xScale = DAT_009197a4->GetWidth() * kPerScreenWidth;
#endif
    float yScale = DAT_009197a4->GetHeight() * kPerScreenHeight;
    bool showsEvent = DAT_009428a8->mUnknown12185;
    bool wasShown;
    KEPT size;

    DAT_009428a8->FUN_0051416f();
    topLeft.SetX(mOrigin.GetX() + DAT_009428a8->mTopLeft.GetX() * xScale - left);
    topLeft.SetY(mOrigin.GetY() + DAT_009428a8->mTopLeft.GetY() * yScale - top);
    bottomLeft.SetX(mOrigin.GetX() + DAT_009428a8->mBottomLeft.GetX() * xScale - left);
    bottomLeft.SetY(mOrigin.GetY() + DAT_009428a8->mBottomLeft.GetY() * yScale - top);
    topRight.SetX(mOrigin.GetX() + DAT_009428a8->mTopRight.GetX() * xScale - left);
    topRight.SetY(mOrigin.GetY() + DAT_009428a8->mTopRight.GetY() * yScale - top);
    bottomRight.SetX(mOrigin.GetX() + DAT_009428a8->mBottomRight.GetX() * xScale - left);
    bottomRight.SetY(mOrigin.GetY() + DAT_009428a8->mBottomRight.GetY() * yScale - top);
    DAT_009432e0->SetLocation(mOrigin);
    DAT_009432e4->SetLocation(mOrigin);
    DAT_009432e0->SetXYScale(xScale, yScale);
#ifdef PORT
    // as large as the ground's
    DAT_009432e4->SetXYScale(xScale * kMiniMapTerrainSize / kMiniMapWorldSize, yScale * kMiniMapTerrainSize / kMiniMapWorldSize);
#else
    DAT_009432e4->SetXYScale(xScale * 2.0f, yScale * 2.0f);
#endif
    mUnknowndc[1] = true;
    mUnknowndc[3] = true;
    mUnknowndc[0] = true;
    mUnknowndc[2] = true;
    wasShown = mShowsEvent && !showsEvent;
    mShowsEvent = showsEvent && !DAT_0091986c;
    if (mShowsEvent) {
        GETransformation toTile(false);

        toTile = DAT_009428a8->mTileToTerrain;
        toTile.Apply(DAT_009428a8->mUnknown1216c, flare);
        if (mIsRed)
            color = DAT_009432c0;
        else
            color = DAT_009432b0;
        mIsRed = !mIsRed;
        DAT_009432e8->SetColor(color);
        flare.SetX(flare.GetX() * xScale + mOrigin.GetX()
            - DAT_009432e8->GetTexture(DAT_00918ea8.mValues.mScreenID)->GetHeight() * xScale * 0.375f);
        flare.SetY(flare.GetY() * yScale + mOrigin.GetY()
            - DAT_009432e8->GetTexture(DAT_00918ea8.mValues.mScreenID)->GetWidth() * yScale * 0.375f);
        if (DAT_009432e8->GetLocation() == flare) {
            REDRAW_AROUND_FLARE;
        }
        DAT_009432e8->SetLocation(flare);
        DAT_009432e8->SetXYScale(xScale * 0.75f, yScale * 0.75f);
    } else {
        mIsRed = true;
        if (wasShown) {
            REDRAW_AROUND_FLARE;
        }
    }
    mLines[0].SetStartPoint(bottomLeft);
    mLines[0].SetEndPoint(topLeft);
    mLines[1].SetStartPoint(topLeft);
    mLines[1].SetEndPoint(topRight);
    mLines[2].SetStartPoint(topRight);
    mLines[2].SetEndPoint(bottomRight);
    mLines[3].SetStartPoint(bottomRight);
    mLines[3].SetEndPoint(bottomLeft);
    return UIControl::CopyData();
}

void EEUIMiniMap::FUN_0065e432()
{
    GETextureDescription description;
    GETexture *texture;

    description.mMipLevelsToDrop = 0;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mVolatility = 1;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    DAT_009432e0 = new GEBitmap;
    DAT_009432e4 = new GEBitmap;
    DAT_009432e8 = new GEBitmap;
    texture = gTextureManager->LoadTexture(UString("textures\\Flare"), description);
    texture->SetStageAlphaMode(kStageModulate, kAllStages);
    texture->SetStageColorMode(kStageModulate, kAllStages);
    texture->SetStageMinFilterMode(1, kAllStages);
    texture->SetStageMagFilterMode(1, kAllStages);
    texture->SetStageMipFilterMode(1, kAllStages);
    texture->SetStageMipMapBias(0.0f, kAllStages);
    texture->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    DAT_009432e8->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
}

void EEUIMiniMap::FUN_0065e56c()
{
    DAT_009432e0->Dereference();
    DAT_009432e0 = NULL;
    DAT_009432e4->Dereference();
    DAT_009432e4 = NULL;
    DAT_009432e8->Dereference();
    DAT_009432e8 = NULL;
}

// (our name)
static inline const GERectangle &GetViewRectangle(GERasterizer *rasterizer, U32 screen)
{
    return rasterizer->GetViewport(screen).GetViewRectangle();
}

S32 EEUIMiniMap::DrawPolygons()
{
    GEViewport viewport;
    GERectangle whole;
    GERectangle inside;
    S32 result;

    DAT_009428a8->mTerrainCriticalSection->Enter();
    result = UIControl::DrawPolygons();
    result = GetRasterizer()->Draw(DAT_009432e0, ScreenIndex());
    result = GetRasterizer()->Draw(DAT_009432e4, ScreenIndex());
    if (mShowsEvent)
        result = GetRasterizer()->Draw(DAT_009432e8, ScreenIndex());
    whole = GetViewRectangle(GetRasterizer(), ScreenIndex());
    inside = mCopiedDrawRectangle;
    inside.SetTop(inside.GetTop() + 1.0f);
    inside.SetLeft(inside.GetLeft() + 1.0f);
    inside.SetBottom(inside.GetBottom() - 1.0f);
    inside.SetRight(inside.GetRight() - 1.0f);
    viewport = GetRasterizer()->GetViewport(ScreenIndex());
    viewport.SetViewRectangle(inside);
    GetRasterizer()->SetViewport(viewport, ScreenIndex());
    if (mUnknowndc[0])
        result = GetRasterizer()->Draw(&mLines[0], 1, ScreenIndex());
    if (mUnknowndc[1])
        result = GetRasterizer()->Draw(&mLines[1], 1, ScreenIndex());
    if (mUnknowndc[2])
        result = GetRasterizer()->Draw(&mLines[2], 1, ScreenIndex());
    if (mUnknowndc[3])
        result = GetRasterizer()->Draw(&mLines[3], 1, ScreenIndex());
    viewport = GetRasterizer()->GetViewport(ScreenIndex());
    viewport.SetViewRectangle(whole);
    GetRasterizer()->SetViewport(viewport, ScreenIndex());
    DAT_009428a8->mTerrainCriticalSection->Leave();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return result;
}

S32 EEUIMiniMap::MouseLButtonDown()
{
    CaptureMouse();
    return 0;
}

S32 EEUIMiniMap::MouseRButtonDown()
{
    GE2DPoint point;
#ifdef PORT
    U32 width = LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight());
#else
    U32 width = DAT_009197a4->GetWidth();
#endif
    U32 height = DAT_009197a4->GetHeight();
    U32 modifiers = gISKeyboard->GetModifierState();
    EEAMiniMap *action;

    point.SetX((GetMouseLocation().GetX() - mOrigin.GetX()) / (width * kPerScreenWidth));
    point.SetY((GetMouseLocation().GetY() - mOrigin.GetY()) / (height * kPerScreenHeight));
    if (!DAT_009432d0.Contains(point)) {
        if (point.GetX() < DAT_009432d0.GetLeft())
            point.SetX(DAT_009432d0.GetLeft());
        if (point.GetX() > DAT_009432d0.GetRight())
            point.SetX(DAT_009432d0.GetRight());
        if (point.GetY() < DAT_009432d0.GetTop())
            point.SetY(DAT_009432d0.GetTop());
        if (point.GetY() > DAT_009432d0.GetBottom())
            point.SetY(DAT_009432d0.GetBottom());
    }
    action = mAction;
    action->mKind = EEAMiniMap::kOrder;
    action->mPoint = point;
    action->mModifierState = modifiers;
    gUserInterfaceThread->FUN_0066192f(action);
    CaptureMouse();
    return 0;
}

S32 EEUIMiniMap::MouseLButtonUp()
{
    GE2DPoint tile;
    GE2DPoint point;

    if (GetHasMouseCapture()) {
        if (gMouse->mPointer != kPointerFlare)
            FUN_0065eafa();
        else if (mRectangle.Contains(mForm->GetMouseLocation())) {
            point.SetX(mForm->GetMouseLocation().GetX() - mRectangle.GetLeft());
            point.SetY(mForm->GetMouseLocation().GetY() - mRectangle.GetTop());
            GETransformation toTile(false);

            toTile = DAT_009428a8->mTerrainToTile;
            toTile.Apply(point, tile);
            if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(U2DPoint<S32>(tile)) != NULL) {
                S32 x = (S32)tile.GetX();
                S32 y = (S32)tile.GetY();

                DAT_0091984c->ProcessLocalUserInput(new EEMSendFlare(U2DPoint<S32>(x, y)), kNESlotAll);
                gMouse->mPointer = kPointerUsual;
                ((EEUIFMainGame *)mForm)->FUN_0064fc01(kModeUsual);
            }
        }
        ReleaseCapturedMouse();
    }
    return 0;
}

S32 EEUIMiniMap::MouseMove(const GE2DPoint &)
{
    if (GetHasMouseCapture() && GetLeftMouseButtonDown() && gMouse->mPointer != kPointerFlare) {
        FUN_0065eafa();
        SetDirty(true);
    }
    return 0;
}

void EEUIMiniMap::FUN_0065eafa()
{
    GE2DPoint point;
#ifdef PORT
    U32 width = LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight());
#else
    U32 width = DAT_009197a4->GetWidth();
#endif
    U32 height = DAT_009197a4->GetHeight();
    EEAMiniMap *action;

    point.SetX((GetMouseLocation().GetX() - mOrigin.GetX()) / (width * kPerScreenWidth));
    point.SetY((GetMouseLocation().GetY() - mOrigin.GetY()) / (height * kPerScreenHeight));
    if (!DAT_009432d0.Contains(point)) {
        if (point.GetX() < DAT_009432d0.GetLeft())
            point.SetX(DAT_009432d0.GetLeft());
        else if (point.GetX() > DAT_009432d0.GetRight())
            point.SetX(DAT_009432d0.GetRight());
        if (point.GetY() < DAT_009432d0.GetTop())
            point.SetY(DAT_009432d0.GetTop());
        else if (point.GetY() > DAT_009432d0.GetBottom())
            point.SetY(DAT_009432d0.GetBottom());
    }
    action = mAction;
    action->mKind = EEAMiniMap::kLook;
    action->mPoint = point;
    gUserInterfaceThread->FUN_0066192f(action);
}

void EEUIMiniMap::SetLocation(const GE2DPoint &location)
{
    UIControl::SetLocation(location);
    mOrigin.SetX(location.GetX() + mBorderThickness);
    mOrigin.SetY(location.GetY() + mBorderThickness);
}

// the middle of a tile as a point of the ground's picture (our name)
static inline void MiddleToTerrain(const GETransformation &toTerrain, float x, float y, GE2DPoint &point)
{
    GE2DPoint middle(x + 0.5f, y + 0.5f);
    toTerrain.Apply(middle, point);
}

void EEUIMiniMap::FUN_0065ec44(EEMiniMap *miniMap)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE2DPoint corner;
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;

    if (miniMap != NULL) {
        GETransformation toTerrain(false);
        KEPT size = map->mPlayableHeight > map->mPlayableWidth ? (KEPT)map->mPlayableWidth : (KEPT)map->mPlayableHeight;

#ifdef PORT
        size = GetMiniMapWorldSize(size) / kMiniMapWorldSize;
#else
        if (size < kMiniMapWorldSize)
            size /= kMiniMapWorldSize;
        else
            size = 1.0f;
#endif
        rightTop.SetU(size);
        leftBottom.SetV(size);
        rightBottom.SetU(size);
        rightBottom.SetV(size);
        if (DAT_009432e4 != NULL)
            DAT_009432e4->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
        toTerrain = miniMap->mTileToTerrain;
        MiddleToTerrain(toTerrain, 0.0f, map->mPlayableHeight - 1.0f, corner);
        DAT_009432d0.SetLeft(corner.GetX());
        MiddleToTerrain(toTerrain, map->mSize - 1.0f, map->mPlayableWidth, corner);
        DAT_009432d0.SetRight(corner.GetX());
        MiddleToTerrain(toTerrain, 0.0f, map->mPlayableHeight, corner);
        DAT_009432d0.SetTop(corner.GetY());
        MiddleToTerrain(toTerrain, map->mSize - 1.0f, map->mPlayableWidth - 1.0f, corner);
        DAT_009432d0.SetBottom(corner.GetY());
        EEAMiniMap::DAT_008cf4a0 = miniMap->mTerrainToTile;
        if (DAT_009432e0 != NULL)
            DAT_009432e0->SetTexture(miniMap->mTerrainTexture, DAT_00918ea8.mValues.mScreenID);
        if (DAT_009432e4 != NULL)
            DAT_009432e4->SetTexture(miniMap->mWorldTexture, DAT_00918ea8.mValues.mScreenID);
    }
}

S32 EEUIMiniMap::MouseRButtonUp()
{
    ReleaseCapturedMouse();
    return 0;
}
