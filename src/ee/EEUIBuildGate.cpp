// U2DPoint's constructor is inline here
#define U2DPOINT_INLINE
#include "EEUIBuildGate.h"

#include "../lle/GETransformation.h"
#include "../lle/GEViewport.h"
#include "../lle/ISEntity.h"
#include "../lle/TSLocks.h"
#include "../lle/UMath.h"
#include "EEGhostUnit.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUCGate.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

const S32 kNoTile = -99;                // (our name)

EEUIBuildWall::EEUIBuildWall() : mTechnology(kNoTechnology)
{
    mStart.SetX(kNoTile);
    mStart.SetY(kNoTile);
    mEnd.SetX(kNoTile);
    mEnd.SetY(kNoTile);
    mState = kAwaitsStart;
}

void EEUIBuildGate::FUN_0063fb12(const GE2DPoint &point, S32 direction)
{
    gUIManager->GetUnknown12c()->FUN_0064df0a(point, direction);
}

void EEUIBuildGate::FUN_0063fb2d()
{
    gUIManager->GetUnknown12c()->FUN_0064fc01(0);
}

void EEUIBuildGate::FUN_0063fb40()
{
    FUN_00603135(EEWorld::DAT_00918300.GetPlayer(mPlayer), mUnitSet);
    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void EEUIBuildGate::FUN_0063fb76(U32 player)
{
    EEPlayer *builder = EEWorld::DAT_00918300.GetPlayer(player);

    FUN_0060331e(builder, mUnitSet);
    mX = kNoTile;
    mY = kNoTile;
    mDirection = kGateAlongY;
    mPlayer = player;
    builder->FUN_00558cb6(mClass->mIndex, 0x7f);
}

void EEUIBuildGate::FUN_0063fbbc()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);

    FUN_0063fb40();
    gUIManager->GetUnknown12c()->mUnknown5de = false;
    player->FUN_0055c0a2(mClass->mIndex);
}

void EEUIBuildGate::FUN_0063fbf4(const GE2DPoint &mouse)
{
    GE2DPoint point;
    S32 x;
    S32 y;
    U32 direction;
    RTSTile *tile;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);
    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);

    if (unit != NULL && unit->mClass->mIsInSet9) {
        x = unit->mTileX;
        y = unit->mTileY;
    } else
        FUN_0066322b(mouse, tile, x, y, true);
    if (unit != NULL)
        unit->FUN_004fcad3();

    direction = mDirection;
    point.SetX(x);
    point.SetY(y);
    if (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetLMouseButton()->GetValue() != 0)
        return;
    if (UIManager::GetLMouseButton()->JustUnpressed()) {
        if (FUN_00603069(U2DPoint<S32>(x, y), direction)) {
            mX = x;
            mY = y;
            FUN_0063fb12(point, direction);
        }
        FUN_0063fb40();
        FUN_0063fb2d();
    } else if (!UIManager::GetRMouseButton()->JustPressed() && UIManager::GetRMouseButton()->GetValue() == 0) {
        if (UIManager::GetRMouseButton()->JustUnpressed()) {
            FUN_0063fb40();
            FUN_0063fb2d();
        } else if (x == mX && y == mY) {
            mX = x;
            mY = y;
        } else if (FUN_00603069(U2DPoint<S32>(x, y), direction)) {
            FUN_005f47f4(0.0f, mClass, player);
            FUN_005f5224(mouse, (S32 &)direction);
            mDirection = direction;
        } else {
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            EEWorld::DAT_00918300.FUN_0052e1ad();
            EEWorld::DAT_00918300.mUnknownb18->Leave();
        }
    }
}

void EEUIBuildWall::FUN_0063fb2d()
{
    gUIManager->GetUnknown12c()->FUN_0064fc01(0);
}

void EEUIBuildWall::FUN_0063fdb4()
{
    gUIManager->GetUnknown12c()->FUN_0064df20(mStart, mEnd);
}

void EEUIBuildWall::FUN_0063fdcd(U32 player)
{
    EEPlayer *builder = EEWorld::DAT_00918300.GetPlayer(player);

    mStart.SetX(kNoTile);
    mStart.SetY(kNoTile);
    mEnd.SetX(kNoTile);
    mEnd.SetY(kNoTile);
    mState = kAwaitsStart;
    builder->FUN_00558cb6(builder->GetTechTree()->FUN_004019a1(mTechnology)->GetMadeObject(), 0x7f);
    mPlayer = player;
}

void EEUIBuildWall::FUN_0063fe19()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);

    gUIManager->GetUnknown12c()->mUnknown5de = false;
    player->FUN_0055c0a2(player->GetTechTree()->FUN_004019a1(mTechnology)->GetMadeObject());
}

void EEUIBuildWall::FUN_0063fe56(const GE2DPoint &mouse)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<GE2DPoint> points;
    GETransformation camera(EEWorld::DAT_00918300.mUnknown1c);
    U2DPoint<S32> there;
    RTSTile *tile;
    S32 x;
    S32 y;

    FUN_0066322b(mouse, tile, x, y, true);
    there.SetXY(x, y);
    if (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetLMouseButton()->GetValue() != 0)
        return;
    if (UIManager::GetLMouseButton()->JustUnpressed() && DAT_00919470.GetViewRectangle().Contains(mouse)) {
        switch (mState) {
        case kAwaitsStart:
            mState = kAwaitsEnd;
            mStart.SetX(there.GetX() + 0.5f);
            mStart.SetY(there.GetY() + 0.5f);
            mEnd.SetX(there.GetX() + 0.5f);
            mEnd.SetY(there.GetY() + 0.5f);
            tiles.clear();
            FUN_0063fdb4();
            break;
        case kAwaitsEnd:
            mEnd.SetXY(there.GetX() + 0.5f, there.GetY() + 0.5f);
            tiles.clear();
            FUN_0063fdb4();
            mStart.SetXY(there.GetX() + 0.5f, there.GetY() + 0.5f);
            break;
        }
    } else if (!UIManager::GetRMouseButton()->JustPressed() && UIManager::GetRMouseButton()->GetValue() == 0) {
        if (UIManager::GetRMouseButton()->JustUnpressed()) {
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            EEWorld::DAT_00918300.FUN_0052e1ad();
            EEWorld::DAT_00918300.mUnknownb18->Leave();
            switch (mState) {
            case kAwaitsStart:
            case kAwaitsEnd:
                FUN_0063fb2d();
                break;
            }
        } else if (!(there.GetX() == (float)UMFloor(mStart.GetX()) && there.GetY() == (float)UMFloor(mStart.GetY()))
                   && !(there.GetX() == (float)UMFloor(mEnd.GetX()) && there.GetY() == (float)UMFloor(mEnd.GetY()))) {
            if (mState == kAwaitsStart) {
                tiles.clear();
                tiles.push_back(there);
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                FUN_00629d75(tiles, mTechnology, mPlayer);
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            }
            if (mState == kAwaitsEnd) {
                mEnd.SetX(there.GetX() + 0.5f);
                mEnd.SetY(there.GetY() + 0.5f);
                tiles.clear();
                mStart.InterpolateTo(mEnd, 1.0f, points);
                for (U32 i = 0; i < points.size(); i++)
                    tiles.push_back(U2DPoint<S32>(points[i]));
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                FUN_00629d75(tiles, mTechnology, mPlayer);
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            }
        }
    }
}
