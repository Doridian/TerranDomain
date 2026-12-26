#include "EEAreaEffect.h"

#include "../lle/GE2DPoint.h"
#include "../lle/UFloat.h"
#include "DbRows.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"

#include <math.h>

#define OOS "OUT OF SYNCH DUMP:  "

// (our name)
static inline S32 Bits(float value)
{
    return *(S32 *)&value;
}

EEAreaEffect::EEAreaEffect(EEAreaEffectTemplate *areaEffect) : mLocation(0.0f, 0.0f), mTemplate(areaEffect)
{
    mTemplate->Reference();
    mUnit = NULL;
    mPlayer = 0;
    FUN_006649a0(false);
}

EEAreaEffect::~EEAreaEffect()
{
    mTemplate->Dereference();
    if (mUnit != NULL)
        mUnit->FUN_004fcad3();
    FUN_006649af();
}

bool EEAreaEffect::FUN_006648a8(S32 player, EEComplexUnit *unit, const GE2DPoint &at)
{
    return mTemplate->FUN_00664b52(player, unit, at, FUN_0066409a());
}

// only to be seen
void EEAreaEffect::FUN_006648cc(EEUnit *unit)
{
    if (mTemplate->mEffect != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mTemplate->mEffect, 0, 0, 0, 0);
}

void EEAreaEffect::FUN_006648ef(FILE *file)
{
    fprintf(file, OOS "Area Effect Position Location X: %6.6f\n", mLocation.GetX());
    fprintf(file, OOS "Area Effect Position Location Y: %6.6f\n", mLocation.GetY());
    fprintf(file, OOS "Area Effect Owning Unit ID #%08x\n", mUnit != NULL ? mUnit->mUnitID : -1);
    fprintf(file, OOS "Area Effect Player Number %d\n", mPlayer);
}

S32 EEAreaEffect::FUN_0066494e()
{
    float part = mLocation.GetX();
    S32 sum = *(S32 *)&part;
    part = mLocation.GetY();
    sum += *(S32 *)&part;
    sum += (mUnit != NULL ? mUnit->mUnitID : 0) + mPlayer;
    return sum;
}

float EEAreaEffect::FUN_0066497b()
{
    float scale = FUN_0066409a();
    float reach;
    reach = mTemplate->GetReach();
    reach *= scale;
    return reach;
}

void EEAreaEffect::FUN_0066498f(EEComplexUnit *unit)
{
    mUnit = unit;
    if (mUnit != NULL)
        mUnit->Reference();
}

void EEAreaEffect::FUN_006649a0(bool used)
{
    mTemplate->FUN_00664d93(used);
}

void EEAreaEffect::FUN_006649af()
{
    mTemplate->FUN_00664dc6();
}

EEAreaEffectTemplate::EEAreaEffectTemplate() : mShape(1), mRadius(1.0f), mKind(0)
{
    mColor.SetRed(1.0f);
    mRelation = 2;
    mUnitSet = -1;
    mEffect = NULL;
    mField_80 = NULL;
    mGraphic = NULL;
    mField_88 = -1;
    mField_8c = -1;
    mField_90 = -1;
    mField_94 = -1;
    mField_98 = -1;
    mColor.SetGreen(1.0f);
    mColor.SetBlue(1.0f);
    mOpacity = 0.15f;
    mRed = -1.0f;
    mGreen = -1.0f;
    mBlue = -1.0f;
    mField_ac = -1.0f;
    mField_b0 = -1.0f;
    mField_b4 = false;
    mField_b5 = false;
    mField_b6 = false;
    mField_b7 = false;
    mField_b8 = false;
}

EEAreaEffectTemplate::~EEAreaEffectTemplate()
{
    if (mEffect != NULL)
        mEffect->Dereference();
    if (mField_80 != NULL)
        mField_80->Dereference();
}

bool EEAreaEffectTemplate::FUN_00664a89(S32 player, S32 other)
{
    bool result = false;
    EEPlayer *own = EEWorld::DAT_00918300.GetPlayer(player);
    EEPlayer *others = EEWorld::DAT_00918300.GetPlayer(other);
    bool isFriend = own->FUN_00513b62(others);

    if (mRelation == 4 || (mRelation == 1 && player == other) || (mRelation == 2 && isFriend)
        || (mRelation == 3 && others != own && own->mIsEnemy[others->mPlayerNumber]))
        result = true;
    return result;
}

bool EEAreaEffectTemplate::FUN_00664af7(S32 other, S32 player)
{
    bool result = false;
    EEPlayer *others = EEWorld::DAT_00918300.GetPlayer(other);
    EEPlayer *own = EEWorld::DAT_00918300.GetPlayer(player);
    bool isFriend = own == others || !others->mIsEnemy[own->mPlayerNumber];

    if ((mRelation == 1 && other != player) || (mRelation == 2 && !isFriend) || (mRelation == 3 && isFriend))
        result = true;
    return result;
}

bool EEAreaEffectTemplate::FUN_00664b52(S32 player, EEComplexUnit *unit, const GE2DPoint &at, float scale)
{
    GE2DPoint point;
    S32 other = unit->GetPlayer()->mPlayerNumber;
    bool result = false;

    if (DAT_00917570.FUN_004a7618(unit->GetClass()->GetIndex(), mUnitSet) && FUN_00664a89(player, other)
        && unit->GetUnknown340()) {
        GE3DPoint location = unit->GetLocation().GetPosition();
        point.SetX(location.GetX());
        point.SetY(location.GetY());
        if (FUN_00664be9(point, at, scale))
            result = true;
    }
    return result;
}

bool EEAreaEffectTemplate::FUN_00664be9(const GE2DPoint &point, const GE2DPoint &at, float scale)
{
    float reach = scale * mRadius;
    bool result = false;

    if (mShape == 1) {
        float x = fabs(point.GetX() - at.GetX());
        float y = fabs(point.GetY() - at.GetY());
        if (x <= reach && y <= reach)
            result = true;
    } else if (mShape == 2) {
        if (at.DistanceTo(point) <= reach)
            result = true;
    }
    return result;
}

bool EEAreaEffectTemplate::FUN_00664c71(const DbAreaEffectRow &row)
{
    mKind = row.kind;
    mIndex = row.index;
    mRadius = row.radius;
    mShape = row.shape;
    mRelation = row.relation;
    mUnitSet = row.unitSet;
    if (row.field_74 > 0) {
        mEffect = EEGraphicEffect::FUN_00404c83(row.field_74);
        if (mEffect != NULL)
            mEffect->Reference();
    }
    if (row.field_80 > 0) {
        mField_80 = EEGraphicEffect::FUN_00404c83(row.field_80);
        if (mField_80 != NULL)
            mField_80->Reference();
    }
    if (row.graphic > 0)
        mGraphic = EEGraphicObject::FUN_00406a4f(row.graphic);
    else
        mGraphic = NULL;
    mField_88 = row.field_88;
    mField_8c = row.field_8c;
    mField_90 = row.field_90;
    mField_94 = row.field_94;
    mField_98 = row.field_98;
    mRed = row.red;
    mGreen = row.green;
    mBlue = row.blue;
    mField_ac = row.field_ac;
    mField_b0 = row.field_b0;
    mField_b4 = row.field_b4;
    mField_b5 = row.field_b5;
    mField_b6 = row.field_b6;
    mField_b7 = row.field_b7;
    mField_b8 = row.field_b8;
    mColor.SetRed(mRed);
    mColor.SetGreen(mGreen);
    mColor.SetBlue(mBlue);
    mOpacity = mField_ac;
    return true;
}

void EEAreaEffectTemplate::FUN_00664d93(bool used)
{
    if (mEffect != NULL)
        mEffect->FUN_004d15a2(used);
    if (mField_80 != NULL)
        mField_80->FUN_004d15a2(used);
    if (mGraphic != NULL)
        mGraphic->FUN_004d29bc();
}

void EEAreaEffectTemplate::FUN_00664dc6()
{
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
    if (mField_80 != NULL)
        mField_80->FUN_004d164b();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}
