// EEComplexUnit's loading and saving: the game has it apart from the rest of
// the class, in an object before that of EEComplexUnit.cpp (docs/OBJECTS.md).
// What a unit saves, in order: docs/FORMATS.md.
#include "EEComplexUnit.h"
#include "../common/Edition.h"
#include "../lle/FSFile.h"
#include "EEGraphicObject.h"
#include "EEHerd.h"
#include "ModelPoints.h"
#include "EEPPatrolGroup.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEDataPreLoading.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"

#include <string.h>

bool FUN_0053db96();                                                 // a setting of whoever loads the game

const U32 kNone = 0xffffffff;
const S32 kFirstImprovement = 200000;       // what can be improved by classes: no technology of the tree

inline EEUnit *FindUnit(U32 id) { return (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id); }

// hit points and the like are saved as the share of the most there can be
inline KEPT Share(S32 value, S32 most)
{
    return value > 0 && most > 0 ? (KEPT)value / most : 0.0f;
}

S32 EEComplexUnit::FUN_00628d9e(U32 major, U32 minor, FSFile &file)
{
    EEGoalQueueContainer spareQueue(this);
    EEWaypoint waypoint;
    U2DPoint<S32> destination;
    bool isAtEnd = false;
    bool flag;
    float scale;
    float share;
    float coordinate;
    U32 frame;
    U32 classIndex;
    U32 group;
    U32 state;
    U32 queueCount;
    U32 herd;
    U32 behavior;
    U32 unused;
    U32 id;
    S32 object;
    S32 tile;
    S32 count;
    S32 i;
    S32 result;
    GETransformation location(false);

    if (major == 0 && minor <= 200) {
        result = EEUnit::FUN_00628d9e(major, minor, file);
        if (result == keseOK) {
            FUN_005e7c38();
            mBehavior = FUN_005e7c01(5);
            mBuildingQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(object);
                if (result == keseOK)
                    mBuildingQueue.push_back(object);
            }
            mCitizenBuildQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mCitizenBuildQueue.push_back((EEComplexUnit *)id);
            }
            mUnknown6c.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mUnknown6c.push_back((EEComplexUnit *)id);
            }
            mWaypoints.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = waypoint.mLocation.Load(file);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknownc);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknown10);
                if (result == keseOK)
                    mWaypoints.push_back(waypoint);
            }
            if (result == keseOK)
                result = mProjectileStart.Load(major, minor, file);
            if (result == keseOK)
                result = location.Load(file);
            if (result == keseOK) {
                mModel.SetLocation(location);
                result = file.Read(flag);
                mUnknown342 = flag;
            }
            if (result == keseOK)
                result = file.Read(scale);
            if (result == keseOK) {
                if (FUN_0053db96() || scale == 0.0f) {
                    if (GetClass() != NULL)
                        scale = GetClass()->GetField_e8();
                    else if (scale == 0.0f)
                        scale = 1.0f;
                }
                mModel.SetScale(scale);
                result = file.Read(frame);
            }
            if (result == keseOK) {
                mModel.SetFrame(frame);
                result = mAngularVelocity.Load(file);
            }
            if (result == keseOK)
                result = mUnknown188.Load(file);
            if (result == keseOK) {
                result = file.Read(tile);
                mCollisionTile.SetX(tile);
                result = file.Read(tile);
                mCollisionTile.SetY(tile);
            }
            if (result == keseOK)
                result = file.Read(classIndex);
            if (result == keseOK) {
                if (classIndex != 0 && classIndex != kNone)
                    mUnknown1c0 = EEUnitClass::FUN_005e7c16(classIndex);
                else
                    mUnknown1c0 = NULL;
                result = file.Read(group);
                mUnknown1c4 = (EEPPatrolGroup *)group;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1cc = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d4 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d8 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(state);
                if (GetClass() != NULL && GetClass()->FUN_00622017(state) != NULL) {
                    if (state == 0)
                        state = 5000;
                    FUN_005efcf0(state);
                }
            }
            if (result == keseOK)
                result = file.Read(count);
            if (result == keseOK) {
                FUN_005ea12d(count);
                mUnknown2f4 = count;
                for (i = 0; i < count && result == keseOK; i++)
                    result = file.Read(mUnknown204[i]);
            }
            if (result == keseOK)
                result = file.Read(mCruiseAltitude);
            if (result == keseOK)
                result = file.Read(mVelocity);
            if (result == keseOK)
                result = file.Read(mUnknown220);
            if (result == keseOK)
                result = file.Read(mUnknown21c);
            if (result == keseOK)
                result = file.Read(mUnknown25c);
            if (result == keseOK)
                result = file.Read(mAnimation);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsAction);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsOrder);
            if (result == keseOK)
                result = file.Read(mUnknown26c);
            if (result == keseOK)
                result = file.Read(mUnknown224);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown29c, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown294);
            if (result == keseOK)
                result = file.Read(mCrewHitPoints);
            if (result == keseOK)
                result = file.Read(mUnknown27c);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mFlightTime, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mReloadTime);
            if (result == keseOK)
                result = file.Read(mUnknown2a4);
            if (result == keseOK)
                result = file.Read(mRottingAwayTime);
            if (result == keseOK)
                result = file.Read(mUnknown2ac);
            if (result == keseOK)
                result = file.Read(mUnknown2b8);
            if (result == keseOK)
                result = file.Read(mUnknown290);
            if (result == keseOK)
                result = file.Read(mUnknown22c);
            if (result == keseOK)
                result = file.Read(mCollisionResolutionCount);
            if (result == keseOK)
                result = file.Read(mUnknown2b4);
            if (result == keseOK)
                result = file.Read(mUnknown280);
            if (result == keseOK)
                result = file.Read(mAmmunition);
            if (result == keseOK)
                result = file.Read(mUnknown2fc);
            if (result == keseOK)
                result = file.Read(unused);
            if (result == keseOK)
                result = file.Read(mUnknown2e8);
            if (result == keseOK)
                result = file.Read(mTimesUpdated);
            result = file.Read(mUnknown300);
            if (result == keseOK)
                result = file.Read(mCollisionState);
            if (result == keseOK)
                result = file.Read(mUnknown33b);
            if (result == keseOK)
                result = file.Read(mUnknown334);
            if (result == keseOK)
                result = file.Read(mUnknown335);
            if (result == keseOK)
                result = file.Read(mUnknown337);
            if (result == keseOK)
                result = file.Read(mUnknown33f);
            if (result == keseOK)
                result = file.Read(mUnknown33e);
            if (result == keseOK)
                result = file.Read(mClearanceGranted);
            if (result == keseOK)
                result = file.Read(mUnknown340);
            if (minor <= 27) {
                if (result == keseOK)
                    result = file.Read(flag);
                if (result == keseOK)
                    result = file.Read(flag);
            } else {
                if (result == keseOK)
                    result = file.Read(mUnknown218);
                if (result == keseOK)
                    result = file.Read(mUnknown33a);
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f8 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown2b0);
            if (result == keseOK)
                result = file.Read(mUnknown2f8);
            FUN_005e7c44();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1dc = (EEComplexUnit *)id;
            }
            FUN_005e7c5b();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown284, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown288);
            if (result == keseOK)
                result = file.Read(mUnknown338);
            if (result == keseOK)
                result = file.Read(mUnknown274);
            id = kNone;
            mUnknown1fc = (EEUnit *)kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1fc = (EEUnit *)id;
            }
            if (result == keseOK)
                result = mUnknowndc.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown341);
            if (result == keseOK)
                result = mUnknown1ac.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown33d);
            if (result == keseOK)
                result = file.Read(mUnknown33c);
            if (result == keseOK)
                result = file.Read(mUnknown270);
            if (result == keseOK)
                result = file.Read(mUnknown228);
            if (result == keseOK) {
                result = file.Read(queueCount);
                for (i = 0; i < queueCount; i++) {
                    if (result == keseOK) {
                        if (i < mGoalQueues.size())
                            result = mGoalQueues[i].FUN_005f5bad(major, minor, file);
                        else
                            result = spareQueue.FUN_005f5bad(major, minor, file);
                    }
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2bc);
            if (result == keseOK)
                result = file.Read(mUnknown2c0);
            herd = 0;
            if (result == keseOK) {
                result = file.Read(herd);
                mUnknown200 = (EEHerd *)herd;
            }
            id = kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e4 = (EEComplexUnit *)id;
            }
            count = 0;
            result = file.Read(count);
            mUnknownb4.resize(count, NULL);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                mUnknownb4[i] = (EEComplexUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mGrowthRate);
            if (result == keseOK)
                result = file.Read(mUnknown343);
            if (result == keseOK)
                result = file.Read(mUnknown344);
            if (result == keseOK)
                result = file.Read(mUnknown318);
            if (result == keseOK)
                result = file.Read(mUnknown314);
            if (result == keseOK)
                result = file.Read(mUnknown310);
            if (result == keseOK)
                result = file.Read(mUnknown30c);
            if (result == keseOK) {
                result = file.Read(isAtEnd);
                if (result == keseOK)
                    result = destination.Load(file);
                if (!isAtEnd)
                    DAT_00917d00.FUN_005e7c26(std::make_pair(mUnitID, destination));
            }
            if (result == keseOK)
                result = file.Read(mUnknown2c4);
            if (result == keseOK)
                result = file.Read(mUnknown2c8);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mPower, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown2cc);
            if (result == keseOK)
                result = file.Read(mUnknown339);
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetX(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetY(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetZ(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown214 = coordinate;
            }
            if (result == keseOK) {
                result = file.Read(behavior);
                mBehavior = (EEUnitBehavior *)behavior;
            }
            if (result == keseOK)
                result = file.Read(mUnknown332);
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f4 = (EEUnit *)id;
            }
        }
    } else if (major == 0 && minor < 211) {
        result = EEUnit::FUN_00628d9e(major, minor, file);
        if (result == keseOK) {
            FUN_005e7c38();
            mBehavior = FUN_005e7c01(5);
            mBuildingQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(object);
                if (result == keseOK)
                    mBuildingQueue.push_back(object);
            }
            mCitizenBuildQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mCitizenBuildQueue.push_back((EEComplexUnit *)id);
            }
            mUnknown6c.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mUnknown6c.push_back((EEComplexUnit *)id);
            }
            mWaypoints.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = waypoint.mLocation.Load(file);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknownc);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknown10);
                if (result == keseOK)
                    mWaypoints.push_back(waypoint);
            }
            if (result == keseOK)
                result = mProjectileStart.Load(major, minor, file);
            if (result == keseOK)
                result = location.Load(file);
            if (result == keseOK) {
                mModel.SetLocation(location);
                result = file.Read(flag);
                mUnknown342 = flag;
            }
            if (result == keseOK)
                result = file.Read(scale);
            if (result == keseOK) {
                if (FUN_0053db96() || scale == 0.0f) {
                    if (GetClass() != NULL)
                        scale = GetClass()->GetField_e8();
                    else if (scale == 0.0f)
                        scale = 1.0f;
                }
                mModel.SetScale(scale);
                result = file.Read(frame);
            }
            if (result == keseOK) {
                mModel.SetFrame(frame);
                result = mAngularVelocity.Load(file);
            }
            if (result == keseOK)
                result = mUnknown188.Load(file);
            if (result == keseOK) {
                result = file.Read(tile);
                mCollisionTile.SetX(tile);
                result = file.Read(tile);
                mCollisionTile.SetY(tile);
            }
            if (result == keseOK)
                result = file.Read(classIndex);
            if (result == keseOK) {
                if (classIndex != 0 && classIndex != kNone)
                    mUnknown1c0 = EEUnitClass::FUN_005e7c16(classIndex);
                else
                    mUnknown1c0 = NULL;
                result = file.Read(group);
                mUnknown1c4 = (EEPPatrolGroup *)group;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1cc = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d4 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d8 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(state);
                if (GetClass() != NULL && GetClass()->FUN_00622017(state) != NULL) {
                    if (state == 0)
                        state = 5000;
                    FUN_005efcf0(state);
                }
            }
            if (result == keseOK)
                result = file.Read(count);
            if (result == keseOK) {
                FUN_005ea12d(count);
                mUnknown2f4 = count;
                for (i = 0; i < count && result == keseOK; i++)
                    result = file.Read(mUnknown204[i]);
            }
            if (result == keseOK)
                result = file.Read(mCruiseAltitude);
            if (result == keseOK)
                result = file.Read(mVelocity);
            if (result == keseOK)
                result = file.Read(mUnknown220);
            if (result == keseOK)
                result = file.Read(mUnknown21c);
            if (result == keseOK)
                result = file.Read(mUnknown25c);
            if (result == keseOK)
                result = file.Read(mAnimation);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsAction);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsOrder);
            if (result == keseOK)
                result = file.Read(mUnknown26c);
            if (result == keseOK)
                result = file.Read(mUnknown224);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown29c, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown294);
            if (result == keseOK)
                result = file.Read(mCrewHitPoints);
            if (result == keseOK)
                result = file.Read(mUnknown27c);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mFlightTime, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mReloadTime);
            if (result == keseOK)
                result = file.Read(mUnknown2a4);
            if (result == keseOK)
                result = file.Read(mRottingAwayTime);
            if (result == keseOK)
                result = file.Read(mUnknown2ac);
            if (result == keseOK)
                result = file.Read(mUnknown2b8);
            if (result == keseOK)
                result = file.Read(mUnknown290);
            if (result == keseOK)
                result = file.Read(mUnknown22c);
            if (result == keseOK)
                result = file.Read(mCollisionResolutionCount);
            if (result == keseOK)
                result = file.Read(mUnknown2b4);
            if (result == keseOK)
                result = file.Read(mUnknown280);
            if (result == keseOK)
                result = file.Read(mAmmunition);
            if (result == keseOK)
                result = file.Read(mUnknown2fc);
            if (result == keseOK)
                result = file.Read(unused);
            if (result == keseOK)
                result = file.Read(mUnknown2e8);
            if (result == keseOK)
                result = file.Read(mTimesUpdated);
            result = file.Read(mUnknown300);
            if (result == keseOK)
                result = file.Read(mCollisionState);
            if (result == keseOK)
                result = file.Read(mUnknown33b);
            if (result == keseOK)
                result = file.Read(mUnknown334);
            if (result == keseOK)
                result = file.Read(mUnknown335);
            if (result == keseOK)
                result = file.Read(mUnknown337);
            if (result == keseOK)
                result = file.Read(mUnknown33f);
            if (result == keseOK)
                result = file.Read(mUnknown33e);
            if (result == keseOK)
                result = file.Read(mClearanceGranted);
            if (result == keseOK)
                result = file.Read(mUnknown340);
            if (minor <= 27) {
                if (result == keseOK)
                    result = file.Read(flag);
                if (result == keseOK)
                    result = file.Read(flag);
            } else {
                if (result == keseOK)
                    result = file.Read(mUnknown218);
                if (result == keseOK)
                    result = file.Read(mUnknown33a);
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f8 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown2b0);
            if (result == keseOK)
                result = file.Read(mUnknown2f8);
            FUN_005e7c44();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1dc = (EEComplexUnit *)id;
            }
            FUN_005e7c5b();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown284, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown288);
            if (result == keseOK)
                result = file.Read(mUnknown338);
            if (result == keseOK)
                result = file.Read(mUnknown274);
            id = kNone;
            mUnknown1fc = (EEUnit *)kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1fc = (EEUnit *)id;
            }
            if (result == keseOK)
                result = mUnknowndc.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown341);
            if (result == keseOK)
                result = mUnknown1ac.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown33d);
            if (result == keseOK)
                result = file.Read(mUnknown33c);
            if (result == keseOK)
                result = file.Read(mUnknown270);
            if (result == keseOK)
                result = file.Read(mUnknown228);
            if (result == keseOK) {
                result = file.Read(queueCount);
                for (i = 0; i < queueCount; i++) {
                    if (result == keseOK) {
                        if (i < mGoalQueues.size())
                            result = mGoalQueues[i].FUN_005f5bad(major, minor, file);
                        else
                            result = spareQueue.FUN_005f5bad(major, minor, file);
                    }
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2bc);
            if (result == keseOK)
                result = file.Read(mUnknown2c0);
            herd = 0;
            if (result == keseOK) {
                result = file.Read(herd);
                mUnknown200 = (EEHerd *)herd;
            }
            id = kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e4 = (EEComplexUnit *)id;
            }
            count = 0;
            result = file.Read(count);
            mUnknownb4.resize(count, NULL);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                mUnknownb4[i] = (EEComplexUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mGrowthRate);
            if (result == keseOK)
                result = file.Read(mUnknown343);
            if (result == keseOK)
                result = file.Read(mUnknown344);
            if (result == keseOK)
                result = file.Read(mUnknown318);
            if (result == keseOK)
                result = file.Read(mUnknown314);
            if (result == keseOK)
                result = file.Read(mUnknown310);
            if (result == keseOK)
                result = file.Read(mUnknown30c);
            if (result == keseOK) {
                result = file.Read(isAtEnd);
                if (result == keseOK)
                    result = destination.Load(file);
                if (!isAtEnd)
                    DAT_00917d00.FUN_005e7c26(std::make_pair(mUnitID, destination));
            }
            if (result == keseOK)
                result = file.Read(mUnknown2c4);
            if (result == keseOK)
                result = file.Read(mUnknown2c8);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mPower, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown2cc);
            if (result == keseOK)
                result = file.Read(mUnknown339);
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetX(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetY(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetZ(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown214 = coordinate;
            }
            if (result == keseOK) {
                result = file.Read(behavior);
                mBehavior = (EEUnitBehavior *)behavior;
            }
            if (result == keseOK)
                result = file.Read(mUnknown332);
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f4 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown345);
            if (result == keseOK && (major > 0 || minor >= 205)) {
                result = file.Read(count);
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(tile);
                    if (result == keseOK)
                        FUN_005e7ca3(i, tile);
                }
            }
        }
    } else if (major == 0 && minor < 213) {
        result = EEUnit::FUN_00628d9e(major, minor, file);
        if (result == keseOK) {
            FUN_005e7c38();
            mBehavior = FUN_005e7c01(5);
            mBuildingQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(object);
                if (result == keseOK)
                    mBuildingQueue.push_back(object);
            }
            mCitizenBuildQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mCitizenBuildQueue.push_back((EEComplexUnit *)id);
            }
            mUnknown6c.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mUnknown6c.push_back((EEComplexUnit *)id);
            }
            mWaypoints.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = waypoint.mLocation.Load(file);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknownc);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknown10);
                if (result == keseOK)
                    mWaypoints.push_back(waypoint);
            }
            if (result == keseOK)
                result = mProjectileStart.Load(major, minor, file);
            if (result == keseOK)
                result = location.Load(file);
            if (result == keseOK) {
                mModel.SetLocation(location);
                result = file.Read(flag);
                mUnknown342 = flag;
            }
            if (result == keseOK)
                result = file.Read(scale);
            if (result == keseOK) {
                if (FUN_0053db96() || scale == 0.0f) {
                    if (GetClass() != NULL)
                        scale = GetClass()->GetField_e8();
                    else if (scale == 0.0f)
                        scale = 1.0f;
                }
                mModel.SetScale(scale);
                result = file.Read(frame);
            }
            if (result == keseOK) {
                mModel.SetFrame(frame);
                result = mAngularVelocity.Load(file);
            }
            if (result == keseOK)
                result = mUnknown188.Load(file);
            if (result == keseOK) {
                result = file.Read(tile);
                mCollisionTile.SetX(tile);
                result = file.Read(tile);
                mCollisionTile.SetY(tile);
            }
            if (result == keseOK)
                result = file.Read(classIndex);
            if (result == keseOK) {
                if (classIndex != 0 && classIndex != kNone)
                    mUnknown1c0 = EEUnitClass::FUN_005e7c16(classIndex);
                else
                    mUnknown1c0 = NULL;
                result = file.Read(group);
                mUnknown1c4 = (EEPPatrolGroup *)group;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1cc = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d4 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d8 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(state);
                if (GetClass() != NULL && GetClass()->FUN_00622017(state) != NULL) {
                    if (state == 0)
                        state = 5000;
                    FUN_005efcf0(state);
                }
            }
            if (result == keseOK)
                result = file.Read(count);
            if (result == keseOK) {
                FUN_005ea12d(count);
                mUnknown2f4 = count;
                for (i = 0; i < count && result == keseOK; i++)
                    result = file.Read(mUnknown204[i]);
            }
            if (result == keseOK)
                result = file.Read(mCruiseAltitude);
            if (result == keseOK)
                result = file.Read(mVelocity);
            if (result == keseOK)
                result = file.Read(mUnknown220);
            if (result == keseOK)
                result = file.Read(mUnknown21c);
            if (result == keseOK)
                result = file.Read(mUnknown25c);
            if (result == keseOK)
                result = file.Read(mAnimation);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsAction);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsOrder);
            if (result == keseOK)
                result = file.Read(mUnknown26c);
            if (result == keseOK)
                result = file.Read(mUnknown224);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown29c, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown294);
            if (result == keseOK)
                result = file.Read(mCrewHitPoints);
            if (result == keseOK)
                result = file.Read(mUnknown27c);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mFlightTime, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mReloadTime);
            if (result == keseOK)
                result = file.Read(mUnknown2a4);
            if (result == keseOK)
                result = file.Read(mRottingAwayTime);
            if (result == keseOK)
                result = file.Read(mUnknown2ac);
            if (result == keseOK)
                result = file.Read(mUnknown2b8);
            if (result == keseOK)
                result = file.Read(mUnknown290);
            if (result == keseOK)
                result = file.Read(mUnknown22c);
            if (result == keseOK)
                result = file.Read(mCollisionResolutionCount);
            if (result == keseOK)
                result = file.Read(mUnknown2b4);
            if (result == keseOK)
                result = file.Read(mUnknown280);
            if (result == keseOK)
                result = file.Read(mAmmunition);
            if (result == keseOK)
                result = file.Read(mUnknown2fc);
            if (result == keseOK)
                result = file.Read(unused);
            if (result == keseOK)
                result = file.Read(mUnknown2e8);
            if (result == keseOK)
                result = file.Read(mTimesUpdated);
            result = file.Read(mUnknown300);
            if (result == keseOK)
                result = file.Read(mCollisionState);
            if (result == keseOK)
                result = file.Read(mUnknown33b);
            if (result == keseOK)
                result = file.Read(mUnknown334);
            if (result == keseOK)
                result = file.Read(mUnknown335);
            if (result == keseOK)
                result = file.Read(mUnknown337);
            if (result == keseOK)
                result = file.Read(mUnknown33f);
            if (result == keseOK)
                result = file.Read(mUnknown33e);
            if (result == keseOK)
                result = file.Read(mClearanceGranted);
            if (result == keseOK)
                result = file.Read(mUnknown340);
            if (minor <= 27) {
                if (result == keseOK)
                    result = file.Read(flag);
                if (result == keseOK)
                    result = file.Read(flag);
            } else {
                if (result == keseOK)
                    result = file.Read(mUnknown218);
                if (result == keseOK)
                    result = file.Read(mUnknown33a);
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f8 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown2b0);
            if (result == keseOK)
                result = file.Read(mUnknown2f8);
            FUN_005e7c44();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1dc = (EEComplexUnit *)id;
            }
            FUN_005e7c5b();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown284, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown288);
            if (result == keseOK)
                result = file.Read(mUnknown338);
            if (result == keseOK)
                result = file.Read(mUnknown274);
            id = kNone;
            mUnknown1fc = (EEUnit *)kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1fc = (EEUnit *)id;
            }
            if (result == keseOK)
                result = mUnknowndc.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown341);
            if (result == keseOK)
                result = mUnknown1ac.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown33d);
            if (result == keseOK)
                result = file.Read(mUnknown33c);
            if (result == keseOK)
                result = file.Read(mUnknown270);
            if (result == keseOK)
                result = file.Read(mUnknown228);
            if (result == keseOK) {
                result = file.Read(queueCount);
                for (i = 0; i < queueCount; i++) {
                    if (result == keseOK) {
                        if (i < mGoalQueues.size())
                            result = mGoalQueues[i].FUN_005f5bad(major, minor, file);
                        else
                            result = spareQueue.FUN_005f5bad(major, minor, file);
                    }
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2bc);
            if (result == keseOK)
                result = file.Read(mUnknown2c0);
            herd = 0;
            if (result == keseOK) {
                result = file.Read(herd);
                mUnknown200 = (EEHerd *)herd;
            }
            id = kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e4 = (EEComplexUnit *)id;
            }
            count = 0;
            result = file.Read(count);
            mUnknownb4.resize(count, NULL);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                mUnknownb4[i] = (EEComplexUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mGrowthRate);
            if (result == keseOK)
                result = file.Read(mUnknown343);
            if (result == keseOK)
                result = file.Read(mUnknown344);
            if (result == keseOK)
                result = file.Read(mUnknown318);
            if (result == keseOK)
                result = file.Read(mUnknown314);
            if (result == keseOK)
                result = file.Read(mUnknown310);
            if (result == keseOK)
                result = file.Read(mUnknown30c);
            if (result == keseOK) {
                result = file.Read(isAtEnd);
                if (result == keseOK)
                    result = destination.Load(file);
                if (!isAtEnd)
                    DAT_00917d00.FUN_005e7c26(std::make_pair(mUnitID, destination));
            }
            if (result == keseOK)
                result = file.Read(mUnknown2c4);
            if (result == keseOK)
                result = file.Read(mUnknown2c8);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mPower, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown2cc);
            if (result == keseOK)
                result = file.Read(mUnknown339);
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetX(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetY(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetZ(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown214 = coordinate;
            }
            if (result == keseOK) {
                result = file.Read(behavior);
                mBehavior = (EEUnitBehavior *)behavior;
            }
            if (result == keseOK)
                result = file.Read(mUnknown332);
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f4 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown345);
            if (result == keseOK && (major > 0 || minor >= 205)) {
                result = file.Read(count);
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(tile);
                    if (result == keseOK)
                        FUN_005e7ca3(i, tile);
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2dc);
            if (result == keseOK)
                result = file.Read(mUnknown2e0);
        }
    } else if (major == 0 && minor < 226) {
        result = EEUnit::FUN_00628d9e(major, minor, file);
        if (result == keseOK) {
            FUN_005e7c38();
            mBehavior = FUN_005e7c01(5);
            mBuildingQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(object);
                if (result == keseOK)
                    mBuildingQueue.push_back(object);
            }
            mCitizenBuildQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mCitizenBuildQueue.push_back((EEComplexUnit *)id);
            }
            mUnknown6c.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mUnknown6c.push_back((EEComplexUnit *)id);
            }
            mWaypoints.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = waypoint.mLocation.Load(file);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknownc);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknown10);
                if (result == keseOK)
                    mWaypoints.push_back(waypoint);
            }
            if (result == keseOK)
                result = mProjectileStart.Load(major, minor, file);
            if (result == keseOK)
                result = location.Load(file);
            if (result == keseOK) {
                mModel.SetLocation(location);
                result = file.Read(flag);
                mUnknown342 = flag;
            }
            if (result == keseOK)
                result = file.Read(scale);
            if (result == keseOK) {
                if (FUN_0053db96() || scale == 0.0f) {
                    if (GetClass() != NULL)
                        scale = GetClass()->GetField_e8();
                    else if (scale == 0.0f)
                        scale = 1.0f;
                }
                mModel.SetScale(scale);
                result = file.Read(frame);
            }
            if (result == keseOK) {
                mModel.SetFrame(frame);
                result = mAngularVelocity.Load(file);
            }
            if (result == keseOK)
                result = mUnknown188.Load(file);
            if (result == keseOK) {
                result = file.Read(tile);
                mCollisionTile.SetX(tile);
                result = file.Read(tile);
                mCollisionTile.SetY(tile);
            }
            if (result == keseOK)
                result = file.Read(classIndex);
            if (result == keseOK) {
                if (classIndex != 0 && classIndex != kNone)
                    mUnknown1c0 = EEUnitClass::FUN_005e7c16(classIndex);
                else
                    mUnknown1c0 = NULL;
                result = file.Read(group);
                mUnknown1c4 = (EEPPatrolGroup *)group;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1cc = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d4 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d8 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(state);
                if (GetClass() != NULL && GetClass()->FUN_00622017(state) != NULL) {
                    if (state == 0)
                        state = 5000;
                    FUN_005efcf0(state);
                }
            }
            if (result == keseOK)
                result = file.Read(count);
            if (result == keseOK) {
                FUN_005ea12d(count);
                mUnknown2f4 = count;
                for (i = 0; i < count && result == keseOK; i++)
                    result = file.Read(mUnknown204[i]);
            }
            if (result == keseOK)
                result = file.Read(mCruiseAltitude);
            if (result == keseOK)
                result = file.Read(mVelocity);
            if (result == keseOK)
                result = file.Read(mUnknown220);
            if (result == keseOK)
                result = file.Read(mUnknown21c);
            if (result == keseOK)
                result = file.Read(mUnknown25c);
            if (result == keseOK)
                result = file.Read(mAnimation);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsAction);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsOrder);
            if (result == keseOK)
                result = file.Read(mUnknown26c);
            if (result == keseOK)
                result = file.Read(mUnknown224);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown29c, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown294);
            if (result == keseOK)
                result = file.Read(mCrewHitPoints);
            if (result == keseOK)
                result = file.Read(mUnknown27c);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mFlightTime, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mReloadTime);
            if (result == keseOK)
                result = file.Read(mUnknown2a4);
            if (result == keseOK)
                result = file.Read(mRottingAwayTime);
            if (result == keseOK)
                result = file.Read(mUnknown2ac);
            if (result == keseOK)
                result = file.Read(mUnknown2b8);
            if (result == keseOK)
                result = file.Read(mUnknown290);
            if (result == keseOK)
                result = file.Read(mUnknown22c);
            if (result == keseOK)
                result = file.Read(mCollisionResolutionCount);
            if (result == keseOK)
                result = file.Read(mUnknown2b4);
            if (result == keseOK)
                result = file.Read(mUnknown280);
            if (result == keseOK)
                result = file.Read(mAmmunition);
            if (result == keseOK)
                result = file.Read(mUnknown2fc);
            if (result == keseOK)
                result = file.Read(unused);
            if (result == keseOK)
                result = file.Read(mUnknown2e8);
            if (result == keseOK)
                result = file.Read(mTimesUpdated);
            result = file.Read(mUnknown300);
            if (result == keseOK)
                result = file.Read(mCollisionState);
            if (result == keseOK)
                result = file.Read(mUnknown33b);
            if (result == keseOK)
                result = file.Read(mUnknown334);
            if (result == keseOK)
                result = file.Read(mUnknown335);
            if (result == keseOK)
                result = file.Read(mUnknown337);
            if (result == keseOK)
                result = file.Read(mUnknown33f);
            if (result == keseOK)
                result = file.Read(mUnknown33e);
            if (result == keseOK)
                result = file.Read(mClearanceGranted);
            if (result == keseOK)
                result = file.Read(mUnknown340);
            if (minor <= 27) {
                if (result == keseOK)
                    result = file.Read(flag);
                if (result == keseOK)
                    result = file.Read(flag);
            } else {
                if (result == keseOK)
                    result = file.Read(mUnknown218);
                if (result == keseOK)
                    result = file.Read(mUnknown33a);
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f8 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown2b0);
            if (result == keseOK)
                result = file.Read(mUnknown2f8);
            FUN_005e7c44();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1dc = (EEComplexUnit *)id;
            }
            FUN_005e7c5b();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown284, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown288);
            if (result == keseOK)
                result = file.Read(mUnknown338);
            if (result == keseOK)
                result = file.Read(mUnknown274);
            id = kNone;
            mUnknown1fc = (EEUnit *)kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1fc = (EEUnit *)id;
            }
            if (result == keseOK)
                result = mUnknowndc.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown341);
            if (result == keseOK)
                result = mUnknown1ac.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown33d);
            if (result == keseOK)
                result = file.Read(mUnknown33c);
            if (result == keseOK)
                result = file.Read(mUnknown270);
            if (result == keseOK)
                result = file.Read(mUnknown228);
            if (result == keseOK) {
                result = file.Read(queueCount);
                for (i = 0; i < queueCount; i++) {
                    if (result == keseOK) {
                        if (i < mGoalQueues.size())
                            result = mGoalQueues[i].FUN_005f5bad(major, minor, file);
                        else
                            result = spareQueue.FUN_005f5bad(major, minor, file);
                    }
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2bc);
            if (result == keseOK)
                result = file.Read(mUnknown2c0);
            herd = 0;
            if (result == keseOK) {
                result = file.Read(herd);
                mUnknown200 = (EEHerd *)herd;
            }
            id = kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e4 = (EEComplexUnit *)id;
            }
            count = 0;
            result = file.Read(count);
            mUnknownb4.resize(count, NULL);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                mUnknownb4[i] = (EEComplexUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mGrowthRate);
            if (result == keseOK)
                result = file.Read(mUnknown343);
            if (result == keseOK)
                result = file.Read(mUnknown344);
            if (result == keseOK)
                result = file.Read(mUnknown318);
            if (result == keseOK)
                result = file.Read(mUnknown314);
            if (result == keseOK)
                result = file.Read(mUnknown310);
            if (result == keseOK)
                result = file.Read(mUnknown30c);
            if (result == keseOK) {
                result = file.Read(isAtEnd);
                if (result == keseOK)
                    result = destination.Load(file);
                if (!isAtEnd)
                    DAT_00917d00.FUN_005e7c26(std::make_pair(mUnitID, destination));
            }
            if (result == keseOK)
                result = file.Read(mUnknown2c4);
            if (result == keseOK)
                result = file.Read(mUnknown2c8);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mPower, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown2cc);
            if (result == keseOK)
                result = file.Read(mUnknown339);
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetX(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetY(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetZ(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown214 = coordinate;
            }
            if (result == keseOK) {
                result = file.Read(behavior);
                mBehavior = (EEUnitBehavior *)behavior;
            }
            if (result == keseOK)
                result = file.Read(mUnknown332);
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f4 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown345);
            if (result == keseOK && (major > 0 || minor >= 205)) {
                result = file.Read(count);
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(tile);
                    if (result == keseOK)
                        FUN_005e7ca3(i, tile);
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2dc);
            if (result == keseOK)
                result = file.Read(mUnknown2e0);
            if (result == keseOK)
                result = mUnknown124.Load(file);
        }
    } else {
        result = EEUnit::FUN_00628d9e(major, minor, file);
        if (result == keseOK) {
            FUN_005e7c38();
            mBehavior = FUN_005e7c01(5);
            mBuildingQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(object);
#ifdef PORT
                U32 mark = 0;
                if (result == keseOK && IsConquestFile(major, minor))
                    result = file.Read(mark);
#endif
                if (result == keseOK)
#ifdef PORT
                    mBuildingQueue.push_back(EEQueuedTechnology(object, mark));
#else
                    mBuildingQueue.push_back(object);
#endif
            }
            mCitizenBuildQueue.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mCitizenBuildQueue.push_back((EEComplexUnit *)id);
            }
            mUnknown6c.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                if (result == keseOK)
                    mUnknown6c.push_back((EEComplexUnit *)id);
            }
            mWaypoints.clear();
            result = file.Read(count);
            for (i = 0; i < count && result == keseOK; i++) {
                result = waypoint.mLocation.Load(file);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknownc);
                if (result == keseOK)
                    result = file.Read(waypoint.mUnknown10);
                if (result == keseOK)
                    mWaypoints.push_back(waypoint);
            }
            if (result == keseOK)
                result = mProjectileStart.Load(major, minor, file);
            if (result == keseOK)
                result = location.Load(file);
            if (result == keseOK) {
                mModel.SetLocation(location);
                result = file.Read(flag);
                mUnknown342 = flag;
            }
            if (result == keseOK)
                result = file.Read(scale);
            if (result == keseOK) {
                if (FUN_0053db96() || scale == 0.0f) {
                    if (GetClass() != NULL)
                        scale = GetClass()->GetField_e8();
                    else if (scale == 0.0f)
                        scale = 1.0f;
                }
                mModel.SetScale(scale);
                result = file.Read(frame);
            }
            if (result == keseOK) {
                mModel.SetFrame(frame);
                result = mAngularVelocity.Load(file);
            }
            if (result == keseOK)
                result = mUnknown188.Load(file);
            if (result == keseOK) {
                result = file.Read(tile);
                mCollisionTile.SetX(tile);
                result = file.Read(tile);
                mCollisionTile.SetY(tile);
            }
            if (result == keseOK)
                result = file.Read(classIndex);
            if (result == keseOK) {
                if (classIndex != 0 && classIndex != kNone)
                    mUnknown1c0 = EEUnitClass::FUN_005e7c16(classIndex);
                else
                    mUnknown1c0 = NULL;
                result = file.Read(group);
                mUnknown1c4 = (EEPPatrolGroup *)group;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1cc = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d4 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1d8 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(state);
                if (GetClass() != NULL && GetClass()->FUN_00622017(state) != NULL) {
                    if (state == 0)
                        state = 5000;
                    FUN_005efcf0(state);
                }
            }
            if (result == keseOK)
                result = file.Read(count);
            if (result == keseOK) {
                FUN_005ea12d(count);
                mUnknown2f4 = count;
                for (i = 0; i < count && result == keseOK; i++)
                    result = file.Read(mUnknown204[i]);
            }
            if (result == keseOK)
                result = file.Read(mCruiseAltitude);
            if (result == keseOK)
                result = file.Read(mVelocity);
            if (result == keseOK)
                result = file.Read(mUnknown220);
            if (result == keseOK)
                result = file.Read(mUnknown21c);
            if (result == keseOK)
                result = file.Read(mUnknown25c);
            if (result == keseOK)
                result = file.Read(mAnimation);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsAction);
            if (result == keseOK)
                result = file.Read(mCurrentPhysicsOrder);
            if (result == keseOK)
                result = file.Read(mUnknown26c);
            if (result == keseOK)
                result = file.Read(mUnknown224);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown29c, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown294);
            if (result == keseOK)
                result = file.Read(mCrewHitPoints);
            if (result == keseOK)
                result = file.Read(mUnknown27c);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mFlightTime, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mReloadTime);
            if (result == keseOK)
                result = file.Read(mUnknown2a4);
            if (result == keseOK)
                result = file.Read(mRottingAwayTime);
            if (result == keseOK)
                result = file.Read(mUnknown2ac);
            if (result == keseOK)
                result = file.Read(mUnknown2b8);
            if (result == keseOK)
                result = file.Read(mUnknown290);
            if (result == keseOK)
                result = file.Read(mUnknown22c);
            if (result == keseOK)
                result = file.Read(mCollisionResolutionCount);
            if (result == keseOK)
                result = file.Read(mUnknown2b4);
            if (result == keseOK)
                result = file.Read(mUnknown280);
            if (result == keseOK)
                result = file.Read(mAmmunition);
            if (result == keseOK)
                result = file.Read(mUnknown2fc);
            if (result == keseOK)
                result = file.Read(unused);
            if (result == keseOK)
                result = file.Read(mUnknown2e8);
            if (result == keseOK)
                result = file.Read(mTimesUpdated);
            result = file.Read(mUnknown300);
            if (result == keseOK)
                result = file.Read(mCollisionState);
            if (result == keseOK)
                result = file.Read(mUnknown33b);
            if (result == keseOK)
                result = file.Read(mUnknown334);
            if (result == keseOK)
                result = file.Read(mUnknown335);
            if (result == keseOK)
                result = file.Read(mUnknown337);
            if (result == keseOK)
                result = file.Read(mUnknown33f);
            if (result == keseOK)
                result = file.Read(mUnknown33e);
            if (result == keseOK)
                result = file.Read(mClearanceGranted);
            if (result == keseOK)
                result = file.Read(mUnknown340);
            if (minor <= 27) {
                if (result == keseOK)
                    result = file.Read(flag);
                if (result == keseOK)
                    result = file.Read(flag);
            } else {
                if (result == keseOK)
                    result = file.Read(mUnknown218);
                if (result == keseOK)
                    result = file.Read(mUnknown33a);
            }
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f8 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown2b0);
            if (result == keseOK)
                result = file.Read(mUnknown2f8);
            FUN_005e7c44();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1dc = (EEComplexUnit *)id;
            }
            FUN_005e7c5b();
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e0 = (EEComplexUnit *)id;
            }
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mUnknown284, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown288);
            if (result == keseOK)
                result = file.Read(mUnknown338);
            if (result == keseOK)
                result = file.Read(mUnknown274);
            id = kNone;
            mUnknown1fc = (EEUnit *)kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1fc = (EEUnit *)id;
            }
            if (result == keseOK)
                result = mUnknowndc.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown341);
            if (result == keseOK)
                result = mUnknown1ac.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown33d);
            if (result == keseOK)
                result = file.Read(mUnknown33c);
            if (result == keseOK)
                result = file.Read(mUnknown270);
            if (result == keseOK)
                result = file.Read(mUnknown228);
            if (result == keseOK) {
                result = file.Read(queueCount);
                for (i = 0; i < queueCount; i++) {
                    if (result == keseOK) {
                        if (i < mGoalQueues.size())
                            result = mGoalQueues[i].FUN_005f5bad(major, minor, file);
                        else
                            result = spareQueue.FUN_005f5bad(major, minor, file);
                    }
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2bc);
            if (result == keseOK)
                result = file.Read(mUnknown2c0);
            herd = 0;
            if (result == keseOK) {
                result = file.Read(herd);
                mUnknown200 = (EEHerd *)herd;
            }
            id = kNone;
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1e4 = (EEComplexUnit *)id;
            }
            count = 0;
            result = file.Read(count);
            mUnknownb4.resize(count, NULL);
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(id);
                mUnknownb4[i] = (EEComplexUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mGrowthRate);
            if (result == keseOK)
                result = file.Read(mUnknown343);
            if (result == keseOK)
                result = file.Read(mUnknown344);
            if (result == keseOK)
                result = file.Read(mUnknown318);
            if (result == keseOK)
                result = file.Read(mUnknown314);
            if (result == keseOK)
                result = file.Read(mUnknown310);
            if (result == keseOK)
                result = file.Read(mUnknown30c);
            if (result == keseOK) {
                result = file.Read(isAtEnd);
                if (result == keseOK)
                    result = destination.Load(file);
                if (!isAtEnd)
                    DAT_00917d00.FUN_005e7c26(std::make_pair(mUnitID, destination));
            }
            if (result == keseOK)
                result = file.Read(mUnknown2c4);
            if (result == keseOK)
                result = file.Read(mUnknown2c8);
            if (result == keseOK) {
                result = file.Read(share);
                memcpy(&mPower, &share, sizeof share);
            }
            if (result == keseOK)
                result = file.Read(mUnknown2cc);
            if (result == keseOK)
                result = file.Read(mUnknown339);
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetX(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetY(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown118.SetZ(coordinate);
            }
            if (result == keseOK) {
                result = file.Read(coordinate);
                mUnknown214 = coordinate;
            }
            if (result == keseOK) {
                result = file.Read(behavior);
                mBehavior = (EEUnitBehavior *)behavior;
            }
            if (result == keseOK)
                result = file.Read(mUnknown332);
            if (result == keseOK) {
                result = file.Read(id);
                mUnknown1f4 = (EEUnit *)id;
            }
            if (result == keseOK)
                result = file.Read(mUnknown345);
            if (result == keseOK && (major > 0 || minor >= 205)) {
                result = file.Read(count);
                for (i = 0; i < count && result == keseOK; i++) {
                    result = file.Read(tile);
                    if (result == keseOK)
                        FUN_005e7ca3(i, tile);
                }
            }
            if (result == keseOK)
                result = file.Read(mUnknown2dc);
            if (result == keseOK)
                result = file.Read(mUnknown2e0);
            if (result == keseOK)
                result = mUnknown124.Load(file);
            if (result == keseOK)
                result = file.Read(mUnknown31c);
#ifdef PORT
            if (IsConquestFile(major, minor)) {
                if (result == keseOK)
                    result = file.Read(mConquest328);
                if (result == keseOK)
                    result = file.Read(mConquest355);
                if (result == keseOK)
                    result = file.Read(mConquest358);
                if (result == keseOK)
                    result = file.Read(mConquest35c);
                if (result == keseOK)
                    result = file.Read(mConquest250);
                if (result == keseOK)
                    result = file.Read(mConquest32c);
            }
#endif
        }
    }
    return result;
}

S32 EEComplexUnit::FUN_00616e4d(U32 major, U32 minor)
{
    float share;

    memcpy(&share, &mUnknown29c, sizeof share);
    mUnknown29c = (S32)(mUpgrade->GetHitPoints() * share + 0.00001f);
    if (share != 0.0f && mUnknown29c == 0)
        mUnknown29c = 1;
    memcpy(&share, &mFlightTime, sizeof share);
    mFlightTime = (S32)(mUpgrade->GetFlightTime() * share + 0.00001f);
    if (share != 0.0f && mFlightTime == 0)
        mFlightTime = 1;
    memcpy(&share, &mUnknown284, sizeof share);
    mUnknown284 = (S32)(mClass->mField_338 * share + 0.00001f);
    if (share != 0.0f && mUnknown284 == 0)
        mUnknown284 = 1;
    memcpy(&share, &mPower, sizeof share);
    mPower = (S32)(mUpgrade->GetPower() * share + 0.00001f);
    if (share != 0.0f && mPower == 0)
        mPower = 1;
    if (major == 0 && minor <= 200) {
        mUnknown345 = mClass->Slot54() && mClass->mIndex != 42 && !mUnknown340 && mHitPoints == 1;
        if (mUnknown345 == true) {
            GetPlayer()->FUN_0055c0a2(mClass->mIndex);
            gDataPreLoadingThread->FUN_004ceebe(GetPlayer()->mPlayerNumber, mClass->mIndex);
        }
    }
    return EEUnit::FUN_00616e4d(major, minor);
}

S32 EEComplexUnit::FUN_00628e89(U32 major, U32 minor)
{
    std::vector<S32> unused;
    std::vector<EEComplexUnit *> inside;
    std::vector<EEQueuedTechnology> building;
    bool hasFailed = false;
    bool isLost = false;
    bool isLocation = false;
    S32 count;
    S32 i;
    U32 j;
    S32 technology;

    S32 result = EEUnit::FUN_00628e89(major, minor);
    if (result != keseOK)
        return result;
    if (mAction == NULL && mClass != NULL)
        FUN_005efcf0(kStateIdle);
    if (mClass == NULL) {
        mUnknown1c4 = NULL;
        mUnknown25c = kNoTechnology;
        mBuildingQueue.clear();
        mCitizenBuildQueue.clear();
        mUnknown6c.clear();
        mUnknown1cc = NULL;
        mUnknown1d0 = NULL;
        mUnknown1d4 = NULL;
        mUnknown1d8 = NULL;
        mUnknown1f8 = NULL;
        mUnknown1f4 = NULL;
        mUnknown1dc = NULL;
        mUnknown1e0 = NULL;
        mUnknown1fc = NULL;
        mUnknown1e4 = NULL;
        mBehavior = NULL;
        mUnknown200 = NULL;
        for (i = mUnknownb4.size() - 1; i >= 0; i--)
            SetUnknownb4(i, NULL);
        for (i = 0; i < mGoalQueues.size(); i++) {
            for (j = 0; j < GetGoalQueue(i).mGoals.size(); j++) {
                EEUnitGoal *goal = (*(GetGoalQueue(i).mGoals.begin() + j));
                result = goal->FUN_0060b3ee(major, minor);
                if (result == keseOK && goal->mKind == kGoalAttackUnit && major == 0 && minor < 224
                    && ((EEUGAttackUnit *)goal)->mAttackingUnit != this)
                    ((EEUGAttackUnit *)goal)->mAttackingUnit = this;
                if (!hasFailed)
                    hasFailed = result != keseOK;
            }
            if (hasFailed)
                mGoalQueues[i].FUN_005f5ac9();
        }
        return result;
    }
    count = mCitizenBuildQueue.size();
    for (i = 0; i < count; i++) {
        mCitizenBuildQueue[i] = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)mCitizenBuildQueue[i]);
        mCitizenBuildQueue[i]->Reference();
    }
    count = mUnknown6c.size();
    for (i = 0; i < count; i++) {
        if (!GetPlayer()->FUN_0055c5bb((U32)mUnknown6c[i])) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown6c[i]));
            unit->Reference();
            inside.push_back(unit);
        }
    }
    mUnknown6c.clear();
    mUnknown6c = inside;
    for (i = 0; i < mGoalQueues.size(); i++) {
        hasFailed = false;
        for (j = 0; j < mGoalQueues[i].mGoals.size(); j++) {
            EEUnitGoal *goal = mGoalQueues[i].FUN_004fdff9(j);
            result = goal->FUN_0060b3ee(major, minor);
            if (result == keseOK) {
                if (goal->mKind == kGoalAttackUnit && major == 0 && minor < 224
                    && ((EEUGAttackUnit *)goal)->mAttackingUnit != this)
                    ((EEUGAttackUnit *)goal)->mAttackingUnit = this;
            } else if (goal->mKind == kGoalPatrol) {
                GetPlayer()->FUN_0055495e(this);
            }
            if (!hasFailed)
                hasFailed = result != keseOK;
            isLocation = goal->mKind == kGoalLocation && dynamic_cast<EEUGLocation *>(goal)->mIsAutoWaypoint == true;
            if (result == keseOK && i == 0 && goal->mKind == kGoalBuildRepair)
                mUnknown25c = ((EEUGBuildRepair *)goal)->mTargetTechTreeID;
        }
        if (hasFailed) {
            mGoalQueues[i].FUN_005f5ac9();
            if (i == 0 && mClass != NULL) {
                FUN_005efcf0(kStateIdle);
                if (mCurrentPhysicsAction != 3)
                    mCurrentPhysicsAction = 3;
            }
        }
    }
    if (mUnknown1c4 != (EEPPatrolGroup *)kNone) {
        mUnknown1c4 = GetPlayer()->FUN_00556dcf((U32)mUnknown1c4);
        if (mUnknown1c4 != NULL)
            mUnknown1c4->Reference();
        else
            result = 3;
    } else {
        mUnknown1c4 = NULL;
    }
    mUnknown1cc = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1cc));
    if (mUnknown1cc != NULL)
        mUnknown1cc->Reference();
    mUnknown1d0 = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1d0));
    if (mUnknown1d0 != NULL)
        mUnknown1d0->Reference();
    mUnknown1d4 = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1d4));
    if (mUnknown1d4 != NULL)
        mUnknown1d4->Reference();
    mUnknown1d8 = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1d8));
    if (mUnknown1d8 != NULL) {
        if (mUnknown1d8->mClass->mField_1b0 > 0
            && (mUnknown1d8->FUN_0044e4e0(this) || mUnknown1d8->FUN_0044e4e0((EEComplexUnit *)mUnitID))) {
            mUnknown1d8->Reference();
        } else {
            mUnknown1d8 = NULL;
            isLost = true;
        }
    }
    if (mUnknown25c == kNoTechnology) {
        mUnknown27c = 0;
    } else if (mUnknown25c < kFirstImprovement && GetPlayer()->mTechTree->FUN_004019a1(mUnknown25c) == NULL) {
        mUnknown25c = kNoTechnology;
        mUnknown27c = 0;
    }
    if (mClass->Slot54() && mUnknown25c != kNoTechnology && mUnknown25c < kFirstImprovement) {
        EETechTreeNode *node = GetPlayer()->mTechTree->FUN_004019a1(mUnknown25c);
        if (node != NULL && (node->mData->mObject < 0 || EEUnitClass::FUN_005e7c16(node->mData->mObject) == NULL))
            node->mUnknown1d = false;
    }
    for (j = 0; j < mBuildingQueue.size(); j++) {
        technology = mBuildingQueue[j];
        if (technology < kFirstImprovement) {
            EETechTreeNode *node = GetPlayer()->mTechTree->FUN_004019a1(technology);
            if (node != NULL) {
                if (node->mData->mObject >= 0 && EEUnitClass::FUN_005e7c16(node->mData->mObject) != NULL)
                    building.push_back(mBuildingQueue[j]);
                else
                    node->mUnknown1d = false;
            }
        }
    }
    mBuildingQueue.clear();
    mBuildingQueue = building;
    EEUnit *unit = dynamic_cast<EEUnit *>(FindUnit((U32)mUnknown1f8));
    mUnknown1f8 = NULL;
    if (unit != NULL && (unit->mUnitID != 0 || unit->mResource != 0))
        FUN_005f007a(unit);
    mUnknown1dc = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1dc));
    if (mUnknown1dc != NULL)
        mUnknown1dc->Reference();
    if (mUnknown1e0 != (EEComplexUnit *)kNone && mUnknown1e0 != NULL) {
        mUnknown1e0 = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1e0));
        if (mUnknown1e0 != NULL)
            mUnknown1e0->Reference();
        else
            isLost = true;
    } else {
        mUnknown1e0 = NULL;
    }
    if (mUnknown1fc != (EEUnit *)kNone && mClass != NULL) {
        mUnknown1fc = dynamic_cast<EEUnit *>(FindUnit((U32)mUnknown1fc));
        if (mUnknown1fc != NULL)
            mUnknown1fc->Reference();
    } else {
        mUnknown1fc = NULL;
    }
    U32 turretCount = FUN_006178fb()->FUN_0040dd91();
    if (turretCount != mUnknown2f4) {
        float *turrets;
        if (turretCount == 0) {
            turrets = NULL;
        } else {
            turrets = new float[turretCount];
            for (U32 k = 0; k < turretCount; k++)
                turrets[k] = k < mUnknown2f4 ? mUnknown204[k] : 0.0f;
        }
        delete[] mUnknown204;
        mUnknown204 = turrets;
    }
    EEGraphicObject *graphic = mUpgrade->mGraphic;
    if (mModel.GetFrame() >= graphic->mLastFrames[mAnimation])
        FUN_005e7c72(graphic->mFirstFrames[mAnimation]);
    if (mUnknown25c != kNoTechnology)
        gDataPreLoadingThread->FUN_004ceea3(GetPlayer()->mPlayerNumber, mUnknown25c);
    EETechTreeNode *current = FUN_0040dce7();
    if (current != NULL && current->mData->mKind == 4 && mHitPoints > 0 && mUnknown340 == true) {
        if (major == 0 && minor < 226)
            GetPlayer()->FUN_0055542d(this, false);
        else
            GetPlayer()->FUN_0055542d(this, true);
    }
    mUnknown200 = NULL;
    for (i = mUnknownb4.size() - 1; i >= 0; i--) {
        EEComplexUnit *&other = mUnknownb4[i];
        other = dynamic_cast<EEComplexUnit *>(FindUnit((U32)other));
        if (mUnknownb4[i] != NULL)
            mUnknownb4[i]->Reference();
        else
            mUnknownb4.erase(mUnknownb4.begin() + i);
    }
    if (mUnknown1e4 != (EEComplexUnit *)kNone) {
        mUnknown1e4 = dynamic_cast<EEComplexUnit *>(FindUnit((U32)mUnknown1e4));
        if (mUnknown1e4 != NULL)
            mUnknown1e4->Reference();
    } else {
        mUnknown1e4 = NULL;
    }
    if (isLost == true)
        GetPlayer()->FUN_00554e1c(this);
    if ((U32)mBehavior < 8) {
        if ((U32)mBehavior != 3 && (U32)mBehavior != 4)
            mBehavior = FUN_005e7c01((U32)mBehavior);
        else
            mBehavior = NULL;
    } else {
        for (j = 0; j < 8; j++) {
            if (mBehavior == FUN_005e7c01(j))
                break;
        }
        if (j == 8)
            mBehavior = NULL;
    }
    if (mBehavior == NULL) {
        if (mClass != NULL)
            mBehavior = mClass->mBehavior;
        if (mBehavior == NULL)
            mBehavior = FUN_005e7c01(5);
    }
    if (mPlayer != NULL && mUpgrade->mGraphic->mWeaponMounts[mAnimation] != NULL) {
        if (mUnknown2e8 >= mUpgrade->mGraphic->mWeaponMounts[mAnimation]->mPoints.size())
            mUnknown2e8 = 0;
    }
    unit = dynamic_cast<EEUnit *>(FindUnit((U32)mUnknown1f4));
    mUnknown1f4 = NULL;
    if (unit != NULL && (unit->mUnitID != 0 || unit->mResource != 0))
        FUN_005f0224(unit);
    if (mHitPoints <= 0)
        mUnknowne4.Clear();
    else
        FUN_005f17af();
    FUN_005efc7c();
    FUN_005efc8e();
    if (isLocation) {
        for (i = mGoalQueues[0].mGoals.size() - 1; i >= 0; i--) {
            EEUnitGoal *goal = mGoalQueues[0].mGoals.back();
            if (goal == NULL || dynamic_cast<EEUGLocation *>(goal) == NULL
                || !dynamic_cast<EEUGLocation *>(goal)->mIsAutoWaypoint)
                break;
            mGoalQueues[0].FUN_005f5c82();
        }
    }
    if (mRottingAwayTime > mClass->mField_1a8)
        mRottingAwayTime = mClass->mField_1a8;
    if (major == 0 && minor <= 202)
        mUnknown334 = mClass->mField_248;
    if ((mClass->mClassType == 6 || mClass->mClassType == 22) && mAction->mState == kStateResourcesRotting
        && mResourceAmount != 0)
        mResourceAmount = 0;
    return result;
}

S32 EEComplexUnit::FUN_00628e8e(U32 major, U32 minor, FSFile &file)
{
    std::vector<S32> unused;
    EEWaypoint waypoint;
    U2DPoint<S32> destination;
    U32 none = 0;
    U32 frame;
    U32 classIndex;
    U32 group;
    U32 state;
    U32 queueCount;
    U32 herd;
    U32 behavior;
    bool isAtEnd;
    U32 id;
    S32 object;
    S32 tile;
    S32 count;
    S32 i;
    float scale;
    float share;

    S32 result = EEUnit::FUN_00628e8e(major, minor, file);
    if (result == keseOK) {
        count = mBuildingQueue.size();
        result = file.Write(count);
        for (i = 0; i < count && result == keseOK; i++) {
            object = mBuildingQueue[i];
            result = file.Write(object);
#ifdef PORT
            if (result == keseOK && IsConquestFile(major, minor))
                result = file.Write(mBuildingQueue[i].mMark);
#endif
        }
        S32 citizens = mCitizenBuildQueue.size();
        count = 0;
        for (i = 0; i < citizens; i++) {
            EEComplexUnit *citizen = mCitizenBuildQueue[i];
            if (citizen->mIsValid)
                count++;
        }
        result = file.Write(count);
        for (i = 0; i < citizens && result == keseOK; i++) {
            if (mCitizenBuildQueue[i]->mIsValid) {
                id = mCitizenBuildQueue[i]->mUnitID;
                result = file.Write(id);
            }
        }
        count = mUnknown6c.size();
        result = file.Write(count);
        for (i = 0; i < count && result == keseOK; i++) {
            id = mUnknown6c[i]->mUnitID;
            result = file.Write(id);
        }
        count = mWaypoints.size();
        result = file.Write(count);
        for (i = 0; i < count && result == keseOK; i++) {
            waypoint = mWaypoints[i];
            result = waypoint.mLocation.Save(file);
            if (result == keseOK)
                result = file.Write(waypoint.mUnknownc);
            if (result == keseOK)
                result = file.Write(waypoint.mUnknown10);
        }
        if (result == keseOK)
            result = mProjectileStart.Save(file);
        if (result == keseOK)
            result = mModel.GetLocation().Save(file);
        if (result == keseOK)
            result = file.Write(mUnknown342);
        if (result == keseOK) {
            scale = mModel.GetScale();
            result = file.Write(scale);
        }
        if (result == keseOK) {
            frame = mModel.GetFrame();
            result = file.Write(frame);
        }
        if (result == keseOK)
            result = mAngularVelocity.Save(file);
        if (result == keseOK)
            result = mUnknown188.Save(file);
        if (result == keseOK) {
            tile = mCollisionTile.GetX();
            result = file.Write(tile);
            tile = mCollisionTile.GetY();
            result = file.Write(tile);
        }
        if (result == keseOK) {
            if (mUnknown1c0 == NULL)
                classIndex = 0;
            else
                classIndex = mUnknown1c0->mIndex;
            result = file.Write(classIndex);
        }
        if (result == keseOK) {
            U32 groupID = mUnknown1c4 != NULL ? mUnknown1c4->mID : kNone;
            group = groupID;
            result = file.Write(group);
        }
        if (result == keseOK) {
            if (mUnknown1cc != NULL)
                id = mUnknown1cc->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            if (mUnknown1d0 != NULL)
                id = mUnknown1d0->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            if (mUnknown1d4 != NULL)
                id = mUnknown1d4->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            if (mUnknown1d8 != NULL && mUnknown1d8->mClass->mField_1b0 != 0)
                id = mUnknown1d8->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            U32 current = GetState();
            state = current;
            result = file.Write(state);
        }
        if (result == keseOK) {
            count = FUN_006178fb()->FUN_0040dd91();
            result = file.Write(count);
        }
        if (result == keseOK) {
            for (i = 0; i < count && result == keseOK; i++)
                result = file.Write(mUnknown204[i]);
        }
        if (result == keseOK)
            result = file.Write(mCruiseAltitude);
        if (result == keseOK)
            result = file.Write(mVelocity);
        if (result == keseOK)
            result = file.Write(mUnknown220);
        if (result == keseOK)
            result = file.Write(mUnknown21c);
        if (result == keseOK)
            result = file.Write(mUnknown25c);
        if (result == keseOK)
            result = file.Write(mAnimation);
        if (result == keseOK)
            result = file.Write(mCurrentPhysicsAction);
        if (result == keseOK)
            result = file.Write(mCurrentPhysicsOrder);
        if (result == keseOK)
            result = file.Write(mUnknown26c);
        if (result == keseOK)
            result = file.Write(mUnknown224);
        if (result == keseOK) {
            share = mUnknown29c > 0 && mUpgrade->GetHitPoints() > 0
                ? (KEPT)mUnknown29c / mUpgrade->GetHitPoints() : 0.0f;
            result = file.Write(share);
        }
        if (result == keseOK)
            result = file.Write(mUnknown294);
        if (result == keseOK)
            result = file.Write(mCrewHitPoints);
        if (result == keseOK)
            result = file.Write(mUnknown27c);
        if (result == keseOK) {
            share = mFlightTime > 0 && mUpgrade->GetFlightTime() > 0
                ? (KEPT)mFlightTime / mUpgrade->GetFlightTime() : 0.0f;
            result = file.Write(share);
        }
        if (result == keseOK)
            result = file.Write(mReloadTime);
        if (result == keseOK)
            result = file.Write(mUnknown2a4);
        if (result == keseOK)
            result = file.Write(mRottingAwayTime);
        if (result == keseOK)
            result = file.Write(mUnknown2ac);
        if (result == keseOK)
            result = file.Write(mUnknown2b8);
        if (result == keseOK)
            result = file.Write(mUnknown290);
        if (result == keseOK)
            result = file.Write(mUnknown22c);
        if (result == keseOK)
            result = file.Write(mCollisionResolutionCount);
        if (result == keseOK)
            result = file.Write(mUnknown2b4);
        if (result == keseOK)
            result = file.Write(mUnknown280);
        if (result == keseOK)
            result = file.Write(mAmmunition);
        if (result == keseOK)
            result = file.Write(mUnknown2fc);
        if (result == keseOK)
            result = file.Write(none);
        if (result == keseOK)
            result = file.Write(mUnknown2e8);
        if (result == keseOK)
            result = file.Write(mTimesUpdated);
        if (result == keseOK)
            result = file.Write(mUnknown300);
        if (result == keseOK)
            result = file.Write(mCollisionState);
        if (result == keseOK)
            result = file.Write(mUnknown33b);
        if (result == keseOK)
            result = file.Write(mUnknown334);
        if (result == keseOK)
            result = file.Write(mUnknown335);
        if (result == keseOK)
            result = file.Write(mUnknown337);
        if (result == keseOK)
            result = file.Write(mUnknown33f);
        if (result == keseOK)
            result = file.Write(mUnknown33e);
        if (result == keseOK)
            result = file.Write(mClearanceGranted);
        if (result == keseOK)
            result = file.Write(mUnknown340);
        if (result == keseOK)
            result = file.Write(mUnknown218);
        if (result == keseOK)
            result = file.Write(mUnknown33a);
        if (result == keseOK) {
            if (mUnknown1f8 != NULL)
                id = mUnknown1f8->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK)
            result = file.Write(mUnknown2b0);
        if (result == keseOK)
            result = file.Write(mUnknown2f8);
        if (result == keseOK) {
            if (mUnknown1dc != NULL)
                id = mUnknown1dc->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            if (mUnknown1e0 != NULL)
                id = mUnknown1e0->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK) {
            share = mUnknown284 > 0 && mClass->mField_338 > 0 ? (KEPT)mUnknown284 / mClass->mField_338 : 0.0f;
            result = file.Write(share);
        }
        if (result == keseOK)
            result = file.Write(mUnknown288);
        if (result == keseOK)
            result = file.Write(mUnknown338);
        if (result == keseOK)
            result = file.Write(mUnknown274);
        if (result == keseOK) {
            U32 unitID = mUnknown1fc != NULL ? mUnknown1fc->mUnitID : kNone;
            id = unitID;
            result = file.Write(id);
        }
        if (result == keseOK)
            result = mUnknowndc.Save(file);
        if (result == keseOK)
            result = file.Write(mUnknown341);
        if (result == keseOK)
            result = mUnknown1ac.Save(file);
        if (result == keseOK)
            result = file.Write(mUnknown33d);
        if (result == keseOK)
            result = file.Write(mUnknown33c);
        if (result == keseOK)
            result = file.Write(mUnknown270);
        if (result == keseOK)
            result = file.Write(mUnknown228);
        queueCount = mGoalQueues.size();
        result = file.Write(queueCount);
        for (i = 0; i < queueCount; i++) {
            if (result == keseOK)
                result = mGoalQueues[i].FUN_005f5d0c(major, minor, file);
        }
        if (result == keseOK)
            result = file.Write(mUnknown2bc);
        if (result == keseOK)
            result = file.Write(mUnknown2c0);
        U16 herdID = mUnknown200 != NULL ? mUnknown200->mUnknownf6 : 0;
        herd = herdID;
        if (result == keseOK)
            result = file.Write(herd);
        if (mUnknown200 != NULL)
            mUnknown200->FUN_004a00b0(this);
        U32 unitID = mUnknown1e4 != NULL ? mUnknown1e4->mUnitID : kNone;
        id = unitID;
        if (result == keseOK)
            result = file.Write(id);
        count = mUnknownb4.size();
        result = file.Write(count);
        for (i = 0; i < count && result == keseOK; i++) {
            id = mUnknownb4[i]->mUnitID;
            result = file.Write(id);
        }
        if (result == keseOK)
            result = file.Write(mGrowthRate);
        if (result == keseOK)
            result = file.Write(mUnknown343);
        if (result == keseOK)
            result = file.Write(mUnknown344);
        if (result == keseOK)
            result = file.Write(mUnknown318);
        if (result == keseOK)
            result = file.Write(mUnknown314);
        if (result == keseOK)
            result = file.Write(mUnknown310);
        if (result == keseOK)
            result = file.Write(mUnknown30c);
        if (result == keseOK) {
            isAtEnd = DAT_00917d00.FUN_004a156e(this, destination);
            result = file.Write(isAtEnd);
        }
        if (result == keseOK)
            result = destination.Save(file);
        if (result == keseOK)
            result = file.Write(mUnknown2c4);
        if (result == keseOK)
            result = file.Write(mUnknown2c8);
        if (result == keseOK) {
            S32 power = mUpgrade->GetPower();
            share = power > 0 ? (KEPT)mPower / power : 0.0f;
            result = file.Write(share);
        }
        if (result == keseOK)
            result = file.Write(mUnknown2cc);
        if (result == keseOK)
            result = file.Write(mUnknown339);
        if (result == keseOK) {
            float coordinate = mUnknown118.GetX();
            result = file.Write(coordinate);
        }
        if (result == keseOK) {
            float coordinate = mUnknown118.GetY();
            result = file.Write(coordinate);
        }
        if (result == keseOK) {
            float coordinate = mUnknown118.GetZ();
            result = file.Write(coordinate);
        }
        if (result == keseOK)
            result = file.Write(mUnknown214);
        if (result == keseOK) {
            for (behavior = 0; behavior < 8; behavior++) {
                if (FUN_005e7c01(behavior) == mBehavior)
                    break;
            }
            result = file.Write(behavior);
        }
        if (result == keseOK)
            result = file.Write(mUnknown332);
        if (result == keseOK) {
            if (mUnknown1f4 != NULL)
                id = mUnknown1f4->mUnitID;
            else
                id = kNone;
            result = file.Write(id);
        }
        if (result == keseOK)
            result = file.Write(mUnknown345);
        count = mUnknowncc.size();
        result = file.Write(count);
        for (i = 0; i < count && result == keseOK; i++) {
            S32 value = mUnknowncc[i];
            result = file.Write(value);
        }
        if (result == keseOK)
            result = file.Write(mUnknown2dc);
        if (result == keseOK)
            result = file.Write(mUnknown2e0);
        if (result == keseOK)
            result = mUnknown124.Save(file);
        if (result == keseOK)
            result = file.Write(mUnknown31c);
#ifdef PORT
        if (IsConquestFile(major, minor)) {
            if (result == keseOK)
                result = file.Write(mConquest328);
            if (result == keseOK)
                result = file.Write(mConquest355);
            if (result == keseOK)
                result = file.Write(mConquest358);
            if (result == keseOK)
                result = file.Write(mConquest35c);
            if (result == keseOK)
                result = file.Write(mConquest250);
            if (result == keseOK)
                result = file.Write(mConquest32c);
        }
#endif
    }
    return result;
}

void EEComplexUnit::FUN_005e7c72(U32 frame)
{
    U32 animation = mAnimation;
    mModel.SetModel(FUN_006178fb()->mModels[animation]);
    mModel.SetFrame(frame);
}
