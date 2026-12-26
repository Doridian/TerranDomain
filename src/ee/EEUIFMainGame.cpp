// The main form: the pointer over the world, what starts its modes, and the bars of a cutscene
#include "EEUIFMainGame.h"

#include "../lle/FSFile.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESoundManager.h"
#include "../lle/TSLocks.h"
#include "../lle/UIBackground.h"
#include "../lle/UIControl.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEABuild.h"
#include "EEACalamity.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EECCVolcano.h"
#include "EEGhostUnit.h"
#include "EEGraphicObject.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUCBasicPriest.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

// Less is inline in the original than in ours (docs/GAMECODE.md)
#define LESS_INLINING EEWorld::DAT_00918300.mUnknown9c0.size()

const U32 kSoundPlacing = 0x207;            // (our names)
const U32 kSoundCannot = 0x208;
const S32 kStringCannotBuild = 0x273a;
const S32 kVolcanoTechnology = 1017;        // its place is shown as a building's

const U32 kEpochLabel = 25;                 // the form's controls (our names)
const U32 kCommandUnitsControl = 29;
const U32 kCancelButton = 244;

// Whether units with some of the flags can go into one with others
bool FUN_0062a7b6(U32 selected, U32 flags)
{
    return ((flags & 0x80) == 0x80 && (selected & 0x400) == 0x400)
        || ((flags & 0x100) == 0x100 && (selected & 0x800) == 0x800)
        || ((flags & 0x200) == 0x200 && (selected & 0x1000) == 0x1000)
        || ((flags & 0x4000) == 0x4000 && (selected & 0x2000) == 0x2000);
}

void EEUIFMainGame::FUN_0064df0a(const GE2DPoint &point, S32 direction)
{
    mBuild->FUN_004018c7(point, direction);
}

void EEUIFMainGame::FUN_0064df20(const GE2DPoint &start, const GE2DPoint &end)
{
    mBuild->FUN_00401934(start, end);
}

void EEUIFMainGame::FUN_0064e0a8(const UWideString &epoch)
{
    UITextLabel *label = (UITextLabel *)GetControl(kEpochLabel);

    if (label != NULL)
        label->SetText(epoch);
}

void EEUIFMainGame::FUN_0064ea61()
{
    for (U32 id = 103; id < 125; id++) {
        if (id != 100 && id != 107 && id != 111 && id != 112 && id != 113)
            GetBackgroundByID(id)->SetVisibility(true);
    }
    GetBackgroundByID(101)->SetVisibility(true);
    GetBackgroundByID(144)->SetVisibility(true);
    GetBackgroundByID(143)->SetVisibility(true);
    GetBackgroundByID(145)->SetVisibility(true);
    for (S32 group = 0; group < 2; group++)
        GetEntityGroup(group)->Enable();
    GetManager()->RedrawAll();
}

S32 EEUIFMainGame::FUN_0064eb64(EEUnit *unit, U32 flags, bool)
{
    S32 pointer = kPointerUsual;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    EESelectedGroup *selection = player->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();
    bool isArmed = false;
    bool canAttack = false;
    bool isTargetArmed = false;

    for (U32 i = 0; i < count; i++) {
        EEUnit *attacker = selection->FUN_0055d81b(i);

        if (attacker->mClass->mUnknown4dc == 0x10 && attacker->mUpgrade->mAttack > 0.0f) {
            if (unit->mUpgrade->mAttack > 0.0f)
                isTargetArmed = true;
            isArmed = true;
            if (!canAttack)
                canAttack = attacker->mComplexUnit->mUnknown340;
        }
    }
    if (isArmed && owner != player && player->mIsEnemy[owner->mPlayerNumber] != 0 && flags != 0 && flags != 8) {
        if (canAttack)
            pointer = kPointerAttack;
        else
            pointer = isTargetArmed ? kPointerCantAttack : kPointerUsual;
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064ec5f(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    S32 pointer = kPointerUsual;
    EESelectedGroup *selection = player->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        EEComplexUnit *carrier = selection->FUN_005f65b7(1);

        if (carrier->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))
            pointer = kPointerLoad;
        else if (owner == player) {
            if ((flags == 0x10 || unit->mClass->mIndex == 67 || unit->mClass->mIndex == kUnitAirport
                 || unit->mClass->mUnknown61e)
                && (isHidden || (unit->mHitPoints > 0 && unit->mHitPoints < unit->mUpgrade->GetHitPoints())))
                pointer = kPointerRepair;
            else if (FUN_0062a7b6(selected, flags) && unit->mLink != NULL && unit->mComplexUnit->mUnknown340) {
                if (unit->mClass->mClassType == kClassFortress && unit->mHitPoints != unit->mUpgrade->GetHitPoints())
                    pointer = kPointerRepair;
                else
                    pointer = kPointerGarrison;
            }
        } else if (player->mIsEnemy[owner->mPlayerNumber] != 0 && unit->mHitPoints > 0) {
            for (U32 i = 0; i < count; i++) {
                EEUnit *attacker = selection->FUN_0055d81b(i);

                if (attacker->mClass->mUnknown4dc & 1) {
                    if (attacker->GetComplexUnit()->FUN_004c02a3(unit->GetClass()))
                        pointer = kPointerAttack;
                    break;
                }
            }
        }
    }
    return pointer;
}

// The pointer for an enemy: whether one of the selected units can do damage to it, and is far enough away
static inline float GetMinRange(EEUnitClass *c) { return c->GetMinRange(); }
static S32 FUN_0064ee0f(EEUnit *unit, U32 flags, bool isHidden)
{
    S32 pointer = kPointerUsual;
    GE3DPoint center;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    GE3DPoint from;
    GE3DPoint location;
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();
    bool canAttack = false;
    bool isArmed = false;
    bool isFarEnough = false;

    if (flags == 8 || (!isHidden && unit->mHitPoints <= 0))
        return pointer;
    if (unit->mComplexUnit != NULL && unit->FUN_006178fb()->mModel != NULL) {
        center = unit->FUN_006178fb()->mAttackPoint;
        center.SetX(center.GetX() * upgrade->mField_e8);
        center.SetY(center.GetY() * upgrade->mField_e8);
        center.SetZ(center.GetZ() * upgrade->mField_e8);
        unit->mComplexUnit->mModel.GetLocation().Apply(center, location);
    } else {
        location.SetX(unit->mTileX + 0.5f);
        location.SetY(unit->mTileY + 0.5f);
        location.SetZ(unit->mTile->mHeight);
    }
    for (U32 i = 0; i < count && !(canAttack && isFarEnough); i++) {
        EEUnit *attacker = selection->FUN_0055d81b(i);

        if (attacker->mLink == NULL || attacker->mComplexUnit->FUN_0042e347() != 0) {
            if (attacker->mClass->mIndex == kUnitAirport || attacker->mClass->mIndex == 126
                || attacker->mClass->mIndex == 127) {
                U32 passengerCount = attacker->mComplexUnit->FUN_0042e347();

                for (U32 j = 0; j < passengerCount; j++) {
                    EEComplexUnit *passenger = attacker->mComplexUnit->GetPassenger(j);

                    if (passenger->FUN_004c02a3(unit->mClass)) {
                        canAttack = true;
                        if (passenger->mUpgrade->mAttack > 0.0f)
                            isArmed = true;
                        passenger->mModel.GetLocation().GetPosition(from);
                        if (!(from.DistanceToSquared(location)
                              < GetMinRange(passenger->mClass) * GetMinRange(passenger->mClass)))
                            isFarEnough = true;
                    }
                }
            }
        } else if (attacker->mComplexUnit->FUN_004c02a3(unit->mClass)) {
            canAttack = true;
            if (attacker->mUpgrade->mAttack > 0.0f)
                isArmed = true;
            if (attacker->mComplexUnit != NULL) {
                attacker->mComplexUnit->mModel.GetLocation().GetPosition(from);
                if (!(from.DistanceToSquared(location)
                      < GetMinRange(attacker->mClass) * GetMinRange(attacker->mClass)))
                    isFarEnough = true;
            }
        }
    }
    if (canAttack)
        pointer = isFarEnough ? kPointerAttack : kPointerTooClose;
    else if (isArmed == true)
        pointer = kPointerCantAttack;
    else
        pointer = kPointerUsual;
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f128(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEPlayer *owner = unit->GetPlayer();
    S32 pointer = kPointerUsual;

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        if (owner == player) {
            if (FUN_0062a7b6(selected, flags) && unit->mLink != NULL && unit->mComplexUnit->mUnknown340)
                pointer = kPointerGarrison;
            else if (flags == 0x20)
                pointer = kPointer20;
        } else if (player->mIsEnemy[owner->mPlayerNumber] != 0) {
            pointer = FUN_0064ee0f(unit, flags, isHidden);
            if (pointer == kPointerAttack && isHidden && (selected & 0x8000) == 0x8000)
                pointer = kPointerAttackGround;
        }
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f1e0(EEUnit *unit, U32, bool)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    S32 pointer = kPointerUsual;

    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
        EEComplexUnit *carrier = selection->FUN_005f65b7(0x40);

        if (carrier->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))
            pointer = kPointerLoad;
    }
    return pointer;
}

S32 EEUIFMainGame::FUN_0064f232(EEUnit *unit, U32 flags, U32 selected, bool isHidden)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEComplexUnit *target = unit->mComplexUnit;
    EEComplexUnit *priest = player->mPredictedSelection->FUN_004039d7();
    EEUCBasicPriest *priestClass = dynamic_cast<EEUCBasicPriest *>(priest->GetClass());
    S32 pointer = kPointerUsual;
    bool isTargetable = EEUUGetIsUnitClassTargetable(unit->mClass);
    bool isPossible = false;
    bool canConvert = false;

    if (isTargetable) {
        EEPlayer *owner = unit->GetPlayer();

        if (owner == player || player->mIsEnemy[owner->mPlayerNumber] == 0) {
            if (FUN_00630e07(priest, target))
                pointer = kPointerHeal;
            if (owner == player && FUN_0062a7b6(selected, flags) && unit->mLink != NULL
                && unit->mComplexUnit->mUnknown340)
                pointer = kPointerGarrison;
        } else if (target != NULL) {
            for (U32 i = 0; i < player->mPredictedSelection->FUN_0055d82a(); i++) {
                if (canConvert || isPossible)
                    break;
                priest = player->mPredictedSelection->FUN_0055d81b(i);
                priestClass = dynamic_cast<EEUCBasicPriest *>(priest->GetClass());
                if (priestClass != NULL && priestClass->FUN_00600381(priest, target, &isPossible))
                    canConvert = true;
                else
                    canConvert = false;
            }
            if (canConvert)
                pointer = kPointerConvert;
            else if (isPossible)
                pointer = kPointerConvertNot;
            else
                pointer = FUN_0064ee0f(unit, flags, isHidden);
        }
    }
    return pointer;
}

bool EEUIFMainGame::FUN_0064edc6(const GE2DPoint &mouse)
{
    bool isInView = true;

    if (mUnknown4d4 != NULL && mUnknown4d4->GetIsVisible())
        isInView = !mUnknown4d4->GetRectangle().Contains(mouse);
    if (DAT_00919470.GetViewRectangle().Contains(mouse) && isInView)
        return true;
    return false;
}

void EEUIFMainGame::FUN_0064f3c7(const UWideString &text, S32 line)
{
    mErrorCriticalSection->Enter();
    mUnknown1a0[line] = text;
    mUnknown5dd = true;
    mErrorCriticalSection->Leave();
}

S32 EEUIFMainGame::FUN_0064f69a(U32 major, U32 minor, FSFile &file)
{
    S32 error = keseOK;

    if (major > 1 || (major == 0 && minor >= 210)) {
        error = file.Read(mUnknown5e2);
        if (error == keseOK)
            error = file.Read(mUnknown5e3);
    }
    return error;
}

S32 EEUIFMainGame::FUN_0064f6e0(U32, U32, FSFile &file)
{
    S32 error = file.Write(mUnknown5e2);

    if (error == keseOK)
        error = file.Write(mUnknown5e3);
    return error;
}

void EEUIFMainGame::FUN_0064f72a(U32 unitID, S32 technology)
{
    UWideString text;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EEUnit *unit = (EEUnit *)player->FUN_0055fafb(unitID);

    if (unit != NULL && node != NULL && unit->mComplexUnit != NULL) {
        if (player->FUN_0055574d(technology, unit->mComplexUnit->mClass->GetIndex(), 1, true, 3, NULL)) {
            gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
            mBuild->mTechnology = technology;
            FUN_0064fc01(kModeBuild);
            FUN_005f4608(GetMouseLocation(), node->GetMadeObject(), player, 0.0f, false);
        } else {
            gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundCannot)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
            gResource->GetString(kStringCannotBuild, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
        }
    }
}

void EEUIFMainGame::FUN_0064f86c(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[node->GetMadeObject()];
    U32 unitSet = node->FUN_0042e31f(0);

    if (unitClass != NULL && node != NULL) {
        mBuild->mTechnology = technology;
        mGate.SetTechnology(technology);
        mGate.SetUnitSet(unitSet);
        mGate.SetClass(unitClass);
        (&mGate)->FUN_0063fb76(player->GetPlayerNumber());
        FUN_0064fc01(kModeGate);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
}

void EEUIFMainGame::FUN_0064f92a(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);

    if (EEUnitClass::DAT_009418a0[node->GetMadeObject()] != NULL && node != NULL) {
        mBuild->mTechnology = technology;
        mWall.SetTechnology(technology);
        (&mWall)->FUN_0063fdcd(player->GetPlayerNumber());
        FUN_0064fc01(kModeWall);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
}

void EEUIFMainGame::FUN_0064f9c3(S32 technology)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EESelectedGroup *selection = player->mPredictedSelection;
    EEComplexUnit *unit = selection->FUN_0055d82a() != 0 ? selection->FUN_0055d81b(0) : NULL;

    if (unit != NULL && node != NULL && (U32)node->GetField_cc() > 0) {
        EECalamityClass *calamityClass = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());

        if (calamityClass != NULL) {
            EEACalamity *action = mCalamity;

            action->mTechnology = technology;
            action->mCalamity = calamityClass;
            mCalamity->FUN_004aef89(unit->mUnitID);
            if (calamityClass->Slot14() == 1)
                mCalamity->FUN_00401b59(GetMouseLocation());
            else {
                FUN_0064fc01(kModeCalamity);
                GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
                if (technology == kVolcanoTechnology) {
                    U32 unitClass = dynamic_cast<EECCVolcano *>(calamityClass)->mUnitClass;

                    FUN_005f4608(GetMouseLocation(), unitClass, player, 0.0f, false);
                }
                if (gUIManager->mUnknown12c != NULL)
                    gUIManager->mUnknown12c->mUnknown5df = true;
            }
        }
    }
}

void EEUIFMainGame::FUN_0064fb30()
{
    if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() > 0) {
        FUN_0064fc01(kModeHeal);
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundPlacing)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
        GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->mUnknown5df = true;
    }
}

void EEUIFMainGame::FUN_0064fbb3(U32 keys)
{
    mUnknown5d4 = keys;
    SetHotKeyGroupEnabled(2, true);
    switch (mUnknown5d4) {
    case 0:
        SetHotKeyGroupEnabled(0, true);
        SetHotKeyGroupEnabled(1, false);
        break;
    case 1:
        SetHotKeyGroupEnabled(0, false);
        SetHotKeyGroupEnabled(1, true);
        break;
    case 2:
        SetHotKeyGroupEnabled(0, true);
        SetHotKeyGroupEnabled(1, true);
        break;
    }
}

void EEUIFMainGame::FUN_0064fc01(U32 mode)
{
    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    EEWorld::DAT_00918300.mUnknownb18->Leave();
    GetManager()->ForceUIUpdate();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00661fd4();
    if (mUnknown5c0 == kModeWall)
        (&mWall)->FUN_0063fe19();
    else if (mUnknown5c0 == kModeGate)
        (&mGate)->FUN_0063fbbc();
    mUnknown5c0 = mode;
}

void EEUIFMainGame::FUN_0064fc73()
{
    for (U32 i = 0; i < 22; i++)
        GetBackgroundByID(i + 103)->SetVisibility(false);
    GetBackgroundByID(100)->SetVisibility(false);
    GetBackgroundByID(101)->SetVisibility(false);
    GetBackgroundByID(144)->SetVisibility(false);
    GetBackgroundByID(143)->SetVisibility(false);
    GetBackgroundByID(145)->SetVisibility(false);
    for (S32 group = 0; group < 3; group++)
        GetEntityGroup(group)->Disable();
}

void EEUIFMainGame::FUN_0065029e()
{
    const GERectangle &view = DAT_00919794->GetViewport(DAT_00919428).GetViewRectangle();
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEComplexUnit *first = player->mPredictedSelection->FUN_004039d7();
    S32 pointer = kPointerUsual;
    U32 selected = player->mPredictedSelection->mUnknown38;
    bool withMarked = selected & 1;

    if ((GetMouseOverControl() == NULL || GetMouseOverControl() == GetControl(kCommandUnitsControl)) && first != NULL
        && first->mHitPoints > 0 && selected != 0 && view.Contains(gMouse->mPosition)) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, withMarked);

        if (unit != NULL) {
            bool isHidden = !FUN_00631b64(unit, player, true);
            U32 flags = unit->mClass->mUnknown4dc;
            S32 other;

            if (unit->mLink != NULL && unit->mComplexUnit->mUnknown33b)
                pointer = kPointerCantAttack;
            else if (flags != 0) {
                if ((selected & 0x10) == 0x10 && (other = FUN_0064eb64(unit, flags, isHidden)) != 0)
                    pointer = other;
                if (((selected & 4) == 4 || first->mClass->mIsInSet81)
                    && (other = FUN_0064f232(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
                if ((selected & 0x40) == 0x40 && (other = FUN_0064f1e0(unit, flags, isHidden)) != 0)
                    pointer = other;
                if ((selected & 1) == 1 && (other = FUN_0064ec5f(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
                if ((selected & 2) == 2 && (other = FUN_0064f128(unit, flags, selected, isHidden)) != 0)
                    pointer = other;
            }
            unit->FUN_004fcad3();
        }
    }
    LESS_INLINING;
    LESS_INLINING;
    LESS_INLINING;
    LESS_INLINING;
    gMouse->mPointer = pointer;
}
