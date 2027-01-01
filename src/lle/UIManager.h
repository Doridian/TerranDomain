// UIManager: the forms, the stack of those that are open, and what they share:
// fonts, the controls' pictures, the music (lle's exports). ee derives its own.
#ifndef LLE_UIMANAGER_H
#define LLE_UIMANAGER_H

#include "../common/Platform.h"
#include "GERasterizer.h"
#include "UIForm.h"
#include "UWideString.h"

#include <algorithm>
#include <deque>
#include <vector>

class FSFileSpec;
class FSPath;
class GEBitmap;
class GEFont;
class GESurface;
class GETexture;
class ISEntity;
class SESMInstanceNode;
class SESoundManager;
class UIBackground;
class UIBackgroundTable;
class UIControlsTable;
class UIIMECandidate;
class UResourceFile;
struct UIIMECandidateList;

class LLE_API UIManager {
public:
    // make a user defined event from its number, or 0
    typedef UIEvent *(__cdecl *FormEventCallback)(UIManager *, U32);
    typedef UIEvent *(__cdecl *ControlEventCallback)(UIForm *, U32);

    UIManager(GERasterizer *rasterizer, SESoundManager *soundManager, U32 numberOfSurfaces, U32 textureBitDepth,
              UResourceFile *stringTable, U32 screen);
    virtual ~UIManager();

    // the input method's window procedure calls these
    virtual S32 ChangeIMECandidateWindow(const UIIMECandidateList &candidates);
    virtual S32 ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 cursor);
    virtual S32 CloseIMECandidateWindow();
    virtual S32 CloseIMECompositionString();

    // of the database's types that lle doesn't know: ee overrides them
    virtual UIBackground *CreateUserDefinedBackground(const UIBackgroundTable &) { return 0; }
    virtual UIControl *CreateUserDefinedControl(UIControlsTable &) { return 0; }
    virtual UIForm *CreateForm(const UIDbDataForms &data) { return new UIForm(this, data, true); }

    virtual S32 OpenIMECandidateWindow();
    virtual S32 OpenIMECompositionString();
    virtual S32 UpdateUI(const GE2DPoint &mouseLocation);

protected:
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateMouse(const GE2DPoint &location);

public:
    void AddDirtyRectangle(const GERectangle &rectangle, UIForm *form);
    // happens after the update
    void AddEventToTrigger(UIEvent *event, UIForm *form, UIEntity *entity)
    {
        TriggeredEvent triggered;
        triggered.mEvent = event;
        triggered.mEntity = entity;
        triggered.mForm = form;
        event->Reference();
        mTriggeredEvents.push_back(triggered);
    }
    void AddForm(UIForm *form) { mForms.push_back(form); }
    void AddIMEResultString(const UWideString &text);
    void ChangeRasterizer(GERasterizer *rasterizer) { mRasterizer = rasterizer; }
    S32 CopyData();
    void CreateBackgrounds();                               // from UIBackgroundTable
    // another one of the same picture that's as large as the rectangle
    GEBitmap *CreateBitmapForScaledControl(GEBitmap *bitmap, const GERectangle &rectangle);
    UIEvent *CreateControlEvent(UIForm *form, U32 id);      // or 0
    UIEvent *CreateFormEvent(U32 id);
    void CreateIMECandidateWindow(GEFont *font);
    S32 DrawPolygons();
    S32 DrawText();
    void ForceUIUpdate() { mForceUpdate = true; }
    UIForm *GetFormByID(U32 id) const;                      // or 0

    GEBitmap *GetAlphaSortDownBitmap() const { return mAlphaSortDownBitmap; }
    GEBitmap *GetAlphaSortUpBitmap() const { return mAlphaSortUpBitmap; }
    UIIMECandidate *GetCandidateWindow() const { return mCandidateWindow; }
    GEBitmap *GetCheckDownNot() const { return mCheckDownNot; }
    GEBitmap *GetCheckDownOff() const { return mCheckDownOff; }
    GEBitmap *GetCheckDownOn() const { return mCheckDownOn; }
    GEBitmap *GetCheckNot() const { return mCheckNot; }
    GEBitmap *GetCheckOff() const { return mCheckOff; }
    GEBitmap *GetCheckOn() const { return mCheckOn; }
    UIForm *GetCurrentForm() const { return mFormStack.size() > 0 ? mFormStack.back() : 0; }
    GEBitmap *GetDragBarBitmap() const { return mDragBarBitmap; }
    bool GetDrawCandidateWindow() const { return mDrawCandidateWindow; }
    GESurface *GetDrawingSurface() const { return mRasterizer->GetSecondarySurface(mScreen); }
    GEFont *GetFont(U32 index) const { return mFonts[index]; }
    U32 GetFormCount() const { return mFormStack.size(); }  // of the stack
#ifdef PORT
    UIForm *GetFormOfStack(U32 i) const { return mFormStack[i]; }
#endif
    static ISEntity *GetLMouseButton() { return sLMouseButton; }
    static bool GetMouseLeftHanded() { return sMouseLeftHanded; }
    static ISEntity *GetMouseWheel() { return sMouseWheel; }
    static S32 GetMouseWheelScrollAmount();                 // in lines
    U32 GetNumberOfSurfaces() const { return mNumberOfSurfaces; }
    GEBitmap *GetRadioDownOff() const { return mRadioDownOff; }
    GEBitmap *GetRadioDownOn() const { return mRadioDownOn; }
    GEBitmap *GetRadioOff() const { return mRadioOff; }
    GEBitmap *GetRadioOn() const { return mRadioOn; }
    GERasterizer *GetRasterizer() const { return mRasterizer; }
    static ISEntity *GetRMouseButton() { return sRMouseButton; }
    GEBitmap *GetSBBitmapDownNormal() const { return mSBBitmapDownNormal; }
    GEBitmap *GetSBBitmapDownPressed() const { return mSBBitmapDownPressed; }
    GEBitmap *GetSBBitmapLeftNormal() const { return mSBBitmapLeftNormal; }
    GEBitmap *GetSBBitmapLeftPressed() const { return mSBBitmapLeftPressed; }
    GEBitmap *GetSBBitmapRightNormal() const { return mSBBitmapRightNormal; }
    GEBitmap *GetSBBitmapRightPressed() const { return mSBBitmapRightPressed; }
    GEBitmap *GetSBBitmapUpNormal() const { return mSBBitmapUpNormal; }
    GEBitmap *GetSBBitmapUpPressed() const { return mSBBitmapUpPressed; }
    U32 GetScreen() const { return mScreen; }
    SESoundManager *GetSoundManager() const { return mSoundManager; }
    UResourceFile *GetStringTable() const { return mStringTable; }
    U32 GetUITextureBitDepth() const { return mTextureBitDepth; }
    U32 GetVisibleFormCount() const { return mVisibleForms.size(); }
    bool IsFormOnStack(UIForm *form)
    {
        return std::find(mFormStack.begin(), mFormStack.end(), form) != mFormStack.end();
    }
    bool IsFormVisible(UIForm *form)
    {
        return std::find(mVisibleForms.begin(), mVisibleForms.end(), form) != mVisibleForms.end();
    }

    // all of the UI's tables, the files' names are in UserInterface.h
    void LoadDatabase(FSPath *path, const UString &directory);
    void LockUIForCopyData() { mCriticalSection->Enter(); }
    // the forms open and close here. The stack's top gets the input; a form
    // stays visible unless one over it covers it
    S32 Pop();
    S32 PopTo(UIForm *form);
    S32 Push(UIForm *form);
    S32 SwapForm(UIForm *form);
    void ProcessAllEventsForForm(UIForm *form);
    void RedrawAll();
    void RegisterControlEventCallback(ControlEventCallback callback)
    {
        ControlEventCallback added = callback;
        mControlEventCallbacks.push_back(added);
    }
    void RegisterFormEventCallback(FormEventCallback callback)
    {
        FormEventCallback added = callback;
        mFormEventCallbacks.push_back(added);
    }
    void RelayoutAllForms();
    void RemoveDatabase();
    void SetFont(U32 index, GEFont *font) { mFonts[index] = font; }
    static void SetMouseLeftHanded(bool isLeftHanded);
    void SetMusicVolume(float volume);
    void SetNumberOfFonts(U32 count) { mFonts.resize(count); }
    void StartMusic(const UWideString &name);
    void StopMusic();
    void UnlockUIForCopyData() { mCriticalSection->Leave(); }
    S32 UpdateTranslatedKey(const char *character, short repeatCount);

protected:
    void RemoveAndStopSoundInstance();
    void RemoveSoundInstance();
    void SetSoundInstance(SESMInstanceNode *instance);

private:
    void AddClippedForms(U32 index);
    U32 AddToVisibleForms(UIForm *form);
    void CreateBitmap(GEBitmap *bitmap, UNCHANGED GETextureCoordinate &leftTop, UNCHANGED GETextureCoordinate &rightTop,
                      UNCHANGED GETextureCoordinate &leftBottom, UNCHANGED GETextureCoordinate &rightBottom);
    void LoadTexture(const UString &name, GETexture *&texture);
    void RemoveClippedForms(U32 index);
    void ResetClippedForms();

public:         // for the library's instances (*Instances.cpp)
    struct TriggeredEvent {
        UIEvent *mEvent;                                    // with a reference
        UIForm *mForm;
        UIEntity *mEntity;
    };

private:

    TSCriticalSection *mCriticalSection;                    // the original's name
    TSCriticalSection *mDrawCriticalSection;                // the original's name
    std::vector<FormEventCallback> mFormEventCallbacks;
    std::vector<ControlEventCallback> mControlEventCallbacks;
    std::vector<UIForm *> mFormStack;
    std::vector<UIForm *> mForms;                           // all there are
    std::vector<UIForm *> mVisibleForms;
    std::deque<TriggeredEvent> mTriggeredEvents;
    std::vector<UIForm *> mCopiedVisibleForms;
    std::vector<GEFont *> mFonts;
    UWideString mMusicFileName;
    GERasterizer *mRasterizer;
    SESoundManager *mSoundManager;
    GETexture *mControlsTexture;                            // with all of the pictures
    GEBitmap *mAlphaSortUpBitmap;
    GEBitmap *mAlphaSortDownBitmap;
    GEBitmap *mSBBitmapDownNormal;
    GEBitmap *mSBBitmapDownPressed;
    GEBitmap *mSBBitmapLeftNormal;
    GEBitmap *mSBBitmapLeftPressed;
    GEBitmap *mSBBitmapRightNormal;
    GEBitmap *mSBBitmapRightPressed;
    GEBitmap *mSBBitmapUpNormal;
    GEBitmap *mSBBitmapUpPressed;
    GEBitmap *mDragBarBitmap;
    GEBitmap *mCheckOff;
    GEBitmap *mCheckDownOff;
    GEBitmap *mCheckOn;
    GEBitmap *mCheckDownOn;
    GEBitmap *mCheckNot;
    GEBitmap *mCheckDownNot;
    GEBitmap *mRadioOff;
    GEBitmap *mRadioDownOff;
    GEBitmap *mRadioOn;
    GEBitmap *mRadioDownOn;
    UResourceFile *mStringTable;
    UIIMECandidate *mCandidateWindow;                       // or 0
    S32 mMusicSample;                                       // -1 without
    SESMInstanceNode *mMusicInstance;
    float mMusicVolume;
    U32 mNumberOfSurfaces;
    U32 mScreen;
    U32 mTextureBitDepth;
    bool mShowCandidateWindow;
    bool mDrawCandidateWindow;                              // the graphics thread's copy
    bool mStopMusic;                                        // at the next update
    bool mStartMusic;
    bool mForceUpdate;

    static ISEntity *sLMouseButton;
    static ISEntity *sRMouseButton;
    static ISEntity *sMouseWheel;
    static bool sMouseLeftHanded;
};

ASSERT_SIZE(UIManager, 0x12c);

#endif
