// EEUnit: "Units\EEUnit.cpp".
#include "EEUnit.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UShutdown.h"
#include "../lle/UWideString.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIPathArea.h"
#include "EEComplexUnit.h"
#include "EEDataPreLoading.h"
#include "EEDoppelgangerManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEInfluenceTable.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EEUCGate.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#ifdef PORT
#include "../common/Edition.h"
#include "UnitClassRows.h"

const U32 kBaseMissileEffect = 207;                 // effects of The Art of Conquest (our names)
const S32 kEffectWithoutHit = 33;                   // EEGraphicEffect::mField_6c
#endif
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <string.h>
#include <vector>

UString EEUnit::DAT_00941828("EEUnit-HitPoints");
UString EEUnit::DAT_00941810("EEUnit-Data");

EEUnit::EEUnit()
{
    FUN_00628cdd();
    FUN_00616bdd();
    SetReferenceCountToZeroWithoutDeleting();
}

EEUnit::~EEUnit()
{
    EEUnit::FUN_00628bc6();
}

void EEUnit::FUN_0061624b(S32 amount)
{
    mResourceAmount += amount;
}

bool EEUnit::FUN_00616255(EEUnit *from, U32 x, U32 y, bool isKnown, bool evenIfEmpty)
{
    bool isSeen = isKnown;
    if (!isSeen && EEWorld::DAT_00918300.mMap != NULL) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
        if (tile != NULL)
            isSeen = tile->FUN_00404a8a(mPlayer);
    }
    bool can = mUpgrade->GetCarryAmount() > 0;
    if (!can)
        return can;
    if (isSeen && (evenIfEmpty || from->mResourceAmount > 0) && from->mResource > 1 && from->mResource < 7) {
        if (mClass->mClassType == 6) {
            if (from->mClass->mIndex == 42) {
                if (from->mPlayer == mPlayer && from->mComplexUnit->mUnknown340
                    && from->mHitPoints == from->mUpgrade->GetHitPoints())
                    return true;
            } else if (from->mTile->mTerrainType != 1 && from->mClass->mClassType != 6
                       && from->mClass->mClassType != 22) {
                if (from->mPlayer != mPlayer && GetPlayer()->mIsEnemy[from->mPlayer->mPlayerNumber])
                    return true;
                if (from->mHitPoints == 0)
                    return true;
            }
        } else if (mClass->mClassType == 22 && from->mClass->mClassType == 4 && from->mPlayer != mPlayer
                   && GetPlayer()->mIsEnemy[from->mPlayer->mPlayerNumber]) {
            return true;
        }
    }
    return false;
}

void EEUnit::FUN_0061637d(bool isPreloading)
{
    mClass->FUN_00622501();
    if (isPreloading && UShutdownInProgress() != true && EEWorld::DAT_00918300.mUnknownb99 != true)
        gDataPreLoadingThread->FUN_004ceef4(mPlayer->mPlayerNumber, mClass->mIndex);
    else
        GetPlayer()->FUN_0055c0a2(mClass->mIndex);
    mHitPoints = 0;
    if (mComplexUnit != NULL)
        EEWorld::DAT_00918300.FUN_00530913(mComplexUnit);
    RTSUnit::FUN_00628b8e();
}

void EEUnit::FUN_006163f3(RTSUnit *other)
{
    EEUnit *unit = dynamic_cast<EEUnit *>(other);
    mResource = unit->mResource;
    SPEND(9, GetPlayer()->mUpgrades.size());
    EEUnitClassUpgrade *upgrade = unit->GetPlayer()->mUpgrades[unit->mClass->mIndex];
    mHitPoints = URound(GetPlayer()->mUpgrades[mClass->mIndex]->GetHitPoints()
                        * ((KEPT)unit->mHitPoints / upgrade->GetHitPoints()));
    mResourceAmount = unit->mResourceAmount;
    FUN_006048ab(other);
}

bool EEUnit::FUN_0061648e()
{
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        if (mUnknown44_5 == true) {
            signed char turn = (S32)gPhysicsThread->mTime / 1000 % 3;
            if ((signed char)mUnknown44Turn <= turn) {
                mUnknown44Turn = 0;
                mUnknown44_5 = false;
                EEMap *map = EEWorld::DAT_00918300.GetMap();
                map->FUN_004039ac(mTileX, mTileY);
                unsigned char next = ((S32)gPhysicsThread->mTime + 2) / 1000 % 3;
                std::vector<U2DPoint<S32> > tiles;
                S32 size = mClass->mField_194;
                if (size > 1) {
                    U2DPoint<S32> tile;
                    tiles.reserve(size * size + 2);
                    tile.SetXY(mTileX, mTileY);
                    tiles.push_back(tile);
                    S32 i;
                    for (i = mTileY + size; i >= mTileY; i--) {
                        tile.SetXY(mTileX - 1, i);
                        tiles.push_back(tile);
                    }
                    for (i = mTileX + size - 1; i >= mTileX; i--) {
                        tile.SetXY(i, mTileY + size);
                        tiles.push_back(tile);
                    }
                } else {
                    tiles.resize(4);
                    tiles[0].SetXY(mTileX, mTileY);
                    tiles[1].SetXY(mTileX, mTileY + 1);
                    tiles[2].SetXY(mTileX - 1, mTileY + 1);
                    tiles[3].SetXY(mTileX - 1, mTileY);
                }
                for (S32 i = tiles.size() - 1; i >= 0; i--) {
                    S32 y = tiles[i].GetY();
                    S32 x = tiles[i].GetX();
                    RTSTile *tile = map->FUN_004039ac(x, y);
                    if (tile == NULL)
                        continue;
                    for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                        EEUnit *unit = (EEUnit *)node->mUnit;
                        EEComplexUnit *complex = unit->mComplexUnit;
                        bool isThere;
                        if (complex != NULL) {
                            bool hasFood = complex->mResource == 2 && complex->mResourceAmount > 0
                                && complex->mComplexUnit != NULL && complex->mClass->mClassType != 6
                                && complex->mClass->mClassType != 22 && complex->mPlayer->mPlayerNumber == 0;
                            isThere = complex->mUnknown346 && (complex->mHitPoints > 0 || hasFood);
                        } else {
                            isThere = !unit->mClass->mField_3ae && !unit->mClass->mIsProjectile
                                && unit->mClass->mSpeed > 0.0f;
                        }
                        if (isThere) {
                            mUnknown44_5 = true;
                            mUnknown44Turn = next;
                            i = -1;
                            break;
                        }
                    }
                }
            }
        }
    } else {
        mUnknown44_5 = false;
    }
    return mUnknown44_5 == true && !FUN_005f3487();
}

EEUnit *EEUnit::FUN_00616776(EEUnitClass *unitClass, S32 x, S32 y, EEPlayer *player)
{
    EEUnit *unit = new EEUnit;
    unit->FUN_00616b33(unitClass, x, y, player);
    return unit;
}

EEUnit *EEUnit::FUN_006167ab()
{
    return new EEUnit;
}

void EEUnit::FUN_00628bc6()
{
    RTSUnit::FUN_00628bc6();
}

bool EEUnit::FUN_006167c7(EEUnit *other)
{
    return !mClass->mField_37c || (mHitPoints == 0 && mClass->mClassType != 1)
        || (mClass->mField_198 == 3 && other != NULL && GOES_THROUGH_WOODS(other));
}

S32 EEUnit::FUN_00616808(U32)
{
    return 0;
}

KEPT EEUnit::FUN_0061680d(EEUnit *other, S32 *x, S32 *y)
{
    KEPT best = FUN_00545a2a(other);
    S32 size = other->mClass->mField_194;
    S32 otherX = other->mTileX;
    S32 otherY = other->mTileY;
    *x = otherX;
    *y = otherY;
    if (size > 1) {
        S32 endY = otherY + size;
        for (S32 i = otherX; i < otherX + size; i++) {
            for (S32 j = otherY; j < endY; j++) {
                float distance = (mTileX - i) * (mTileX - i) + (mTileY - j) * (mTileY - j);
                if (distance < best) {
                    best = distance;
                    *x = i;
                    *y = j;
                }
                if (i > otherX && i < otherX + size - 1)
                    j += size - 2;
            }
        }
    }
    return best;
}

void EEUnit::FUN_00628bf7(UWideString &text)
{
    UWideString line;
    RTSUnit::FUN_00628bf7(line);
    text += line;
    sprintf(line, "res %d / %d:", mResource, mResourceAmount);
    text += line;
    sprintf(line, "obj %d:", mClass->mIndex);
    text += line;
    sprintf(line, "hp %d:", mHitPoints);
    text += line;
}

void EEUnit::FUN_00628c45(UWideString &text)
{
    UWideString line;
    if (mComplexUnit == NULL) {
        sprintf(line, "\n======] SIMPLE UNIT [======\n");
        text += line;
    }
    RTSUnit::FUN_00628c45(line);
    text += line;
    if (mComplexUnit == NULL) {
        sprintf(line, "Object Type and Name: %d, %s\n", mClass->mIndex, (const char *)mClass->mName);
        text += line;
    }
    if (mResource != 0) {
        sprintf(line, "Resource Type/Amount:%d / %d\n", mResource, mResourceAmount);
        text += line;
    }
    S32 hitPoints = mHitPoints;
    S32 most = mUpgrade->GetHitPoints();
    sprintf(line, "Health: %d / %d (%.2f%%)\n", hitPoints, most, (KEPT)hitPoints / most);
    text += line;
}

U2DPoint<S32> EEUnit::FUN_00616a49(bool isLand, S32 distance)
{
    EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(this);
    U2DPoint<S32> result;
    result.SetXY(mTileX, mTileY);
    S32 size = mClass->mField_194;
    if (size > 1 && (continent == NULL || continent->mKind != isLand)) {
        S32 lastX = mTileX + size + distance;
        S32 lastY = mTileY + size + distance;
        for (S32 i = mTileX - distance; i < lastX; i++) {
            for (S32 j = mTileY - distance; j < lastY; j++) {
                if ((U32)i < DAT_00917bc8.mWidth && (U32)j < DAT_00917bc8.mHeight) {
                    continent = DAT_00917bc8.FUN_0041c537(i, j);
                    if (continent != NULL && continent->mKind == isLand) {
                        result.SetXY(i, j);
                        i = lastX;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

void EEUnit::FUN_00616b0c(GE3DPoint &location)
{
    location.SetX(mTileX + 0.5f);
    location.SetY(mTileY + 0.5f);
    location.SetZ(mTile->GetHeight());
}

void EEUnit::FUN_00616b33(EEUnitClass *unitClass, S32 x, S32 y, EEPlayer *player)
{
    FUN_00628ca3(false);
    FUN_00616bdd();
    if (GetReferenceCount() == 0)
        SetReferenceCountToOne();
    mPlayer = player;
    mClass = unitClass;
    if (unitClass != NULL)
        mUpgrade = player->mUpgrades[unitClass->mIndex];
    FUN_00616f9d(x, y, false);
}

void EEUnit::FUN_00616b8a(EEUnitClass *unitClass, EEPlayer *player)
{
    FUN_00628ca3(true);
    FUN_00616bdd();
    if (GetReferenceCount() == 0)
        SetReferenceCountToOne();
    mPlayer = player;
    mClass = unitClass;
    mComplexUnit = (EEComplexUnit *)this;
    if (unitClass != NULL)
        mUpgrade = player->mUpgrades[unitClass->mIndex];
    mResourceAmount = 0;
    mResource = 0;
    mHitPoints = 0;
}

void EEUnit::FUN_00616bdd()
{
    mClass = NULL;
    mComplexUnit = NULL;
    mResourceAmount = 0;
    mResource = 0;
    mHitPoints = 0;
    mFlags = 0;
    mUpgrade = NULL;
}

void EEUnit::FUN_00616bf5(bool isPreloading)
{
    if (!isPreloading)
        GetPlayer()->FUN_00558cb6(mClass->mIndex, 0x7f);
    else
        gDataPreLoadingThread->FUN_004ceebe(mPlayer->mPlayerNumber, mClass->mIndex);
}

void EEUnit::FUN_00616c31(bool isSeen, bool unknown1, bool unknown2)
{
    RTSTile *tile = mTile;
    if (mHitPoints == 0)
        return;
    if (mTileX == kOffTheMap)
        GetPlayer()->FUN_00559df7(this);
    FUN_005ef0e4(mTileX, mTileY);
    if (FUN_005f3487() && DAT_00913b60.FUN_0040e257(tile, this, mPlayer->mPlayerNumber) != NULL)
        DAT_00913b60.FUN_0040e85e(tile, mTileX, mTileY, GetPlayer());
    mHitPoints = 0;
    if (mComplexUnit == NULL && isSeen) {
        if (mClass->mField_24c != NULL)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, mClass->mField_24c, 0, 0, 0, 0);
        EESoundObject *sound = mUpgrade->mField_164;
        if (sound != NULL) {
            float where[3];      // volume, pan and pitch
            mClass->FUN_0061e737(this, sound, &where[0], &where[1], &where[2]);
            gSoundManager->Play(sound->mSound, where[0], where[1], where[2], sound->mField_78, NULL);
        }
    }
    if (mClass->mIndex == 42 || mClass->mClassType == 6 || mClass->mClassType == 22)
        mResourceAmount = 0;
    FUN_005ea210(mTileX, mTileY);
    if (!FUN_00631a70(this, EEWorld::DAT_00918300.GetOwnPlayer()))
        DAT_009428a8->FUN_00515d68(this, mTileX, mTileY, kOffTheMap, kOffTheMap);
    if (EEWorld::DAT_00918300.mCamera.mUnknownd0 == this)
        EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
    if (EEWorld::DAT_00918300.mCamera.mUnknownd4 == this)
        EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
    if (mComplexUnit == NULL)
        GetPlayer()->FUN_0055c397(this, (unsigned char)(unknown1 | unknown2));
}

void EEUnit::FUN_00628d98()
{
    FUN_00628bc6();
    SetReferenceCountToZeroWithoutDeleting();
    delete this;
}

S32 EEUnit::FUN_00628d9e(U32 major, U32 minor, FSFile &file)
{
    S32 result = RTSUnit::FUN_00628d9e(major, minor, file);
    if (result == keseOK) {
        result = file.Read(mResource);
        if (result == keseOK) {
            float share;
            result = file.Read(share);
            // the share, until FUN_00616e4d can make hit points of it
            memcpy(&mHitPoints, &share, sizeof share);
            if (result == keseOK) {
                result = file.Read(mResourceAmount);
                if (result == keseOK) {
                    S32 unused;
                    result = file.Read(unused);
                }
            }
        }
    }
    return result;
}

S32 EEUnit::FUN_00616e4d(U32, U32)
{
    if (mClass != NULL) {
        float share;
        memcpy(&share, &mHitPoints, sizeof share);
        mHitPoints = URound(mUpgrade->GetHitPoints() * share + 0.00001f);
        if (share != 0.0f && mHitPoints == 0)
            mHitPoints = 1;
    }
    return keseOK;
}

S32 EEUnit::FUN_00628e89(U32 major, U32 minor)
{
    return RTSUnit::FUN_00628e89(major, minor);
}

S32 EEUnit::FUN_00628e8e(U32 major, U32 minor, FSFile &file)
{
    S32 unused = 0;
    S32 result = RTSUnit::FUN_00628e8e(major, minor, file);
    result = file.Write(mResource);
    if (result == keseOK) {
        result = file.Write(float((KEPT)mHitPoints / mUpgrade->GetHitPoints()));
        if (result == keseOK) {
            result = file.Write(mResourceAmount);
            if (result == keseOK)
                result = file.Write(unused);
        }
    }
    return result;
}

void EEUnit::FUN_00616f30(S32 hitPoints)
{
    if (mHitPoints != hitPoints)
        mHitPoints = hitPoints;
    if (mClass->mField_36c && mHitPoints <= 0 && mComplexUnit != NULL)
        EEWorld::DAT_00918300.FUN_00530896(mComplexUnit);
    if (mLink != NULL && mPlayer == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]) {
        EEComplexUnit *complex = mComplexUnit;
        if (GetPlayer()->mPredictedSelection->FUN_005f6507(complex))
            gUserInterfaceThread->FUN_00662165();
    }
}

void EEUnit::FUN_00616f9d(S32 x, S32 y, bool isInWorld)
{
    S32 oldX = mTileX;
    S32 oldY = mTileY;
    RTSRegionTable<EEComplexUnit *> *regions = EEWorld::DAT_00918300.mMap != NULL ? EEWorld::DAT_00918300.GetMap()->mUnitRegions : NULL;
    RTSTile *oldTile = mTile;
    bool isInSameRegion = false;
    if (oldX == x && oldY == y)
        return;
    if (isInWorld == true) {
        if (x == kOffTheMap)
            GetPlayer()->FUN_00554b86(this);
        else if (oldX == kOffTheMap)
            GetPlayer()->FUN_00559df7(this);
        if (mComplexUnit != NULL) {
            mComplexUnit->mUnknown24c = mComplexUnit->mCollisionResolutionCount;
            mComplexUnit->mCollisionResolutionCount = 0.0f;
        }
    }
    if (isInWorld) {
        if (mHitPoints != 0 && !FUN_00631a70(this, EEWorld::DAT_00918300.GetOwnPlayer())
            && (mPlayer == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer] || !FUN_005f3487()))
            DAT_009428a8->FUN_00515d68(this, mTileX, mTileY, x, y);
        FUN_006178f0(mTileX, mTileY, x, y);
        if (mTile != NULL) {
            if (mClass->mField_194 <= 1) {
                U2DPoint<S32> from;
                U2DPoint<S32> to;
                from.SetXY(oldX / regions->mTilesPerRegion, oldY / regions->mTilesPerRegion);
                to.SetXY(x / regions->mTilesPerRegion, y / regions->mTilesPerRegion);
                if (from.GetX() == to.GetX() && from.GetY() == to.GetY() && EEWorld::DAT_00918300.mMap != NULL
                    && EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) != NULL)
                    isInSameRegion = true;
                else
                    isInSameRegion = false;
            }
            if (!isInSameRegion) {
                mClass->FUN_00622544(this);
                if (mClass->mField_370 != 0)
                    EEWorld::DAT_00918300.mInfluence->FUN_004a056b(this, mTileX, mTileY);
            }
            mClass->FUN_006225d3(this);
        }
    }
    mUnknown44_4 = true;
    mTileX = x;
    mTileY = y;
    if (x != kOffTheMap && mClass->mField_3ae && !(mClass->mTerrain & 1) && !mClass->mIsProjectile
        && mClass->mSpeed == 0.0f)
        FUN_0061648e();
    if (EEWorld::DAT_00918300.mMap != NULL) {
        mTile = EEWorld::DAT_00918300.mMap->GetTile(x, y);
        if (isInWorld) {
            if (mTile != NULL) {
                mClass->FUN_00621259(this);
                if (!isInSameRegion) {
                    mClass->FUN_006211ec(this);
                    if (mClass->mField_370 != 0)
                        EEWorld::DAT_00918300.mInfluence->FUN_004a04fd(this, x, y);
                }
                if (oldTile == NULL && mComplexUnit != NULL && mComplexUnit->mUnknown1cc == NULL
                    && (!mClass->mField_36c || mHitPoints <= 0))
                    EEWorld::DAT_00918300.FUN_00530896(mComplexUnit);
            }
            if ((oldTile != NULL || oldX == kOffTheMap) && oldX != x)
                EEWorld::DAT_00918300.FUN_005310b3(this);
        }
    }
}

void EEUnit::FUN_0061724d(S32 amount)
{
    mResourceAmount -= amount;
    if (mResourceAmount > 0)
        return;
    mResourceAmount = 0;
    if (mClass->mClassType == 1) {
        if (!FUN_00631a70(this, EEWorld::DAT_00918300.GetOwnPlayer()))
            DAT_009428a8->FUN_00515d68(this, mTileX, mTileY, kOffTheMap, kOffTheMap);
        GetPlayer()->FUN_0055c397(this, 0);
        mPlayer->FUN_0055fd76(this, false);
    }
}

void EEUnit::FUN_006172bc(EEUnit *attacker, S32 damage, U32 player, S32 kind)
{
    EEComplexUnit *complex = mComplexUnit;
    EEPlayer *owner = dynamic_cast<EEPlayer *>(mPlayer);
    U2DPoint<S32> from;
    S32 effective = damage;
    S32 total = damage;
#ifdef PORT
    bool isShown = true;
#endif
    if (complex != NULL && complex->mUnknown1cc != NULL) {
        complex->mUnknown1cc->FUN_006172bc(attacker, damage, player, kind);
        return;
    }
    if (!EEWorld::DAT_00918300.mUnknownba0 && (complex == NULL || !IS_UNTOUCHABLE(complex))) {
        S32 hitPoints = mHitPoints;
        if (hitPoints <= 0)
            return;
        if (complex != NULL) {
            if (kind != 2) {
                S32 before = damage;
                complex->mUnknownf8.FUN_00664ea1(1, before, total, complex);
                complex->FUN_005edca4(total, effective);
            }
            if (attacker != NULL && attacker->mLink != NULL && attacker->mPlayer != mPlayer
                && GetPlayer()->mIsEnemy[attacker->mPlayer->mPlayerNumber]) {
                EEComplexUnit *target = NULL;
                if (attacker->mComplexUnit->mUnknown1e0 == NULL) {
                    if (EEUUGetIsUnitClassTargetable(attacker->mClass))
                        target = attacker->mComplexUnit;
                } else if (EEUUGetIsUnitClassTargetable(attacker->mComplexUnit->mUnknown1e0->mClass)) {
                    target = attacker->mComplexUnit->mUnknown1e0;
                }
#ifdef PORT
                // some shots have an effect of their own, without the one of a hit
                if (IsConquest() && target != NULL && target->mClass->mField_29c != NULL
                    && target->mClass->mField_29c->mField_6c == kEffectWithoutHit)
                    isShown = false;
#endif
                if (target != NULL) {
                    complex->FUN_00617917(target);
                    if (complex->mAction != NULL && complex->mAction->mState == 5000
                        && complex->mClass->FUN_00622017(2018) != NULL) {
                        complex->FUN_005efcf0(2018);
                        complex->mClass->FUN_0061ad41(complex);
                    }
                }
            }
        }
        KEPT tenth = mUpgrade->GetHitPoints() * 0.1f;
        if (hitPoints > tenth && hitPoints - effective <= tenth)
            mClass->FUN_006058a0(this);
        hitPoints -= effective;
        if (hitPoints < 0)
            hitPoints = 0;
        owner->FUN_00557147(player, effective, this);
        if (mTileX != kOffTheMap) {
            if (attacker != NULL) {
                EEComplexUnit *unit;
                if (attacker->mLink != NULL && (unit = attacker->mComplexUnit->mUnknown1e0) != NULL) {
                    EEComplexUnit *&other = attacker->mComplexUnit->mUnknown1e0;
                    EEUnit *carrier = unit->mUnknown1d8;
                    if (carrier == NULL) {
                        U2DPoint<S32> tile(other->mTileX, other->mTileY);
                        from = tile;
                    } else {
                        U2DPoint<S32> tile(carrier->mTileX, carrier->mTileY);
                        from = tile;
                    }
                } else {
                    U2DPoint<S32> tile(attacker->mTileX, attacker->mTileY);
                    from = tile;
                }
            }
            if (from.GetX() < 0 || from.GetY() < 0) {
                U2DPoint<S32> tile(mTileX, mTileY);
                from = tile;
            }
            if (attacker != NULL) {
                U2DPoint<S32> tile(mTileX, mTileY);
                owner->mEvents.FUN_0055edd2(tile, from, 1, owner, -1, false);
            } else {
                U2DPoint<S32> where(mTileX, mTileY);
                U2DPoint<S32> tile(mTileX, mTileY);
                owner->mEvents.FUN_0055edd2(tile, where, 1, owner, -1, false);
            }
        }
        if (hitPoints > 0) {
            EEGraphicEffect *effect = mClass->mField_250;
            if (effect != NULL && (mLink == NULL || mComplexUnit->mUnknown340)) {
                KEPT per = 1.0f / mUpgrade->GetHitPoints();
                if (mHitPoints * per >= effect->GetField_b0() && hitPoints * per < effect->GetField_b0()) {
                    if (mClass->mClassType != 25) {
                        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, effect, 0, 0, 0, 0);
                    } else {
                        EEUCGate *gate = dynamic_cast<EEUCGate *>(mClass);
                        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(gate->FUN_0060310e(GetComplexUnit()),
                                                                mClass->GetField_250(), 0, 0, 0, 0);
                        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(gate->FUN_006030ea(GetComplexUnit()),
                                                                mClass->GetField_250(), 0, 0, 0, 0);
                    }
                }
            }
#ifdef PORT
            if (mClass->mField_26c != NULL && isShown)
#else
            if (mClass->mField_26c != NULL)
#endif
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, mClass->mField_26c, 0, 0, 0, 0);
            else if (mClass->mField_270 != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, mClass->mField_270, 0, 0, 0, 0);
            mHitPoints = hitPoints;
            if (complex != NULL) {
                if (complex->mUnknown2ac != 0)
                    complex->mUnknown2ac = 0;
                if (IsPlaneClass(complex->mClass->mClassType) && complex->mAmmunition > 0 && hitPoints == 1
                    && complex->mFlightTime != 0)
                    complex->mFlightTime = 0;
            }
        } else if (mClass->mClassType != 1 && mClass->mClassType != 0) {
            if (complex != NULL && mPlayer->mPlayerNumber != EEWorld::DAT_00918300.mPlayers[0]->mPlayerNumber
                && mPlayer->mPlayerNumber != player) {
                S32 type = complex->mClass->mClassType;
                EEWorld::DAT_00918300.GetPlayer(player)->mStatistics.FUN_0055dbcf(
                    type != 2 && type != 19 && type != 25 && type != 24 ? 3 : 2, 1);
            }
            FUN_00616c31(true, false, false);
            mHitPoints = hitPoints;
#ifdef PORT
            if (IsConquest() && mClass->mIndex == kBaseMissile)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, EEGraphicEffect::FUN_00404c83(kBaseMissileEffect), 0, 0, 0, 0);
#endif
        } else {
            mHitPoints = 0;
        }
        if (mPlayer == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer] && mClass->mClassType != 1)
            DAT_009428a8->FUN_00519bc1(GE2DPoint(mTileX, mTileY));
        if (complex != NULL && mPlayer == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]
            && GetPlayer()->mPredictedSelection->FUN_005f6507(complex))
            gUserInterfaceThread->FUN_00662165();
    } else if (mHitPoints > 0) {
        if (mClass->mField_26c != NULL)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, mClass->mField_26c, 0, 0, 0, 0);
        else if (mClass->mField_270 != NULL)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(this, mClass->mField_270, 0, 0, 0, 0);
    }
}

void EEUnit::FUN_00617841(EEUnit *by)
{
    EEAIForest *forest = DAT_00917bc8.FUN_0042c4d5(this);
    S32 least = 3;
    S32 most = 3;
    if (forest != NULL && forest->mUnknown7c <= gPhysicsThread->mTime && forest->mTiles.Size() > 1) {
        if (by != NULL && (by->mClass->mClassType == 6 || by->mClass->mClassType == 22)) {
            least = gPhysicsThread->FUN_005531c2(0, 2);
            most = gPhysicsThread->FUN_005531c2(1, 2);
        }
        U2DPoint<S32> tile;
        tile.SetXY(mTileX, mTileY);
        forest->FUN_0042c935(tile, least, most);
        U32 now = gPhysicsThread->mTime;
        forest->mUnknown7c = now + gPhysicsThread->FUN_005531c2(125000, 275000);
    }
}

void EEUnit::FUN_006178f0(S32, S32, S32, S32) {}

void EEUnit::FUN_00628b8e()
{
    EEUnit::FUN_0061637d(false);
}

EEGraphicObject *EEUnit::FUN_006178fb()
{
    return mUpgrade->mGraphic;
}

void EEUnit::FUN_00628f9a()
{
    FUN_00616bdd();
    FUN_00628cdd();
    mIsValid = false;
}

void EEComplexUnit::FUN_00617917(EEComplexUnit *unit)
{
    if (mUnknown1dc != unit) {
        if (mUnknown1dc != NULL)
            mUnknown1dc->FUN_004fcad3();
        mUnknown1dc = unit;
        unit->Reference();
    }
}

KEPT EEUnit::FUN_00545a2a(EEUnit *other)
{
    S32 y = mTileY - other->mTileY;
    S32 x = mTileX - other->mTileX;

    return x * x + y * y;
}

// what only a complex unit does
void EEUnit::FUN_005f3467()
{
}

void EEUnit::FUN_005f34b5()
{
}

void EEUnit::FUN_005ea210(S32, S32)
{
}

void EEUnit::FUN_005eb579(FILE *, S32)
{
}

bool EEUnit::FUN_005f3487()
{
    return false;
}

void EEUnit::FUN_005ef0e4(S32, S32)
{
}
