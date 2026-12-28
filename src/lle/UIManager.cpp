#include "UIManager.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "FSPath.h"
#include "FileSystem.h"
#include "GEBitmap.h"
#include "GETexture.h"
#include "GETextureManager.h"
#include "GEWindow.h"
#include "InputSystem.h"
#include "ISKeyboard.h"
#include "ISMouse.h"
#include "SESMInstanceNode.h"
#include "SESoundManager.h"
#include "TSScheduler.h"
#include "UIBackgroundTable.h"
#include "UIBFull.h"
#include "UIControlsTable.h"
#include "UIFontTable.h"
#include "UIHotKey.h"
#include "UIIMECandidate.h"
#include "UILRTiledBackground.h"
#include "UIStretchedTiledBackground.h"
#include "UITBTiledBackground.h"
#include "UserInterface.h"

#include <mbstring.h>

#define THIS_FILE ES_SOURCE("User Interface\\UIManager.cpp")

ISEntity *UIManager::sLMouseButton;
ISEntity *UIManager::sRMouseButton;
ISEntity *UIManager::sMouseWheel;
bool UIManager::sMouseLeftHanded;

// The controls' pictures are 20 pixels wide and high, in one texture.
UIManager::UIManager(GERasterizer *rasterizer, SESoundManager *soundManager, U32 numberOfSurfaces, U32 textureBitDepth,
                     UResourceFile *stringTable, U32 screen)
{
    FSFileSpec directory(gStartupVolume + gStartupDirectory);       // nothing uses it

    mRasterizer = rasterizer;
    mScreen = screen;
    mNumberOfSurfaces = numberOfSurfaces;
    mTextureBitDepth = textureBitDepth;
    mStringTable = stringTable;
    mSoundManager = soundManager;
    ES_VERIFY_AT(THIS_FILE, 0x44, TSScheduler::CreateCriticalSection(this->mCriticalSection) == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x45, TSScheduler::CreateCriticalSection(this->mDrawCriticalSection) == keseOK);

    mRasterizer->GetScreen(screen);
    LoadTexture("textures\\UIControls", mControlsTexture);
    U32 width = mControlsTexture->GetSurface()->GetWidth();
    U32 height = mControlsTexture->GetSurface()->GetHeight();

    mDragBarBitmap = new GEBitmap;
    mDragBarBitmap->SetTexture(mControlsTexture, screen);
    CreateBitmap(mDragBarBitmap, GETextureCoordinate(80.0f / width, 40.0f / height),
                 GETextureCoordinate(100.0f / width, 40.0f / height), GETextureCoordinate(80.0f / width, 60.0f / height),
                 GETextureCoordinate(100.0f / width, 60.0f / height));

    mCheckOn = new GEBitmap;
    mCheckOn->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckOn, GETextureCoordinate(0.0f / width, 0.0f / height),
                 GETextureCoordinate(20.0f / width, 0.0f / height), GETextureCoordinate(0.0f / width, 20.0f / height),
                 GETextureCoordinate(20.0f / width, 20.0f / height));

    mCheckDownOn = new GEBitmap;
    mCheckDownOn->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckDownOn, GETextureCoordinate(20.0f / width, 0.0f / height),
                 GETextureCoordinate(40.0f / width, 0.0f / height), GETextureCoordinate(20.0f / width, 20.0f / height),
                 GETextureCoordinate(40.0f / width, 20.0f / height));

    mCheckNot = new GEBitmap;
    mCheckNot->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckNot, GETextureCoordinate(0.0f / width, 60.0f / height),
                 GETextureCoordinate(20.0f / width, 60.0f / height), GETextureCoordinate(0.0f / width, 80.0f / height),
                 GETextureCoordinate(20.0f / width, 80.0f / height));

    mCheckDownNot = new GEBitmap;
    mCheckDownNot->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckDownNot, GETextureCoordinate(20.0f / width, 60.0f / height),
                 GETextureCoordinate(40.0f / width, 60.0f / height), GETextureCoordinate(20.0f / width, 80.0f / height),
                 GETextureCoordinate(40.0f / width, 80.0f / height));

    mAlphaSortUpBitmap = new GEBitmap;
    mAlphaSortUpBitmap->SetTexture(mControlsTexture, screen);
    CreateBitmap(mAlphaSortUpBitmap, GETextureCoordinate(40.0f / width, 60.0f / height),
                 GETextureCoordinate(60.0f / width, 60.0f / height), GETextureCoordinate(40.0f / width, 80.0f / height),
                 GETextureCoordinate(60.0f / width, 80.0f / height));

    mAlphaSortDownBitmap = new GEBitmap;
    mAlphaSortDownBitmap->SetTexture(mControlsTexture, screen);
    CreateBitmap(mAlphaSortDownBitmap, GETextureCoordinate(60.0f / width, 60.0f / height),
                 GETextureCoordinate(80.0f / width, 60.0f / height), GETextureCoordinate(60.0f / width, 80.0f / height),
                 GETextureCoordinate(80.0f / width, 80.0f / height));

    mCheckOff = new GEBitmap;
    mCheckOff->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckOff, GETextureCoordinate(40.0f / width, 0.0f / height),
                 GETextureCoordinate(60.0f / width, 0.0f / height), GETextureCoordinate(40.0f / width, 20.0f / height),
                 GETextureCoordinate(60.0f / width, 20.0f / height));

    mCheckDownOff = new GEBitmap;
    mCheckDownOff->SetTexture(mControlsTexture, screen);
    CreateBitmap(mCheckDownOff, GETextureCoordinate(60.0f / width, 0.0f / height),
                 GETextureCoordinate(80.0f / width, 0.0f / height), GETextureCoordinate(60.0f / width, 20.0f / height),
                 GETextureCoordinate(80.0f / width, 20.0f / height));

    mRadioOn = new GEBitmap;
    mRadioOn->SetTexture(mControlsTexture, screen);
    CreateBitmap(mRadioOn, GETextureCoordinate(80.0f / width, 0.0f / height),
                 GETextureCoordinate(100.0f / width, 0.0f / height), GETextureCoordinate(80.0f / width, 20.0f / height),
                 GETextureCoordinate(100.0f / width, 20.0f / height));

    mRadioDownOn = new GEBitmap;
    mRadioDownOn->SetTexture(mControlsTexture, screen);
    CreateBitmap(mRadioDownOn, GETextureCoordinate(100.0f / width, 0.0f / height),
                 GETextureCoordinate(120.0f / width, 0.0f / height), GETextureCoordinate(100.0f / width, 20.0f / height),
                 GETextureCoordinate(120.0f / width, 20.0f / height));

    mRadioOff = new GEBitmap;
    mRadioOff->SetTexture(mControlsTexture, screen);
    CreateBitmap(mRadioOff, GETextureCoordinate(0.0f / width, 20.0f / height),
                 GETextureCoordinate(20.0f / width, 20.0f / height), GETextureCoordinate(0.0f / width, 40.0f / height),
                 GETextureCoordinate(20.0f / width, 40.0f / height));

    mRadioDownOff = new GEBitmap;
    mRadioDownOff->SetTexture(mControlsTexture, screen);
    CreateBitmap(mRadioDownOff, GETextureCoordinate(20.0f / width, 20.0f / height),
                 GETextureCoordinate(40.0f / width, 20.0f / height), GETextureCoordinate(20.0f / width, 40.0f / height),
                 GETextureCoordinate(40.0f / width, 40.0f / height));

    mSBBitmapUpNormal = new GEBitmap;
    mSBBitmapUpNormal->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapUpNormal, GETextureCoordinate(40.0f / width, 20.0f / height),
                 GETextureCoordinate(60.0f / width, 20.0f / height), GETextureCoordinate(40.0f / width, 40.0f / height),
                 GETextureCoordinate(60.0f / width, 40.0f / height));

    mSBBitmapUpPressed = new GEBitmap;
    mSBBitmapUpPressed->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapUpPressed, GETextureCoordinate(60.0f / width, 20.0f / height),
                 GETextureCoordinate(80.0f / width, 20.0f / height), GETextureCoordinate(60.0f / width, 40.0f / height),
                 GETextureCoordinate(80.0f / width, 40.0f / height));

    mSBBitmapDownPressed = new GEBitmap;
    mSBBitmapDownPressed->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapDownPressed, GETextureCoordinate(80.0f / width, 20.0f / height),
                 GETextureCoordinate(100.0f / width, 20.0f / height), GETextureCoordinate(80.0f / width, 40.0f / height),
                 GETextureCoordinate(100.0f / width, 40.0f / height));

    mSBBitmapDownNormal = new GEBitmap;
    mSBBitmapDownNormal->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapDownNormal, GETextureCoordinate(100.0f / width, 20.0f / height),
                 GETextureCoordinate(120.0f / width, 20.0f / height), GETextureCoordinate(100.0f / width, 40.0f / height),
                 GETextureCoordinate(120.0f / width, 40.0f / height));

    mSBBitmapRightNormal = new GEBitmap;
    mSBBitmapRightNormal->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapRightNormal, GETextureCoordinate(0.0f / width, 40.0f / height),
                 GETextureCoordinate(20.0f / width, 40.0f / height), GETextureCoordinate(0.0f / width, 60.0f / height),
                 GETextureCoordinate(20.0f / width, 60.0f / height));

    mSBBitmapRightPressed = new GEBitmap;
    mSBBitmapRightPressed->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapRightPressed, GETextureCoordinate(20.0f / width, 40.0f / height),
                 GETextureCoordinate(40.0f / width, 40.0f / height), GETextureCoordinate(20.0f / width, 60.0f / height),
                 GETextureCoordinate(40.0f / width, 60.0f / height));

    mSBBitmapLeftPressed = new GEBitmap;
    mSBBitmapLeftPressed->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapLeftPressed, GETextureCoordinate(40.0f / width, 40.0f / height),
                 GETextureCoordinate(60.0f / width, 40.0f / height), GETextureCoordinate(40.0f / width, 60.0f / height),
                 GETextureCoordinate(60.0f / width, 60.0f / height));

    mSBBitmapLeftNormal = new GEBitmap;
    mSBBitmapLeftNormal->SetTexture(mControlsTexture, screen);
    CreateBitmap(mSBBitmapLeftNormal, GETextureCoordinate(60.0f / width, 40.0f / height),
                 GETextureCoordinate(80.0f / width, 40.0f / height), GETextureCoordinate(60.0f / width, 60.0f / height),
                 GETextureCoordinate(80.0f / width, 60.0f / height));

    if (sLMouseButton == 0) {
        gISMouse->GetEntity(3, sLMouseButton);
        gISMouse->GetEntity(4, sRMouseButton);
        gISMouse->GetEntity(2, sMouseWheel);
    }
    mShowCandidateWindow = false;
    mDrawCandidateWindow = false;
    mMusicVolume = 1.0f;
    mMusicSample = -1;
    mStartMusic = false;
    mStopMusic = false;
    mForceUpdate = false;
    mCandidateWindow = 0;
    mMusicInstance = 0;
}

UIManager::~UIManager()
{
    S32 i;
    U32 count = mForms.size();              // for nothing, as what follows: it decides what else the compiler puts in line
    mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(),
    mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(),
    mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size(), mForms.size();
    RemoveAndStopSoundInstance();
    TSScheduler::DestroyCriticalSection(mCriticalSection);
    TSScheduler::DestroyCriticalSection(mDrawCriticalSection);
    mControlsTexture->Dereference();
    mSBBitmapDownNormal->Dereference();
    mSBBitmapDownPressed->Dereference();
    mSBBitmapLeftNormal->Dereference();
    mSBBitmapLeftPressed->Dereference();
    mSBBitmapRightNormal->Dereference();
    mSBBitmapRightPressed->Dereference();
    mSBBitmapUpNormal->Dereference();
    mSBBitmapUpPressed->Dereference();
    mDragBarBitmap->Dereference();
    mCheckOff->Dereference();
    mCheckDownOff->Dereference();
    mCheckNot->Dereference();
    mCheckDownNot->Dereference();
    mCheckOn->Dereference();
    mCheckDownOn->Dereference();
    mRadioOff->Dereference();
    mRadioDownOff->Dereference();
    mRadioOn->Dereference();
    mRadioDownOn->Dereference();
    mAlphaSortUpBitmap->Dereference();
    mAlphaSortDownBitmap->Dereference();
    for (i = 0; i < mForms.size(); i++) {
        delete mForms[i];
        mForms[i] = 0;
    }
    UIHotKey::DeleteHotKeys();
    mForms.clear();
    mVisibleForms.clear();
    delete mCandidateWindow;
    RemoveDatabase();
}

// Shows the forms again that the visible one covered: those below it in the
// stack that nothing between them covers.
void UIManager::AddClippedForms(U32 index)
{
    std::vector<UIForm *> added;

    for (U32 i = 0; mFormStack[i] != mVisibleForms[index]; i++) {
        if (mVisibleForms[index]->GetRectangle().Contains(mFormStack[i]->GetRectangle())) {
            bool isCovered = false;
            for (U32 j = i + 1; mFormStack[j] != mVisibleForms[index]; j++) {
                if (mFormStack[j]->GetRectangle().Contains(mFormStack[i]->GetRectangle())) {
                    isCovered = true;
                    break;
                }
            }
            if (!isCovered)
                added.push_back(mFormStack[i]);
        }
    }
    for (U32 k = 0; k < added.size(); k++)
        AddToVisibleForms(added[k]);
}

U32 UIManager::AddToVisibleForms(UIForm *form)
{
    U32 index = 0;
    if (!(mVisibleForms.size() > 0) && mFormStack.back() == form) {
        if (mVisibleForms.back() != form) {
            index = mVisibleForms.size();
            mVisibleForms.push_back(form);
            form->Open();
        }
    } else {
        for (U32 i = 0; i < mFormStack.size(); i++) {
            if (mFormStack[i] == form) {
                if (mVisibleForms[index] != form) {
                    mVisibleForms.insert(mVisibleForms.begin() + index, form);
                    form->Open();
                }
                break;
            } else if (mFormStack[i] == mVisibleForms[index]) {
                index++;
                if (index == mVisibleForms.size()) {
                    index = mVisibleForms.size();
                    mVisibleForms.push_back(form);
                    form->Open();
                    break;
                }
            }
        }
    }
    return index;
}

void UIManager::AddDirtyRectangle(const GERectangle &rectangle, UIForm *form)
{
    GERectangle part;

    if (mFormStack.size() > 0) {
        if (form == mFormStack.back()) {
            form->AddDirtyRectangle(rectangle);
        } else {
            U32 i;
            for (i = 0; i < mVisibleForms.size(); i++) {
                if (mVisibleForms[i] == form)
                    break;
            }
            for (; i < mVisibleForms.size(); i++) {
                if (mVisibleForms[i]->mRectangle.And(rectangle, part) == true) {
                    mVisibleForms[i]->AddDirtyRectangle(part);
                    mVisibleForms[i]->RedrawIntersectControls(part);
                }
            }
        }
    }
}

void UIManager::AddIMEResultString(const UWideString &text)
{
    mCriticalSection->Enter();
    if (mFormStack.size() > 0)
        mFormStack.back()->AddIMEResultString(text);
    mCriticalSection->Leave();
}

S32 UIManager::ChangeIMECandidateWindow(const UIIMECandidateList &candidates)
{
    mCriticalSection->Enter();
    if (GetCurrentForm() != 0 && GetCurrentForm()->mKeyboardCaptured != 0 &&
        GetCurrentForm()->mKeyboardCaptured->GetIMEEnabled() == true) {
        if ((candidates.mStyle & kIMECandidateCode) && candidates.mCount <= 1) {
            mShowCandidateWindow = false;
        } else {
            mShowCandidateWindow = true;
            mCandidateWindow->SetCandidateList(candidates, GetCurrentForm()->mKeyboardCaptured->GetRectangle().GetLeft());
        }
    }
    mCriticalSection->Leave();
    return keseOK;
}

S32 UIManager::ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 cursor)
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0)
        result = mFormStack.back()->ChangeIMECompositionString(text, attributes, cursor);
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::CloseIMECandidateWindow()
{
    mCandidateWindow->CloseCandidateWindow();
    mShowCandidateWindow = false;
    return keseOK;
}

S32 UIManager::CloseIMECompositionString()
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0)
        result = mFormStack.back()->CloseIMECompositionString();
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::CopyData()
{
    S32 result = keseOK;

    mCopiedVisibleForms.clear();
    for (S32 i = 0; i < (S32)mVisibleForms.size(); i++) {
        result = mVisibleForms[i]->CopyData();
        mCopiedVisibleForms.push_back(mVisibleForms[i]);
    }
    mDrawCandidateWindow = mShowCandidateWindow;
    if (mDrawCandidateWindow == true)
        result = mCandidateWindow->CopyData();
    return result;
}

void UIManager::CreateBackgrounds()
{
    GETextureDescription description;
    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    U32 count = UIBackgroundTable::GetArraySize();
    description.mPixelDepth = mTextureBitDepth;

    for (U32 i = 0; i < count; i++) {
        UIBackgroundTable *table = UIBackgroundTable::GetUIBackgroundTable(i);
        if (table == 0)
            continue;
        description.mHasAlpha = table->GetHasAlpha();
        UIForm *form = GetFormByID(table->GetFormID());
        switch (table->GetBackgroundType()) {
        case kBackgroundBitmap:
            new UIBitmapBackground(table->GetBackgroundID(), table->GetTextureFile(), description,
                                   table->GetTextureRect(), table->GetLayout(), form, table->GetDrawPriority(),
                                   table->GetVisible());
            break;
        case kBackgroundTiled:                  // docs/BUGS.md: not its background's number
            new UITiledBackground(table->GetID(), table->GetTextureFile(), description, table->GetTextureRect(),
                                  table->GetLayout(), form, table->GetDrawPriority(), table->GetVisible());
            break;
        case kBackgroundFull:
            new UIBFull(table->GetBackgroundID(), table->GetTextureFile(), description, table->GetTextureRect(),
                        table->GetLayout(), form, table->GetDrawPriority(), table->GetNumCols(), table->GetNumRows(),
                        table->GetVisible());
            break;
        case kBackgroundLRTiled:
            new UILRTiledBackground(table->GetBackgroundID(), table->GetTextureFile(), description,
                                    table->GetTextureRect(), table->GetLayout(), form, table->GetDrawPriority(),
                                    table->GetVisible());
            break;
        case kBackgroundTBTiled:
            new UITBTiledBackground(table->GetBackgroundID(), table->GetTextureFile(), description,
                                    table->GetTextureRect(), table->GetLayout(), form, table->GetDrawPriority(),
                                    table->GetVisible());
            break;
        case kBackgroundStretchedTiled:
            new UIStretchedTiledBackground(table->GetBackgroundID(), table->GetTextureFile(), description,
                                           table->GetTextureRect(), table->GetTileWidthPercent(),
                                           table->GetTileHeightPercent(), table->GetLayout(), form,
                                           table->GetDrawPriority(), table->GetVisible());
            break;
        default:
            CreateUserDefinedBackground(*table);
            break;
        }
    }
}

void UIManager::CreateBitmap(GEBitmap *bitmap, UNCHANGED GETextureCoordinate &leftTop, UNCHANGED GETextureCoordinate &rightTop,
                             UNCHANGED GETextureCoordinate &leftBottom, UNCHANGED GETextureCoordinate &rightBottom)
{
    bitmap->SetOpacity(1.0f);
    bitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    bitmap->SetXYScale(rightTop.GetU() - leftTop.GetU(), leftBottom.GetV() - leftTop.GetV());
}

GEBitmap *UIManager::CreateBitmapForScaledControl(GEBitmap *bitmap, const GERectangle &rectangle)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;

    bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
    GEBitmap *scaled = new GEBitmap;
    scaled->SetTexture(bitmap->GetTexture(mScreen), mScreen);
    scaled->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    scaled->SetXYScale(rectangle.GetWidth() * bitmap->GetXScale() * 0.05f,
                       rectangle.GetHeight() * bitmap->GetYScale() * 0.05f);
    return scaled;
}

UIEvent *UIManager::CreateControlEvent(UIForm *form, U32 id)
{
    UIEvent *event = 0;
    for (U32 i = 0; i < mControlEventCallbacks.size() && event == 0; i++)
        event = mControlEventCallbacks[i](form, id);
    return event;
}

UIEvent *UIManager::CreateFormEvent(U32 id)
{
    UIEvent *event = 0;
    for (U32 i = 0; i < mFormEventCallbacks.size() && event == 0; i++)
        event = mFormEventCallbacks[i](this, id);
    return event;
}

void UIManager::CreateIMECandidateWindow(GEFont *font)
{
    mCandidateWindow = new UIIMECandidate(this, 0.2f, 0.35f, font);
}

S32 UIManager::DrawPolygons()
{
    S32 result = keseOK;
    U32 source;
    U32 destination;

    mRasterizer->GetBlending(source, destination, mScreen);
    mRasterizer->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, mScreen);
    mDrawCriticalSection->Enter();
    for (U32 i = 0; i < mCopiedVisibleForms.size(); i++) {
        result = mCopiedVisibleForms[i]->DrawPolygons();
        if (!mCopiedVisibleForms[i]->GetUseGDIForText())
            result = mCopiedVisibleForms[i]->DrawText();
    }
    if (mDrawCandidateWindow == true)
        result = mCandidateWindow->DrawPolygons();
    mDrawCriticalSection->Leave();
    mRasterizer->SetBlending(source, destination, mScreen);
    return result;
}

S32 UIManager::DrawText()
{
    S32 result = keseOK;

    mDrawCriticalSection->Enter();
    if (mCopiedVisibleForms.size() > 0) {
        for (U32 i = 0; i < mCopiedVisibleForms.size(); i++) {
            if (mCopiedVisibleForms[i]->GetUseGDIForText() == true)
                result = mCopiedVisibleForms[i]->DrawText();
        }
    }
    if (mDrawCandidateWindow == true)
        result = mCandidateWindow->DrawText();
    mDrawCriticalSection->Leave();
    return result;
}

UIForm *UIManager::GetFormByID(U32 id) const
{
    U32 i;
    for (i = 0; i < mForms.size(); i++) {
        if (mForms[i]->GetFormID() == id)
            break;
    }
    return mForms[i];                           // docs/BUGS.md: one past the last if there's none
}

S32 UIManager::GetMouseWheelScrollAmount()
{
    S32 amount = 0;
    S32 value = sMouseWheel->GetNormalizedValue();
    if (value != 0)
        amount = value > 0 ? -1 : 1;
    return amount;
}

void UIManager::LoadDatabase(FSPath *path, const UString &directory)
{
    FSFileSpec *theDbFile = 0;

    S32 theResult = path->FindFile(directory + gDbUIFontsFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x42c, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x42d, theDbFile != NULL);
    theResult = UIFontTable::Create(*theDbFile, this);
    ES_VERIFY_AT(THIS_FILE, 0x42f, theResult == keseOK);
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIFormsFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x434, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x435, theDbFile != NULL);
    theResult = UIForm::Create(*theDbFile, this);
    ES_VERIFY_AT(THIS_FILE, 0x437, theResult == keseOK);
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIBackgroundFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x43c, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x43d, theDbFile != NULL);
    theResult = UIBackgroundTable::Create(*theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x43f, theResult == keseOK);
    CreateBackgrounds();
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIControlsFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x445, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x446, theDbFile != NULL);
    UIControlsTable::Create(*theDbFile, this);
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIControlEventsFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x44c, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x44d, theDbFile != NULL);
    UIEvent::CreateControlEvents(*theDbFile);
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIFormEventsFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x453, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x454, theDbFile != NULL);
    UIEvent::CreateFormEvents(*theDbFile, this);
    delete theDbFile;

    theResult = path->FindFile(directory + gDbUIHotKeyFileName, theDbFile);
    ES_VERIFY_AT(THIS_FILE, 0x45a, theResult == keseOK);
    ES_VERIFY_AT(THIS_FILE, 0x45b, theDbFile != NULL);
    UIHotKey::CreateHotKeys(*theDbFile);
    delete theDbFile;
}

void UIManager::LoadTexture(const UString &name, GETexture *&texture)
{
    GETextureManager *manager = mRasterizer->GetScreen(mScreen)->GetTextureManager();
    GETextureDescription description;
    description.mPixelDepth = mTextureBitDepth;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    texture = manager->LoadTexture(name, description);
    texture->Reference();
    texture->SetStageAlphaMode(2, -1);
    texture->SetStageColorMode(2, -1);
    texture->SetStageMinFilterMode(1, -1);
    texture->SetStageMagFilterMode(1, -1);
    texture->SetStageMipFilterMode(1, -1);
    texture->SetStageMipMapBias(-0.75f, -1);
    texture->SetStageTextureAddressingMode(0, -1);
}

S32 UIManager::OpenIMECandidateWindow()
{
    GERectangle screen;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0) {
        UIControl *control = mFormStack.back()->mKeyboardCaptured;
        if (control != 0 && control->GetIMEEnabled() == true) {
            GEWindow *window = mRasterizer->GetWindow(mScreen);
            if (window != 0) {
                mShowCandidateWindow = true;
                screen.SetLeft(window->GetClientOrigin().GetX());
                screen.SetRight(window->GetWidth() + screen.GetLeft());
                screen.SetTop(window->GetClientOrigin().GetY());
                screen.SetBottom(window->GetHeight() + screen.GetTop());
                mCandidateWindow->OpenCandidateWindow(screen, control->GetRectangle());
            }
        }
    }
    mCriticalSection->Leave();
    return keseOK;
}

S32 UIManager::OpenIMECompositionString()
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0)
        result = mFormStack.back()->OpenIMECompositionString();
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::Pop()
{
    mCriticalSection->Enter();
    mDrawCriticalSection->Enter();
    if (mFormStack.size() > 0) {
        UIForm *form = mFormStack[mFormStack.size() - 1];
        mCopiedVisibleForms.clear();
        form->Deactivate();
        form->Close();
        AddClippedForms(mVisibleForms.size() - 1);
        AddDirtyRectangle(form->GetRectangle(), mVisibleForms[0]);
        mFormStack.pop_back();
        mVisibleForms.pop_back();
        if (mFormStack.size() > 0)
            mFormStack.back()->Activate();
    }
    ResetClippedForms();
    mDrawCriticalSection->Leave();
    mCriticalSection->Leave();
    return keseOK;
}

S32 UIManager::PopTo(UIForm *form)
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    mDrawCriticalSection->Enter();
    if (std::find(mFormStack.begin(), mFormStack.end(), form) != mFormStack.end()) {
        while (GetCurrentForm() != form) {
            result = Pop();
            if (result != keseOK)
                break;
        }
    }
    mDrawCriticalSection->Leave();
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::Push(UIForm *form)
{
    mCriticalSection->Enter();
    mDrawCriticalSection->Enter();
    for (U32 i = 0; i < mFormStack.size(); i++) {
        if (mFormStack[i] == form) {
            mDrawCriticalSection->Leave();
            mCriticalSection->Leave();
            return keseOK;
        }
    }
    mCopiedVisibleForms.clear();
    if (mFormStack.size() > 0)
        mFormStack.back()->Deactivate();
    mFormStack.push_back(form);
    mVisibleForms.push_back(form);
    form->Open();
    form->Activate();
    RemoveClippedForms(mVisibleForms.size() - 1);
    AddDirtyRectangle(form->mRectangle, form);
    ResetClippedForms();
    mDrawCriticalSection->Leave();
    mCriticalSection->Leave();
    return keseOK;
}

void UIManager::RedrawAll()
{
    mCriticalSection->Enter();
    for (U32 i = 0; i < mVisibleForms.size(); i++) {
        mVisibleForms[i]->AddDirtyRectangle(mVisibleForms[i]->mRectangle);
        mVisibleForms[i]->SetAllControlsDirty();
    }
    mCriticalSection->Leave();
}

// Closes the forms that the visible one covers, or itself if one over it does.
void UIManager::RemoveClippedForms(U32 index)
{
    GERectangle rectangle = mVisibleForms[index]->mRectangle;
    bool isCovered = false;
    S32 i;

    for (i = index + 1; i < (S32)mVisibleForms.size(); i++) {
        if (mVisibleForms[i]->mRectangle.Contains(rectangle)) {
            mVisibleForms[i]->Close();
            mVisibleForms.erase(mVisibleForms.begin() + i);
            isCovered = true;
            break;
        }
    }
    if (!isCovered)
        AddDirtyRectangle(rectangle, mVisibleForms[index]);
    for (i = index - 1; i >= 0; i--) {
        if (rectangle.Contains(mVisibleForms[i]->mRectangle)) {
            mVisibleForms[i]->Close();
            mVisibleForms.erase(mVisibleForms.begin() + i);
        }
    }
}

void UIManager::ResetClippedForms()
{
    for (U32 i = 0; i < mVisibleForms.size(); i++) {
        mVisibleForms[i]->ClearAllClipRectangles();
        for (U32 j = i + 1; j < mVisibleForms.size(); j++)
            mVisibleForms[i]->AddClipRectangle(mVisibleForms[j]->mRectangle);
    }
}

void UIManager::RelayoutAllForms()
{
    GERectangle screen(0.0f, 0.0f, mRasterizer->GetWindow(mScreen)->GetWidth() - 1.0f,
                       mRasterizer->GetWindow(mScreen)->GetHeight() - 1.0f);

    for (U32 i = 0; i < mFormStack.size(); i++)
        mFormStack[i]->RelayoutForm(screen);
    ResetClippedForms();
}

void UIManager::ProcessAllEventsForForm(UIForm *form)
{
    std::deque<TriggeredEvent> others;

    while (!mTriggeredEvents.empty()) {
        TriggeredEvent triggered = mTriggeredEvents.front();
        mTriggeredEvents.pop_front();
        if (triggered.mForm != form) {
            others.push_back(triggered);
        } else {
            triggered.mEvent->ProcessEvent(triggered.mForm, triggered.mEntity);
            triggered.mEvent->Dereference();
        }
    }
    mTriggeredEvents = others;
}

void UIManager::RemoveAndStopSoundInstance()
{
    if (mMusicInstance != 0) {
        mSoundManager->Stop(mMusicInstance, false);
        RemoveSoundInstance();
    }
}

void UIManager::RemoveSoundInstance()
{
    if (mMusicInstance != 0)
        mMusicInstance->Dereference();
    mMusicInstance = 0;
}

void UIManager::RemoveDatabase()
{
    UIControlsTable::DeleteAll();
    UIBackgroundTable::DeleteAll();
    UIFontTable::DeleteAll();
}

void UIManager::SetSoundInstance(SESMInstanceNode *instance)
{
    if (instance != mMusicInstance) {
        RemoveSoundInstance();
        mMusicInstance = instance;
        if (mMusicInstance != 0)
            mMusicInstance->Reference();
    }
}

S32 UIManager::SwapForm(UIForm *form)
{
    mCriticalSection->Enter();
    mDrawCriticalSection->Enter();
    for (U32 i = 0; i < mFormStack.size(); i++) {
        if (mFormStack[i] == form) {
            mDrawCriticalSection->Leave();
            mCriticalSection->Leave();
            return keseOK;
        }
    }
    mCopiedVisibleForms.clear();
    if (mFormStack.size() > 0) {
        UIForm *current = mFormStack.back();
        current->Deactivate();
        current->Close();
        form->Open();
        form->Activate();
        if (!form->mRectangle.Contains(mVisibleForms.back()->mRectangle)) {
            AddClippedForms(mVisibleForms.size() - 1);
            AddDirtyRectangle(current->mRectangle, mVisibleForms.front());
        }
        mFormStack.pop_back();
        mVisibleForms.pop_back();
    } else {
        form->Open();
        form->Activate();
    }
    mFormStack.push_back(form);
    mVisibleForms.push_back(form);
    RemoveClippedForms(mVisibleForms.size() - 1);
    AddDirtyRectangle(form->mRectangle, form);
    ResetClippedForms();
    mDrawCriticalSection->Leave();
    mCriticalSection->Leave();
    return keseOK;
}

void UIManager::SetMouseLeftHanded(bool isLeftHanded)
{
    ISEntity *button = sLMouseButton;
    if (isLeftHanded != sMouseLeftHanded) {
        sLMouseButton = sRMouseButton;
        sRMouseButton = button;
        sMouseLeftHanded = isLeftHanded;
    }
}

void UIManager::SetMusicVolume(float volume)
{
    mMusicVolume = volume;
    if (mMusicInstance != 0)
        mSoundManager->SetSoundParameters(mMusicInstance, volume, 0.0f, 1.0f);
}

void UIManager::StartMusic(const UWideString &name)
{
    UWideString lower(name);

    if (mSoundManager != 0) {
        _mbslwr((unsigned char *)(const char *)lower);
        if (mMusicFileName != lower) {
            mStopMusic = true;
            if (mMusicSample != -1) {
                RemoveAndStopSoundInstance();
                mSoundManager->Unload(mMusicSample);
            }
            {
                UString fileName(name);
                mMusicSample = mSoundManager->Load(fileName, 0, 1);
            }
            if (mMusicSample != -1) {
                mMusicFileName = name;
                mStartMusic = true;
            }
        }
    }
}

void UIManager::StopMusic()
{
    RemoveAndStopSoundInstance();
    if (mMusicSample != -1) {
        mSoundManager->Unload(mMusicSample);
        mMusicSample = -1;
        mMusicFileName = "";
        mStopMusic = true;
    }
}

S32 UIManager::UpdateKeyboard()
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0) {
        if (gISKeyboard->GetShouldUpdate() || mFormStack.back()->GetIsKeyboardCaptured() || mForceUpdate == true) {
            UIHotKey::UpdatePressedPollAmount();
            result = mFormStack.back()->UpdateKeyboard();
        }
    }
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::UpdateMouse(const GE2DPoint &location)
{
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0) {
        if (gISMouse->GetShouldUpdate() || mFormStack.back()->GetIsMouseCaptured() || mForceUpdate == true) {
            mFormStack.back()->UpdateMouseLocation(location);
            result = mFormStack.back()->UpdateMouse();
        }
    }
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::UpdateTranslatedKey(const char *character, short repeatCount)
{
    static UWideString sText;
    S32 result = keseOK;

    mCriticalSection->Enter();
    if (mFormStack.size() > 0 && repeatCount < 16) {
        sText.CopyString(character, 1);
        result = mFormStack.back()->UpdateTranslatedKey(sText, repeatCount);
    }
    mCriticalSection->Leave();
    return result;
}

S32 UIManager::UpdateUI(const GE2DPoint &mouseLocation)
{
    UpdateKeyboard();
    S32 result = UpdateMouse(mouseLocation);
    mForceUpdate = false;

    mCriticalSection->Enter();
    while (!mTriggeredEvents.empty()) {
        TriggeredEvent triggered = mTriggeredEvents.front();
        mTriggeredEvents.pop_front();
        triggered.mEvent->ProcessEvent(triggered.mForm, triggered.mEntity);
        triggered.mEvent->Dereference();
    }
    if (mStopMusic == true) {
        RemoveAndStopSoundInstance();
        mStopMusic = false;
    }
    if (mStartMusic == true) {
        if (mMusicInstance == 0) {
            SetSoundInstance(mSoundManager->PlayAndReturnReferencedNode(mMusicSample, mMusicVolume, 0.0f, 1.0f, true, 0));
            if (mMusicInstance != 0)
                mMusicInstance->Dereference();      // the one it came with
        }
        mStartMusic = false;
    }
    mCriticalSection->Leave();
    return result;
}
