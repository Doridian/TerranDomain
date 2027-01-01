// EEUIFError.cpp: message boxes (the file's name from the executable's asserts).
#include "EEUIFError.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEFont.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEWindow.h"
#include "../lle/UFloat.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIFontTable.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "EEUIBGenericBackground.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#define CHECK_ERROR(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFError.cpp", line, #condition)

// the screen that the places are for (our names)
#define kDesignedWidth 1024.0f
#define kDesignedHeight 768.0f
#ifdef PORT
#define TAHOMA16_HEIGHT (gFontTahoma16->GetHeight() * 16.0f / LookGetTextSize(16))  // before it's scaled
#define TEXT_WIDTH ((float)LookGetTextSize(280))
#else
#define TAHOMA16_HEIGHT gFontTahoma16->GetHeight()
#define TEXT_WIDTH 280.0f
#endif

const U32 kErrorFont = 28;                      // the database's row (our name)
const U32 kStringOK = 0x7614;                   // (our names)
const U32 kStringCancel = 0x7611;
const U32 kStringYes = 0x7650;
const U32 kStringNo = 0x7651;

// the kinds of box (our names)
enum {
    kErrorOK = 0,
    kErrorYesNo = 1,
    kErrorYesNoCancel = 2,
    kErrorEdit = 3,
    kErrorCancel = 4
};

static const GEColor DAT_00942618(1.0f, 1.0f, 1.0f);            // the scroll bar's
static const GEColor DAT_00942608(1.0f, 1.0f, 1.0f);            // behind the buttons
static const GEColor DAT_009425f8(0.0f, 0.0f, 0.0f);            // text
static const GEColor DAT_009425e8(0.61f, 0.46f, 0.0f);          // text of a button under the pointer
static const GEColor DAT_009425d8(1.0f, 1.0f, 1.0f);            // behind what is typed
static const GEColor DAT_009425c8(0.61f, 0.46f, 0.0f);          // behind selected text
static const GEColor DAT_009425b8(0.91f, 0.85f, 0.73f);         // the box

EEUIFEBOK::EEUIFEBOK(UIForm *form, U32 index)
    : UIButton(index, NULL, NULL, NULL, GERectangle(GE2DPoint(0.0f, 0.0f), 50.0f, 20.0f), form, index, 1), mFunction(NULL),
      mArgument(NULL)
{
    SetFocusedTextColor(DAT_009425e8);
    mWasPressed = false;
}

S32 EEUIFEBOK::DrawPolygons()
{
    GERhombus area;

    area.SetColor(DAT_00942608);
    area.SetRectangle(mCopiedDrawRectangle);
    area.SetOpacity(0.4f);
    GetRasterizer()->Draw(&area, GetScreenIndex());
    return UIButton::DrawPolygons();
}

void EEUIFEBOK::ButtonUp()
{
    mWasPressed = true;
    UIButton::ButtonUp();
    gUserInterfaceThread->FUN_00661db4(NULL);
}

EEUIFEBCancel::EEUIFEBCancel(UIForm *form, U32 index)
    : UIButton(index, NULL, NULL, NULL, GERectangle(GE2DPoint(0.0f, 0.0f), 50.0f, 20.0f), form, index, 1), mFunction(NULL),
      mArgument(NULL), mClosedForm(NULL)
{
    SetFocusedTextColor(DAT_009425e8);
    mWasPressed = false;
}

S32 EEUIFEBCancel::DrawPolygons()
{
    GERhombus area;

    area.SetColor(DAT_00942608);
    area.SetRectangle(mCopiedDrawRectangle);
    area.SetOpacity(0.4f);
    GetRasterizer()->Draw(&area, GetScreenIndex());
    return UIButton::DrawPolygons();
}

void EEUIFEBCancel::ButtonUp()
{
    mWasPressed = true;
    UIButton::ButtonUp();
    gUserInterfaceThread->FUN_00661db4(mClosedForm);
}

EEUIFError::EEUIFError(UIManager *manager) : UIForm(7, 1, manager, (U32)-1, true)
{
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    UILayoutUtility layout;
    GETextureDescription description;
    GEFont *font;
    GEText *label;

    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));

    mError = new UITextLabel(UWideString(""), font, 0, GERectangle(GE2DPoint(0.0f, 0.0f), TEXT_WIDTH, 135.0f), this,
                             kLabelMultiLine, 0, 0);
    CHECK_ERROR(219, this->mError);
    mError->SetScrollBarBgColor(DAT_00942618);
    mError->SetScrollBarBgOpacity(0.3f);
    mError->SetAlignment(kTextCentered);
    label = mError->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(DAT_009425f8);
    AddControl(mError, 0);

    mOk = new EEUIFEBOK(this, 1);
    CHECK_ERROR(235, this->mOk);
    AddControl(mOk, 0);

    mNo = new EEUIFEBCancel(this, 2);
    CHECK_ERROR(243, this->mNo);
    AddControl(mNo, 0);

    mCancel = new EEUIFEBCancel(this, 3);
    CHECK_ERROR(251, this->mCancel);
    AddControl(mCancel, 0);

    mEditBox = new UIEditBox(4, font, 50, false, GERectangle(GE2DPoint(0.0f, 0.0f), 220.0f, 24.0f), this, 4, 2,
                             false, false);
    CHECK_ERROR(259, this->mEditBox);
    mEditBox->GetGEText()->SetIsTransparent(true);
    mEditBox->GetGEText()->SetFgColor(DAT_009425f8);
    mEditBox->SetSelectedBgColor(DAT_009425c8);
    mEditBox->SetBgColor(DAT_009425d8);
    mEditBox->SetCursorColor(DAT_009425f8);
    AddControl(mEditBox, 0);

    GetEntityGroup(0)->Enable();
    mKind = kErrorOK;

    layout.SetLeft(kLayoutProportional, 295.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 730.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 262.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 506.0f / kDesignedHeight);
    SetLayout(layout);

    description.mPixelDepth = GetManager()->GetUITextureBitDepth();
    description.mHasAlpha = true;
    mFrame = new EEUIBGenericBackground(0, "textures\\EEGenericBack_Gold", description, layout, this, 0, DAT_009425b8,
                                        true, 1.0f, 1.0f, 1.0f, kBackgroundHasFrame | kBackgroundHasLargeCorners);
    font->Dereference();
}

EEUIFError::~EEUIFError()
{
    delete mError;
    delete mOk;
    delete mNo;
    delete mCancel;
    delete mEditBox;
}

void EEUIFError::FUN_0064afd6(const UWideString &text, S32 alignment, void (*callback)(const char *), bool isPassword)
{
    UWideString name;
    GEText *label;

    gResource->GetString(kStringOK, name);
    mOk->SetText(name, gFontTahoma12);
    mOk->SetCallback((void (*)(void *))callback, (void *)mEditBox->GetText(0));
    mOk->SetDisplayMode(1);
    label = mOk->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    mError->SetAlignment(alignment);
    mError->SetText(text);
    mError->SetRectangle(GERectangle(GE2DPoint(0.0f, 0.0f), TEXT_WIDTH, 50.0f));

    mNo->SetDisplayMode(0);
    mCancel->SetDisplayMode(0);
    mEditBox->SetDisplayMode(1);
    SetTabbing(true);
    SetTabStop(mEditBox->GetIndex());
    mEditBox->SetIsPasswordBox(isPassword);

    mKind = kErrorEdit;
    gUserInterfaceThread->FUN_00661dcd(this);
}

void EEUIFError::FUN_0064b13b(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), UIForm *form)
{
    UWideString name;
    GEText *label;

    gResource->GetString(kStringCancel, name);
    mCancel->SetText(name, gFontTahoma12);
    mCancel->SetCallback((void (*)(void *))callback, (void *)argument);
    mCancel->SetDisplayMode(1);
    mCancel->mClosedForm = form;
    label = mCancel->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    mError->SetAlignment(alignment);
    mError->SetText(text);
    mNo->SetDisplayMode(0);
    mOk->SetDisplayMode(0);
    mEditBox->SetDisplayMode(0);

    mKind = kErrorCancel;
    gUserInterfaceThread->FUN_00661dcd(this);
}

void EEUIFError::FUN_0064b244(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), bool isShown)
{
    UWideString name;
    GEText *label;

    gResource->GetString(kStringOK, name);
    mOk->SetText(name, gFontTahoma12);
    mOk->SetCallback((void (*)(void *))callback, (void *)argument);
    mOk->SetDisplayMode(1);
    label = mOk->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    mError->SetAlignment(alignment);
    mError->SetText(text);
    if (isShown)
        mOk->SetDisplayMode(1);
    else
        mOk->SetDisplayMode(0);
    mNo->SetDisplayMode(0);
    mCancel->SetDisplayMode(0);
    mEditBox->SetDisplayMode(0);

    mKind = kErrorOK;
    gUserInterfaceThread->FUN_00661dcd(this);
}

void EEUIFError::FUN_0064b350(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR))
{
    UWideString name;
    GEText *label;

    gResource->GetString(kStringYes, name);
    mOk->SetText(name, gFontTahoma12);
    mOk->SetCallback((void (*)(void *))callback, (void *)argument);
    mOk->SetDisplayMode(1);
    label = mOk->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    gResource->GetString(kStringNo, name);
    mNo->SetText(name, gFontTahoma12);
    mNo->SetCallback((void (*)(void *))other, (void *)argument);
    mNo->SetDisplayMode(1);
    label = mNo->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    mError->SetAlignment(alignment);
    mError->SetText(text);
    mCancel->SetDisplayMode(0);
    mEditBox->SetDisplayMode(0);

    mKind = kErrorYesNo;
    gUserInterfaceThread->FUN_00661dcd(this);
}

void EEUIFError::FUN_0064b4b5(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR))
{
    UWideString name;
    GEText *label;

    gResource->GetString(kStringYes, name);
    mOk->SetText(name, gFontTahoma12);
    mOk->SetCallback((void (*)(void *))callback, (void *)argument);
    mOk->SetDisplayMode(1);
    label = mOk->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    gResource->GetString(kStringNo, name);
    mNo->SetText(name, gFontTahoma12);
    mNo->SetCallback((void (*)(void *))other, (void *)argument);
    mNo->SetDisplayMode(1);
    label = mNo->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    gResource->GetString(kStringCancel, name);
    mCancel->SetText(name, gFontTahoma12);
    mCancel->SetDisplayMode(1);
    label = mCancel->GetGEText();
    label->SetFgColor(DAT_009425f8);
    label->SetIsTransparent(true);

    mEditBox->SetDisplayMode(0);
    mError->SetAlignment(alignment);
    mError->SetText(text);

    mKind = kErrorYesNoCancel;
    gUserInterfaceThread->FUN_00661dcd(this);
}

S32 EEUIFError::DrawBackground(const GERectangle &rectangle)
{
    return UIForm::DrawBackground(rectangle);
}

void EEUIFError::Open()
{
    UIForm::Open();
#ifdef PORT
    mFrame->SetFrameScale(LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight()) * (1.0f / kDesignedWidth),
                          DAT_009197a4->GetHeight() * (float)(1.0f / kDesignedHeight));
#else
    mFrame->SetFrameScale(DAT_009197a4->GetWidth() * (1.0f / kDesignedWidth),
                          DAT_009197a4->GetHeight() * (float)(1.0f / kDesignedHeight));
#endif
    switch (mKind) {
    case kErrorOK:
        FUN_0064bda9();
        break;
    case kErrorYesNo:
        FUN_0064ba58();
        break;
    case kErrorYesNoCancel:
        FUN_0064bbdd();
        break;
    case kErrorEdit:
        FUN_0064b8d4();
        break;
    case kErrorCancel:
        FUN_0064b796();
        break;
    }
}

void EEUIFError::Close()
{
    EEFormCallback *callback = new EEFormCallback;

    callback->mFunction = NULL;
    callback->mArgument = NULL;
    if (mOk != NULL && mOk->mWasPressed) {
        callback->mFunction = mOk->mFunction;
        callback->mArgument = mOk->mArgument;
    } else if (mNo != NULL && mNo->mWasPressed) {
        callback->mFunction = mNo->mFunction;
        callback->mArgument = mNo->mArgument;
    } else if (mCancel != NULL && mCancel->mWasPressed) {
        callback->mFunction = mCancel->mFunction;
        callback->mArgument = mCancel->mArgument;
    }
    gUserInterfaceThread->FUN_00661e03(this, callback);
    UIForm::Close();
}

void EEUIFError::FUN_0064b796()                       // a button to cancel
{
    UILayoutUtility layout;
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    GERectangle place;
    GEFont *font;

    layout.SetLeft(kLayoutProportional, 451.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 573.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 465.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 491.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mCancel->SetRectangle(place);
    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));
    mCancel->GetGEText()->SetFont(font);
    font->Dereference();

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 300.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 460.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mError->SetRectangle(place);
}

void EEUIFError::FUN_0064b8d4()                       // a line to type in
{
    UILayoutUtility layout;
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    GERectangle place;
    GEFont *font;

    layout.SetLeft(kLayoutProportional, 451.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 573.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 465.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 491.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mOk->SetRectangle(place);
    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));
    mOk->GetGEText()->SetFont(font);
    font->Dereference();

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 300.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 420.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mError->SetRectangle(place);

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 430.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 460.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mEditBox->SetRectangle(place);
}

void EEUIFError::FUN_0064ba58()                       // yes and no
{
    UILayoutUtility layout;
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    GERectangle place;
    GEFont *font;

    layout.SetLeft(kLayoutProportional, 388.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 510.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 465.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 491.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mOk->SetRectangle(place);
    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));
    mOk->GetGEText()->SetFont(font);

    layout.SetLeft(kLayoutProportional, 514.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 636.0f / kDesignedWidth);
    layout.CalculateRectangle(window, place, true);
    mNo->SetRectangle(place);
    mNo->GetGEText()->SetFont(font);
    font->Dereference();

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 300.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 460.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mError->SetRectangle(place);
}

void EEUIFError::FUN_0064bbdd()                       // yes, no and cancel
{
    UILayoutUtility layout;
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    GERectangle place;
    GEFont *font;

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 447.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 465.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 491.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mOk->SetRectangle(place);
    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));
    mOk->GetGEText()->SetFont(font);

    layout.SetLeft(kLayoutProportional, 451.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 573.0f / kDesignedWidth);
    layout.CalculateRectangle(window, place, true);
    mNo->SetRectangle(place);
    mNo->GetGEText()->SetFont(font);

    layout.SetLeft(kLayoutProportional, 577.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.CalculateRectangle(window, place, true);
    mCancel->SetRectangle(place);
    mCancel->GetGEText()->SetFont(font);
    font->Dereference();

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 300.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 460.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mError->SetRectangle(place);
}

void EEUIFError::FUN_0064bda9()                       // OK
{
    UILayoutUtility layout;
    GERectangle window(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight());
    GERectangle place;
    GEFont *font;
    U32 lines;
    KEPT margin;

    layout.SetLeft(kLayoutProportional, 451.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 573.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 465.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 491.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);
    mOk->SetRectangle(place);
    font = UIFontTable::CreateClosestFont(kErrorFont, URound(window.GetHeight() *
                                                             (TAHOMA16_HEIGHT * (float)(1.0f / kDesignedHeight))));
    mOk->GetGEText()->SetFont(font);
    font->Dereference();

    layout.SetLeft(kLayoutProportional, 325.0f / kDesignedWidth);
    layout.SetRight(kLayoutProportional, 699.0f / kDesignedWidth);
    layout.SetTop(kLayoutProportional, 300.0f / kDesignedHeight);
    layout.SetBottom(kLayoutProportional, 460.0f / kDesignedHeight);
    layout.CalculateRectangle(window, place, true);

    // the text in the middle, if it's short
    lines = UMFloor(place.GetHeight() / gFontTahoma12->GetHeight()) - 2;
    if (lines > mError->GetLineCount())
        margin = (KEPT)gFontTahoma12->GetHeight() * (KEPT)(lines - mError->GetLineCount()) * 0.5f;
    else
        margin = 0.0f;
    place.SetTop(place.GetTop() + margin);
    place.SetBottom(place.GetBottom() - margin);
    mError->SetRectangle(place);
}
