#define GE2DPOINT_COPY_IMPORTED     // the DLL's copy constructor of GE2DPoint
// EEUICPortrait: the selected unit's picture in the panel of the game.
#include "EEUICPortrait.h"

#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEText.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIFontTable.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEButtonObject.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

// (our names)
const U32 kPortraitFont = 54;
const U32 kNoImprovement = 16;
const U32 kSoundTakenBack = 0x207;
const S32 kStringImprovement = 0x2afc;
const S32 kStringProduct = 0x2afd;
const U32 kMostImprovements = 47;               // rows of the world's table: the most that is shown,
const U32 kImprovementTime = 0x39;              // and how long each kind takes, for the first and later

#define PLAY(sound) \
    gSoundManager->Play(EESoundObject::FUN_00405a58(sound)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL)

EEUICPortrait::EEUICPortrait(UIForm *form, const GERectangle &rectangle, U32 id, U32 index, bool isEditor)
    : UIControl(0, id, rectangle, form, index, 0)
{
    mPicture = new GEBitmap;
    mPicture->SetLocation(rectangle.GetTopLeft());
    mProductBar = new GERhombus;
    mProductBar->SetColor(GEColor(0.15f, 1.0f, 0.15f));
    mProductBar->SetOpacity(0.5f);
    mImprovementBar = new GERhombus;
    mImprovementBar->SetColor(GEColor(1.0f, 1.0f, 0.15f));
    mImprovementBar->SetOpacity(0.5f);
    mRemainder = new GERhombus;
    mRemainder->SetRectangle(rectangle);
    mRemainder->SetColor(GEColor(1.0f, 0.15f, 0.15f));
    mRemainder->SetOpacity(0.5f);
    mIsEditor = isEditor;
    mHasProduct = false;
    mHasImprovement = false;
    mUnit = NULL;
    mImprovementCount = 0;
    mText = new GEText(UIFontTable::CreateClosestFont(kPortraitFont, (U32)(rectangle.GetHeight() * 0.5f)));
    mText->SetAlignment(kTextRight);
    mText->SetIsTransparent(true);
    mText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mText->SetLocation(rectangle.GetTopRight());
}

EEUICPortrait::~EEUICPortrait()
{
    delete mProductBar;
    delete mRemainder;
    delete mImprovementBar;
    delete mText;
    if (mUnit != NULL) {
        mButton->FUN_004d031c();
        mUnit->FUN_004fcad3();
    }
    mPicture->Dereference();
}

void EEUICPortrait::FUN_006422bb(GERectangle &improvement, GERectangle &product) const
{
    improvement = mRectangle;
    product = mRectangle;
    if (mHasImprovement == true && mHasProduct == true) {
        product.SetBottom(product.GetTop() + product.GetHeight() * 0.5f);
        improvement.SetTop(product.GetTop() + 1.0f);
    }
}

S32 EEUICPortrait::DrawPolygons()
{
    GERectangle rectangle;
    S32 result = UIControl::DrawPolygons();

    result = GetRasterizer()->Draw(mPicture, GetScreenIndex());
    if (mHasProduct) {
        result = GetRasterizer()->Draw(mProductBar, GetScreenIndex());
        rectangle.SetLeft(mProductBar->GetRectangle().GetRight());
        rectangle.SetRight(mCopiedDrawRectangle.GetRight() + 1.0f);
        rectangle.SetTop(mProductBar->GetRectangle().GetTop());
        rectangle.SetBottom(mProductBar->GetRectangle().GetBottom());
        mRemainder->SetRectangle(rectangle);
        result = GetRasterizer()->Draw(mRemainder, GetScreenIndex());
    }
    if (mHasImprovement) {
        result = GetRasterizer()->Draw(mImprovementBar, GetScreenIndex());
        rectangle.SetLeft(mImprovementBar->GetRectangle().GetRight());
        rectangle.SetRight(mCopiedDrawRectangle.GetRight() + 1.0f);
        rectangle.SetTop(mImprovementBar->GetRectangle().GetTop());
        rectangle.SetBottom(mImprovementBar->GetRectangle().GetBottom());
        mRemainder->SetRectangle(rectangle);
        result = GetRasterizer()->Draw(mRemainder, GetScreenIndex());
    }
    return result;
}

S32 EEUICPortrait::DrawText()
{
    mDrawCount--;
    S32 result = 0;

    if (mImprovementCount > 0)
        result = GetForm()->DrawClippedText(mCopiedDrawRectangle, mText, this);
    return result;
}

bool EEUICPortrait::GetHelpString(UWideString &text) const
{
    GERectangle improvement;
    GERectangle product;
    UWideString name;
    UWideString format;
    UWideString whole;
    bool result = true;

    // the same twice each, as in the original
    if (mHasImprovement == true && mHasProduct == true) {
        FUN_006422bb(improvement, product);
        if (product.Contains(GetMouseLocation()) && mUnit->GetClass()->Slot48() == true) {
            gResource->GetString(kStringProduct, format);

            EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(
                mUnit->GetComplexUnit()->GetUnknown25c());

            if (node != NULL) {
                if (node->mData->mMakesObject == true)
                    gResource->GetString(EEUnitClass::DAT_009418a0[node->GetMadeObject()]->GetNameString(), name);
                else
                    gResource->GetString(node->mData->mNameString, name);
                sprintf(whole, format, (const char *)name);
            } else
                result = false;
        } else {
            gResource->GetString(kStringImprovement, format);

            U32 improvementKind = mUnit->GetPlayer()->FUN_00642e3d(mUnit->GetClass()->GetIndex());

            mUnit->GetUpgrade()->FUN_00627915(name, improvementKind);
            sprintf(whole, format, (const char *)name);
        }
    } else if (mHasImprovement == true) {
        gResource->GetString(kStringImprovement, format);

        U32 improvementKind = mUnit->GetPlayer()->FUN_00642e3d(mUnit->GetClass()->GetIndex());

        mUnit->GetUpgrade()->FUN_00627915(name, improvementKind);
        sprintf(whole, format, (const char *)name);
    } else if (mHasProduct == true && mUnit->GetClass()->Slot48() == true) {
        gResource->GetString(kStringProduct, format);

        EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(
            mUnit->GetComplexUnit()->GetUnknown25c());

        if (node != NULL) {
            if (node->mData->mMakesObject == true)
                gResource->GetString(EEUnitClass::DAT_009418a0[node->GetMadeObject()]->GetNameString(), name);
            else
                gResource->GetString(node->mData->mNameString, name);
            sprintf(whole, format, (const char *)name);
        } else
            result = false;
    } else
        result = false;
    text = whole;
    return result;
}

S32 EEUICPortrait::MouseLButtonDown()
{
    GERectangle improvementPlace;
    GERectangle productPlace;

    if (mUnit != NULL && mUnit->mHitPoints > 0 && mUnit->mLink != NULL) {
        EEComplexUnit *unit = mUnit->GetComplexUnit();
        S32 technology = unit->GetUnknown25c();
        U32 improvement = unit->GetPlayer()->FUN_00642e3d(unit->GetClass()->GetIndex());

        if (technology != kNoTechnology) {
            if (improvement != kNoImprovement) {
                FUN_006422bb(improvementPlace, productPlace);
                if (mHasProduct && productPlace.Contains(GetMouseLocation())) {
                    if (mUnit->GetClass()->Slot48()) {
                        DAT_0091984c->ProcessLocalUserInput(new EEMRemoveTechnology(unit->GetUnitID(), technology, true, false), 0xff);
                        PLAY(kSoundTakenBack);
                    }
                } else if (mHasImprovement) {
                    DAT_0091984c->ProcessLocalUserInput(new EEMRemoveImprovement(unit->GetUnitID(), improvement), 0xff);
                    PLAY(kSoundTakenBack);
                }
            } else if (mUnit->GetClass()->Slot48()) {
                DAT_0091984c->ProcessLocalUserInput(new EEMRemoveTechnology(unit->GetUnitID(), technology, true, false), 0xff);
                PLAY(kSoundTakenBack);
            }
        } else if (improvement != kNoImprovement) {
            DAT_0091984c->ProcessLocalUserInput(new EEMRemoveImprovement(unit->GetUnitID(), improvement), 0xff);
            PLAY(kSoundTakenBack);
        }
    }
    return 0;
}

S32 EEUICPortrait::MouseMove(const GE2DPoint &)
{
    if (mHasProduct && mHasImprovement)
        mForm->UpdateHelpString();
    return 0;
}

S32 EEUICPortrait::MouseRButtonDown()
{
    return MouseLButtonDown();
}

void EEUICPortrait::FUN_006428d7(EEUnit *unit)
{
    if (mUnit != NULL) {
        mButton->FUN_004d031c();
        mUnit->FUN_004fcad3();
    }
    mUnit = unit;
    if (mUnit != NULL) {
        mUnit->Reference();
        mButton = mUnit->GetUpgrade()->mButton;
        mButton->FUN_004cfdcd();
        mPicture->SetTexture(mButton->GetTexture(), DAT_00918ea8.mValues.mScreenID);
        mButton->FUN_004cff8b(mPicture, &mRectangle, DAT_00918ea8.mValues.mScreenID);
        mHasProduct = false;
        mHasImprovement = false;
        SetDirty(true);
        FUN_0064297d();
    }
}

void EEUICPortrait::FUN_0064297d()
{
    GERectangle rectangle;
    U32 oldCount = mImprovementCount;
    bool hadProduct = mHasProduct;
    bool hadImprovement = mHasImprovement;
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    U32 count = 0;

    if (unit != NULL) {
        if (unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer()) {
            if (unit->mUnknown27c > 0) {
                mHasProduct = true;
                SetDirty(true);
            } else if (mHasProduct) {
                mHasProduct = false;
                SetDirty(true);
            }

            U32 improvement = unit->GetPlayer()->FUN_00642e3d(unit->GetClass()->GetIndex());

            if (improvement != kNoImprovement) {
                mHasImprovement = true;
                SetDirty(true);
            } else if (mHasImprovement) {
                mHasImprovement = false;
                SetDirty(true);
            }
            if (mHasImprovement == true && mHasProduct == true) {
                EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(unit->GetUnknown25c());
                EEUnitClassUpgrade *upgrade = NULL;
                float factor;

                if (node->mData->mMakesObject && (upgrade = mUnit->GetPlayer()->GetUpgrade(node->GetMadeObject())) != NULL)
                    factor = upgrade->mUnknown94;
                else
                    factor = 1.0f;

                S32 time = (S32)(node->FUN_005be76b() * factor + 0.5f);

                rectangle.SetTopLeft(mRectangle.GetTopLeft());
                rectangle.SetBottom(mRectangle.GetHeight() * 0.5f + rectangle.GetTop() + 1.0f);
                rectangle.SetRight((KEPT)(time - unit->mUnknown27c) / (KEPT)time * mRectangle.GetWidth() + rectangle.GetLeft());
                mProductBar->SetRectangle(rectangle);

                S32 whole = unit->GetUpgrade()->GetLevel(improvement) == 1
                                ? DAT_00917bb0.GetField_10(improvement + kImprovementTime)
                                : DAT_00917bb0.GetField_14(improvement + kImprovementTime);

                rectangle.SetLeft(mRectangle.GetLeft());

                float left = rectangle.GetLeft();

                rectangle.SetRight(mRectangle.GetWidth()
                                       * (((KEPT)whole - unit->GetPlayer()->FUN_00642e87(unit->GetClass()->GetIndex()))
                                          / (KEPT)whole)
                                   + left + 1.0f);
                rectangle.SetTop(mRectangle.GetHeight() * 0.5f + mRectangle.GetTop());
                rectangle.SetBottom(mRectangle.GetBottom() + 1.0f);
                mImprovementBar->SetRectangle(rectangle);
            } else if (mHasImprovement == true) {
                S32 whole = unit->GetUpgrade()->GetLevel(improvement) == 1
                                ? DAT_00917bb0.GetField_10(improvement + kImprovementTime)
                                : DAT_00917bb0.GetField_14(improvement + kImprovementTime);

                rectangle.SetLeft(mRectangle.GetLeft());

                float left = rectangle.GetLeft();

                rectangle.SetRight(mRectangle.GetWidth()
                                       * (((KEPT)whole - unit->GetPlayer()->FUN_00642e87(unit->GetClass()->GetIndex()))
                                          / (KEPT)whole)
                                   + left + 1.0f);
                rectangle.SetTop(mRectangle.GetTop());
                rectangle.SetBottom(mRectangle.GetBottom() + 1.0f);
                mImprovementBar->SetRectangle(rectangle);
            } else if (mHasProduct == true) {
                EETechTreeNode *node = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_004019a1(unit->GetUnknown25c());

                if (node != NULL) {
                    EEUnitClassUpgrade *upgrade = NULL;
                    float factor;

                    if (node->mData->mMakesObject && (upgrade = mUnit->GetPlayer()->GetUpgrade(node->GetMadeObject())) != NULL)
                        factor = upgrade->mUnknown94;
                    else
                        factor = 1.0f;

                    S32 time = (S32)(node->FUN_005be76b() * factor + 0.5f);

                    rectangle.SetTopLeft(GE2DPoint(mRectangle.GetLeft(), mRectangle.GetTop()));
                    rectangle.SetBottom(mRectangle.GetHeight() + rectangle.GetTop());
                    rectangle.SetRight((KEPT)(time - unit->mUnknown27c) / (KEPT)time * mRectangle.GetWidth()
                                       + rectangle.GetLeft());
                    mProductBar->SetRectangle(rectangle);
                }
            }
        }
        count = unit->GetUpgrade()->GetImprovementCount();
    }
    mImprovementCount = count;
    if (mImprovementCount > (U32)DAT_00917bb0.GetField_10(kMostImprovements))
        mImprovementCount = DAT_00917bb0.GetField_10(kMostImprovements);
    if (mImprovementCount != oldCount) {
        UWideString *text = new UWideString;

        if (mImprovementCount > 0)
            sprintf(*text, "%d", mImprovementCount);
        mText->SetText(*text);
        delete text;
    }
    if (hadImprovement != mHasImprovement || hadProduct != mHasProduct)
        mForm->UpdateHelpString();
}

#ifdef PORT
void EEUICPortrait::StretchPictures(float x, float y)
{
    GEFont *font = UIFontTable::CreateClosestFont(kPortraitFont, (U32)(mRectangle.GetHeight() * 0.5f));

    mPicture->SetLocation(mRectangle.GetTopLeft());
    mPicture->Stretch(x, y);
    mText->SetFont(font);
    font->Dereference();
    mText->SetLocation(mRectangle.GetTopRight());
}
#endif
