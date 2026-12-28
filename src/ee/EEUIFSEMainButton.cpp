#include "EEUIFSEMainButton.h"

#include "../lle/GEBitmap.h"
#include "../lle/GERectangle.h"
#include "../lle/GETexture.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EERenderObject.h"
#include "EEUIFScenarioEditor.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EEUIFSEMainButton::EEUIFSEMainButton(U32 id, unsigned char entityGroup, GETexture *texture, const GE2DPoint &picture,
                                     const GE2DPoint &pressedPicture, const GE2DPoint &location, UIForm *form, U32 page,
                                     U32 index, bool isChecked)
    : UIRadioButton(id, UWideString(""), gFontArial10, GERectangle(location, 32.0f, 32.0f), form, index, 0, false,
                    isChecked, false)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;

    mUncheckedBitmap = new GEBitmap;
    mPage = page;
    mUncheckedBitmap->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    leftTop.SetU(picture.GetX() / texture->GetWidth());
    leftTop.SetV(picture.GetY() / texture->GetHeight());
    rightBottom.SetU((32.0f + picture.GetX()) / texture->GetWidth());
    const float &theValue = 32.0f;
    rightBottom.SetV((32.0f + picture.GetY()) / texture->GetHeight());
    rightTop.SetU(rightBottom.GetU());
    rightTop.SetV(leftTop.GetV());
    leftBottom.SetU(leftTop.GetU());
    leftBottom.SetV(rightBottom.GetV());
    mUncheckedBitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    mUncheckedBitmap->SetScale(32.0f / texture->GetWidth(), theValue / texture->GetHeight());
    mPressedBitmap = new GEBitmap;
    mPressedBitmap->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    leftTop.SetU(pressedPicture.GetX() / texture->GetWidth());
    leftTop.SetV(pressedPicture.GetY() / texture->GetHeight());
    rightBottom.SetU((pressedPicture.GetX() + 32.0f) / texture->GetWidth());
    rightBottom.SetV((pressedPicture.GetY() + 32.0f) / texture->GetHeight());
    rightTop.SetU(rightBottom.GetU());
    rightTop.SetV(leftTop.GetV());
    leftBottom.SetU(leftTop.GetU());
    leftBottom.SetV(rightBottom.GetV());
    mPressedBitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    const float &value = 32.0f;
    mPressedBitmap->SetScale(32.0f / texture->GetWidth(), value / texture->GetHeight());
    SetNormalBitmap(mUncheckedBitmap);
    SetPressedBitmap(mPressedBitmap);
    SetBitmapDrawOffset(GE2DPoint(0.0f, 0.0f));
    mEditor = (EEUIFScenarioEditor *)form;
    mEntityGroup = entityGroup;
}

EEUIFSEMainButton::~EEUIFSEMainButton()
{
    mUncheckedBitmap->Dereference();
    mPressedBitmap->Dereference();
}

void EEUIFSEMainButton::Check()
{
    UIRadioButton::Check();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00661b9e(mEntityGroup, mPage);
    else
        mEditor->FUN_0058f1e4(mEntityGroup, mPage);
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mPressedBitmap);
}

void EEUIFSEMainButton::FUN_0059162b()
{
    UIRadioButton::Check();
    mEditor->FUN_0058f1e4(mEntityGroup, mPage);
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mPressedBitmap);
}

void EEUIFSEMainButton::UnCheck()
{
    UIRadioButton::UnCheck();
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mUncheckedBitmap);
}
