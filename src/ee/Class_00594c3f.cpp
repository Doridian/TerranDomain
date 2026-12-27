#include "Class_00594c3f.h"

#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UILayoutUtility.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEUICPortrait.h"
#include "EEUIFMGAttribute.h"
#include "EEUIFMGStatusBar.h"
#include "EmpireEarth.h"

const S32 kPageUnit = 6;                        // the page's group in the form (our name)

Class_00594c3f::Class_00594c3f(U32 &id, U32 &index, UIForm *form)
{
    UILayoutUtility layout;
    UWideString text("");
    GERectangle rectangle;
    GE2DPoint location;
    GEText *label;
    float width;

    mBox = new EEUIFMGStatusBox(form);

    rectangle.SetLeft(6.0f);
    rectangle.SetTop(451.0f);
    rectangle.SetRight(36.0f);
    rectangle.SetBottom(481.0f);
    mPortrait = new EEUICPortrait(form, rectangle, id, index, false);
    form->AddControl(mPortrait, kPageUnit);
    mBox->mPortrait = mPortrait;
    mPortrait->SetDisplayMode(kDisplayHidden);
    id++;
    index++;

    location.SetX(mPortrait->GetRectangle().GetRight() + 4.0f);
    location.SetY(mPortrait->GetRectangle().GetTop());
    mName = new UITextLabel(text, gFontTahoma12, id, GERectangle(location, 200.0f, 15.0f), form, kLabelSingleLine,
        index, 0);
    label = mName->GetGEText();
    label->SetFgColor(GEColor(0.0f, 0.0f, 0.0f));
    label->SetIsTransparent(true);
    form->AddControl(mName, kPageUnit);
    mBox->mName = mName;
    mName->SetDisplayMode(kDisplayHidden);
    id++;
    index++;

    layout.SetLeft(kLayoutFromLeft, 6.0f);
    layout.SetRight(kLayoutFromLeft, 57.0f);
    layout.SetTop(kLayoutFromRight, 111.0f);
    layout.SetBottom(kLayoutFromRight, 76.0f);
    layout.CalculateRectangle(form->GetRectangle(), rectangle, false);
    mHitPoints = new EEUIFMGStatusBar(id, index, layout, 800, 600, rectangle, form, true, true);
    form->AddControl(mHitPoints, kPageUnit);
    mBox->mHitPoints = mHitPoints;
    mHitPoints->SetDisplayMode(kDisplayHidden);
    id++;
    index++;

    layout.SetLeft(kLayoutFromLeft, 6.0f);
    layout.SetRight(kLayoutFromLeft, 57.0f);
    layout.SetTop(kLayoutFromRight, 74.0f);
    layout.SetBottom(kLayoutFromRight, 39.0f);
    layout.CalculateRectangle(form->GetRectangle(), rectangle, false);
    mPower = new EEUIFMGStatusBar(id, index, layout, 800, 600, rectangle, form, true, true);
    form->AddControl(mPower, kPageUnit);
    mBox->mPower = mPower;
    mPower->SetDisplayMode(kDisplayHidden);
    id++;
    index++;

    for (U32 i = 0; i < kMaxAttributes; i++) {
        location.SetX(i < kFirstColumnSize ? 62.0f : 156.0f);
        location.SetY(i < kFirstColumnSize ? i * 20.0f + 466.0f : (i - kFirstColumnSize) * 20.0f + 486.0f);
        rectangle.SetTop(location.GetY());
        rectangle.SetLeft(location.GetX());
        width = (float)(i < kFirstColumnSize ? 57 : 48);
        rectangle.SetRight(location.GetX() + width + 19.0f);
        rectangle.SetBottom(rectangle.GetTop() + 17.0f);
        mAttributes[i] = new EEUIFMGAttribute(gFontTahoma10, form, rectangle, index, id, GEColor(0.0f, 0.0f, 0.0f), true, 0);
        form->AddControl(mAttributes[i], kPageUnit);
        mAttributes[i]->SetDisplayMode(kDisplayHidden);
        id++;
        index++;

        location.SetX(rectangle.GetLeft() + 19.0f);
        mLabels[i] = new UITextLabel(text, gFontTahoma12, id, GERectangle(location, width, 17.0f), form, kLabelSingleLine,
            index, 0);
        label = mLabels[i]->GetGEText();
        label->SetFgColor(GEColor(0.0f, 0.0f, 0.0f));
        label->SetIsTransparent(true);
        mLabels[i]->SetAlignment(2);
        form->AddControl(mLabels[i], kPageUnit);
        mLabels[i]->SetDisplayMode(kDisplayHidden);
        id++;
        index++;
        if (i < kFirstColumnSize)
            mBox->SetAttribute(i, mAttributes[i], mLabels[i]);
        else
            mBox->SetSecondAttribute(i - kFirstColumnSize, mAttributes[i], mLabels[i]);
    }

    gResource->GetString(0x76d7, text);
    mUnknown58 = new UITextLabel(text, gFontTahoma12, id, GERectangle(GE2DPoint(156.0f, 466.0f), 85.0f, 17.0f), form, kLabelSingleLine,
        index, 0);
    mUnknown58->SetAlignment(1);
    label = mUnknown58->GetGEText();
    label->SetFgColor(GEColor(0.0f, 0.0f, 0.0f));
    label->SetIsTransparent(true);
    form->AddControl(mUnknown58, kPageUnit);
    mBox->mUnknown98 = mUnknown58;
    mUnknown58->SetDisplayMode(kDisplayHidden);
    id++;
    index++;
}

Class_00594c3f::~Class_00594c3f()
{
    delete mBox;
    delete mPortrait;
    delete mUnknown58;
    delete mHitPoints;
    delete mPower;
    delete mName;
    for (U32 i = 0; i < kMaxAttributes; i++) {
        delete mAttributes[i];
        delete mLabels[i];
    }
}

void Class_00594c3f::FUN_005952c4(EEUnit *unit)
{
    mBox->FUN_006549c1(unit);
}
