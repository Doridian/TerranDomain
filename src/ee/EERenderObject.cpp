#include "EERenderObject.h"

#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UMath.h"
#include "Class_0051ae6a.h"
#include "EEComplexUnit.h"
#include "EEDoppelganger.h"
#include "EEGhostUnit.h"
#include "EEGraphicObject.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUIManager.h"
#include "EEUnitPicker.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <float.h>
#include <string.h>

// The world is shown between these lines of a screen of 1600 by 1200 units
const float kViewLeft = 0.0f;
const float kViewRight = 1600.0f;
const float kViewTop = 35.0f;
const float kViewBottom = 1085.0f;
const float kRadiansPerDegree = 0.017453292f;
const float kWaveSpeed = 0.8f;                      // in a second
const float kUnknown82c2ec = 50.0f;
const float kTransparentOpacity = 0.35f;            // by the option
const float kScalePart = 0.025f;                    // trees have eleven sizes, by their ids
const float kHighAmbientFactor = 0.6f;
const float kHighSunFactor = 10.0f;
const float kInverseFilmAspectRatio = 1.0f / 2.35f; // of cutscenes
const float kFogStartPerStep = 4.0f;
const float kFogStart = 4.0f;
const float kTopPart = 0.5f;                        // of the view: what is higher fades
const float kOpaque = 1.0f;
const float kCloakedOpacity = 0.6f;                 // of an enemy that one sees through

// (our name)
inline bool IsVisible(const GEPhysicalModel &model, const GEViewport &viewport, bool isOrthographic)
{
    return model.Intersects(viewport, isOrthographic);
}

RenderLists EERenderObject::DAT_008d2cb8;
EEEffect::List EERenderObject::DAT_008d2c78[kEffectListCount];
RenderLight EERenderObject::DAT_00912540;
GEViewport EERenderObject::DAT_008d2768;
GELight EERenderObject::DAT_008d29f8;
U32 EERenderObject::DAT_008d29f0;
GEVector EERenderObject::DAT_008d2a70;
GEColor EERenderObject::DAT_008d2a80;
GEVector EERenderObject::DAT_008d2aa0[3];
float EERenderObject::DAT_008d2ac4[kTimesOfDay];
float EERenderObject::DAT_008d2b08[kTimesOfDay];
float EERenderObject::DAT_008d2b4c[kTimesOfDay];
float EERenderObject::DAT_008d2b90;
GEColor EERenderObject::DAT_008d2b98;
GEColor EERenderObject::DAT_008d2ba8[kTimesOfDay];
float EERenderObject::DAT_008a7f68 = 1.0f;
float EERenderObject::DAT_008a7f6c = 1.0f;
U32 EERenderObject::DAT_009128d4;
float EERenderObject::DAT_009128d8;
float EERenderObject::DAT_009128dc;
U32 EERenderObject::DAT_008a7f70 = 1;
float EERenderObject::DAT_008a7f74 = 1.0f;
float EERenderObject::DAT_008a7f78 = 1.0f;
float EERenderObject::DAT_009128e0;
float EERenderObject::DAT_009128e4;
bool EERenderObject::DAT_009128ec;
bool EERenderObject::DAT_009128c8;
GEBitmap *EERenderObject::DAT_009128c4;
float EERenderObject::DAT_009128c0 = kOpaque - kCloakedOpacity;
std::vector<U32> EERenderObject::DAT_008d2a90;
U32 EERenderObject::DAT_009128e8;

EERenderObject::EERenderObject()
{
}

EERenderObject::~EERenderObject()
{
}

void EERenderObject::FUN_00500379()
{
    U32 i;

    if (DAT_009128c8)
        return;
    DAT_008d29f8.SetAttenuation0(1.0f);
    DAT_008d29f8.SetAttenuation1(0.0f);
    DAT_008d29f8.SetAttenuation2(0.0f);
    DAT_00912540.mTimeOfDay = -100.0f;
    DAT_008d29f8.SetStyle(1);
    DAT_008d2b98 = GEColor(0.663f, 0.784f, 1.0f);
    DAT_008d2ba8[0] = GEColor(1.0f, 0.4f, 0.0f);
    DAT_008d2ba8[1] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[2] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[3] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[4] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[5] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[6] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[7] = GEColor(1.0f, 1.0f, 1.0f);
    DAT_008d2ba8[8] = GEColor(1.0f, 0.4f, 0.0f);
    DAT_008d2ba8[9] = GEColor(0.775f, 0.475f, 0.5f);
    DAT_008d2ba8[10] = GEColor(0.549f, 0.549f, 1.0f);
    DAT_008d2ba8[11] = GEColor(0.549f, 0.549f, 1.0f);
    DAT_008d2ba8[12] = GEColor(0.549f, 0.549f, 1.0f);
    DAT_008d2ba8[13] = GEColor(0.549f, 0.549f, 1.0f);
    DAT_008d2ba8[14] = GEColor(0.549f, 0.549f, 1.0f);
    DAT_008d2ba8[15] = GEColor(0.775f, 0.475f, 0.5f);
    DAT_008d2ba8[16] = GEColor(1.0f, 0.4f, 0.0f);
    DAT_008d2b4c[0] = 1.0f;
    DAT_008d2b4c[1] = 1.0f;
    DAT_008d2b4c[2] = 1.0f;
    DAT_008d2b4c[3] = 1.0f;
    DAT_008d2b4c[4] = 1.0f;
    DAT_008d2b4c[5] = 1.0f;
    DAT_008d2b4c[6] = 1.0f;
    DAT_008d2b4c[7] = 1.0f;
    DAT_008d2b4c[8] = 1.0f;
    DAT_008d2b4c[9] = 0.0f;
    DAT_008d2b4c[10] = 0.9f;
    DAT_008d2b4c[11] = 0.9f;
    DAT_008d2b4c[12] = 0.9f;
    DAT_008d2b4c[13] = 0.9f;
    DAT_008d2b4c[14] = 0.9f;
    DAT_008d2b4c[15] = 0.0f;
    DAT_008d2b4c[16] = 1.0f;
    DAT_008d2b08[0] = 0.5f;
    DAT_008d2b08[1] = 0.5f;
    DAT_008d2b08[2] = 0.5f;
    DAT_008d2b08[3] = 0.5f;
    DAT_008d2b08[4] = 0.5f;
    DAT_008d2b08[5] = 0.5f;
    DAT_008d2b08[6] = 0.5f;
    DAT_008d2b08[7] = 0.5f;
    DAT_008d2b08[8] = 0.5f;
    DAT_008d2b08[9] = 0.7f;
    DAT_008d2b08[10] = 0.3f;
    DAT_008d2b08[11] = 0.3f;
    DAT_008d2b08[12] = 0.3f;
    DAT_008d2b08[13] = 0.3f;
    DAT_008d2b08[14] = 0.3f;
    DAT_008d2b08[15] = 0.7f;
    DAT_008d2b08[16] = 0.5f;
    DAT_008d2ac4[0] = 0.7f;
    DAT_008d2ac4[1] = 0.6f;
    DAT_008d2ac4[2] = 0.6f;
    DAT_008d2ac4[3] = 0.6f;
    DAT_008d2ac4[4] = 0.6f;
    DAT_008d2ac4[5] = 0.6f;
    DAT_008d2ac4[6] = 0.6f;
    DAT_008d2ac4[7] = 0.6f;
    DAT_008d2ac4[8] = 0.6f;
    DAT_008d2ac4[9] = 0.7f;
    DAT_008d2ac4[10] = 0.7f;
    DAT_008d2ac4[11] = 0.6f;
    DAT_008d2ac4[12] = 0.6f;
    DAT_008d2ac4[13] = 0.6f;
    DAT_008d2ac4[14] = 0.6f;
    DAT_008d2ac4[15] = 0.7f;
    DAT_008d2ac4[16] = 0.7f;
    DAT_008d2aa0[0] = GEVector(0.0f, 0.0f, -1.0f);
    DAT_008d2aa0[1] = GEVector(1.0f, 1.0f, -1.0f);
    DAT_008d2aa0[2] = GEVector(-1.0f, -1.0f, -1.0f);
    DAT_008d2aa0[0].Normalize();
    DAT_008d2aa0[1].Normalize();
    DAT_008d2aa0[2].Normalize();
    DAT_008a7f68 = 1.0f;
    DAT_009128d4 = 0;
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    DAT_009128d8 = 0.0f;
    DAT_009128dc = 0.0f;
    DAT_008a7f6c = 1.0f;
    DAT_008a7f70 = 1;
    DAT_008a7f74 = 1.0f;
    DAT_009128e0 = 0.0f;
    DAT_009128e4 = 0.0f;
    DAT_008a7f78 = 1.0f;
    for (i = 0; i < kEffectListCount; i++)
        DAT_008d2c78[i].clear();
    for (i = 0; i < kMaxRenderUnits; i++)
        DAT_008d2cb8.mUnitEntries[i].mHealth.resize(1);
    DAT_009128c8 = true;
    DAT_009128c4 = new GEBitmap;
}

void EERenderObject::FUN_00500823(U32 milliseconds)
{
    DAT_008a7f78 = DAT_008a7f74;
    DAT_009128e4 = 0.0f;
    DAT_008a7f70 = 1;
    if (milliseconds == 0)
        DAT_009128e0 = FLT_MAX;
    else
        DAT_009128e0 = 1.0f / milliseconds;
}

void EERenderObject::FUN_0050086f(U32 milliseconds)
{
    DAT_008a7f78 = DAT_008a7f74;
    DAT_009128e4 = 0.0f;
    DAT_008a7f70 = 0;
    if (milliseconds == 0)
        DAT_009128e0 = FLT_MAX;
    else
        DAT_009128e0 = 1.0f / milliseconds;
}

bool EERenderObject::FUN_005008b8(EEUnit *unit, RTSTile *tile, std::set<EEUnit *> &seen)
{
    GEPhysicalModel model;
    GETransformation place(false);
    GE3DPoint point;
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    bool isSeen = true;
    bool isFood = false;

    if (unit->mResource == 2 && unit->mResourceAmount > 0 && complexUnit != NULL
        && unit->mClass->mClassType != kClassLandCitizen && unit->mClass->mClassType != kClassNavalCitizen
        && unit->mPlayer->mPlayerNumber == 0)
        isFood = true;                      // nobody's, as an animal's
    if ((tile->FUN_0044e46e(player) || isFood || DAT_0091986c) && upgrade->mField_e8 != 0.0f) {
        if (!unit->mClass->mUnknown619 && unit->mClass->mIndex != kUnitPathPoint) {
            if (DAT_008d2cb8.mUnitCount < kMaxRenderUnits
                && !(complexUnit != NULL && complexUnit->GetState() == kStateDead)) {
                if (unit->mClass->mField_194 > 1) {
                    isSeen = false;
                    if (seen.find(unit) == seen.end()) {
                        isSeen = true;
                        seen.insert(unit);
                    }
                }
                if (isSeen) {
                    if (complexUnit != NULL) {
                        if (complexUnit->mClass->mClassType != kClassGate)
                            isSeen = complexUnit->IsVisible(DAT_00919470, DAT_00919461);
                        if (isSeen && !DAT_0091986c) {
                            if (complexUnit->mClass->mIndex == kUnitPathPoint)
                                isSeen = unit->mPlayer == player && FUN_00651420();
                            else if (complexUnit->FUN_005f3487())
                                isSeen = unit->mPlayer == player;
                            else if (complexUnit->mClass->mIsInSet8a)
                                isSeen = false;
                        }
                    } else {
                        float half = unit->mClass->mField_194 * 0.5f;

                        point.SetX(unit->mTileX + half);
                        point.SetY(unit->mTileY + half);
                        point.SetZ(mesh.GetMeshZ(point.GetX(), point.GetY()));
                        place.SetOrientationYPR(DAT_00912540.mCameraYaw, 0.0f, 0.0f);
                        place.SetPosition(point);
                        place.SetElement(3, 0, 0.0f);
                        place.SetElement(3, 1, 0.0f);
                        place.SetElement(3, 2, 0.0f);
                        place.SetElement(3, 3, 1.0f);
                        model.SetModel(unit->FUN_006178fb()->GetModel(0));
                        model.SetFrame(0);
                        model.SetLocationAndScale(place, upgrade->mField_e8);
                        isSeen = IsVisible(model, DAT_00919470, DAT_00919461);
                        if (isSeen)
                            isSeen = !unit->FUN_0046efcf() || unit->mPlayer == player;
                    }
                }
            } else {
                isSeen = false;
            }
        } else if (unit->mClass->mUnknown619 && DAT_008d2cb8.mSimpleCount < kMaxRenderSimpleObjects) {
            S32 id = unit->mUnitID;
            S32 size = unit->mClass->mField_194;
            float half = size * 0.5f;

            point.SetX((id % 3 - 1) * size * 0.125f + unit->mTileX + half);
            point.SetY((id / 3 % 3 - 1) * size * 0.125f + unit->mTileY + half);
            point.SetZ(mesh.GetMeshZ(point.GetX(), point.GetY()));
            place.SetOrientationYPR(DAT_00912540.mCameraYaw, 0.0f, 0.0f);
            place.SetPosition(point);
            place.SetElement(3, 0, 0.0f);
            place.SetElement(3, 1, 0.0f);
            place.SetElement(3, 2, 0.0f);
            place.SetElement(3, 3, 1.0f);
            model.SetModel(unit->FUN_006178fb()->GetModel(0));
            model.SetFrame(0);
            model.SetLocationAndScale(place, upgrade->mField_e8);
            isSeen = IsVisible(model, DAT_00919470, DAT_00919461);
        } else {
            isSeen = false;
        }
    } else {
        isSeen = false;
    }
    return isSeen;
}

void EERenderObject::FUN_00500ce6(RenderSimpleObject *entries, U32 &count)
{
    U32 i;

    for (i = 0; i < count; i++)
        entries[i].mGraphic->FUN_004d343b();
    count = 0;
}

void EERenderObject::FUN_00500d10(RenderUnit *entries, U32 &count)
{
    U32 i;

    for (i = 0; i < count; i++) {
        entries[i].mGraphic->FUN_004d343b();
        if (entries[i].mUnknowne4 != NULL)
            entries[i].mUnknowne4->FUN_004d343b();
        if (entries[i].mHealth.size() != 1)
            entries[i].mHealth.resize(1);
        entries[i].mTurretAngles.clear();
        entries[i].mUnknown78.clear();
        entries[i].mUnknown88.clear();
        entries[i].mUnknown98.clear();
        entries[i].mUnknowna8.clear();
        entries[i].mUnknownb8.clear();
    }
    DAT_008d2cb8.mUnitUnderMouse = NULL;
    DAT_008d2cb8.mUnknown3f87c = 0;
    count = 0;
}

void EERenderObject::FUN_00500db2()
{
    RenderPlacedBuilding building;

    while (DAT_008d2cb8.mPlacedBuildings.size() > 0) {
        building = DAT_008d2cb8.mPlacedBuildings.back();
        DAT_008d2cb8.mPlacedBuildings.pop_back();
        building.mGraphic->FUN_004d343b();
    }
}

void EERenderObject::FUN_005010a9()
{
    typedef std::map<S32, std::pair<S32, S32> > Rows;

    Rows rows;                                      // the regions that are seen
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    Rows::iterator row;
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    EEEffectsTable *table = map->mEffectRegions;
    U32 i;

    for (i = 0; i < kEffectListCount; i++) {
        for (list = DAT_008d2c78[i].begin(); list != DAT_008d2c78[i].end(); ++list) {
            for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
                (*effect)->FUN_004fcad3();
        }
        DAT_008d2c78[i].clear();
    }

    GETerrainMesh &mesh = map->GetTerrainMesh();
    U32 rowCount = mesh.GetNumVisibleTileRows();

    for (i = 0; i < rowCount; i++) {
        S32 y;
        S32 first;
        S32 last;
        S32 regionY;

        mesh.GetVisibleTileRow(i, y, first, last);
        first = first / table->mTilesPerRegion;
        regionY = y / table->mTilesPerRegion;
        last = last / table->mTilesPerRegion;
        regionY = y / table->mTilesPerRegion;
        row = rows.find(regionY);
        if (row != rows.end()) {
            (*row).second.first = min((*row).second.first, first);
            (*row).second.second = max((*row).second.second, last);
        } else {
            rows.insert(Rows::value_type(regionY, std::pair<S32, S32>(first, last)));
        }
    }
    for (row = rows.begin(); row != rows.end(); ++row) {
        S32 y = (*row).first;

        for (S32 x = (*row).second.first; x <= (*row).second.second; x++) {
            RTSRegion<EEEffect *> *region = table->GetUnits(x, y);

            if (region != NULL) {
                U32 count = region->mUnits.size();

                for (i = 0; i < count; i++) {
                    EEEffect *seen = region->mUnits[i];

                    if (seen->mUnknown2d == 0
                        || (seen->mUnknown2d == 1 && seen->mUnknown20 == EEWorld::DAT_00918300.mOwnPlayer)) {
                        seen->Slot2c();
                        if (seen->FUN_004f8512(DAT_008d2c78) == 0)
                            seen->Reference();
                    }
                }
            }
        }
    }
}

void EERenderObject::FUN_0050130d()
{
    float timeOfDay = EEWorld::DAT_00918300.mTimeOfDay;
    GERectangle rectangle;
    GEColor black(0.0f, 0.0f, 0.0f);
    GERectangle view;
    GEVector forward(0.0f, 1.0f, 0.0f);
    GEVector direction;
    GEColor color;
    static U32 sLastTime = TMGetTime();
    bool hasChanged = false;

    if (DAT_009128ca)
        return;

    U32 now = TMGetTime();
    float value = now - sLastTime;
    float light;

    sLastTime = now;
    DAT_008d2b90 += value * kWaveSpeed * 0.001f;
    if (DAT_008d2b90 >= 1.0f)
        DAT_008d2b90 -= 1.0f;
    DAT_00912540.mUnknown80 = EEWorld::DAT_00918300.mEnvironment->mUnknown34;

    float turns = value * 0.00005f;     // VC6 would make one factor of the two

    DAT_00912540.mUnknown78 += turns * 6.2831855f;
    DAT_00912540.mUnknown7c += value * DAT_00912540.mUnknown80;
    DAT_009128dc += value;
    if (DAT_009128d4 == 0)
        light = DAT_008a7f6c + (1.0f - DAT_008a7f6c) * (DAT_009128d8 * DAT_009128dc);
    else
        light = (1.0f - DAT_009128d8 * DAT_009128dc) * DAT_008a7f6c;
    if (light > 1.0f)
        light = 1.0f;
    else if (light < 0.0f)
        light = 0.0f;
    if (light != DAT_008a7f68)
        hasChanged = true;
    DAT_008a7f68 = light;

    DAT_009128e4 += value;
    if (DAT_008a7f70 == 1)
        value = DAT_008a7f78 + (1.0f - DAT_008a7f78) * (DAT_009128e0 * DAT_009128e4);
    else
        value = (1.0f - DAT_009128e0 * DAT_009128e4) * DAT_008a7f78;
    if (value > 1.0f)
        value = 1.0f;
    else if (value < 0.0f)
        value = 0.0f;
    if (DAT_009128ec == true || value == 0.0f) {
        float height = (1200.0f - (kViewRight - kViewLeft) * kInverseFilmAspectRatio) * 0.5f;

        view.SetTop(height * (1.0f - value) + kViewTop * value);
        view.SetBottom((1200.0f - height) * (1.0f - value) + kViewBottom * value);
        rectangle.SetLeft(0.0f);
        rectangle.SetRight((float)DAT_009193fc);
        rectangle.SetTop(0.0f);
        rectangle.SetBottom(view.GetTop() * (DAT_009193f8 * (1.0f / 1200.0f)) + 1.0f);
        DAT_00919794->Clear(black, rectangle, DAT_00919428);
        rectangle.SetTop(view.GetBottom() * (DAT_009193f8 * (1.0f / 1200.0f)));
        rectangle.SetBottom((float)DAT_009193f8);
        DAT_00919794->Clear(black, rectangle, DAT_00919428);
        DAT_009128ec = false;
    }
    if (value != DAT_008a7f74) {
        view.SetLeft(kViewLeft);
        view.SetRight(kViewRight);

        float height = (1200.0f - (kViewRight - kViewLeft) * kInverseFilmAspectRatio) * 0.5f;

        view.SetTop(height * (1.0f - value) + kViewTop * value);
        view.SetBottom((1200.0f - height) * (1.0f - value) + kViewBottom * value);
        FUN_005351e8(view);
        rectangle.SetLeft(0.0f);
        rectangle.SetRight((float)DAT_009193fc);
        rectangle.SetTop(0.0f);
        rectangle.SetBottom(view.GetTop() * (DAT_009193f8 * (1.0f / 1200.0f)) + 1.0f);
        DAT_00919794->Clear(black, rectangle, DAT_00919428);
        rectangle.SetTop(view.GetBottom() * (DAT_009193f8 * (1.0f / 1200.0f)));
        rectangle.SetBottom((float)DAT_009193f8);
        DAT_00919794->Clear(black, rectangle, DAT_00919428);
        if (value == 0.0f)
            DAT_009128ec = true;
        if (value == 1.0f) {
            gUIManager->mUnknown12c->FUN_0064ea61();
            gUIManager->RedrawAll();
        }
        if (DAT_008a7f74 == 1.0f) {
            gUIManager->mUnknown12c->FUN_0064fc73();
            gUIManager->RedrawAll();
        }
    }
    DAT_008a7f74 = value;

    const GETransformation &camera = EEWorld::DAT_00918300.mUnknown1c;

    DAT_00919470.SetCamera(camera);
    DAT_00919794->SetViewport(DAT_00919470, DAT_00919428);
    DAT_008d2768 = DAT_00919470;
    camera.Apply(forward, direction);
    DAT_00912540.mCameraYaw = UMArcTan2(-direction.GetX(), direction.GetY());
    DAT_00912540.mWind = EEWorld::DAT_00918300.mWind;
    DAT_00912540.mUnknown70 = 0.0f;
    DAT_00912540.mUnknown8c = false;
    if (DAT_00912540.mTimeOfDay != timeOfDay) {
        DAT_00912540.mTimeOfDay = timeOfDay;
        DAT_00912540.mHasTimeChanged = true;
        if (timeOfDay >= 0.5625f && timeOfDay <= 0.9375f)
            DAT_008d2a70 = EEWorld::DAT_00918300.mUnknown980;
        else
            DAT_008d2a70 = EEWorld::DAT_00918300.mUnknown98c;
        timeOfDay *= kTimesOfDay - 1;

        float fraction = timeOfDay - UMFloor(timeOfDay);
        U32 index = UMFloorUnsigned(timeOfDay);
        U32 next = index + 1;

        if (next > kTimesOfDay - 1)
            next = kTimesOfDay - 1;

        float rest = 1.0f - fraction;
        GEColor sun(DAT_008d2ba8[next].GetRed() * fraction + DAT_008d2ba8[index].GetRed() * rest,
                    DAT_008d2ba8[next].GetGreen() * fraction + DAT_008d2ba8[index].GetGreen() * rest,
                    DAT_008d2ba8[next].GetBlue() * fraction + DAT_008d2ba8[index].GetBlue() * rest);

        DAT_00912540.mTerrainSunColor = sun;
        DAT_00912540.mTerrainAmbientColor = DAT_008d2b98;
        DAT_00912540.mSunColor = sun;
        DAT_00912540.mAmbientColor = DAT_008d2b98;
        DAT_00912540.mTerrainSunIntensity = fraction * DAT_008d2b4c[next] + rest * DAT_008d2b4c[index];
        DAT_00912540.mSunIntensity = DAT_00912540.mTerrainSunIntensity;
        DAT_00912540.mTerrainAmbientIntensity = fraction * DAT_008d2b08[next] + rest * DAT_008d2b08[index];
        DAT_00912540.mAmbientIntensity = fraction * DAT_008d2ac4[next] + rest * DAT_008d2ac4[index];
        color.SetRed(DAT_008d2b98.GetRed() * DAT_00912540.mAmbientIntensity);
        color.SetGreen(DAT_008d2b98.GetGreen() * DAT_00912540.mAmbientIntensity);
        color.SetBlue(DAT_008d2b98.GetBlue() * DAT_00912540.mAmbientIntensity);

        // the order of the sums matters while the processor keeps 24 bits
        float share = DAT_008d2aa0[0].GetX() * DAT_008d2a70.GetX() + DAT_008d2aa0[0].GetZ() * DAT_008d2a70.GetZ();
        share += DAT_008d2aa0[0].GetY() * DAT_008d2a70.GetY();

        if (share > 0.0f) {
            color.SetRed(color.GetRed() + sun.GetRed() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetGreen(color.GetGreen() + sun.GetGreen() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetBlue(color.GetBlue() + sun.GetBlue() * DAT_00912540.mSunIntensity * share * 0.333333f);
        }
        share = DAT_008d2aa0[1].GetX() * DAT_008d2a70.GetX() + DAT_008d2aa0[1].GetZ() * DAT_008d2a70.GetZ();
        share += DAT_008d2aa0[1].GetY() * DAT_008d2a70.GetY();
        if (share > 0.0f) {
            color.SetRed(color.GetRed() + sun.GetRed() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetGreen(color.GetGreen() + sun.GetGreen() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetBlue(color.GetBlue() + sun.GetBlue() * DAT_00912540.mSunIntensity * share * 0.333333f);
        }
        share = DAT_008d2aa0[2].DotProduct(DAT_008d2a70);
        if (share > 0.0f) {
            color.SetRed(color.GetRed() + sun.GetRed() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetGreen(color.GetGreen() + sun.GetGreen() * DAT_00912540.mSunIntensity * share * 0.333333f);
            color.SetBlue(color.GetBlue() + sun.GetBlue() * DAT_00912540.mSunIntensity * share * 0.333333f);
        }
        color.Normalize();
        DAT_00912540.mUnlitColor = color;
        DAT_00912540.mUnlitHalfColor.SetRed(color.GetRed() * 0.5f);
        DAT_00912540.mUnlitHalfColor.SetGreen(color.GetGreen() * 0.5f);
        DAT_00912540.mUnlitHalfColor.SetBlue(color.GetBlue() * 0.5f);
        DAT_00912540.mUnlitOtherColor = color;
        hasChanged = true;
    } else {
        DAT_00912540.mHasTimeChanged = false;
    }
    if (hasChanged && DAT_009128cb) {
        FUN_005049d6();
        DAT_00919794->Light(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), DAT_00919428);
    }
    DAT_00912540.mTransparency = DAT_00919448;
    DAT_009128ca = true;
}

#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

void EERenderObject::FUN_00501c29()
{
    RenderPlacedBuilding building;
    U32 i;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    if (DAT_00941444) {
        std::vector<EEGhostUnit *> &ghosts = EEWorld::DAT_00918300.mUnknown9c0;

        // for the inliner's budget, which the original had spent by here
        SPEND4(ghosts), SPEND4(ghosts), SPEND4(ghosts), SPEND4(ghosts), SPEND4(ghosts), SPEND4(ghosts), SPEND4(ghosts);
        ghosts.size();

        for (i = 0; i < ghosts.size(); i++) {
            EEGhostUnit *ghost = ghosts[i];

            building.mGraphic = ghost->FUN_00506208();
            building.mGraphic->FUN_004d29bc();
            building.mFrame = ghost->mFrame;
            building.mNextFrame = ghost->mFrame;
            building.mFrameFraction = 0.0f;
            building.mAnimation = ghost->mAnimation;
            building.mUnknowne4 = NULL;
            building.mUnknown145 = false;
            building.mScale = ghost->FUN_00506227();
            building.mUnknown144 = ghost->mCanBeThere;
            building.mType = ghost->mClass->mClassType;
            building.mSize = ghost->mClass->mField_194;
            building.mPlayerColor = ghost->mPlayer->mColor;
            building.mClass = ghost->mClass;
            building.mType = ghost->mClass->mClassType;
            building.mUnknown146 = false;
            building.mUnknown147 = false;
            building.mUnknown418 = ghost->mTileX;
            building.mUnknown41c = ghost->mTileY;
            memcpy(building.mUnknown388, ghost->mIsFree, sizeof(ghost->mIsFree));
            memcpy(building.mUnknown148, ghost->mHeights, sizeof(ghost->mHeights));
            building.mTransform = ghost->mLocation;
            building.mTransform.SetZ(building.mTransform.GetZ() + 0.001f);
            DAT_008d2cb8.mPlacedBuildings.push_back(building);
        }
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void EERenderObject::FUN_00501dff(EEUnit *unit, RenderSimpleObject *object, RenderLists::SimpleMap &objects,
                                  RenderFrame &frame)
{
    GEPhysicalModel model;                          // nothing uses it
    GETransformation place(false);
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 id = unit->GetUnitID();
    EEUnitClassUpgrade *upgrade = unit->GetUpgrade();
    S32 size = unit->GetClass()->mField_194;
    bool hasShadow;

    object->mPosition.SetX((id % 3 - 1) * size * 0.125f + size * 0.5f + unit->mTileX);
    object->mPosition.SetY((id / 3 % 3 - 1) * size * 0.125f + unit->GetClass()->mField_194 * 0.5f + unit->mTileY);
    object->mPosition.SetZ(map->GetMeshZ(object->mPosition.GetX(), object->mPosition.GetY()));
    place.SetOrientationYPR(frame.mCameraYaw, 0.0f, 0.0f);
    place.SetPosition(object->mPosition);
    place.SetElement(3, 0, 0.0f);
    place.SetElement(3, 1, 0.0f);
    place.SetElement(3, 2, 0.0f);
    place.SetElement(3, 3, 1.0f);
    if (frame.mCountsSounds)
        DAT_009174e0.mUnknown4.FUN_00506249(unit);
    object->mHealth = (float)unit->mHitPoints / upgrade->mHitPoints;
    object->mUnknown38 = false;
    object->mGraphic = unit->FUN_006178fb();
    object->mGraphic->FUN_004d29bc();
    object->mScale = upgrade->mField_e8;
    object->mScale *= (S32)(unit->GetUnitID() % 11) * kScalePart + 1.0f;

    S32 x = unit->mTileX;
    S32 y = unit->mTileY;

    hasShadow = !FUN_00502200(map->GetTile(x - 1, y - 1));
    if (!hasShadow)
        hasShadow = !FUN_00502200(map->GetTile(x + 1, y + 1));
    if (!hasShadow) {
        object->mUnknown18 = 0.0f;
        object->mUnknown1c = 0.0f;
    } else {
        object->mUnknown18 = unit->GetClass()->mField_1f8;
        object->mUnknown1c = unit->GetClass()->mField_1fc;
    }
    if (unit == player->mUnknown9d8
        || (DAT_0091986c
            && (unit->mUnknown29
                || std::find(DAT_008d2a90.begin(), DAT_008d2a90.end(), unit->GetUnitID()) != DAT_008d2a90.end()))) {
        object->mUnknown14 = unit->GetClass()->mField_1f4;
        DAT_008d2cb8.mSelectedSimpleObjects.push_back(object);
    }
    object->mAnimation = 0;

    U32 frameCount = object->mGraphic->GetModel(object->mAnimation)->GetFrameCount();

    object->mFrame = 0;
    object->mNextFrame = object->mFrame;
    if (frameCount > 1) {
        object->mFrame++;

        S32 angle = (DAT_009128e8 + unit->GetUnitID() * 8) % 360 - 180;
        float fraction = (UMSin(angle * kRadiansPerDegree) + 1.0f) * 0.5f;

        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        object->mFrameFraction = fraction;
    } else {
        object->mFrameFraction = 0.0f;
    }
    objects.insert(RenderLists::SimpleMap::value_type(object->mGraphic->mTextures[object->mAnimation], object));
    EEUnitPicker::DAT_009125d8.FUN_0050f6e2(unit, place, object->mOpacity);
    DAT_008d2cb8.mSimpleShadows.insert(RenderLists::SimpleMap::value_type(object->mGraphic->mOtherTexture, object));
}

bool EERenderObject::FUN_00502200(RTSTile *tile)
{
    bool result = false;

    if (tile != NULL) {
        for (RTSTUnitList *unit = tile->mFirstUnit; unit != NULL && !result; unit = unit->mNext)
            result = ((EEUnit *)unit->mUnit)->GetClass()->mUnknown619;
    }
    return result;
}

void EERenderObject::FUN_00502224(EEDoppelganger *doppelganger, RenderSimpleObject *object, U32 &count,
                                  RenderLists::SimpleMap &objects, U32 most, S32 x, S32 y, RenderFrame &frame)
{
    GEPhysicalModel model;
    GETransformation place(false);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 id = doppelganger->mUnit->mUnitID;
    float scale = doppelganger->mUnit->mClass->mField_e8;
    S32 size = doppelganger->mUnit->mClass->mField_194;
    bool hasShadow;

    object->mPosition.SetX((id % 3 - 1) * size * 0.125f + size * 0.5f + x);
    object->mPosition.SetY((id / 3 % 3 - 1) * size * 0.125f + doppelganger->mUnit->mClass->mField_194 * 0.5f + y);
    object->mPosition.SetZ(map->GetMeshZ(object->mPosition.GetX(), object->mPosition.GetY()));
    place.SetOrientationYPR(frame.mCameraYaw, 0.0f, 0.0f);
    place.SetPosition(object->mPosition);
    place.SetElement(3, 0, 0.0f);
    place.SetElement(3, 1, 0.0f);
    place.SetElement(3, 2, 0.0f);
    place.SetElement(3, 3, 1.0f);

    U32 animation = doppelganger->FUN_00406a76();

    model.SetModel(doppelganger->FUN_00406a92()->GetModel(animation));
    model.SetFrame(0);
    model.SetLocationAndScale(place, scale);
    if (count < most && IsVisible(model, DAT_00919470, DAT_00919461)) {
        S32 hitPoints = ((EEPlayer *)doppelganger->FUN_005f3b59())
                            ->mUpgrades[doppelganger->mUnit->mClass->mIndex]->mHitPoints;

        object->mScale = scale;
        object->mHealth = (float)doppelganger->FUN_00406aaf() / hitPoints;
        object->mUnknown38 = true;
        object->mOpacity = 1.0f;
        object->mScale = ((S32)(doppelganger->mUnit->mUnitID % 11) * kScalePart + 1.0f) * scale;
        object->mGraphic = doppelganger->FUN_00406a92();
        object->mGraphic->FUN_004d29bc();
        hasShadow = !FUN_00502200(map->GetTile(x - 1, y - 1));
        if (!hasShadow)
            hasShadow = !FUN_00502200(map->GetTile(x + 1, y + 1));
        if (!hasShadow) {
            object->mUnknown18 = 0.0f;
            object->mUnknown1c = 0.0f;
        } else {
            object->mUnknown18 = doppelganger->mUnit->mClass->mField_1f8;
            object->mUnknown1c = doppelganger->mUnit->mClass->mField_1fc;
        }
        object->mAnimation = doppelganger->FUN_00406a76();
        object->mFrame = doppelganger->FUN_00406a8e();
        object->mNextFrame = object->mFrame;
        if (object->mFrame + 1 < object->mGraphic->GetModel(object->mAnimation)->GetFrameCount()) {
            object->mFrame++;

            S32 angle = (DAT_009128e8 + doppelganger->mUnit->mUnitID * 8) % 360 - 180;
            float fraction = (UMSin(angle * kRadiansPerDegree) + 1.0f) * 0.5f;

            if (fraction < 0.0f)
                fraction = 0.0f;
            else if (fraction > 1.0f)
                fraction = 1.0f;
            object->mFrameFraction = fraction;
        } else {
            object->mFrameFraction = 0.0f;
        }
        if (frame.mCountsSounds)
            DAT_009174e0.mUnknown4.FUN_00506249(doppelganger->mUnit);
        objects.insert(RenderLists::SimpleMap::value_type(object->mGraphic->mTextures[0], object));
        EEUnitPicker::DAT_009125d8.FUN_0050f6e2(doppelganger->mUnit, place, object->mOpacity);
        DAT_008d2cb8.mSimpleShadows.insert(
            RenderLists::SimpleMap::value_type(object->mGraphic->mOtherTexture, object));
        count++;
    }
}

void EERenderObject::FUN_00503a7f()
{
    static U32 sLastTime = TMGetTime();
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00919428);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 now = TMGetTime();
    U32 passed = now - sLastTime;

    if (!DAT_009128cb) {
        FUN_0050130d();
        map->GetTerrainMesh().UpdateVisibleTerrain(EEWorld::DAT_00918300.mUnknown1c, viewport, 2, 1, 3, DAT_00919461);
        FUN_005049d6();
        DAT_00919794->Light(map->GetTerrainMesh(), DAT_00919428);
    }
    if (!DAT_009128cb || passed >= 100) {
        DAT_00919794->TransformToCamera(map->GetTerrainMesh(), viewport, passed * 0.001f, DAT_009128cb, DAT_00919461);
        sLastTime = now;
    }
    DAT_009128cb = true;
}

void EERenderObject::FUN_005042fe()
{
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    U32 i;

    if (!DAT_009128c8)
        return;
    EEWorld::DAT_00918300.mLock->ReadLock();
    for (i = 0; i < kEffectListCount; i++) {
        for (list = DAT_008d2c78[i].begin(); list != DAT_008d2c78[i].end(); ++list) {
            for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
                (*effect)->FUN_004fcad3();
        }
        DAT_008d2c78[i].clear();
    }
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    FUN_00500ce6(DAT_008d2cb8.mSimpleEntries, DAT_008d2cb8.mSimpleCount);
    FUN_00500d10(DAT_008d2cb8.mUnitEntries, DAT_008d2cb8.mUnitCount);
    DAT_008d2cb8.mSimpleObjects.clear();
    DAT_008d2cb8.mUnits.clear();
    DAT_008d2cb8.mTransparentSimpleObjects.clear();
    DAT_008d2cb8.mTransparentUnits.clear();
    DAT_008d2cb8.mSimpleShadows.clear();
    DAT_008d2cb8.mUnitShadows.clear();
    DAT_008d2cb8.mSelectedSimpleObjects.clear();
    DAT_008d2cb8.mSelectedUnits.clear();
    DAT_008d2cb8.mUnitCount = 0;
    DAT_008d2cb8.mSimpleCount = 0;
    FUN_00500db2();
    DAT_009128c4->Dereference();
    EEUnitPicker::DAT_009125d8.FUN_0050f663();
    DAT_009128c8 = false;
}

void EERenderObject::FUN_00504442(U32 milliseconds)
{
    DAT_008a7f6c = DAT_008a7f68;
    DAT_009128dc = 0.0f;
    DAT_009128d4 = 0;
    if (milliseconds == 0)
        DAT_009128d8 = FLT_MAX;
    else
        DAT_009128d8 = 1.0f / milliseconds;
}

void EERenderObject::FUN_0050448b(U32 milliseconds)
{
    DAT_008a7f6c = DAT_008a7f68;
    DAT_009128dc = 0.0f;
    DAT_009128d4 = 1;
    if (milliseconds == 0)
        DAT_009128d8 = FLT_MAX;
    else
        DAT_009128d8 = 1.0f / milliseconds;
}

// (our name)
inline void PlaceAt(GETransformation &place, S32 x, S32 y, float half)
{
    place.SetX(x + half);
    place.SetY(y + half);
}

bool EERenderObject::FUN_005044d7(EEUnit *unit, float &opacity)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    bool isTransparent;

    opacity = 1.0f;
    isTransparent = false;
    U32 transparency = DAT_00912540.mTransparency;

    if (transparency == 1 && (unit->mClass->mField_3ae || (unit->mFlags & 0x10) == 0x10) && unit->FUN_0061648e()) {
        isTransparent = true;
        opacity = kTransparentOpacity;
    } else if (transparency == 2 && unit->mClass->mField_3ae) {
        isTransparent = true;
        opacity = kTransparentOpacity;
    } else if (complexUnit != NULL) {
        if (complexUnit->GetState() != kStateUnitRotting) {
            if (complexUnit->mUnknown339 && !DAT_0091986c) {
                float value = complexUnit->mUnknown218;

                opacity = value;
                if (value < 1.0f)
                    isTransparent = true;
                if (EEWorld::DAT_00918300.GetOwnPlayer() != complexUnit->GetPlayer()
                    && complexUnit->GetPlayer()->mIsEnemy[EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber] != 0
                    && !((EEPlayer *)EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer])->mUnknown467) {
                    value = (value - kCloakedOpacity) / DAT_009128c0 * kCloakedOpacity;
                    opacity = value;
                    if (value < 0.0f)
                        opacity = 0.0f;
                    else if (value > kCloakedOpacity)
                        opacity = kCloakedOpacity;
                }
            } else {
                opacity = 1.0f;
            }
        } else {
            S32 time = unit->mClass->mField_1a8;

            if (time != 0)
                opacity = (float)unit->mComplexUnit->mRottingAwayTime / time;
            else
                opacity = 0.0f;
        }
    }
    if (unit->mClass->Slot54() && !EEWorld::DAT_00918300.mUnknownba0 && !DAT_00919461) {
        GE3DPoint center;
        GE3DPoint seen;
        S32 frame;
        float scale;
        GEModel *model;
        float part = 1.0f / (DAT_00919470.GetRearClippingDistance() - DAT_00919470.GetFrontClippingDistance());
        float top = part * kTopPart;

        if (complexUnit != NULL) {
            model = unit->FUN_006178fb()->GetModel(complexUnit->mAnimation);
            scale = complexUnit->mModel.GetScale();
            frame = complexUnit->mModel.GetFrame();
            complexUnit->mModel.GetLocation().Apply(model->GetCenterPoint(), center);
        } else {
            GETransformation place;

            PlaceAt(place, unit->mTileX, unit->mTileY, 0.5f);
            place.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(place.GetX(), place.GetY()));
            model = unit->FUN_006178fb()->GetModel(0);
            frame = 0;
            scale = unit->mUpgrade->mField_e8;
            place.Apply(model->GetCenterPoint(), center);
        }
        DAT_00919470.GetCameraInverse().Apply(center, seen);

        float distance = (seen.GetY() - model->GetBoundingRadius(frame) * scale
                          - DAT_00919470.GetFrontClippingDistance()) * part;

        if (distance < top) {
            distance /= top;
            isTransparent = true;
            if (distance < 0.0f)
                distance = 0.0f;
            if (distance < opacity)
                opacity = distance;
        }
    }
    return isTransparent;
}

void EERenderObject::FUN_005047b2()
{
    U32 screen = DAT_00919428;
    GEColor color(DAT_008d2a80.GetRed() * DAT_008a7f68, DAT_008d2a80.GetGreen() * DAT_008a7f68,
                  DAT_008d2a80.GetBlue() * DAT_008a7f68);

    if (!DAT_00919461) {
        DAT_00919794->SetFog(1, screen);
        DAT_00919794->SetFogColor(color, screen);
        DAT_00919794->SetFogRange(DAT_00919470.GetRearClippingDistance() - (kFogStartPerStep * DAT_009193c0 + kFogStart),
                                  DAT_00919470.GetRearClippingDistance(), screen);
        DAT_00919794->SetFogType(1, screen);
    } else {
        DAT_00919794->SetFog(0, screen);
    }
}

void EERenderObject::FUN_0050486a()
{
    DAT_00919794->SetFog(0, DAT_00919428);
}

void EERenderObject::FUN_00504881()
{
    U32 screen = DAT_00919428;

    DAT_00919794->SetAmbientIntensity(0.0f, screen);
    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(0, screen);
}

void EERenderObject::FUN_005048bf()
{
    U32 screen = DAT_00919428;

    DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitColor, screen);
    DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
}

void EERenderObject::FUN_00504915()
{
    U32 screen = DAT_00919428;

    DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitOtherColor, screen);
    DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
}

void EERenderObject::FUN_0050496b()
{
    U32 screen = DAT_00919428;

    DAT_00919794->SetAmbientColor(GEColor(1.0f, 1.0f, 1.0f), screen);
    DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
}

void EERenderObject::FUN_005049d6()
{
    U32 screen = DAT_00919428;

    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
    DAT_00919794->SetAmbientColor(DAT_00912540.mTerrainAmbientColor, screen);
    DAT_00919794->SetAmbientIntensity(DAT_00912540.mTerrainAmbientIntensity * DAT_008a7f68, screen);
    DAT_008d29f8.SetColor(DAT_00912540.mTerrainSunColor);
    DAT_008d29f8.SetIntensity(DAT_00912540.mTerrainSunIntensity * DAT_008a7f68);
    DAT_008d29f8.SetDirection(DAT_008d2a70);
    DAT_00919794->AddLight(DAT_008d29f8, screen, DAT_008d29f0);
}

void EERenderObject::FUN_00504a81()
{
    U32 screen = DAT_00919428;
    GEVector direction(DAT_008d2a70);

    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
    if (DAT_00919462) {
        direction.SetZ(DAT_008d2a70.GetZ() * kHighSunFactor);
        direction.Normalize();
        DAT_00919794->SetAmbientColor(DAT_00912540.mAmbientColor, screen);
        DAT_00919794->SetAmbientIntensity(DAT_00912540.mAmbientIntensity * DAT_008a7f68 * kHighAmbientFactor, screen);
        DAT_008d29f8.SetColor(DAT_00912540.mSunColor);
        DAT_008d29f8.SetIntensity(DAT_00912540.mSunIntensity * DAT_008a7f68);
        DAT_008d29f8.SetDirection(direction);
        DAT_00919794->AddLight(DAT_008d29f8, screen, DAT_008d29f0);
    } else {
        DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitColor, screen);
        DAT_00919794->SetAmbientIntensity(kHighAmbientFactor, screen);
    }
}

void EERenderObject::FUN_00504ba4()
{
    U32 screen = DAT_00919428;

    DAT_00919794->RemoveAllLights(screen);
    DAT_00919794->SetLighting(1, screen);
    if (DAT_00919462) {
        DAT_00919794->SetAmbientColor(DAT_00912540.mAmbientColor, screen);
        DAT_00919794->SetAmbientIntensity(DAT_00912540.mAmbientIntensity * DAT_008a7f68, screen);
        DAT_008d29f8.SetColor(DAT_00912540.mSunColor);
        DAT_008d29f8.SetIntensity(DAT_00912540.mSunIntensity * DAT_008a7f68);
        DAT_008d29f8.SetDirection(DAT_008d2a70);
        DAT_00919794->AddLight(DAT_008d29f8, screen, DAT_008d29f0);
    } else {
        DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitColor, screen);
        DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    }
}

void EERenderObject::FUN_00504c8b()
{
    U32 screen = DAT_00919428;

    if (DAT_00919462) {
        DAT_00919794->SetAmbientIntensity(DAT_00912540.mAmbientIntensity * DAT_008a7f68, screen);
        DAT_008d29f8.SetIntensity(DAT_00912540.mSunIntensity * DAT_008a7f68);
        DAT_00919794->UpdateLight(DAT_008d29f0, DAT_008d29f8, screen);
    } else {
        DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitColor, screen);
        DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    }
}

void EERenderObject::FUN_00504d17()
{
    U32 screen = DAT_00919428;

    if (DAT_00919462) {
        DAT_00919794->SetAmbientIntensity(DAT_00912540.mAmbientIntensity * DAT_008a7f68 * 0.5f, screen);
        DAT_008d29f8.SetIntensity(DAT_00912540.mSunIntensity * DAT_008a7f68 * 0.5f);
        DAT_00919794->UpdateLight(DAT_008d29f0, DAT_008d29f8, screen);
    } else {
        DAT_00919794->SetAmbientColor(DAT_00912540.mUnlitHalfColor, screen);
        DAT_00919794->SetAmbientIntensity(DAT_008a7f68, screen);
    }
}

void EERenderObject::FUN_00504daf()
{
    gGraphicsThread->FUN_005103c5();
    gGraphicsThread->FUN_00510479(DAT_00943318);
    gGraphicsThread->FUN_00510479(DAT_00943314);
    gGraphicsThread->FUN_00510479(DAT_00943310);
    gGraphicsThread->FUN_00510479(DAT_0094330c);
    gGraphicsThread->FUN_00510479(DAT_00943308);
    gGraphicsThread->FUN_00510479(DAT_00943304);
}

void EERenderObject::FUN_00504e21()
{
    gGraphicsThread->FUN_005103c5();
    gGraphicsThread->FUN_00510479(DAT_00943318);
    gGraphicsThread->FUN_00510479(DAT_00943314);
    gGraphicsThread->FUN_00510479(DAT_00943310);
    gGraphicsThread->FUN_00510479(DAT_0094330c);
    gGraphicsThread->FUN_00510479(DAT_00943308);
}

RenderLists::RenderLists()
{
    mUnitCount = 0;
    mSimpleCount = 0;
}

RenderLight::RenderLight()
{
    mUnknown8c = false;
    mUnknown70 = 0.0f;
    mUnknown80 = 1.25e-6f;
    mHasTimeChanged = true;
    mTransparency = 1;
    mTimeOfDay = 0.0f;
    mUnknown78 = 0.0f;
    mUnknown7c = 0.0f;
    mCameraYaw = 0.0f;
}
