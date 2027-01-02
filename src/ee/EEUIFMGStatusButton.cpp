// the original calls lle's copy of the constructor here
#define GE2DPOINT_COPY_IMPORTED
#include "EEUIFMGStatusButton.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEText.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/UIBackground.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIForm.h"
#include "../lle/UIHotKey.h"
#include "../lle/UIManager.h"
#include "../lle/UResourceFile.h"
#include "EEButtonObject.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUCBasicPriest.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/PowerMessages.h"
#include "../aoc/Powers.h"
#include "../common/Edition.h"
#include "EEPhysics.h"
#include "UnitClassRows.h"
#endif

const U32 kSoundPlacing = 0x207;                // (our names)
const U32 kSoundCannot = 0x208;
const U32 kCancelButton = 244;
const U32 kBehaviorGroup = 9;                   // the form's groups with a row of buttons, and their pictures
const U32 kFormationGroup = 8;
const U32 kBehaviorBackground = 0x97;
const U32 kFormationBackground = 0x98;
const S32 kStringOrders = 0x1771;
const S32 kStringCannotCast = 0x274e;
const S32 kStringPower = 0x7548;
const S32 kStringCount = 0x7705;

#define PLAY(sound) \
    gSoundManager->Play(EESoundObject::FUN_00405a58(sound)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL)

// the person has to say where; until then there is a button to cancel it
__forceinline void StartMode(EEUIFMainGame *form, U32 mode)
{
    form->FUN_0064fc01(mode);
    form->GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
    if (gUIManager->GetUnknown12c() != NULL)
        gUIManager->GetUnknown12c()->mUnknown5df = true;
}

EEUIFMGStatusButton::EEUIFMGStatusButton(UIManager *manager, const GERectangle &rectangle, const UIControlsTable &data)
    : UIButton(data.GetID(), NULL, NULL, NULL, rectangle, manager->GetFormByID(data.GetFormID()), data.GetFormIndex(), 0)
{
    GETextureManager *textures;
    GETextureDescription description;
    GETexture *texture;
    GEBitmap *normal;
    GEBitmap *pressed;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    textures = manager->GetRasterizer()->GetTextureManager(manager->GetScreen());
    mHasPicture = false;
    mIsOrder = false;
    mShowsCount = false;
    mUnitID = 0;
    mTechnology = 0;
    mCount = 0;
    mOrder = 0;
    mButton = NULL;
    mWhenSaid = 0;
    normal = data.CreateNormalBitmap(manager, mRectangle);
    pressed = data.CreatePressedBitmap(manager, mRectangle);
    SetPressedBitmap(pressed);
    SetNormalBitmap(normal);
    normal->Dereference();
    pressed->Dereference();
    mUnknown138 = mUnknown134 = 40.0f;
    mPicture = new GEBitmap;
    mPicture->SetLocation(mRectangle.GetTopLeft());

    {
        GE2DPoint corner(mRectangle.GetTopLeft());
        GE2DPoint location(corner.GetX() + 3.0f, corner.GetY() + 1.0f);

        mBuildQueue = new GEText(data.GetFont());
        if (!(mBuildQueue != NULL))
            ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGStatusButton.cpp", 95,
                     "this->mBuildQueue");
        mBuildQueue->SetLocation(location);
    }
    data.SetupGEText(mBuildQueue);
    description.mHasAlpha = true;
    description.mPixelDepth = manager->GetUITextureBitDepth();
    {
        UString name("textures\\Dither");

        texture = textures->LoadTexture(name, description);
    }
    if (texture != NULL) {
        texture->SetStageAlphaMode(2, kAllStages);
        texture->SetStageColorMode(2, kAllStages);
        texture->SetStageMinFilterMode(1, kAllStages);
        texture->SetStageMagFilterMode(1, kAllStages);
        texture->SetStageMipFilterMode(1, kAllStages);
        texture->SetStageMipMapBias(-0.75f, kAllStages);
        texture->SetStageTextureAddressingMode(0, kAllStages);
        mDither = new GEBitmap;
        mDither->SetTexture(texture, manager->GetScreen());
        mDither->ComputeStretchedCoordsAndScale(rectangle, rectangle,
                                                GERectangle(0.0f, 0.0f, (KEPT)texture->GetWidth(), (KEPT)texture->GetHeight()),
                                                manager->GetScreen());
    }
}

EEUIFMGStatusButton::~EEUIFMGStatusButton()
{
    mPicture->Dereference();
    delete mBuildQueue;
    mDither->Dereference();
    FUN_0065787c();
}

void EEUIFMGStatusButton::ButtonUp()
{
    UWideString text;
    bool canCast = false;

    gUIManager->GetUnknown12c()->GetEntityGroup(kBehaviorGroup)->Disable();
    gUIManager->GetUnknown12c()->GetBackgroundByID(kBehaviorBackground)->SetVisibility(false);
    gUIManager->GetUnknown12c()->GetEntityGroup(kFormationGroup)->Disable();
    gUIManager->GetUnknown12c()->GetBackgroundByID(kFormationBackground)->SetVisibility(false);
    if (mIsOrder)
        FUN_00658176();
    else {
        EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology);

        if (node->mData->mKind != kTechCalamity) {
            if (node->mData->mObject > 0) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[node->mData->mObject];

                if (unitClass != NULL) {
                    if (unitClass->Slot54() && !IsShipClass(unitClass->mClassType)) {
                        if (node->mData->mKind != kTechWall
                            && !(node->mData->mMakesObject && unitClass->mClassType == kClassGate))
                            ((EEUIFMainGame *)mForm)->FUN_0064f72a(mUnitID, mTechnology);
                        else if (node->mData->mKind == kTechWall)
                            ((EEUIFMainGame *)mForm)->FUN_0064f92a(mTechnology);
                        else if (node->mData->mMakesObject && unitClass->mClassType == kClassGate)
                            ((EEUIFMainGame *)mForm)->FUN_0064f86c(mTechnology);
                        else if (node->mData->mKind == kTechHeal)
                            ((EEUIFMainGame *)mForm)->FUN_0064fb30();
                    } else if (ShiftKeyPressed()) {
                        if (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, mUnitClass, 5, true, 3, &text)
                            == true) {
                            DAT_0091984c->ProcessLocalUserInput(new EEMResearchTechnology(mUnitID, mTechnology, true), 0xff);
                            PLAY(kSoundPlacing);
                        }
                    } else
                        goto research;
                }
            } else {
research:
                if (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, mUnitClass, 1, true, 3, &text) == true) {
                    DAT_0091984c->ProcessLocalUserInput(new EEMResearchTechnology(mUnitID, mTechnology, false), 0xff);
                    PLAY(kSoundPlacing);
                } else {
                    PLAY(kSoundCannot);
                    if (TMGetTime() - mWhenSaid > DAT_00917bb0.GetField_10(75)) {
                        gUserInterfaceThread->FUN_00661f79(text, 0);
                        mWhenSaid = TMGetTime();
                    }
                }
            }
        } else {
            EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
            EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;

#ifdef PORT
            if (calamity == NULL)               // it isn't there: nobody can
                selection = NULL;
#endif
            if (selection != NULL) {
                U32 count = selection->FUN_0055d82a();

                for (U32 i = 0; i < count && !canCast; i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);

                    if (unit != NULL && unit->GetPower() >= calamity->FUN_004a8a22()
                        && node->FUN_005befcb(unit->mClass->GetIndex()))
                        canCast = true;
                    else
                        canCast = false;
                }
            }
            if (canCast) {
                PLAY(kSoundPlacing);
                ((EEUIFMainGame *)mForm)->FUN_0064f9c3(mTechnology);
            } else {
                gResource->GetString(kStringCannotCast, text);
                PLAY(kSoundCannot);
                if (TMGetTime() - mWhenSaid > DAT_00917bb0.GetField_10(75)) {
                    gUserInterfaceThread->FUN_00661f79(text, 0);
                    mWhenSaid = TMGetTime();
                }
            }
        }
    }
    UIButton::ButtonUp();
}

void EEUIFMGStatusButton::FUN_0065787c()
{
    if (mButton != NULL) {
        mButton->FUN_004d031c();
        mButton = NULL;
    }
}

#ifdef PORT
const S32 kStringTrade = 0x15a2;                // buy; the next is to sell, and then what is between the two of them
const S32 kStringResources = 0x75a2;            // by their numbers
const S32 kStringNoHurryYet = 0x7c94;
const S32 kTradeAmount = 100;
const S32 kUnloadPower = 100;                   // the teleporter's

// What the market's button of an order trades. False if it isn't one
static bool GetTrade(U32 order, S32 &resource, bool &isSale)
{
    static const S32 kResources[] = { kFood, kWood, kStone, kIron };

    if (order < kOrderTrades || order >= kOrderTrades + kTradeCount)
        return false;
    resource = kResources[(order - kOrderTrades) % (kTradeCount / 2)];
    isSale = order >= kOrderTrades + kTradeCount / 2;
    return true;
}

// One of those selected can unload: a teleporter needs power for it
static bool CanUnload(EESelectedGroup *selection)
{
    for (U32 i = 0; selection != NULL && i < selection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);
        if (unit != NULL && (unit->mClass->mIndex != kTeleporter || unit->GetPower() >= kUnloadPower))
            return true;
    }
    return false;
}

// A tournament has Just In Time Manufacturing only after a while
static bool IsTooEarlyToHurry()
{
    return EEWorld::DAT_00918300.mOptions.mGameVariant == 4 && gPhysicsThread->GetUnknown94() < GetHurryTime();
}

// aoc:0066e734
bool EEUIFMGStatusButton::CanBeOrdered() const
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EESelectedGroup *selection = player->mPredictedSelection;
    S32 resource;
    bool isSale;

    if (!IsConquest())
        return true;
    if (GetTrade(mOrder, resource, isSale))
        return isSale ? player->mResources[resource] >= kTradeAmount
                      : player->mResources[kGold] >= GetMarketPrice(player, resource, false);
    switch (mOrder) {
    case kOrderUnload:
        return CanUnload(selection);
    case kOrderFanaticism:
        for (U32 i = 0; selection != NULL && i < selection->FUN_0055d82a(); i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit != NULL && CanBeFanatic(unit) && !IsFanatic(unit))
                return true;
        }
        return false;
    case kOrderHurryOn:
    case kOrderHurryOff:
        return !IsTooEarlyToHurry();
    }
    return true;
}

// aoc:0066f2f2
bool EEUIFMGStatusButton::GiveConquestOrder()
{
    EEUIFMainGame *form = (EEUIFMainGame *)mForm;
    EEComplexUnit *unit;
    S32 resource;
    bool isSale;

    if (!IsConquest())
        return false;
    if (GetTrade(mOrder, resource, isSale)) {
        if (CanBeOrdered())
            DAT_0091984c->ProcessLocalUserInput(new EEMExchangeResources(isSale, resource, ShiftKeyPressed()), 0xff);
        return true;
    }
    switch (mOrder) {
    case kOrderUnload:
        if (!CanBeOrdered())
            return true;
        if (!FUN_006631f5(unit) || unit->mClass->mIndex != kTeleporter)
            return false;
        form->mUnknown5de = true;               // not at once as of a fortress: it says where
        gMouse->mPointer = 12;
        StartMode(form, kModeUnload);
        return true;
    case kOrderConvert:
    case kOrderAssimilate:
        if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() > 0) {
            form->mUnknown5de = true;
            StartMode(form, kModeConvert);
        }
        return true;
    case kOrderParatroopersRally:
        StartMode(form, kModeParatroopers);
        return true;
    case kOrderFanaticism:
        DAT_0091984c->ProcessLocalUserInput(new EEMGoFanatic, 0xff);
        return true;
    case kOrderHurryOn:
    case kOrderHurryOff:
        if (IsTooEarlyToHurry()) {
            UWideString text;

            gResource->GetString(kStringNoHurryYet, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
        } else
            DAT_0091984c->ProcessLocalUserInput(new EEMJITManufacturing, 0xff);
        return true;
    }
    return false;
}
#endif

S32 EEUIFMGStatusButton::CopyData()
{
    UWideString text;
    bool canCast = false;

    mShowsCount = false;
    if (mIsOrder)
#ifdef PORT
        mCanBeHad = CanBeOrdered();
#else
        mCanBeHad = true;
#endif
    else {
        EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology);

        if (mCount > 0) {
            sprintf(text, "%d", mCount);
            mBuildQueue->SetText(text);
            mShowsCount = true;
        }
        if (node->mData->mKind == kTechCalamity && (U32)node->GetField_cc() > 0) {
            EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
            EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;

#ifdef PORT
            if (calamity == NULL)               // it isn't there: nobody can
                selection = NULL;
#endif
            if (selection != NULL) {
                U32 count = selection->FUN_0055d82a();

                for (U32 i = 0; i < count && !canCast; i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);

                    if (unit != NULL && unit->GetPower() >= calamity->FUN_004a8a22()
                        && node->FUN_005befcb(unit->mClass->GetIndex()))
                        canCast = true;
                    else
                        canCast = false;
                }
            }
            mCanBeHad = canCast;
        } else
            mCanBeHad = EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055574d(mTechnology, mUnitClass, 1, true, 3, NULL);
    }
    if (mButton != NULL && mOrder != kOrderBehavior && mOrder != kOrderFormation) {
        if (GetCurrentBitmap() == mPressedBitmap)
            mButton->FUN_004d016b(mPicture, &mRectangle, GetScreenIndex());
        else
            mButton->FUN_004cff8b(mPicture, &mRectangle, GetScreenIndex());
        mHasPicture = true;
    } else
        mHasPicture = false;
    return UIButton::CopyData();
}

S32 EEUIFMGStatusButton::DrawPolygons()
{
    GERhombus unused;

    if (mHasPicture) {
        mPicture->SetColor(GEColor(1.0f, 1.0f, 1.0f));
        GetRasterizer()->Draw(mPicture, GetScreenIndex());
        if (!mCanBeHad) {
            mDither->SetLocation(GE2DPoint(mCopiedDrawRectangle.GetLeft(), mCopiedDrawRectangle.GetTop()));
            GetRasterizer()->Draw(mDither, GetScreenIndex());
        }
    }
    return UIButton::DrawPolygons();
}

S32 EEUIFMGStatusButton::DrawText()
{
    if (mShowsCount)
        mForm->DrawClippedText(mRectangle, mBuildQueue, this);
    return UIButton::DrawText();
}

bool EEUIFMGStatusButton::GetHelpString(UWideString &text) const
{
    UWideString other;
    UWideString format;
    UWideString key;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    U32 time = 0;

    if (mIsOrder) {
#ifdef PORT
        S32 resource;
        bool isSale;

        if (IsConquest() && GetTrade(mOrder, resource, isSale)) {      // aoc:0066ebdf
            gResource->GetString(kStringTrade + isSale, format);
            gResource->GetString(kStringResources + resource, other);
            sprintf(text, "%s %d %s", (const char *)format, kTradeAmount, (const char *)other);
            gResource->GetString(kStringTrade + 2, other);
            text += " ";
            text += other;
            gResource->GetString(kStringResources + kGold, other);
            sprintf(format, " %d %s", GetMarketPrice(player, resource, isSale), (const char *)other);
            text += format;
        } else
#endif
        gResource->GetString(mOrder + kStringOrders, text);
        if ((mOrder == kOrderConvert || mOrder == kOrderAssimilate) && player->mPredictedSelection->FUN_0055d82a() > 0) {
            EEComplexUnit *unit = player->mPredictedSelection->FUN_0055d81b(0);

            if (unit != NULL && unit->GetClass()->GetIsPriest()) {
                text += ": ";
                gResource->GetString(kStringPower, format);
                text += format;
                text += ": ";
#ifdef PORT
                sprintf(other, "%d", unit->GetClass()->GetPowerToConvert(unit->GetComplexUnit()));
#else
                sprintf(other, "%d", dynamic_cast<EEUCBasicPriest *>(unit->GetClass())->FUN_005ffeea(unit->GetComplexUnit()));
#endif
                text += other;
            }
        }

        EEButtonObject *button = EEButtonObject::FUN_005bb037(mOrder);

        if (button != NULL && button->FUN_00652643() != NULL) {
            button->FUN_00652643()->GetHotKeyName(key);
            text = text + " (" + key + ")";
        }
    } else {
        text = UWideString("");

        EETechTreeNode *node = player->GetTechTree()->FUN_004019a1(mTechnology);

        if (node != NULL) {
            EEUnitClass *unitClass;

            if (node->mData->mObject > 0 && (unitClass = EEUnitClass::DAT_009418a0[node->mData->mObject]) != NULL) {
                if (player->mUpgrades[unitClass->GetIndex()]->mName.GetLength() == 0)
                    gResource->GetString(EEUnitClass::DAT_009418a0[node->mData->mObject]->mNameString, text);
                else
                    text = player->mUpgrades[unitClass->GetIndex()]->mName;
                time = unitClass->FUN_00605692();
            } else {
                gResource->GetString(node->mData->mNameString, format);
                sprintf(text, "%s", (const char *)format);
            }
            text += ": ";
            if (node->mData->mKind != kTechCalamity)
                node->FUN_005be9f9(other, mUnitClass, 1.0f);
            else {
                EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());

                gResource->GetString(kStringPower, format);
                other = format;
                other += ": ";
#ifdef PORT
                sprintf(format, "%d", calamity != NULL ? calamity->FUN_004a8a22() : 0);
#else
                sprintf(format, "%d", calamity->FUN_004a8a22());
#endif
                other += format;
            }
            text += other;
            if (time > 1) {
                gResource->GetString(kStringCount, format);
                sprintf(other, " %s: %d", (const char *)format, time);
                text += other;
            }
            if (node->mData->mMakesObject && node->mData->mNameString > 0) {
                gResource->GetString(node->mData->mNameString, format);
                text += " ";
                text += format;
            }
            if (node->FUN_00652668() != NULL) {
                node->FUN_00652668()->GetHotKeyName(key);
                text = text + " (" + key + ")";
            }
        }
    }
    SPEND(20, EEWorld::DAT_00918300.mUnknown9c0.size());
    return true;
}

void EEUIFMGStatusButton::FUN_00658032()
{
    ButtonDown();
}

void EEUIFMGStatusButton::FUN_0065803a()
{
    if (mState == kButtonPressed)
        ButtonUp();
}

S32 EEUIFMGStatusButton::MouseRButtonDown()
{
    if (!mIsOrder) {
        CaptureMouse();
        UIButton::ButtonDown();
    }
    return 0;
}

S32 EEUIFMGStatusButton::MouseRButtonUp()
{
    bool canBeFive = false;

    ReleaseCapturedMouse();
    if (mIsOrder)
        ButtonUp();
    else if (mRectangle.Contains(GetMouseLocation())) {
        EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology);

        if (node->mData->mKind != kTechCalamity) {
            if (node->mData->mObject > 0) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[node->mData->mObject];

                if (unitClass != NULL) {
                    if ((unitClass->Slot54() && !IsShipClass(unitClass->mClassType))
                        || node->mData->mKind == kTechWall || unitClass->mClassType == kClassGate
                        || node->mData->mKind == kTechHeal)
                        canBeFive = false;
                    else
                        canBeFive = true;
                }
            }
            DAT_0091984c->ProcessLocalUserInput(
                new EEMRemoveTechnology(mUnitID, mTechnology, false, canBeFive && ShiftKeyPressed()), 0xff);
        }
        UIButton::ButtonUp();
    }
    return 0;
}

void EEUIFMGStatusButton::FUN_00658176()
{
#ifdef PORT
    if (GiveConquestOrder()) {
        PLAY(kSoundPlacing);
        return;
    }
#endif
    switch (mOrder) {
    case kOrderBuild:
        gUIManager->FUN_0065876d();
        break;
    case kOrderBack:
        gUIManager->FUN_00658758();
        break;
    case kOrderUnload: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;
        EEComplexUnit *unit;

        if (FUN_006631f5(unit) == true && unit->mClass->mClassType == kClassFortress)
            DAT_0091984c->ProcessLocalUserInput(new EEMUnloadTransport(unit->mUnitID, unit->mTileX, unit->mTileY), 0xff);
        else {
            form->mUnknown5de = true;
            gMouse->mPointer = 12;
            StartMode(form, kModeUnload);
        }
        break;
    }
    case kOrderStop:
        DAT_0091984c->ProcessLocalUserInput(new EEMStopActiveGroup, 0xff);
        ((EEUIFMainGame *)mForm)->FUN_0064fc01(kModeUsual);
        break;
    case kOrderDisband:
        DAT_0091984c->ProcessLocalUserInput(new EEMDisband, 0xff);
        ((EEUIFMainGame *)mForm)->FUN_0064fc01(kModeUsual);
        break;
    case kOrderSelfDestruct:
        DAT_0091984c->ProcessLocalUserInput(new EEMSelfDestruct, 0xff);
        ((EEUIFMainGame *)mForm)->FUN_0064fc01(kModeUsual);
        break;
    case kOrderTimedRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport12);
        break;
    }
    case kOrderAttackGround: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        form->mUnknown5de = true;
        gMouse->mPointer = 23;
        StartMode(form, kModeAttackGround);
        break;
    }
    case kOrderRallyPoint: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeRallyPoint);
        break;
    }
    case kOrderFighterRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport8);
        break;
    }
    case kOrderBomberRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport9);
        break;
    }
    case kOrderAtomicRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport10);
        break;
    }
    case kOrderTimedRally13: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport15);
        break;
    }
    case kOrderTimedFighterRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport14);
        break;
    }
    case kOrderTimedBomberRally: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        StartMode(form, kModeAirport13);
        break;
    }
    case kOrderRepairMechs:
    case kOrderHeal:
        ((EEUIFMainGame *)mForm)->mUnknown5de = true;
        ((EEUIFMainGame *)mForm)->FUN_0064fb30();
        break;
    case kOrderPatrol:
        DAT_0091984c->ProcessLocalUserInput(new EEMPatrol(0xffffffff), 0xff);
        break;
    case kOrderReplantFarms:
        DAT_0091984c->ProcessLocalUserInput(new EEMReplantFarms(0xffffffff), 0xff);
        break;
    case kOrderClearAirport:
        DAT_0091984c->ProcessLocalUserInput(new EEMClearAirportCommands, 0xff);
        break;
    case kOrderExplore:
        DAT_0091984c->ProcessLocalUserInput(new EEMExplore, 0xff);
        break;
    case kOrderGarrison: {
        EEUIFMainGame *form = (EEUIFMainGame *)mForm;

        form->mUnknown5de = true;
        gMouse->mPointer = 21;
        StartMode(form, kModeGarrison);
        break;
    }
    case kOrderLock:
        DAT_0091984c->ProcessLocalUserInput(new EEMLockUnlock(true), 0xff);
        break;
    case kOrderUnlock:
        DAT_0091984c->ProcessLocalUserInput(new EEMLockUnlock(false), 0xff);
        break;
    case kOrderBehavior:
        gUIManager->GetUnknown12c()->GetEntityGroup(kBehaviorGroup)->Enable();
        gUIManager->GetUnknown12c()->GetBackgroundByID(kBehaviorBackground)->SetVisibility(true);
        break;
    case kOrderFormation:
        gUIManager->GetUnknown12c()->GetEntityGroup(kFormationGroup)->Enable();
        gUIManager->GetUnknown12c()->GetBackgroundByID(kFormationBackground)->SetVisibility(true);
        break;
    }
    SPEND(8, EEWorld::DAT_00918300.mUnknown9c0.size());
    PLAY(kSoundPlacing);
}

void EEUIFMGStatusButton::FUN_00658587(U32 order)
{
    FUN_0065787c();
    mCount = 0;
    mIsOrder = true;
    mOrder = order;
    mButton = EEButtonObject::FUN_005bb037(order);
    mButton->FUN_004cfdcd();
}

void EEUIFMGStatusButton::FUN_006585bf(S32 technology, U32 unitClass, U32 unitID)
{
    FUN_0065787c();
    mIsOrder = false;
    mCount = 0;
    mTechnology = technology;
    mUnitClass = unitClass;
    mUnitID = unitID;
    EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(mTechnology);

    mButton = node->mButton;
    mButton->FUN_004cfdcd();
}

void EEUIFMGStatusButton::SetLocation(const GE2DPoint &location)
{
    GE2DPoint place;

    place = location;

    place.SetX(place.GetX() + 3.0f);
    place.SetY(place.GetY() + 1.0f);
    mPicture->SetLocation(location);
    mBuildQueue->SetLocation(place);
    UIButton::SetLocation(location);
}

void EEUIFMGStatusButton::TabbedFrom()
{
    if (mState == kButtonPressed)
        FUN_0065803a();
    else
        UIButton::TabbedFrom();
}

void EEUIFMGStatusButton::TabbedTo()
{
    UIButton::TabbedTo();
}

void EEUIManager::FUN_00658758()
{
    EEUIFMGMainGroup *panel = (EEUIFMGMainGroup *)mUnknown12c->mGroups[kGroupMain];

    panel->mUnknown18 = 0;
    panel->mUnknown21 = true;
}

void EEUIManager::FUN_0065876d()
{
    EEUIFMGMainGroup *panel = (EEUIFMGMainGroup *)mUnknown12c->mGroups[kGroupMain];

    panel->mUnknown18 = 1;
    panel->mUnknown21 = true;
}

#ifdef PORT
void EEUIFMGStatusButton::StretchPictures(float x, float y)
{
    UIButton::StretchPictures(x, y);
    mDither->Stretch(x, y);
}
#endif
