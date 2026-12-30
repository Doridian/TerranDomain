#include "Class_005900bb.h"

#include "../lle/GEColor.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEUIFSERBBrush.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

const S32 kStringBrush = 0x5014;                // the title, then a size each (our name)

// the button of a size, below what was before (our name)
#define ADD_SIZE(size, isChecked) \
    location.SetY(mSizes[size - 1]->GetRectangle().GetBottom() + 1.0f); \
    gResource->GetString(kStringBrush + 1 + size, text); \
    mSizes[size] = new EEUIFSERBBrush(this, size, 2 + size, text, font, location, form, index, isChecked); \
    index++; \
    label = mSizes[size]->GetTextLabel()->GetGEText(); \
    label->SetIsTransparent(true); \
    label->SetFgColor(TEXT_COLOR); \
    form->AddControl(mSizes[size], 2); \
    form->AddControl(mSizes[size], 3)

Class_005900bb::Class_005900bb(U32 &index, const GE2DPoint &place, UIForm *form, GEFont *font)
{
    GE2DPoint location(place);
    UWideString text;
    GEText *label;

    mIsShown = false;
    gResource->GetString(kStringBrush, text);
    mLabel = new UITextLabel(text, font, 7, GERectangle(location, 100.0f, font->GetHeight()), form, kLabelSingleLine,
                             index, 0);
    index++;
    label = mLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mLabel->SetAlignment(1);
    mLabel->SetBgOpacity(0.4f);
    form->AddControl(mLabel, 2);
    form->AddControl(mLabel, 3);

    location.SetY(mLabel->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(kStringBrush + 1, text);
    mSizes[0] = new EEUIFSERBBrush(this, 0, 2, text, font, location, form, index, true);
    index++;
    label = mSizes[0]->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    ADD_SIZE(1, false);
    ADD_SIZE(2, false);
    ADD_SIZE(3, false);
    ADD_SIZE(4, false);
    form->AddControl(mSizes[0], 2);
    form->AddControl(mSizes[0], 3);
    mSize = mSizes[0]->mSize;
    mIsBetween = false;
}

Class_005900bb::~Class_005900bb()
{
    for (U32 i = 0; i < kSizeCount; i++)
        delete mSizes[i];
    delete mLabel;
}

void Class_005900bb::FUN_0059051e(PASSED x, PASSED y, bool isBetween)
{
    if (!isBetween) {
        KEPT size = mSize;
        mArea.SetLeft((S32)(x - size));
        mArea.SetTop((S32)(y - size));
        mArea.SetRight((S32)(size + x));
        mArea.SetBottom((S32)(size + y));
        mIsBetween = false;
    } else {
        x += 0.5f;
        y += 0.5f;
        KEPT size = mSize;
        mArea.SetLeft((S32)(x - size - 1.0f));
        mArea.SetTop((S32)(y - size - 1.0f));
        mArea.SetRight((S32)(size + x));
        mArea.SetBottom((S32)(size + y));
        mIsBetween = true;
    }
}
