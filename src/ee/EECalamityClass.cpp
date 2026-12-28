#include "EECalamityClass.h"

#include "../lle/GE3DPoint.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "DbRows.h"
#include "EEAEManager.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionManager.h"
#include "EEMap.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUnitPicker.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"
#include "RTSTile.h"

EECalamityClass::EECalamityClass() : mDuration(0.0f), mUnitStatus(0)
{
}

EECalamityClass::~EECalamityClass()
{
}

void EECalamityClass::FUN_004a87b0(const DbCalamityRow &row)
{
    mClassEnum = row.classType;
    mDuration = (float)row.field_8c;
    mField_e0 = row.field_e0;
    mPower = row.field_dc;
    mRange = URound(row.field_78);
    mField_d1 = row.field_d1;
    mField_e8 = row.field_e8;
    mNameString = row.nameString;
    mIndex = row.index;
}

S32 EECalamityClass::FUN_004a8815(EECalamity *calamity, float milliseconds, S32 contagion)
{
    S32 result = 0;
    float time = calamity->mTimeAlive;
    time += milliseconds;
    if (contagion != -1) {
        EEContagionHelper *helper = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(contagion);
        if (helper != NULL)
            helper->FUN_004af208(milliseconds);
    }
    calamity->mTimeAlive = time;
    if (time >= mDuration)
        result = kCalamityIsOver;
    return result;
}

static inline float Clamp(float value, float low, float high)
{
    if (high < value)
        return high;
    if (low > value)
        return low;
    return value;
}

void EECalamityClass::FUN_004a8874(EECalamity *calamity, EESoundObject *sound, float volume, float reach, bool isFirst)
{
    GE3DPoint location;
    location = calamity->mTargetLocation;
    SESMInstanceNode *playing = isFirst ? calamity->mSound : calamity->mSound2;
    float loudness;
    float pan;
    float pitch;

    if (playing != NULL) {
        FUN_0062ecd1(sound->mField_7c, location, &loudness, &pan, &pitch, reach);
        if (volume != -1.0f)
            loudness = Clamp(volume, 0.0f, 1.0f);
        gSoundManager->SetSoundParameters(playing, loudness, pan, pitch);
    }
}

S32 EECalamityClass::FUN_004a8922(EEUnit *target, S32 x, S32 y, bool isCasting)
{
    GE3DPoint location;
    return FUN_004a8952(NULL, location, x, y, isCasting, target);
}

S32 EECalamityClass::FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting,
                                  EEUnit *target)
{
    S32 player = 0;
    S32 result = 1;

    if (unit != NULL)
        player = EEWorld::DAT_00918300.FUN_0053b85e(unit->mPlayer);
    if (isCasting
        && (player == 0 || (unit != NULL && unit->mHitPoints > 0 && unit->GetPower() >= FUN_004a8a22()))) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

        if (tile != NULL && (unit == NULL || tile->FUN_00404a8a(unit->mPlayer))) {
            if (mField_d1 && DAT_00917548.FUN_00663cba(kAreaEffectCalamityImmunity, x, y, player))
                result = 2;
            else
                result = 0;
        }
    }
    return result;
}

EECalamity *EEGlobalCalamityClass::FUN_004a943a(EEComplexUnit *originatingUnit)
{
    EECalamity *calamity = new EECalamity(this, originatingUnit);
    Slot24(calamity);
    return calamity;
}

EECalamity *EELocationCalamityClass::FUN_004afb29(const GE3DPoint &location, EEComplexUnit *originatingUnit)
{
    EECalamity *calamity = new EECalamity(this, originatingUnit);
    calamity->mTargetLocation = location;
    Slot24(calamity);
    return calamity;
}

S32 EELocationCalamityClass::FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting,
                                          EEUnit *target)
{
    S32 result = EECalamityClass::FUN_004a8952(unit, location, x, y, isCasting, target);

    if (result == 0 && !Slot4c(unit, x, y))
        result = 1;
    return result;
}

EECalamity *EEUnitCalamityClass::FUN_004afca6(EEUnit *target, EEComplexUnit *originatingUnit)
{
    EECalamity *calamity = new EECalamity(this, originatingUnit);
    calamity->FUN_004a8577((EEComplexUnit *)target);
    calamity->mTargetLocation = GE3DPoint((float)target->mTileX, (float)target->GetTileY(), 0.0f);
    Slot24(calamity);
    return calamity;
}

S32 EEUnitCalamityClass::FUN_004a8a26(const GE3DPoint &, S32, S32, bool)
{
    S32 result = -1;
    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->GetLocation(), 0);

    if (unit != NULL) {
        result = unit->mUnitID;
        unit->FUN_004fcad3();
    }
    return result;
}

S32 EEUnitCalamityClass::FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting,
                                      EEUnit *target)
{
    S32 id = -1;
    S32 result = EECalamityClass::FUN_004a8952(unit, location, x, y, isCasting, target);

    if (result == 0) {
        if (target != NULL)
            id = target->mUnitID;
        result = 1;
        target = EEWorld::DAT_00918300.GetUnit(id);
        if (target != NULL && Slot4c(unit, target))
            result = 0;
    }
    return result;
}

// (in the original it's in EECCLeprosy's file)
void EELocationCalamityClass::FUN_004ab59a(EECalamity *calamity, GE3DPoint &location)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;
    if (source != NULL) {
        const GETransformation &transformation = source->mComplexUnit->GetLocation();
        location.SetX(transformation.GetX());
        location.SetY(transformation.GetY());
        location.SetZ(transformation.GetZ());
    } else
        location = calamity->mTargetLocation;
}

void EECalamityClass::FUN_00474e82(EECalamity *calamity, float milliseconds)
{
}

EEUnit *FUN_004a9492(EECalamity *calamity, U32 unitClass, const GETransformation &location, S32 player)
{
    EEUnit *unit = NULL;
    U32 owner = calamity->mPlayerNumber;
    if (player != -1)
        owner = player;
    EEUnitClass *unitClassOf = EEUnitClass::FUN_005e7c16(unitClass);
    if (unitClassOf != NULL)
        unit = unitClassOf->FUN_0061eb9d(location, owner, false, NULL);
    return unit;
}
