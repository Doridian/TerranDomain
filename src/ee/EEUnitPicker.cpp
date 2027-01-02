#define GE3DPOINT_ASSIGN_IMPORTED
#include "EEUnitPicker.h"

#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../common/Look.h"
#include "UnitClassRows.h"
// The Art of Conquest's missile of a base is one of the player's units
#define IS_UNPICKED_MISSILE(c) ((c)->mClassType == kClassMissile && !(IsConquest() && (c)->mIndex == kBaseMissile))
#define IS_UNPICKED(c) ((c)->mIsProjectile && !(IsConquest() && (c)->mIndex == kBaseMissile))
#else
#define IS_UNPICKED_MISSILE(c) ((c)->mClassType == kClassMissile)
#define IS_UNPICKED(c) ((c)->mIsProjectile)
#endif

const S32 kFamily46 = 46;                           // anti-aircraft guns and missile towers
const U32 kUnitCitizen = 32;                        // indices in dbobjects: men and
const U32 kUnitFemaleCitizen = 480;                 // women
const U32 kFirstSidePlane = 2;                      // of GetFrustrumWorldPlanes, and the last
const U32 kLastSidePlane = 5;
const float kDepthTolerance = 3.0f;                 // in the world's units: so far apart is the same
const float kLeastOpacity = 0.35f;                  // of what the mouse can be on
const float kEditorWidth = 800.0f;
const float kSmallUnit = 0.17f;                     // of the screen's width
const float kDetailLeftOut = 0.25f;
const float kUnitScale = 1.2f;                      // what is aimed at is bigger than what is seen,
const float kTreeScale = 0.9f;                      // and trees are smaller

U32 EEUnitPicker::FUN_0050e34b(EEUnit *unit, bool isGathering)
{
    U32 priority = kPickOther;

    if (unit->mComplexUnit != NULL && unit->mHitPoints > 0 && unit->mPlayer != EEWorld::DAT_00918300.GetPlayer(0)) {
        if (unit->mClass->mFamily == kFamily46) {
            priority = kPickEnemy;
        } else if (!unit->mClass->Slot54() && !unit->mClass->mIsInSet9) {
            if (!EEWorld::DAT_00918300.GetOwnPlayer()->IsEnemy(unit->GetPlayer()))
                priority = kPickFriend;
            else
                priority = kPickEnemy;
        } else {
            priority = kPickBuilding;
        }
    } else if (unit->mResource == kWood) {
        priority = kPickTree;
    } else if (unit->mResource >= kStone && unit->mResource < kCostCount) {
        priority = kPickMine;
    }
    if (isGathering && unit->mClass->mClassType != kClassLandCitizen && unit->mClass->mClassType != kClassNavalCitizen
        && unit->mResource >= kFood && unit->mResource < kCostCount && unit->mResourceAmount > 0)
        priority = kPickGathered;
    return priority;
}

EEUnitPicker::EEUnitPicker(U32 size)
{
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Graphics Thread\\EEUnitPicker.cpp", 338,
                 TSScheduler::CreateCriticalSection(this->mLock) == keseOK);
    mSize = size;
    mEntries = new Entry[size];
    mCount = 0;
    mIsOrthographic = false;
    mTransparency = 0;
}

EEUnitPicker::~EEUnitPicker()
{
    FUN_0050f5ef();
    delete[] mEntries;
    TSScheduler::DestroyCriticalSection(mLock);
}

bool EEUnitPicker::FUN_0050e57f(EEUnit *unit) const
{
    bool isThere = false;

    if (mCount > 0) {
        for (S32 i = mCount - 1; i >= 0 && !isThere; i--)
            isThere = mEntries[i].mUnit == unit;
    }
    return isThere;
}

void EEUnitPicker::FUN_0050e5ba(const GERectangle &rectangle, EEPlayer *player, U32 unitClass,
                                std::vector<U32> &unitIDs)
{
    std::vector<U32> units;
    std::vector<U32> buildings;
    std::vector<GE3DPlane> planes;
    U32 i;

    mLock->Enter();
    if (mCount > 0) {
        mViewport.GetFrustrumWorldPlanes(rectangle, planes, DAT_00918ea8.mValues.mUnknown5b5);
        for (S32 entry = mCount - 1; entry >= 0; entry--) {
            EEComplexUnit *unit = mEntries[entry].mUnit->GetComplexUnit();

            if (unit != NULL && unit->GetClass()->FUN_0062646d() && unit->GetHitPoints() > 0) {
                EEUnitClass *itsClass = unit->GetClass();

                if (itsClass->mClassType != kClassProjectile && itsClass->mClassType != kClassBomb
                    && !IS_UNPICKED_MISSILE(itsClass) && itsClass->mClassType != kClassTorpedo
                    && (player == NULL || unit->GetPlayer() == player)
                    && (unitClass == 0 || itsClass->mIndex == unitClass)
                    && FUN_0050e813(mEntries[entry].mModel, planes)) {
                    while (unit->GetUnknown1cc() != NULL)
                        unit = unit->GetUnknown1cc();
                    if (!unit->GetClass()->Slot54())
                        units.push_back(unit->GetUnitID());
                    else
                        buildings.push_back(unit->GetUnitID());
                }
            }
        }
    }
    mLock->Leave();
    if (unitClass == 0) {
        if (units.size() == 0) {
            if (buildings.size() > 0)
                unitIDs.push_back(buildings[0]);
        } else {
            for (i = 0; i < units.size(); i++)
                unitIDs.push_back(units[i]);
        }
    } else {
        for (i = 0; i < units.size(); i++)
            unitIDs.push_back(units[i]);
        for (i = 0; i < buildings.size(); i++)
            unitIDs.push_back(buildings[i]);
    }
}

bool EEUnitPicker::FUN_0050e813(const GEPhysicalModel &model, const std::vector<GE3DPlane> &planes)
{
    U32 outside = 0;
    GE3DPoint center;
    bool isOutside[6];
    float scale = model.GetScale();
    GEModel *itsModel = model.GetModel();
    U32 frame = model.GetFrame();
    GETransformation location(true);
    bool isInside = true;
    U32 i;

    model.GetLocation().Apply(itsModel->GetInternalTransform(frame), location);
    if (scale != 1.0f) {
        location.Scale(scale, scale, scale);
        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
    }
    location.Apply(itsModel->GetCenterPoint(), center);
    for (i = kFirstSidePlane; i <= kLastSidePlane; i++) {
        isOutside[i] = planes[i].IsPointBelowPlane(center);
        if (isOutside[i])
            outside++;
    }
    if (outside != 0) {
        float radius = itsModel->GetBoundingRadius(frame) * scale;

        for (i = kFirstSidePlane; i <= kLastSidePlane; i++) {
            if (isOutside[i]) {
                GEVector offset;

                planes[i].GetPoint().ComputeVectorTo(center, offset);
                KEPT distance = offset.DotProduct(planes[i].GetNormal());

                distance = UMAbs(distance);
                if (distance <= radius)
                    outside--;
            }
        }
        if (outside == 0) {
            U32 lod = URound((1.0f - kDetailLeftOut) * itsModel->GetLODCount());

            if (lod == itsModel->GetLODCount())
                lod = itsModel->GetLODCount() - 1;
            isInside = FUN_0050e9e9(itsModel, location, frame, lod, planes);
        } else {
            isInside = false;
        }
    }
    return isInside;
}

#ifdef PORT
// Leaves the part of a flat shape that is on or above the plane
static void CutByPlane(std::vector<GE3DPoint> &shape, const GE3DPlane &plane)
{
    std::vector<GE3DPoint> rest;
    const GE3DPoint &origin = plane.GetPoint();
    const GEVector &normal = plane.GetNormal();

    for (size_t i = 0; i < shape.size(); i++) {
        const GE3DPoint &from = shape[i];
        const GE3DPoint &to = shape[(i + 1) % shape.size()];
        float fromHeight = (from.GetX() - origin.GetX()) * normal.GetX() + (from.GetY() - origin.GetY()) * normal.GetY()
                           + (from.GetZ() - origin.GetZ()) * normal.GetZ();
        float toHeight = (to.GetX() - origin.GetX()) * normal.GetX() + (to.GetY() - origin.GetY()) * normal.GetY()
                         + (to.GetZ() - origin.GetZ()) * normal.GetZ();

        if (fromHeight >= 0.0f)
            rest.push_back(from);
        if ((fromHeight >= 0.0f) != (toHeight >= 0.0f)) {
            float part = fromHeight / (fromHeight - toHeight);

            rest.push_back(GE3DPoint(from.GetX() + (to.GetX() - from.GetX()) * part,
                                     from.GetY() + (to.GetY() - from.GetY()) * part,
                                     from.GetZ() + (to.GetZ() - from.GetZ()) * part));
        }
    }
    shape.swap(rest);
}
#endif

bool EEUnitPicker::FUN_0050e9e9(GEModel *model, const GETransformation &location, U32 frame, U32 lod,
                                const std::vector<GE3DPlane> &planes)
{
    GE3DPoint point;
    GE3DPoint place;
    GETransformation transformation(true);
    U32 i;

    if (model->GetParentModel() == NULL)
        transformation = location;
    else
        location.Apply(model->GetInternalTransform(frame), transformation);

    bool isInside = false;
    U32 materialCount = model->GetMaterialCount();

    for (i = 0; i < materialCount && !isInside; i++) {
        GEMaterial *material = model->GetMaterial(i);
        U32 firstVertex = material->GetVertexStartingIndex();
        U32 end = material->GetPolygonStartingIndex(lod) + material->GetPolygonRangeLength(lod);

        for (U32 polygon = material->GetPolygonStartingIndex(lod); polygon < end && !isInside; polygon++) {
            U32 plane;

            model->GetVertexArray(frame)->GetPoint(point, model->GetPolygonArray(lod)->GetVertexIndex1(polygon)
                                                              + firstVertex);
            transformation.Apply(point, place);
            isInside = true;
            for (plane = kFirstSidePlane; plane <= kLastSidePlane && isInside; plane++)
                isInside = planes[plane].IsPointOnOrAbovePlane(place);
            if (!isInside) {
                model->GetVertexArray(frame)->GetPoint(point, model->GetPolygonArray(lod)->GetVertexIndex2(polygon)
                                                                  + firstVertex);
                transformation.Apply(point, place);
                isInside = true;
                for (plane = kFirstSidePlane; plane <= kLastSidePlane && isInside; plane++)
                    isInside = planes[plane].IsPointOnOrAbovePlane(place);
                if (!isInside) {
                    model->GetVertexArray(frame)->GetPoint(point,
                                                           model->GetPolygonArray(lod)->GetVertexIndex3(polygon)
                                                               + firstVertex);
                    transformation.Apply(point, place);
                    isInside = true;
                    for (plane = kFirstSidePlane; plane <= kLastSidePlane && isInside; plane++)
                        isInside = planes[plane].IsPointOnOrAbovePlane(place);
                }
            }
#ifdef PORT
            // the rectangle may be in the middle of it
            if (!isInside) {
                const GEPolygonArray *polygons = model->GetPolygonArray(lod);
                U32 corners[3] = { polygons->GetVertexIndex1(polygon), polygons->GetVertexIndex2(polygon),
                                   polygons->GetVertexIndex3(polygon) };
                std::vector<GE3DPoint> shape(3);

                for (U32 corner = 0; corner < 3; corner++) {
                    model->GetVertexArray(frame)->GetPoint(point, corners[corner] + firstVertex);
                    transformation.Apply(point, shape[corner]);
                }
                for (plane = kFirstSidePlane; plane <= kLastSidePlane && !shape.empty(); plane++)
                    CutByPlane(shape, planes[plane]);
                isInside = !shape.empty();
            }
#endif
        }
    }
    if (!isInside) {
        U32 count = model->GetSubModelCount();

        for (i = 0; i < count && !isInside; i++)
            isInside = FUN_0050e9e9(model->GetSubModel(i), transformation, frame, lod, planes);
    }
    return isInside;
}

EEUnit *EEUnitPicker::FUN_0050ec37(const GE2DPoint &mouse, bool isGathering)
{
    GE3DPoint nearPoint;
    GE3DPoint farPoint;
    GE3DPoint nearPlace;
    GE3DPoint farPlace;
    GE3DLine line;
    std::vector<Pick> picks;
    EEUnit *unit = NULL;
    float perPixel = 1.0f / mViewport.GetHalfWidth();
    float tolerance = kDepthTolerance / (mViewport.GetRearClippingDistance() - mViewport.GetFrontClippingDistance());
#ifdef PORT
    float perWidth = 1.0f / (!DAT_0091986c ? LookGetPlainWidth(DAT_00918ea8.mValues.mGameWindowWidth, DAT_00918ea8.mValues.mGameWindowHeight) : kEditorWidth);
#else
    float perWidth = 1.0f / (!DAT_0091986c ? DAT_00918ea8.mValues.mGameWindowWidth : kEditorWidth);
#endif
    U32 miss = mCount;
    U32 hit = mCount;
    U32 best = mCount;
    float scale = 1.0f;
    S32 i;

    mLock->Enter();
    if (mCount > 0) {
        nearPoint.SetXYZ((mouse.GetX() - mViewport.GetXCenter()) * perPixel, -((mouse.GetY() - mViewport.GetYCenter()) * perPixel), 0.0f);
        farPoint.SetX(nearPoint.GetX());
        farPoint.SetY(nearPoint.GetY());
        farPoint.SetZ(1.0f);
        if (!mIsOrthographic) {
            mViewport.DenormalizePerspectivePoint(nearPoint, mViewport.GetFrontClippingDistance(), nearPlace);
            mViewport.DenormalizePerspectivePoint(farPoint, mViewport.GetRearClippingDistance(), farPlace);
        } else {
            mViewport.DenormalizeOrthographicPoint(nearPoint, nearPlace);
            mViewport.DenormalizeOrthographicPoint(farPoint, farPlace);
        }
        line.Define(nearPlace, farPlace);
        for (i = mCount - 1; i >= 0; i--) {
            Pick pick;
            U32 priority;

            scale = mEntries[i].mModel.GetScale();
            priority = FUN_0050e34b(mEntries[i].mUnit, false);
            mEntries[i].mModel.SetScale((priority != kPickTree ? kUnitScale : kTreeScale) * scale);
            if (mEntries[i].mUnit->mTileX != -10000
                && mEntries[i].mModel.Intersects(line, 1, pick.mDistance, false)) {
                pick.mIndex = i;
                pick.mPriority = FUN_0050e34b(mEntries[i].mUnit, isGathering);
                pick.mIsHit = false;
                pick.mIsNearMiss = false;
                pick.mPlainPriority = priority;
                picks.push_back(pick);
            }
            mEntries[i].mModel.SetScale(scale);
        }
        if (picks.size() > 0) {
            for (i = picks.size() - 1; i >= 0; i--) {
                float distance;

                if (picks[i].mPlainPriority == kPickTree) {
                    scale = mEntries[picks[i].mIndex].mModel.GetScale();
                    mEntries[picks[i].mIndex].mModel.SetScale(kTreeScale * scale);
                }
                if (mEntries[picks[i].mIndex].mModel.Intersects(line, 2, distance, false)) {
                    picks[i].mDistance = distance;
                    picks[i].mIsHit = true;
                } else {
                    picks[i].mIsNearMiss = DAT_00919794->GetPixelSize(mEntries[picks[i].mIndex].mModel, mViewport,
                                                                      mIsOrthographic) * perWidth > kSmallUnit
                                           || picks[i].mPlainPriority == kPickTree;
                }
                if (picks[i].mPlainPriority == kPickTree)
                    mEntries[picks[i].mIndex].mModel.SetScale(scale);
            }
            for (i = picks.size() - 1; i >= 0; i--) {
                if (!picks[i].mIsNearMiss) {
                    if (!picks[i].mIsHit) {
                        if (miss == mCount) {
                            miss = i;
                        } else {
                            float difference = picks[i].mDistance - picks[miss].mDistance;

                            if ((-tolerance <= difference && difference <= tolerance) || mTransparency != 0) {
                                if (picks[i].mPriority > picks[miss].mPriority
                                    || (difference < 0.0f && picks[i].mPriority == picks[miss].mPriority))
                                    miss = i;
                            } else if (difference < 0.0f) {
                                miss = i;
                            }
                        }
                    } else if (hit == mCount) {
                        hit = i;
                    } else {
                        float difference = picks[i].mDistance - picks[hit].mDistance;

                        if ((-tolerance <= difference && difference <= tolerance) || mTransparency != 0) {
                            if (picks[i].mPriority > picks[hit].mPriority
                                || (difference < 0.0f && picks[i].mPriority == picks[hit].mPriority))
                                hit = i;
                        } else if (difference < 0.0f) {
                            hit = i;
                        }
                    }
                }
            }
            if (miss < mCount && hit < mCount) {
                if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() > 0
                    && picks[miss].mPriority > picks[hit].mPriority)
                    best = miss;
                else
                    best = hit;
            } else if (miss < mCount) {
                best = miss;
            } else if (hit < mCount) {
                best = hit;
            }
            if (best < mCount) {
                unit = mEntries[picks[best].mIndex].mUnit;
                EEComplexUnit *part = unit->GetComplexUnit();

                if (part != NULL) {
                    part = part->GetUnknown1cc();
                    while (part != NULL) {
                        unit = part;
                        part = unit->GetComplexUnit()->GetUnknown1cc();
                    }
                }
                unit->Reference();
            }
        }
    }
    mLock->Leave();
    return unit;
}

void EEUnitPicker::FUN_0050f45a(const GERectangle &rectangle, U32 unitClass, std::vector<U32> &unitIDs)
{
    std::vector<GE3DPlane> planes;

    mLock->Enter();
    unitIDs.clear();
    if (mCount > 0) {
        mViewport.GetFrustrumWorldPlanes(rectangle, planes, DAT_00918ea8.mValues.mUnknown5b5);
        for (S32 i = mCount - 1; i >= 0; i--) {
            EEUnit *unit = mEntries[i].mUnit;

            if (unit->GetClass()->FUN_0062646d()) {
                EEUnitClass *itsClass = unit->GetClass();

                if (itsClass->mClassType != kClassProjectile && itsClass->mClassType != kClassBomb
                    && !IS_UNPICKED_MISSILE(itsClass)
                    && (unitClass == 0 || itsClass->mIndex == unitClass
                        || (unitClass == kUnitCitizen && itsClass->mIndex == kUnitFemaleCitizen)
                        || (unitClass == kUnitFemaleCitizen && itsClass->mIndex == kUnitCitizen))
                    && FUN_0050e813(mEntries[i].mModel, planes)) {
                    EEComplexUnit *first = unit->GetComplexUnit();

                    if (first != NULL) {
                        while (first->GetUnknown1cc() != NULL)
                            first = first->GetUnknown1cc();
                        unit = first;
                    }
                    unitIDs.push_back(unit->GetUnitID());
                }
            }
        }
    }
    mLock->Leave();
}

void EEUnitPicker::FUN_0050f589(const GERectangle &rectangle, EEPlayer *player, U32 unitClass,
                                std::vector<U32> &unitIDs)
{
    mLock->Enter();
    unitIDs.clear();
    if (unitClass != kUnitCitizen && unitClass != kUnitFemaleCitizen) {
        FUN_0050e5ba(rectangle, player, unitClass, unitIDs);
    } else {
        FUN_0050e5ba(rectangle, player, kUnitCitizen, unitIDs);
        FUN_0050e5ba(rectangle, player, kUnitFemaleCitizen, unitIDs);
    }
    mLock->Leave();
}

void EEUnitPicker::FUN_0050f5ef()
{
    U32 i;

    for (i = 0; i < mCount; i++) {
        mEntries[i].mModel.SetModel(NULL);
        mEntries[i].mUnit->FUN_004fcad3();
    }
    mCount = 0;
    for (i = 0; i < mParts.size(); i++)
        mParts[i]->FUN_004fcad3();
    mParts.clear();
}

void EEUnitPicker::FUN_0050f663()
{
    FUN_0050f5ef();
    mViewport = DAT_008d2768;
    mIsOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    mTransparency = DAT_00918ea8.mValues.mUnknown59c;
}

void EEUnitPicker::FUN_0050f691(EEComplexUnit *unit)
{
    EEComplexUnit *part = unit;

    while (part->GetUnknown1cc() != NULL)
        part = part->GetUnknown1cc();
    while (part != NULL) {
        if (part != unit) {
            part->Reference();
            mParts.push_back(part);
        }
        part = part->mUnknown1d0;
    }
}

void EEUnitPicker::FUN_0050f6e2(EEUnit *unit, const GETransformation &place, float opacity)
{
    Entry *entry = &mEntries[mCount];
    EEUnitClass *unitClass = unit->GetClass();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();

    if (mCount < mSize && opacity >= kLeastOpacity && unitClass->mIndex != kUnitPathPoint
        && (DAT_0091986c || (unitClass->mClassType != kClassAmbient && !IS_UNPICKED(unitClass)))) {
        unit->Reference();
        entry->mUnit = unit;
        if (complexUnit != NULL) {
            FUN_0050f691(complexUnit);
            entry->mModel = complexUnit->mModel;
            entry->mModel.SetLocation(place);
        } else {
            EEUnitClassUpgrade *upgrade = unit->GetUpgrade();

            entry->mModel.SetFrame(0);
            entry->mModel.SetModel(unit->FUN_006178fb()->mModels[0]);
            entry->mModel.SetLocationAndScale(place, upgrade->GetField_e8());
        }
        mCount++;
    }
}
