#include "EEUIFSERBBrush.h"

#include "Class_005900bb.h"

EEUIFSERBBrush::EEUIFSERBBrush(Class_005900bb *brush, U32 size, U32 id, const UWideString &text, GEFont *font,
                               const GE2DPoint &location, UIForm *form, U32 index, bool isChecked)
    : UIRadioButton(id, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0, false, isChecked, false), mBrush(brush), mSize(size)
{
    SetBgOpacity(0.4f);
}

void EEUIFSERBBrush::Check()
{
    mBrush->mSize = mSize;
    UIRadioButton::Check();
}
