#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// What the main form's modes do with the mouse and the keyboard (EEUIFMainGame.h)
#include "Class_0052aa81.h"
#include "EEUIFMainGame.h"

#include "../common/Spend.h"
#include "../lle/GERasterizer.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/InputSystem.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/TSLocks.h"
#include "../lle/UIManager.h"
#include "DbFamily.h"
#include "EEABuild.h"
#include "EEACalamity.h"
#include "EECameraControl.h"
#include "EEGhostUnit.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EEUICCommandUnits.h"
#include "EEUICSelectUnits.h"
#include "EEUIEMGPauseGame.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitPicker.h"
#include "EEUnitSet.h"
#ifdef PORT
#include "EESelectedGroup.h"
#include "UnitClassRows.h"
#endif
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../../port/Comforts.h"
#include "../common/Look.h"
#endif


// a click with shift stays in the mode; the mode ends when shift is let go (our names)
static bool DAT_009432a8;               // with the airports' orders
static bool DAT_009432a9;               // with the rally point

const U32 kSelectUnitsControl = 28;     // the main form's (our names)
const U32 kCommandUnitsControl = 29;

const U32 kFarmClass = 42;              // (our name)

const U32 kEscapeKey = 0x01;            // keys (our names)
const U32 kF1Key = 0x3b;
const U32 kF3Key = 0x3d;
const U32 kF9Key = 0x43;

const U32 kEventGarrisonFull = 0x7c3a;  // the player's events (our names)
const U32 kEventCantUnload = 0x7c3b;
const U32 kEventCantGarrison = 0x7c41;

// "End Cinematic" by the player (from RTTI)
class EEUIEndCinematicModeEvent : public UIEvent {
public:
    virtual ~EEUIEndCinematicModeEvent() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

S32 EEUIEndCinematicModeEvent::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_0091984c->ProcessLocalUserInput(new EEMEndCinematic(EEWorld::DAT_00918300.mUnknownb70), kNESlotAll);
    return 0;
}

// An order for the selected airport's or carrier's planes: a place, or a unit that the kind of damage works against
static S32 FUN_006587bc(const GE2DPoint &mouse, EEUIFMainGame *form, S32 command, S32 ammoType)
{
    GE3DPoint location;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEUnit *unit = NULL;
    U32 unitID = kNoUnit;
    RTSTile *tile;
    ISEntity *shift;
    bool isQueued;

    form->mUnknown5de = true;
    if (!form->GetIsMouseCaptured() && DAT_00919470.GetViewRectangle().Contains(mouse)) {
        gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);
        isQueued = shift->GetValue() > 0;

        gMouse->mPointer = kPointerPlace;
        FUN_0066326e(mouse, tile, location, true);
        if (command != kModeAirport15) {
            unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);
            if (unit != NULL) {
                unitID = unit->mUnitID;
                if (unit->GetPlayer()->IsEnemy(player) && FUN_00631b64(unit, player, true)) {
                    EEUnitClass *unitClass = unit->mClass;
                    float factor = 0.0f;
                    S32 family = unitClass->mFamily;

                    if (unitClass->FUN_00605664())
                        factor = DAT_008d200c[family][ammoType];

                    KEPT damage = factor;
                    if (damage > 0.0f)
                        gMouse->mPointer = kPointerAttack;
                }
                unit->FUN_004fcad3();
            } else
                unitID = kNoUnit;
        }
        if (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetRMouseButton()->JustUnpressed()) {
            DAT_009432a8 = isQueued != false;
            DAT_0091984c->ProcessLocalUserInput(
                new EEMSetAirportCommand(command, GE2DPoint(location.GetX(), location.GetY()), unitID, isQueued), kNESlotAll);
            if (isQueued)
                return 0;
        } else {
            if (isQueued || !DAT_009432a8)
                return 0;
            DAT_009432a8 = false;
        }
        form->FUN_0064fc01(kModeUsual);
        form->mUnknown5de = false;
        gMouse->mPointer = kPointerUsual;
    } else
        gMouse->mPointer = kPointerUsual;
    return 0;
}

S32 FUN_006589ae(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport10, 0);
}

S32 FUN_006589c3(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport9, 0);
}

S32 FUN_006589d8(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport8, 12);
}

S32 FUN_006589ed(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport12, 0);
}

S32 FUN_00658a02(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport13, 0);
}

S32 FUN_00658a17(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport14, 12);
}

S32 FUN_00658a2c(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeAirport15, 12);
}

#ifdef PORT
// aoc:0066fe79
S32 ParatroopersMouse(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    return FUN_006587bc(mouse, form, kModeParatroopers, 0);
}

// Whom the selected priests, or crusaders, convert. With shift others, too. aoc:006709ee
S32 ConvertMouse(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    bool canConvert = false;
    bool isProtected = false;
    bool isDone = false;
    ISEntity *shift;

    form->mUnknown5de = true;
    gMouse->mPointer = kPointerConvert;
    if (form->GetIsMouseCaptured() || !DAT_00919470.GetViewRectangle().Contains(mouse))
        return 0;
    if (selection->FUN_004039d7() == NULL) {
        form->FUN_0064fc01(kModeUsual);
        form->mUnknown5de = false;
        return 0;
    }

    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);

    if (unit != NULL && unit->mComplexUnit != NULL) {
        for (U32 i = 0; i < selection->FUN_0055d82a() && !canConvert && !isProtected; i++) {
            EEComplexUnit *priest = selection->FUN_0055d81b(i);
            canConvert = priest->GetClass()->CanConvert(priest, unit->mComplexUnit, &isProtected);
        }
        if (canConvert) {
            if (UIManager::GetLMouseButton()->JustUnpressed() || UIManager::GetRMouseButton()->JustUnpressed()) {
                gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);

                bool isQueued = shift->GetValue() > 0;
                EEMAttackUnit *message = new EEMAttackUnit(unit->mUnitID, isQueued);

                message->mIsConversion = true;
                DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
                isDone = !isQueued;
            }
        } else
            gMouse->mPointer = isProtected ? kPointerConvertNot : kPointerHealNot;
    } else if (UIManager::GetRMouseButton()->JustUnpressed())
        isDone = true;
    else
        gMouse->mPointer = kPointerHealNot;
    if (isDone) {
        form->FUN_0064fc01(kModeUsual);
        form->mUnknown5de = false;
    }
    if (unit != NULL)
        unit->FUN_004fcad3();
    return 0;
}
#endif

static inline KEPT GetMinRange(EEUnitClass *unitClass)
{
    return unitClass->GetMinRange();
}

S32 FUN_00658a41(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GE3DPoint location;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEComplexUnit *selected = NULL;

    if (!form->GetIsMouseCaptured()) {
        if (!UIManager::GetLMouseButton()->JustPressed() && !UIManager::GetRMouseButton()->JustPressed()) {
            RTSTile *tile;

            if (FUN_0066326e(mouse, tile, location, true)) {
                if (tile->FUN_0044e46e(player)) {
                    if (FUN_006631f5(selected) == true) {
                        if (selected->mComplexUnit->FUN_0060a86b(location)
                            < GetMinRange(selected->mClass) * GetMinRange(selected->mClass))
                            gMouse->mPointer = kPointerTooClose;
                        else
                            gMouse->mPointer = kPointerAttack;
                    } else
                        gMouse->mPointer = kPointerUsual;
                } else
                    gMouse->mPointer = kPointerAttackGround;
            }
        } else {
            RTSTile *tile;

            if (FUN_0066326e(mouse, tile, location, true) && tile->FUN_0044e46e(player)) {
                EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);

                if (FUN_006631f5(selected) == true) {
                    if (!(selected->mComplexUnit->FUN_0060a86b(location)
                          < GetMinRange(selected->mClass) * GetMinRange(selected->mClass))) {
                        DAT_0091984c->ProcessLocalUserInput(new EEMAttackGround(location.GetX(), location.GetY()), kNESlotAll);
#ifdef PORT
                        FUN_00663138(location, unit);
#endif
                    }
#ifndef PORT
                    FUN_00663138(location, unit);       // too close, too: it looks as if there were an order
#endif
                }
                form->FUN_0064fc01(kModeUsual);
                gMouse->mPointer = kPointerUsual;
                form->mUnknown5de = false;
                if (unit != NULL)
                    unit->FUN_004fcad3();
            }
        }
    }
    return 0;
}

S32 FUN_00658c60(const GE2DPoint &, EEUIFMainGame *form)
{
    GE2DPoint point;
    ISEntity *shift;

    if (!form->GetIsMouseCaptured()) {
        FUN_005f4dda(form->GetMouseLocation());
        gMouse->mPointer = kPointerUsual;
        if (!UIManager::GetLMouseButton()->JustPressed() && UIManager::GetLMouseButton()->GetValue() == 0) {
            if (UIManager::GetLMouseButton()->JustUnpressed()) {
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                for (U32 i = 0; i < EEWorld::DAT_00918300.FUN_004dd727(); i++) {
                    EEGhostUnit *ghost = EEWorld::DAT_00918300.GetGhost(i);

                    // of a farm and its granary's others, those that can't be there are left out
                    if (!ghost->mCanBeThere) {
#ifdef PORT
                        bool isFarm = ghost->GetClass()->mIndex == kFarmClass || ghost->GetClass()->mIndex == kRoboticFarm;

                        if (!isFarm || EEWorld::DAT_00918300.FUN_004dd727() == 1) {
#else
                        if ((ghost->GetClass()->mIndex == kFarmClass && EEWorld::DAT_00918300.FUN_004dd727() == 1)
                            || ghost->GetClass()->mIndex != kFarmClass) {
#endif
                            EEWorld::DAT_00918300.mUnknownb18->Leave();
                            return 0;
                        }
                    }
                }
                gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);
                form->mBuild->mIsQueued = shift->GetValue() > 0;
                point.SetX(EEWorld::DAT_00918300.GetGhost(0)->mTileX);
                point.SetY(EEWorld::DAT_00918300.GetGhost(0)->mTileY);
                form->mBuild->FUN_004017e3(point);
                if (shift->GetValue() == 0) {
                    EEWorld::DAT_00918300.FUN_0052e1ad();
                    form->FUN_0064fc01(kModeUsual);
                }
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            } else if (!UIManager::GetRMouseButton()->JustPressed() && UIManager::GetRMouseButton()->GetValue() == 0
                       && UIManager::GetRMouseButton()->JustUnpressed()) {
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                EEWorld::DAT_00918300.FUN_0052e1ad();
                EEWorld::DAT_00918300.mUnknownb18->Leave();
                form->FUN_0064fc01(kModeUsual);
            }
        }
    }
    SPEND(6, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 FUN_00658e77(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    form->mUnknown5de = true;
    if (!form->GetIsMouseCaptured()) {
        gMouse->mPointer = kPointerUsual;
        (&form->mGate)->FUN_0063fbf4(mouse);
    }
    return 0;
}

S32 FUN_00658ead(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    form->mUnknown5de = true;
    if (!form->GetIsMouseCaptured()) {
        gMouse->mPointer = kPointerUsual;
        (&form->mWall)->FUN_0063fe56(mouse);
    }
    return 0;
}

S32 FUN_00658ee3(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    S32 x = kOffTheMap;
    S32 y = kOffTheMap;
    RTSTile *tile = NULL;

    form->mUnknown5de = true;
    gMouse->mPointer = kPointerFlare;
    if (!form->GetIsMouseCaptured()
        && (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetRMouseButton()->JustPressed())) {
        if (FUN_0066322b(mouse, tile, x, y, true)) {
            FUN_00663100(mouse, NULL);
            DAT_0091984c->ProcessLocalUserInput(new EEMSendFlare(U2DPoint<S32>(x, y)), kNESlotAll);
        }
        form->FUN_0064fc01(kModeUsual);
        gMouse->mPointer = kPointerUsual;
        form->mUnknown5de = false;
    }
    return 0;
}

S32 FUN_00658fc2(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);
    EEComplexUnit *selected = NULL;
    RTSTile *tile;
    S32 x;
    S32 y;

    if (!form->GetIsMouseCaptured() && viewport.GetViewRectangle().Contains(mouse)
        && (UIManager::GetRMouseButton()->JustPressed() || UIManager::GetLMouseButton()->JustPressed())
        && FUN_0066322b(mouse, tile, x, y, true)) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);

        if (unit != NULL) {
            EEComplexUnit *garrison = unit->mComplexUnit;

            if (FUN_006631f5(selected) == true) {
                EEComplexUnit *guest = selected->mComplexUnit;

                if (guest != NULL && garrison != NULL && garrison->mUnknown340 && garrison->mPlayer == guest->mPlayer
                    && garrison->mClass->mField_338 != garrison->mUnknown284) {
                    DAT_0091984c->ProcessLocalUserInput(new EEMLoadGarrison(unit->mUnitID, guest->mUnitID, false), kNESlotAll);
                    FUN_00663100(mouse, garrison);
                } else if (garrison != NULL && garrison->mClass->mField_338 != 0)
                    EEWorld::DAT_00918300.GetOwnPlayer()->AddEvent(U2DPoint<S32>(x, y), 2, EEWorld::DAT_00918300.GetOwnPlayer(), kEventGarrisonFull, false);
                else
                    EEWorld::DAT_00918300.GetOwnPlayer()->AddEvent(U2DPoint<S32>(x, y), 2, EEWorld::DAT_00918300.GetOwnPlayer(), kEventCantGarrison, false);
            } else
                EEWorld::DAT_00918300.GetOwnPlayer()->AddEvent(U2DPoint<S32>(x, y), 2, EEWorld::DAT_00918300.GetOwnPlayer(), kEventCantGarrison, false);
            unit->FUN_004fcad3();
        } else
            EEWorld::DAT_00918300.GetOwnPlayer()->AddEvent(U2DPoint<S32>(x, y), 2, EEWorld::DAT_00918300.GetOwnPlayer(), kEventCantGarrison, false);
        form->FUN_0064fc01(kModeUsual);
        gMouse->mPointer = kPointerUsual;
        form->mUnknown5de = false;
    }
    return 0;
}

S32 FUN_006591fc(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);
    EEComplexUnit *selected = NULL;
    RTSTile *tile;
    S32 x;
    S32 y;

    if (!form->GetIsMouseCaptured() && viewport.GetViewRectangle().Contains(mouse)
        && (UIManager::GetRMouseButton()->JustPressed() || UIManager::GetLMouseButton()->JustPressed())
        && FUN_0066322b(mouse, tile, x, y, true)) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);

        if (FUN_006631f5(selected) == true) {
            if (selected != NULL) {
                EEComplexUnit *transport = selected->mComplexUnit;

                DAT_0091984c->ProcessLocalUserInput(new EEMUnloadTransport(transport->GetUnitID(), x, y), kNESlotAll);
                FUN_00663100(mouse, unit);
            }
        } else
            EEWorld::DAT_00918300.GetOwnPlayer()->AddEvent(U2DPoint<S32>(x, y), 2, EEWorld::DAT_00918300.GetOwnPlayer(), kEventCantUnload, false);
        form->FUN_0064fc01(kModeUsual);
        gMouse->mPointer = kPointerUsual;
        form->mUnknown5de = false;
        if (unit != NULL)
            unit->FUN_004fcad3();
    }
    return 0;
}

S32 FUN_00659391(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);
    EEComplexUnit *selected = NULL;

    form->mUnknown5de = true;
    gMouse->mPointer = kPointerHeal;
    if (!form->GetIsMouseCaptured() && viewport.GetViewRectangle().Contains(mouse)) {
        if (FUN_006631f5(selected)) {
            EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);
            EEComplexUnit *patient;

            if (unit != NULL && (patient = unit->mComplexUnit) != NULL) {
                if (DAT_00917570.FUN_004a7618(patient->mClass->GetIndex(), selected->mUpgrade->GetField350())) {
                    if (UIManager::GetLMouseButton()->JustUnpressed() || UIManager::GetRMouseButton()->JustUnpressed()) {
                        DAT_0091984c->ProcessLocalUserInput(new EEMHealUnit(patient->mUnitID), kNESlotAll);
                        form->FUN_0064fc01(kModeUsual);
                        form->mUnknown5de = false;
                    }
                } else
                    gMouse->mPointer = kPointerHealNot;
            } else if (UIManager::GetRMouseButton()->JustUnpressed()) {
                form->FUN_0064fc01(kModeUsual);
                form->mUnknown5de = false;
            }
            if (unit != NULL)
                unit->FUN_004fcad3();
        } else {
            form->FUN_0064fc01(kModeUsual);
            form->mUnknown5de = false;
        }
    }
    SPEND(3, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 FUN_006594e7(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    EEComplexUnit *selected = NULL;
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);

    form->mUnknown5de = true;
    if (!form->GetIsMouseCaptured()) {
        FUN_005f4dda(form->GetMouseLocation());
        if (viewport.GetViewRectangle().Contains(mouse)) {
            S32 reason = form->mCalamity->FUN_00401c47(mouse);

            if (reason == 0) {
                if (FUN_006631f5(selected) && selected->mHitPoints > 0) {
                    gMouse->mPointer = kPointerCalamity;
                    if (selected->mUnitID == form->mCalamity->mUnitID) {
                        if (UIManager::GetLMouseButton()->JustUnpressed() || UIManager::GetRMouseButton()->JustUnpressed()) {
                            form->mCalamity->FUN_00401b59(mouse);
                            EEWorld::DAT_00918300.mUnknownb18->Enter();
                            EEWorld::DAT_00918300.FUN_0052e1ad();
                            EEWorld::DAT_00918300.mUnknownb18->Leave();
                            form->FUN_0064fc01(kModeUsual);
                            form->mUnknown5de = false;
                        }
                    } else {
                        EEWorld::DAT_00918300.mUnknownb18->Enter();
                        EEWorld::DAT_00918300.FUN_0052e1ad();
                        EEWorld::DAT_00918300.mUnknownb18->Leave();
                        form->FUN_0064fc01(kModeUsual);
                        form->mUnknown5de = false;
                    }
                } else {
                    EEWorld::DAT_00918300.mUnknownb18->Enter();
                    EEWorld::DAT_00918300.FUN_0052e1ad();
                    EEWorld::DAT_00918300.mUnknownb18->Leave();
                    form->FUN_0064fc01(kModeUsual);
                    form->mUnknown5de = false;
                }
            } else if (reason == 1) {
                if (FUN_006631f5(selected)) {
                    if (selected->mHitPoints > 0)
                        gMouse->mPointer = kPointerCalamityNotThere;
                    else
                        gMouse->mPointer = kPointerUsual;
                } else {
                    EEWorld::DAT_00918300.mUnknownb18->Enter();
                    EEWorld::DAT_00918300.FUN_0052e1ad();
                    EEWorld::DAT_00918300.mUnknownb18->Leave();
                    form->FUN_0064fc01(kModeUsual);
                    form->mUnknown5de = false;
                }
            } else if (reason == 2) {
                if (FUN_006631f5(selected)) {
                    if (selected->mHitPoints > 0)
                        gMouse->mPointer = kPointerCalamityTooFar;
                    else
                        gMouse->mPointer = kPointerUsual;
                } else {
                    EEWorld::DAT_00918300.mUnknownb18->Enter();
                    EEWorld::DAT_00918300.FUN_0052e1ad();
                    EEWorld::DAT_00918300.mUnknownb18->Leave();
                    form->FUN_0064fc01(kModeUsual);
                    form->mUnknown5de = false;
                }
            }
        } else
            gMouse->mPointer = kPointerUsual;
    }
    SPEND(3, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 FUN_00659656(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GE3DPoint location;
    GE2DPoint point;
    RTSTile *tile;
    bool isInView = form->FUN_0064edc6(mouse);

    if (form->GetIsMouseCaptured())
        return 0;
    if (UIManager::GetLMouseButton()->JustPressed()) {
        if (!form->GetEntityGroup(1)->GetIsEnabled()) {
            form->mUnknown5cc = 0;
            form->FUN_0064e9ad(true);
        }
        EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
        if (isInView) {
            if (FUN_0066326e(mouse, tile, location, true)) {
                point.SetX(location.GetX()); point.SetY(location.GetY()); form->mUnknown4e8->FUN_006048ab(point);
            }
            ((EEUICSelectUnits *)form->GetControl(kSelectUnitsControl))->FUN_00643852(mouse);
        }
    } else if (UIManager::GetLMouseButton()->GetValue() != 0)
        return 0;
    else if (UIManager::GetLMouseButton()->JustUnpressed()) {
        bool isOnMap = FUN_0066326e(mouse, tile, location, true);

        if (isInView && isOnMap) {
            point.SetX(location.GetX()); point.SetY(location.GetY()); form->mUnknown4e8->FUN_0064c561(point);
        }
    } else if (UIManager::GetRMouseButton()->JustPressed()) {
        if (!form->GetEntityGroup(1)->GetIsEnabled()) {
            form->mUnknown5cc = 0;
            form->FUN_0064e9ad(true);
        }
        if (isInView)
            ((EEUICCommandUnits *)form->GetControl(kCommandUnitsControl))->FUN_00641c7f(mouse);
    } else if (UIManager::GetRMouseButton()->GetValue() == 0)
        UIManager::GetRMouseButton()->JustUnpressed();
    return 0;
}

S32 FUN_006597ff(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    GE3DPoint location;
    RTSTile *tile;
    ISEntity *shift;
    EEComplexUnit *selected = NULL;
    bool isOver = false;

    form->mUnknown5de = true;
    if (!form->GetIsMouseCaptured() && DAT_00919470.GetViewRectangle().Contains(mouse)) {
        gMouse->mPointer = kPointerPlace;
        gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);
        bool isQueued = shift->GetValue() > 0;

        if (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetRMouseButton()->JustUnpressed()) {
            DAT_009432a9 = isQueued != false;
            if (FUN_006631f5(selected)) {
                if (selected->mClass->mField_234) {
                    FUN_0066326e(mouse, tile, location, true);

                    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);
                    U32 unitID;
                    if (unit != NULL) {
                        unitID = unit->mUnitID;
                        unit->FUN_004fcad3();
                    } else
                        unitID = kNoUnit;

                    EEComplexUnit *building = selected->mComplexUnit;
                    DAT_0091984c->ProcessLocalUserInput(
                        new EEMSetRallyGoal(building->GetUnitID(), GE2DPoint(location.GetX(), location.GetY()), unitID, isQueued),
                        kNESlotAll);
#ifdef PORT
                    ComfortsSetRallyOfOthers(*building, GE2DPoint(location.GetX(), location.GetY()), unitID, isQueued);
#endif
                }
            } else
                isOver = true;
            if (!isQueued)
                isOver = true;
        } else {
            if (isQueued || !DAT_009432a9)
                return 0;
            DAT_009432a9 = false;
            form->FUN_0064fc01(kModeUsual);
            form->mUnknown5de = false;
            gMouse->mPointer = kPointerUsual;
            return 0;
        }
    } else
        gMouse->mPointer = kPointerUsual;
    if (isOver == true) {
        form->FUN_0064fc01(kModeUsual);
        form->mUnknown5de = false;
        gMouse->mPointer = kPointerUsual;
    }
    return 0;
}

bool CameraKeyboard(EEUIFMainGame *)
{
    return false;
}

S32 FUN_006599af(const GE2DPoint &mouse, EEUIFMainGame *form)
{
    bool isInView = DAT_00919470.GetViewRectangle().Contains(mouse);

    if (form->GetIsMouseCaptured())
        return 0;
    if (UIManager::GetLMouseButton()->JustPressed()) {
        EEWorld::DAT_00918300.mCamera.FUN_0051f23f(NULL, false, 1.0f, 0.0f, 0.0f);
        if (isInView)
            ((EEUICSelectUnits *)form->GetControl(kSelectUnitsControl))->FUN_00643852(mouse);
    } else if (UIManager::GetLMouseButton()->GetValue() == 0)
        UIManager::GetLMouseButton()->JustUnpressed();
    return 0;
}

bool FUN_00659a3b(EEUIFMainGame *)
{
    ISEntity *key;

    // The second key is only looked for if the keyboard has no Escape: it never does anything (docs/BUGS.md)
#ifdef PORT
    if (((gISKeyboard->GetEntity(kEscapeKey, key) == keseOK && key->GetValue() != 0 && key->JustPressed())
         || (gISKeyboard->GetEntity(kF1Key, key) == keseOK && key->GetValue() != 0 && key->JustPressed()))
        && !DAT_0091984c->GetIsGamePaused()) {
#else
    if ((gISKeyboard->GetEntity(kEscapeKey, key) == keseOK || gISKeyboard->GetEntity(kF1Key, key) == keseOK)
        && key->GetValue() != 0 && key->JustPressed() && !DAT_0091984c->GetIsGamePaused()) {
#endif
        UIEvent *event = new EEUIEndCinematicModeEvent;
        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    } else if (gISKeyboard->GetEntity(kF3Key, key) == keseOK && key->JustPressed()
               && !EEWorld::DAT_00918300.mScenarioManager->mUnknown238) {
        UIEvent *event = new EEUIEMGPauseGame;
        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    } else if (gISKeyboard->GetEntity(kF9Key, key) == keseOK && key->JustPressed())
        gUserInterfaceThread->FUN_00661b04(-1, true, false);
    return true;
}

S32 EEUIFMainGame::UpdateKeyboard()
{
    S32 error = keseOK;

    if (!mKeyboardHandlers[mUnknown5c0](this))
        error = UIForm::UpdateKeyboard();
    return error;
}

S32 EEUIFMainGame::UpdateMouse()
{
    S32 error = keseOK;

    mUnknown5e0 = false;
    if (mUnknown5c0 != kModeCinematic) {
        mUnknown4e8->FUN_0064c7a3(GetMouseLocation());
        if (!GetIsMouseCaptured()) {
            error = UIForm::UpdateMouse();
            if (!GetIsMouseCaptured())
                error = mMouseHandlers[mUnknown5c0](GetMouseLocation(), this);
        } else
            error = UIForm::UpdateMouse();
    }
    return error;
}

S32 FUN_004f43a5(const GE2DPoint &, EEUIFMainGame *)
{
    return 0;
}

bool FUN_00651420(EEUIFMainGame *)
{
    return false;
}
