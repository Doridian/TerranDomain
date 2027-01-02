// The events of the form with the game's settings (EEUIEGSE*), and those that move the camera with the mouse and the
// keyboard, which follow them. The original has them in "UI Events\", but the files' names aren't known.
#include "EEUIEGameSettingsEvents.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"
#include "../lle/ISMouse.h"
#include "../lle/InputSystem.h"
#include "../lle/NEProtocol.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/UIBackground.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIESliderChange.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "EEAmbientSoundManager.h"
#include "Class_0052aa81.h"
#include "EECameraControl.h"
#include "EEMouse.h"
#include "EEMusicManager.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EEUIEMainGameEvents.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../common/Look.h"
#endif

#include <algorithm>
#include <stdlib.h>

// The form, its pages, their controls, and the texts (our names)
const U32 kFormGameSettings = 5;

const U32 kGroupVideo = 1;
const U32 kGroupAudio = 2;
const U32 kGroupInterface = 3;
const U32 kVideoBackground = 0x8c;

const U32 kVideoCardLabel = 5;
const U32 kVideoCard = 6;
const U32 kRasterizerLabel = 7;
const U32 kRasterizer = 8;
const U32 kResolutionLabel = 9;
const U32 kResolution = 10;
const U32 kBlood = 13;
#ifdef PORT
const U32 kBattlefieldMarks = 110;              // The Art of Conquest's
#endif
const U32 kQuality1 = 67;
const U32 kQuality2 = 68;
const U32 kQuality3 = 69;
const U32 kQuality4 = 70;
const U32 kQuality5 = 71;
const U32 kQualityCustom = 72;
const U32 kModelsHigh = 75;
const U32 kModelsMedium = 76;
const U32 kModelsLow = 77;
const U32 kEffectsHigh = 79;
const U32 kEffectsMedium = 80;
const U32 kEffectsLow = 81;
const U32 kFilter = 82;
const U32 kLighting = 83;
const U32 kTextures = 84;
const U32 kVSync = 85;
const U32 kShadows = 86;
const U32 kClouds = 87;
const U32 kWeather = 88;
const U32 kAntialias = 105;
const U32 kNoResolutionInGame = 106;

const U32 kMusicVolume = 25;
const U32 kMusicHigh = 27;
const U32 kMusicLow = 28;
const U32 kMusicOff = 29;
const U32 kSoundVolume = 35;
const U32 kSoundChannels = 39;
const U32 kAmbientSounds = 66;

const U32 kOk = 18;
const U32 kSideScroll = 49;
const U32 kRightHanded = 53;
const U32 kLeftHanded = 54;
const U32 kMouseSensitivity = 56;
const U32 kGrabScroll = 62;
const U32 kAutoSaveTime = 91;
const U32 kAutoSaveTimeLabel = 92;
const U32 kAutoSaveCount = 94;
const U32 kAutoSaveCountLabel = 95;
const U32 kNetworkAdapter = 109;

const S32 kStringDefaults = 0x2156;
const S32 kStringNever = 0x7648;
const S32 kStringAutomatic = 0x802d;

const U32 kMillisecondsInMinute = 60000;
const S32 kQualityCount = 5;

static void FUN_005c7230();
static void FUN_005c725b();
static void FUN_005c7296(U32 rasterizer, U32 screen, std::vector<GEVideoMode> &modes);
static U32 FUN_005c7338(UIForm *form);
static void FUN_005c74f4(UIForm *form, U32 quality);
static S32 FUN_005c76a2(UIForm *form, U32 &mode);
static void FUN_005c7bca(UPTR form);
static void FUN_005c7c40(UIForm *form);
static void FUN_005c7e4a(UIForm *form, Class_0052779d settings);
static void FUN_005c7eed(UIForm *form, Class_0052779d settings);
static void FUN_005c8026(UIForm *form, Class_0052779d settings);
static void FUN_005c8216(UIForm *form, Class_0052779d settings);
static void FUN_005c82ac(UIForm *form, Class_0052779d settings);
static void FUN_005c843e(UIForm *form, Class_0052779d settings);
static void FUN_005c84cc(UIForm *form, Class_0052779d settings);

static UWideString DAT_009411b0;                // the form's music, while it's open in a game
static bool DAT_009411c4;                       // the form was opened in a game

// where the world is on the screen of 1600 by 1200 units
static const float DAT_00830acc = 0.0f;
static const float DAT_00830ad0 = 1600.0f;
static const float DAT_00830ad4 = 35.0f;
static const float DAT_00830ad8 = 1085.0f;
static const float DAT_00830adc = 0.01f;        // the least mouse sensitivity

// the graphics' settings by their quality
static const U32 DAT_00830ae0[kQualityCount] = { 0, 1, 1, 2, 2 };                       // models
static const U32 DAT_00830af4[kQualityCount] = { 0, 1, 1, 2, 2 };                       // effects
static const bool DAT_00830b08[kQualityCount] = { false, false, false, false, true };   // filter
static const bool DAT_00830b10[kQualityCount] = { false, false, false, true, true };    // lighting
static const bool DAT_00830b18[kQualityCount] = { false, false, false, true, true };    // textures
static const bool DAT_00830b20[kQualityCount] = { true, true, true, true, true };       // vertical synchronization
static const bool DAT_00830b28[kQualityCount] = { false, true, true, false, true };     // shadows
static const bool DAT_00830b30[kQualityCount] = { false, true, true, false, true };     // clouds
static const bool DAT_00830b38[kQualityCount] = { false, false, false, false, false };  // weather
static const bool DAT_00830b40[kQualityCount] = { false, false, false, false, false };  // antialiasing

// the largest mode comes first (our name)
class GreaterVideoMode {
public:
    bool operator()(const GEVideoMode &first, const GEVideoMode &second) const
    {
        if (first.mWidth > second.mWidth)
            return true;
        else if (first.mWidth < second.mWidth)
            return false;
        else if (first.mHeight > second.mHeight)
            return true;
        else if (first.mHeight < second.mHeight)
            return false;
        else if (first.mPixelDepth > second.mPixelDepth)
            return true;
        else if (first.mPixelDepth < second.mPixelDepth)
            return false;
        else
            return first.mRefreshRate > second.mRefreshRate ? true : false;
    }
};

// --- the events ------------------------------------------------------------------------

S32 EEUIEGSEAudioTab::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetEntityGroup(kGroupVideo)->Disable();
    form->GetEntityGroup(kGroupInterface)->Disable();
    form->GetEntityGroup(kGroupAudio)->Enable();
    form->GetBackgroundByID(kVideoBackground)->SetVisibility(false);
    return 0;
}

S32 EEUIEGSECancel::ProcessEvent(UIForm *form, UIEntity *)
{
    float volume = DAT_00918ea8.mValues.mMusicVolume;

    DAT_00919844->SetVolume(volume);
    gUIManager->SetMusicVolume(volume);
    gSoundManager->SetMasterVolume(DAT_00918ea8.mValues.mSoundVolume);
    DAT_00919844->SetReverb(DAT_00918ea8.mValues.mReverbEnabled);
    if (DAT_00918ea8.mValues.mMusicEnabled)
        FUN_005c725b();
    else
        FUN_005c7230();
    gMouse->SetSensitivity(DAT_00918ea8.mValues.mMouseSensitivity);
    UIManager::SetMouseLeftHanded(!DAT_00918ea8.mValues.mRightHandMouseOrientation);
    gUserInterfaceThread->FUN_00661db4(NULL);
    form->SetMusicFileName(DAT_009411b0);
    return 0;
}

S32 EEUIEGSEInGameOk::ProcessEvent(UIForm *form, UIEntity *)
{
    std::vector<GEVideoMode> modes;
    UIComboBox *card = (UIComboBox *)form->GetControl(kVideoCard);
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    GEScreen *screen = DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID);
    U32 oldRasterizer = 0;
    bool oldRedraws = DAT_00918ea8.mValues.mUnknown5bc;

    for (U32 i = 0; i < GERasterizer::GetRasterizerCount(); i++) {
        if (GERasterizer::GetRasterizer(i) == DAT_00919794) {
            oldRasterizer = i;
            break;
        }
    }

    U32 oldScreen = DAT_00918ea8.mValues.mScreenID;
    U32 mode;
    S32 result = FUN_005c76a2(form, mode);
    U32 newRasterizer;

    if (list->GetCurrentSelection(newRasterizer) == kErrorNotSupported)
        newRasterizer = 0;

    U32 newScreen = card->GetSelection();

    if (newScreen == -1)
        newScreen = 0;
    FUN_005c7296(newRasterizer, newScreen, modes);

    GEVideoMode current = screen->GetCurrentMode();
    GEVideoMode chosen = modes[mode];

    if (oldRasterizer == newRasterizer && oldScreen == newScreen && current.mPixelDepth == chosen.mPixelDepth
        && current.mHeight == chosen.mHeight && current.mWidth == chosen.mWidth
        && oldRedraws == DAT_00918ea8.mValues.mUnknown5bc)
        gUserInterfaceThread->FUN_00661db4(NULL);
    else
        gUserInterfaceThread->FUN_00661bce(false);
    form->SetMusicFileName(DAT_009411b0);
    SPEND(5, EEWorld::DAT_00918300.mUnknown9c0.size());
    return result;
}

S32 EEUIEGSEInGameOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    DAT_009411b0 = form->GetMusicFileName();
    form->SetMusicFileName("");
    if (DAT_0091984c->IsServer() == true)
        EEWorld::DAT_00918300.FUN_0052f7f6();
    FUN_005c7c40(form);

    UIEvent *event = new EEUIEGSEInGameOk;

    form->GetControl(kOk)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->GetControl(kVideoCard)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kVideoCardLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kRasterizer)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kRasterizerLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kResolution)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kResolutionLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kNoResolutionInGame)->SetDisplayMode(kDisplayShown);
    DAT_009411c4 = true;
    return 0;
}

S32 EEUIEGSEInterfaceTab::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetEntityGroup(kGroupVideo)->Disable();
    form->GetEntityGroup(kGroupAudio)->Disable();
    form->GetEntityGroup(kGroupInterface)->Enable();
    form->GetBackgroundByID(kVideoBackground)->SetVisibility(false);
    return 0;
}

S32 EEUIEGSEMusicQualityRadio::ProcessEvent(UIForm *form, UIEntity *)
{
    UIRadioButton *high = (UIRadioButton *)form->GetControl(kMusicHigh);
    UIRadioButton *low = (UIRadioButton *)form->GetControl(kMusicLow);
    UIRadioButton *off = (UIRadioButton *)form->GetControl(kMusicOff);

    if (off->GetIsChecked())
        FUN_005c7230();
    else
        FUN_005c725b();
    if (high->GetIsChecked())
        DAT_00919844->SetReverb(1);
    else if (low->GetIsChecked())
        DAT_00919844->SetReverb(0);
    return 0;
}

S32 EEUIEGSEMusicVolumeSlider::ProcessEvent(UIForm *form, UIEntity *)
{
    U32 value = ((UISlider *)form->GetControl(kMusicVolume))->GetCurrentRangeValue();
    float volume = value * 0.01f;
    S32 result = DAT_00919844->SetVolume(volume);

    if (DAT_00919844->GetConductorState() == kSEConductorOn)
        gUIManager->SetMusicVolume(volume);
    return result;
}

S32 EEUIEGSEOutOfGameOk::ProcessEvent(UIForm *form, UIEntity *)
{
    U32 mode;
    S32 result = FUN_005c76a2(form, mode);

    form->GetManager()->Pop();
    return result;
}

S32 EEUIEGSEOutOfGameOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    DAT_009411b0 = form->GetMusicFileName();
    FUN_005c7c40(form);

    UIEvent *event = new EEUIEGSEOutOfGameOk;

    form->GetControl(kOk)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    DAT_009411c4 = false;
    return 0;
}

S32 EEUIEGSERenderingSystemListBox::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    static UWideString DAT_00941198;
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    U32 rasterizer;

    list->GetCurrentSelection(rasterizer);
    text = list->GetData(rasterizer);
    if (DAT_00941198 != text)
        FUN_005c8216(form, DAT_00918ea8.FUN_0049740f());
    DAT_00941198 = text;
    return 0;
}

S32 EEUIEGSERestoreDefault::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    gResource->GetString(kStringDefaults, text);
    gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005c7bca, NULL);
    return 0;
}

S32 EEUIEGSESoundVolumeSlider::ProcessEvent(UIForm *, UIEntity *entity)
{
    U32 value = ((UISlider *)entity)->GetCurrentRangeValue();

    return gSoundManager->SetMasterVolume(value * 0.01f);
}

S32 EEUIEGSETestSoundVolume::ProcessEvent(UIForm *, UIEntity *)
{
    U32 sounds[] = { 52, 71, 160, 378 };
    EESoundObject *sound = EESoundObject::FUN_00405a58(sounds[rand() % 4]);

    if (sound != NULL) {
        sound->FUN_004d49a6();
        gSoundManager->Play(sound->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
    return 0;
}

S32 EEUIEGSEVideoCardComboBox::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    static UWideString DAT_00941180;
    UIComboBox *card = (UIComboBox *)form->GetControl(kVideoCard);

    text = card->GetListBox()->GetData(card->GetSelection());
    if (DAT_00941180 != text)
        FUN_005c82ac(form, DAT_00918ea8.FUN_0049740f());
    DAT_00941180 = text;
    return 0;
}

S32 EEUIEGSEVideoTab::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormGameSettings);

    form->GetEntityGroup(kGroupAudio)->Disable();
    form->GetEntityGroup(kGroupInterface)->Disable();
    form->GetEntityGroup(kGroupVideo)->Enable();
    form->GetBackgroundByID(kVideoBackground)->SetVisibility(true);
    return 0;
}

S32 EEUIEGSEGraphicsQuality::ProcessEvent(UIForm *form, UIEntity *entity)
{
    if (entity != NULL) {
        U32 id = ((UIControl *)entity)->GetID();
        U32 quality;

        if (id == form->GetControl(kQuality1)->GetID())
            quality = 0;
        else if (id == form->GetControl(kQuality2)->GetID())
            quality = 1;
        else if (id == form->GetControl(kQuality3)->GetID())
            quality = 2;
        else if (id == form->GetControl(kQuality4)->GetID())
            quality = 3;
        else if (id == form->GetControl(kQuality5)->GetID())
            quality = 4;
        else
            return 0;
        FUN_005c74f4(form, quality);
    }
    return 0;
}

S32 EEUIEGSEAdvancedGraphicsSettingsChanged::ProcessEvent(UIForm *form, UIEntity *)
{
    UIRadioButton *quality1 = (UIRadioButton *)form->GetControl(kQuality1);
    UIRadioButton *quality2 = (UIRadioButton *)form->GetControl(kQuality2);
    UIRadioButton *quality3 = (UIRadioButton *)form->GetControl(kQuality3);
    UIRadioButton *quality4 = (UIRadioButton *)form->GetControl(kQuality4);
    UIRadioButton *quality5 = (UIRadioButton *)form->GetControl(kQuality5);
    UIRadioButton *custom = (UIRadioButton *)form->GetControl(kQualityCustom);
    U32 quality = FUN_005c7338(form);

    custom->SetDisplayMode(kDisplayHidden);
    switch (quality) {
    case 0:
        if (!quality1->GetIsChecked())
            quality1->Check();
        break;
    case 1:
        if (!quality2->GetIsChecked())
            quality2->Check();
        break;
    case 2:
        if (!quality3->GetIsChecked())
            quality3->Check();
        break;
    case 3:
        if (!quality4->GetIsChecked())
            quality4->Check();
        break;
    case 4:
        if (!quality5->GetIsChecked())
            quality5->Check();
        break;
    default:
        custom->SetDisplayMode(kDisplayShown);
        if (!custom->GetIsChecked())
            custom->Check();
        break;
    }
    return 0;
}

// --- what they use -----------------------------------------------------------------------

// the music stops
static void FUN_005c7230()
{
    DAT_00919844->SetConductorState(kSEConductorOff);
    gUIManager->SetMusicVolume(0.0f);
    gMusicManager->FUN_00527466();
}

// and starts
static void FUN_005c725b()
{
    DAT_00919844->SetConductorState(kSEConductorOn);
    if (DAT_009411c4 == true)
        gMusicManager->FUN_005272b5();
    gUIManager->SetMusicVolume(DAT_00919844->GetVolume());
}

// the modes of a screen, the largest first
static void FUN_005c7296(U32 rasterizer, U32 screen, std::vector<GEVideoMode> &modes)
{
    bool isFound = false;

    for (std::vector<EERasterizerChoice>::iterator i = DAT_00919880.begin(); i != DAT_00919880.end() && !isFound; ++i) {
        if (i->mIndex == rasterizer) {
            for (std::vector<EEScreenChoice>::iterator j = i->mScreens.begin(); j != i->mScreens.end() && !isFound; ++j) {
                if (j->mIndex == screen) {
                    for (std::vector<EEVideoModeChoice>::iterator k = j->mModes.begin(); k != j->mModes.end(); ++k)
                        modes.push_back(k->mMode);
                    isFound = true;
                }
            }
        }
    }
#ifdef PORT
    // the window's size is the only one, whatever is chosen here
    if (gLook.mFillsWindow && !modes.empty()) {
        for (U32 i = 0; i < modes.size(); i++) {
            if (modes[i].mPixelDepth == 32)
                modes[0] = modes[i];
        }
        modes.resize(1);
        modes[0].mWidth = DAT_00918ea8.mValues.mGameWindowWidth;
        modes[0].mHeight = DAT_00918ea8.mValues.mGameWindowHeight;
    }
#endif
    std::sort(modes.begin(), modes.end(), GreaterVideoMode());
}

// which quality the boxes show: kQualityCount for none
static U32 FUN_005c7338(UIForm *form)
{
    UICheckBox *filter = (UICheckBox *)form->GetControl(kFilter);
    UICheckBox *lighting = (UICheckBox *)form->GetControl(kLighting);
    UICheckBox *textures = (UICheckBox *)form->GetControl(kTextures);
    UICheckBox *vsync = (UICheckBox *)form->GetControl(kVSync);
    UICheckBox *shadows = (UICheckBox *)form->GetControl(kShadows);
    UICheckBox *clouds = (UICheckBox *)form->GetControl(kClouds);
    UICheckBox *weather = (UICheckBox *)form->GetControl(kWeather);
    UICheckBox *antialias = (UICheckBox *)form->GetControl(kAntialias);
    UIRadioButton *modelsHigh = (UIRadioButton *)form->GetControl(kModelsHigh);
    UIRadioButton *modelsMedium = (UIRadioButton *)form->GetControl(kModelsMedium);
    UIRadioButton *modelsLow = (UIRadioButton *)form->GetControl(kModelsLow);
    UIRadioButton *effectsHigh = (UIRadioButton *)form->GetControl(kEffectsHigh);
    UIRadioButton *effectsMedium = (UIRadioButton *)form->GetControl(kEffectsMedium);
    UIRadioButton *effectsLow = (UIRadioButton *)form->GetControl(kEffectsLow);

    U32 result;

    for (S32 i = 0; i < kQualityCount; i++) {
        if (filter->GetIsChecked() == DAT_00830b08[i] && lighting->GetIsChecked() == DAT_00830b10[i]
            && textures->GetIsChecked() == DAT_00830b18[i] && vsync->GetIsChecked() == DAT_00830b20[i]
            && shadows->GetIsChecked() == DAT_00830b28[i] && clouds->GetIsChecked() == DAT_00830b30[i]
            && weather->GetIsChecked() == DAT_00830b38[i] && antialias->GetIsChecked() == DAT_00830b40[i]
            && (!modelsHigh->GetIsChecked() || DAT_00830ae0[i] == 2)
            && (!modelsMedium->GetIsChecked() || DAT_00830ae0[i] == 1)
            && (!modelsLow->GetIsChecked() || DAT_00830ae0[i] == 0)
            && (!effectsHigh->GetIsChecked() || DAT_00830af4[i] == 2)
            && (!effectsMedium->GetIsChecked() || DAT_00830af4[i] == 1)
            && (!effectsLow->GetIsChecked() || DAT_00830af4[i] == 0)) {
            result = i;
            goto done;
        }
    }
    result = kQualityCount;
done:
    return result;
}

// the boxes show a quality
static void FUN_005c74f4(UIForm *form, U32 quality)
{
    UICheckBox *filter = (UICheckBox *)form->GetControl(kFilter);
    UICheckBox *lighting = (UICheckBox *)form->GetControl(kLighting);
    UICheckBox *textures = (UICheckBox *)form->GetControl(kTextures);
    UICheckBox *vsync = (UICheckBox *)form->GetControl(kVSync);
    UICheckBox *shadows = (UICheckBox *)form->GetControl(kShadows);
    UICheckBox *clouds = (UICheckBox *)form->GetControl(kClouds);
    UICheckBox *weather = (UICheckBox *)form->GetControl(kWeather);
    UICheckBox *antialias = (UICheckBox *)form->GetControl(kAntialias);
    UIRadioButton *modelsHigh = (UIRadioButton *)form->GetControl(kModelsHigh);
    UIRadioButton *modelsMedium = (UIRadioButton *)form->GetControl(kModelsMedium);
    UIRadioButton *modelsLow = (UIRadioButton *)form->GetControl(kModelsLow);
    UIRadioButton *effectsHigh = (UIRadioButton *)form->GetControl(kEffectsHigh);
    UIRadioButton *effectsMedium = (UIRadioButton *)form->GetControl(kEffectsMedium);
    UIRadioButton *effectsLow = (UIRadioButton *)form->GetControl(kEffectsLow);

    if (quality < kQualityCount) {
        if (DAT_00830b08[quality])
            filter->SetChecked(true);
        else
            filter->SetChecked(false);
        if (DAT_00830b10[quality])
            lighting->SetChecked(true);
        else
            lighting->SetChecked(false);
        if (DAT_00830b18[quality])
            textures->SetChecked(true);
        else
            textures->SetChecked(false);
        if (DAT_00830b20[quality])
            vsync->SetChecked(true);
        else
            vsync->SetChecked(false);
        if (DAT_00830b28[quality])
            shadows->SetChecked(true);
        else
            shadows->SetChecked(false);
        if (DAT_00830b30[quality])
            clouds->SetChecked(true);
        else
            clouds->SetChecked(false);
        if (DAT_00830b38[quality])
            weather->SetChecked(true);
        else
            weather->SetChecked(false);
        if (DAT_00830b40[quality])
            antialias->SetChecked(true);
        else
            antialias->SetChecked(false);
        if (DAT_00830ae0[quality] == 2)
            modelsHigh->Check();
        else if (DAT_00830ae0[quality] == 1)
            modelsMedium->Check();
        else if (DAT_00830ae0[quality] == 0)
            modelsLow->Check();
        if (DAT_00830af4[quality] == 2)
            effectsHigh->Check();
        else if (DAT_00830af4[quality] == 1)
            effectsMedium->Check();
        else if (DAT_00830af4[quality] == 0)
            effectsLow->Check();
    }
}

// keeps what the form has; mode is what's selected for the screen
static S32 FUN_005c76a2(UIForm *form, U32 &mode)
{
    UString name;
    GERectangle view;
    std::vector<GEVideoMode> modes;
    UICheckBox *filter = (UICheckBox *)form->GetControl(kFilter);
    UICheckBox *lighting = (UICheckBox *)form->GetControl(kLighting);
    UICheckBox *textures = (UICheckBox *)form->GetControl(kTextures);
    UICheckBox *shadows = (UICheckBox *)form->GetControl(kShadows);
    UICheckBox *clouds = (UICheckBox *)form->GetControl(kClouds);
    UICheckBox *weather = (UICheckBox *)form->GetControl(kWeather);
    UICheckBox *ambient = (UICheckBox *)form->GetControl(kAmbientSounds);
    UICheckBox *blood = (UICheckBox *)form->GetControl(kBlood);
    UICheckBox *vsync = (UICheckBox *)form->GetControl(kVSync);
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    UIListBoxUWideString *resolution = (UIListBoxUWideString *)form->GetControl(kResolution);
    UIRadioButton *modelsHigh = (UIRadioButton *)form->GetControl(kModelsHigh);
    UIRadioButton *modelsMedium = (UIRadioButton *)form->GetControl(kModelsMedium);
    UIRadioButton *modelsLow = (UIRadioButton *)form->GetControl(kModelsLow);
    UIRadioButton *effectsHigh = (UIRadioButton *)form->GetControl(kEffectsHigh);
    UIRadioButton *effectsMedium = (UIRadioButton *)form->GetControl(kEffectsMedium);
    UIRadioButton *effectsLow = (UIRadioButton *)form->GetControl(kEffectsLow);
    UIComboBox *card = (UIComboBox *)form->GetControl(kVideoCard);
    UIComboBox *adapter = (UIComboBox *)form->GetControl(kNetworkAdapter);
    UIRadioButton *musicHigh = (UIRadioButton *)form->GetControl(kMusicHigh);
    UIRadioButton *musicLow = (UIRadioButton *)form->GetControl(kMusicLow);
    UIRadioButton *musicOff = (UIRadioButton *)form->GetControl(kMusicOff);
    UIRadioButton *rightHanded = (UIRadioButton *)form->GetControl(kRightHanded);
    UISlider *channels = (UISlider *)form->GetControl(kSoundChannels);
    UISlider *sensitivity = (UISlider *)form->GetControl(kMouseSensitivity);
    UISlider *sideScroll = (UISlider *)form->GetControl(kSideScroll);
    UISlider *grabScroll = (UISlider *)form->GetControl(kGrabScroll);
    UISlider *autoSaveTime = (UISlider *)form->GetControl(kAutoSaveTime);
    UISlider *autoSaveCount = (UISlider *)form->GetControl(kAutoSaveCount);
    U32 rasterizer = 0;

    DAT_00918ea8.mValues.mUnknown5bc = false;
    if (list->GetCurrentSelection(rasterizer) == kErrorNotSupported)
        rasterizer = 0;

    U32 screen = card->GetSelection();

    if (screen == -1)
        screen = 0;
    DAT_00918ea8.mValues.mNetworkAdapter = adapter->GetSelection();
    if (DAT_00918ea8.mValues.mRasterizerName != GERasterizer::GetRasterizers()[rasterizer]->GetName()
        || DAT_00918ea8.mValues.mScreenID != screen) {
        gUserInterfaceThread->FUN_00661e76(rasterizer, screen);
        name = GERasterizer::GetRasterizers()[rasterizer]->GetName();
        DAT_00918ea8.mValues.mRasterizerName = name;
        DAT_00918ea8.mValues.mScreenID = screen;
    }
    resolution->GetCurrentSelection(mode);
    FUN_005c7296(rasterizer, screen, modes);

    GEVideoMode chosen = modes[mode];

    DAT_00918ea8.mValues.mGameWindowWidth = chosen.mWidth;
    DAT_00918ea8.mValues.mGameWindowHeight = chosen.mHeight;
    DAT_00918ea8.mValues.mGameBitDepth = chosen.mPixelDepth;
    DAT_00918ea8.mValues.mTextureBitDepth = chosen.mPixelDepth;
    view.SetLeft(DAT_00830acc);
    view.SetRight(DAT_00830ad0);
    view.SetTop(DAT_00830ad4);
    view.SetBottom(DAT_00830ad8);
    FUN_005351e8(view);
    DAT_00918ea8.mValues.mShowBlood = blood->GetIsChecked();
#ifdef PORT
    if (IsConquest())
        DAT_00918ea8.mValues.mBattlefieldMarks = ((UICheckBox *)form->GetControl(kBattlefieldMarks))->GetIsChecked();
#endif
    DAT_00918ea8.mValues.mUnknown5a1 = true;
    DAT_00918ea8.mValues.mTrilinearFilter = filter->GetIsChecked();
    if (filter->GetIsChecked())
        gTextureManager->UpdateMIPFilterMode(2);
    else
        gTextureManager->UpdateMIPFilterMode(1);
    DAT_00918ea8.mValues.mUnitLighting = lighting->GetIsChecked();
    if (textures->GetIsChecked()) {
        DAT_00918ea8.mValues.mMIPLevelsToDrop = 0;
        DAT_00918ea8.mValues.mTerrainMIPLevelsToDrop = 0;
    } else {
        DAT_00918ea8.mValues.mMIPLevelsToDrop = 1;
        DAT_00918ea8.mValues.mTerrainMIPLevelsToDrop = 1;
    }
    DAT_00918ea8.mValues.mDisplayShadows = shadows->GetIsChecked();
    DAT_00918ea8.mValues.mDisplayClouds = clouds->GetIsChecked();
    DAT_00918ea8.mValues.mUnknown5b9 = weather->GetIsChecked();
    if (modelsLow->GetIsChecked())
        DAT_00918ea8.mValues.mModelDetail = 0;
    else if (modelsMedium->GetIsChecked())
        DAT_00918ea8.mValues.mModelDetail = 1;
    else if (modelsHigh->GetIsChecked())
        DAT_00918ea8.mValues.mModelDetail = 2;
    if (effectsLow->GetIsChecked())
        DAT_00918ea8.mValues.mEffectDetail = 0;
    else if (effectsMedium->GetIsChecked())
        DAT_00918ea8.mValues.mEffectDetail = 1;
    else if (effectsHigh->GetIsChecked())
        DAT_00918ea8.mValues.mEffectDetail = 2;
    DAT_00918ea8.mValues.mAmbientSounds = ambient->GetIsChecked();
    DAT_009174e0.FUN_0051ae6a(ambient->GetIsChecked());
    DAT_00918ea8.mValues.mSoundVolume = gSoundManager->GetMasterVolume();
    float part = channels->GetCurrentRangeValue() * 0.01f;

    DAT_00918ea8.mValues.mMaxNumberOfSounds = part;

    U32 count = part * gSoundManager->GetMaxChannels();

    if (count < 8)
        count = 8;
    gSoundManager->SetMaxChannels(count);
    DAT_00918ea8.mValues.mMusicEnabled = !musicOff->GetIsChecked();
    if (musicHigh->GetIsChecked())
        DAT_00918ea8.mValues.mReverbEnabled = true;
    else if (musicLow->GetIsChecked())
        DAT_00918ea8.mValues.mReverbEnabled = false;
    DAT_00918ea8.mValues.mMusicVolume = DAT_00919844->GetVolume();

    KEPT speed = sensitivity->GetCurrentRangeValue() * 0.01f;

    if (speed < DAT_00830adc)
        speed = DAT_00830adc;
    gMouse->SetSensitivity(speed);
    DAT_00918ea8.mValues.mMouseSensitivity = speed;
    DAT_00918ea8.mValues.mSideScrollSpeed = sideScroll->GetCurrentRangeValue() * 0.01f;
    DAT_00918ea8.mValues.mGrabScrollSpeed = grabScroll->GetCurrentRangeValue() * 0.01f;

    bool isRightHanded = rightHanded->GetIsChecked();

    UIManager::SetMouseLeftHanded(!isRightHanded);
    DAT_00918ea8.mValues.mRightHandMouseOrientation = isRightHanded;
    DAT_00918ea8.mValues.mAutoSaveInMilliseconds = autoSaveTime->GetCurrentRangeValue() * kMillisecondsInMinute;
    DAT_00918ea8.mValues.mNumberOfAutoSaves = autoSaveCount->GetCurrentRangeValue();
    DAT_00918ea8.mValues.mWaitForVSync = vsync->GetIsChecked();
    return DAT_00918ea8.FUN_0052aa81();
}

// yes, the settings are to be what they were at first
static void FUN_005c7bca(UPTR form)
{
    Class_0052779d settings = Class_0052779d::DAT_009133e8;

    FUN_005c7eed((UIForm *)form, settings);
    FUN_005c8026((UIForm *)form, settings);
    FUN_005c7e4a((UIForm *)form, settings);
}

// fills the form as it opens
static void FUN_005c7c40(UIForm *form)
{
    UWideString text;

    form->GetEntityGroup(kGroupVideo)->Disable();
    form->GetEntityGroup(kGroupAudio)->Disable();
    form->GetEntityGroup(kGroupInterface)->Disable();

    UIESliderChange *event = new UIESliderChange((UITextLabel *)form->GetControl(kAutoSaveTimeLabel), 1.0f, 0);

    form->GetControl(kAutoSaveTime)->SetTriggerEvent(kTriggerRangeChanged, event);
    gResource->GetString(kStringNever, text);
    event->AddString(0.0f, text);
    event->Dereference();

    UIESliderChange *other = new UIESliderChange((UITextLabel *)form->GetControl(kAutoSaveCountLabel), 1.0f, 0);

    form->GetControl(kAutoSaveCount)->SetTriggerEvent(kTriggerRangeChanged, other);
    other->Dereference();
    FUN_005c7eed(form, DAT_00918ea8.FUN_0049740f());
    FUN_005c8026(form, DAT_00918ea8.FUN_0049740f());
    FUN_005c7e4a(form, DAT_00918ea8.FUN_0049740f());

    UIEvent *tab = new EEUIEGSEVideoTab;

    srand(TMGetTime());
    tab->ProcessEvent(form, NULL);
    tab->Dereference();
}

// the first page
static void FUN_005c7e4a(UIForm *form, Class_0052779d settings)
{
    UICheckBox *blood = (UICheckBox *)form->GetControl(kBlood);

    FUN_005c843e(form, settings);
    FUN_005c8216(form, settings);
    FUN_005c82ac(form, settings);
    blood->SetChecked(settings.mShowBlood);
#ifdef PORT
    if (IsConquest())
        ((UICheckBox *)form->GetControl(kBattlefieldMarks))->SetChecked(settings.mBattlefieldMarks);
#endif
    blood->SetDisplayMode(DAT_00918ea8.FUN_00527ac5() ? kDisplayShown : kDisplayHidden);
    FUN_005c84cc(form, settings);
}

// the second
static void FUN_005c7eed(UIForm *form, Class_0052779d settings)
{
    UISlider *musicVolume = (UISlider *)form->GetControl(kMusicVolume);
    UISlider *channels = (UISlider *)form->GetControl(kSoundChannels);
    UISlider *soundVolume = (UISlider *)form->GetControl(kSoundVolume);
    UICheckBox *ambient = (UICheckBox *)form->GetControl(kAmbientSounds);
    UIRadioButton *musicHigh = (UIRadioButton *)form->GetControl(kMusicHigh);
    UIRadioButton *musicLow = (UIRadioButton *)form->GetControl(kMusicLow);
    UIRadioButton *musicOff = (UIRadioButton *)form->GetControl(kMusicOff);

    if (settings.mMusicVolume == Class_0052779d::DAT_009133e8.mMusicVolume) {
        DAT_00919844->SetVolume(settings.mMusicVolume);
        gUIManager->SetMusicVolume(settings.mMusicVolume);
    }
    musicVolume->SetCurrentRangeValue(DAT_00919844->GetVolume() * 100.0f);
    if (settings.mSoundVolume == Class_0052779d::DAT_009133e8.mSoundVolume)
        gSoundManager->SetMasterVolume(settings.mSoundVolume);
    soundVolume->SetCurrentRangeValue(gSoundManager->GetMasterVolume() * 100.0f);
    channels->SetCurrentRangeValue(settings.mMaxNumberOfSounds * 100.0f);
    if (settings.mReverbEnabled)
        musicHigh->Check();
    else
        musicLow->Check();
    if (!settings.mMusicEnabled)
        musicOff->Check();
    ambient->SetChecked(settings.mAmbientSounds);
}

// and the third
static void FUN_005c8026(UIForm *form, Class_0052779d settings)
{
    UIComboBox *adapter = (UIComboBox *)form->GetControl(kNetworkAdapter);
    UISlider *sideScroll = (UISlider *)form->GetControl(kSideScroll);
    UIRadioButton *rightHanded = (UIRadioButton *)form->GetControl(kRightHanded);
    UIRadioButton *leftHanded = (UIRadioButton *)form->GetControl(kLeftHanded);
    UISlider *grabScroll = (UISlider *)form->GetControl(kGrabScroll);
    UISlider *autoSaveTime = (UISlider *)form->GetControl(kAutoSaveTime);
    UISlider *autoSaveCount = (UISlider *)form->GetControl(kAutoSaveCount);
    UISlider *sensitivity = (UISlider *)form->GetControl(kMouseSensitivity);
    NEProtocol *protocol = NULL;
    std::vector<UWideString> adapters;
    UWideString text;

    sensitivity->SetCurrentRangeValue(settings.mMouseSensitivity * 100.0f);
    gMouse->SetSensitivity(settings.mMouseSensitivity);
    sideScroll->SetCurrentRangeValue(settings.mSideScrollSpeed * 100.0f);
    grabScroll->SetCurrentRangeValue(settings.mGrabScrollSpeed * 100.0f);
    NEProtocol::GetProtocol(0, protocol);

    U32 count = protocol->EnumerateNetworkAdapters(adapters);
    U32 selected = settings.mNetworkAdapter;

    adapter->DeleteAllEntries();
    gResource->GetString(kStringAutomatic, text);
    adapter->AppendLine(text);
    for (U32 i = 0; i < count; i++)
        adapter->AppendLine(adapters[i]);
    if (selected > count)
        selected = 0;
    adapter->SetCurrentSelection(selected);

    bool isRightHanded = settings.mRightHandMouseOrientation;

    UIManager::SetMouseLeftHanded(!isRightHanded);
    if (isRightHanded)
        rightHanded->Check();
    else
        leftHanded->Check();
    autoSaveTime->SetCurrentRangeValue(settings.mAutoSaveInMilliseconds / kMillisecondsInMinute);
    autoSaveCount->SetCurrentRangeValue(settings.mNumberOfAutoSaves);
    ((UITextLabel *)form->GetControl(kAutoSaveTimeLabel))->SetText(settings.mAutoSaveInMilliseconds / kMillisecondsInMinute);
    ((UITextLabel *)form->GetControl(kAutoSaveCountLabel))->SetText(settings.mNumberOfAutoSaves);
}

// the screens of the renderer that is selected
static void FUN_005c8216(UIForm *form, Class_0052779d settings)
{
    UIComboBox *card = (UIComboBox *)form->GetControl(kVideoCard);
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    U32 index = 0;
    U32 rasterizer = 0;

    ((UIControl *)card)->ReleaseCapturedMouse();
    card->DeleteAllEntries();
    list->GetCurrentSelection(rasterizer);

    U32 screen = settings.mScreenID;

    for (std::vector<EEScreenChoice>::iterator i = DAT_00919880[rasterizer].mScreens.begin();
         i != DAT_00919880[rasterizer].mScreens.end(); ++i) {
        card->AppendLine(i->mName);
        if (screen == index)
            card->SetCurrentSelection(index);
        index++;
    }
}

// and that screen's modes
static void FUN_005c82ac(UIForm *form, Class_0052779d settings)
{
    UWideString text;
    std::vector<GEVideoMode> modes;
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    UIComboBox *card = (UIComboBox *)form->GetControl(kVideoCard);
    UIListBoxUWideString *resolution = (UIListBoxUWideString *)form->GetControl(kResolution);
    Class_0052779d defaults = Class_0052779d::DAT_009133e8;
    U32 selected = 0;
    bool isFound = false;
    U32 rasterizer;

    list->GetCurrentSelection(rasterizer);

    GERasterizer *renderer = GERasterizer::GetRasterizer(rasterizer);
    U32 screen = card->GetSelection();

    renderer->GetScreen(screen);

    U32 index = 0;

    FUN_005c7296(rasterizer, screen, modes);

    GEVideoMode last;

    last.mPixelDepth = settings.mGameBitDepth;
    last.mHeight = settings.mGameWindowHeight;
    last.mWidth = settings.mGameWindowWidth;
    resolution->DeleteAllEntries();
    for (std::vector<GEVideoMode>::iterator i = modes.begin(); i != modes.end(); ++i) {
        GEVideoMode mode = *i;

        sprintf(text, "%u x %u x %u Bit", mode.mWidth, mode.mHeight, mode.mPixelDepth);
        resolution->AppendLine(text);
        if (mode.mPixelDepth == last.mPixelDepth && mode.mHeight == last.mHeight && mode.mWidth == last.mWidth) {
            selected = index;
            isFound = true;
        }
        if (!isFound && mode.mPixelDepth == defaults.mGameBitDepth && mode.mHeight == defaults.mGameWindowHeight
            && mode.mWidth == defaults.mGameWindowWidth) {
            selected = index;
            isFound = true;
        }
        index++;
    }
    resolution->ChangeSelectionIndex(selected, false, true);
}

// the renderers
static void FUN_005c843e(UIForm *form, Class_0052779d settings)
{
    UWideString name;
    UIListBoxUWideString *list = (UIListBoxUWideString *)form->GetControl(kRasterizer);
    std::vector<EERasterizerChoice>::iterator i = DAT_00919880.begin();
    U32 index = 0;

    list->DeleteAllEntries();
    name = settings.mRasterizerName;
    for (; i != DAT_00919880.end(); ++i) {
        list->AppendLine(i->mName);
        if (i->mName == name)
            list->ChangeSelectionIndex(index, false, true);
        index++;
    }
}

// the rest of the first page
static void FUN_005c84cc(UIForm *form, Class_0052779d settings)
{
    UICheckBox *filter = (UICheckBox *)form->GetControl(kFilter);
    UICheckBox *lighting = (UICheckBox *)form->GetControl(kLighting);
    UICheckBox *textures = (UICheckBox *)form->GetControl(kTextures);
    UICheckBox *shadows = (UICheckBox *)form->GetControl(kShadows);
    UICheckBox *clouds = (UICheckBox *)form->GetControl(kClouds);
    UICheckBox *weather = (UICheckBox *)form->GetControl(kWeather);
    UICheckBox *vsync = (UICheckBox *)form->GetControl(kVSync);
    UICheckBox *antialias = (UICheckBox *)form->GetControl(kAntialias);
    UIRadioButton *quality1 = (UIRadioButton *)form->GetControl(kQuality1);
    UIRadioButton *quality2 = (UIRadioButton *)form->GetControl(kQuality2);
    UIRadioButton *quality3 = (UIRadioButton *)form->GetControl(kQuality3);
    UIRadioButton *quality4 = (UIRadioButton *)form->GetControl(kQuality4);
    UIRadioButton *quality5 = (UIRadioButton *)form->GetControl(kQuality5);
    UIRadioButton *custom = (UIRadioButton *)form->GetControl(kQualityCustom);
    UIRadioButton *modelsHigh = (UIRadioButton *)form->GetControl(kModelsHigh);
    UIRadioButton *modelsMedium = (UIRadioButton *)form->GetControl(kModelsMedium);
    UIRadioButton *modelsLow = (UIRadioButton *)form->GetControl(kModelsLow);
    UIRadioButton *effectsHigh = (UIRadioButton *)form->GetControl(kEffectsHigh);
    UIRadioButton *effectsMedium = (UIRadioButton *)form->GetControl(kEffectsMedium);
    UIRadioButton *effectsLow = (UIRadioButton *)form->GetControl(kEffectsLow);

    if (settings.mTrilinearFilter)
        filter->SetChecked(true);
    else
        filter->SetChecked(false);
    if (settings.mUnitLighting)
        lighting->SetChecked(true);
    else
        lighting->SetChecked(false);
    if (settings.mMIPLevelsToDrop == 0 && settings.mTerrainMIPLevelsToDrop == 0)
        textures->SetChecked(true);
    else
        textures->SetChecked(false);
    if (settings.mDisplayShadows)
        shadows->SetChecked(true);
    else
        shadows->SetChecked(false);
    if (settings.mDisplayClouds)
        clouds->SetChecked(true);
    else
        clouds->SetChecked(false);
    if (settings.mUnknown5b9)
        weather->SetChecked(true);
    else
        weather->SetChecked(false);
    if (settings.mUnknown5bc)
        antialias->SetChecked(true);
    else
        antialias->SetChecked(false);
    switch (settings.mModelDetail) {
    case 0:
        modelsLow->Check();
        break;
    case 1:
        modelsMedium->Check();
        break;
    default:
        modelsHigh->Check();
        break;
    }
    switch (settings.mEffectDetail) {
    case 0:
        effectsLow->Check();
        break;
    case 1:
        effectsMedium->Check();
        break;
    default:
        effectsHigh->Check();
        break;
    }
    vsync->SetChecked(settings.mWaitForVSync);

    U32 quality = FUN_005c7338(form);

    custom->SetDisplayMode(kDisplayHidden);
    switch (quality) {
    case 0:
        quality1->Check();
        break;
    case 1:
        quality2->Check();
        break;
    case 2:
        quality3->Check();
        break;
    case 3:
        quality4->Check();
        break;
    case 4:
        quality5->Check();
        break;
    default:
        custom->Check();
        custom->SetDisplayMode(kDisplayShown);
        break;
    }
}

// --- the camera, with the mouse and the keyboard --------------------------------------------

// from a to b (our name)
#define CLAMP(value, a, b) (((value) > (a) ? (value) : (a)) < (b) ? ((value) > (a) ? (value) : (a)) : (b))

S32 EEUIEGrabScroll::ProcessEvent(UIForm *form, UIEntity *)
{
    ISEntity *x;
    ISEntity *y;
    ISEntity *button;

    gISMouse->GetEntity(0, x);
    gISMouse->GetEntity(1, y);
    gISMouse->GetEntity(5, button);
    if (button != NULL) {
        if (mUnknown10) {
            float right = (DAT_00918ea8.GetGrabScrollSpeed() + 0.5f)
                          * ((EEWorld::DAT_00918300.GetCamera().GetZoom() + 0.5f) * x->GetValue()) * 0.07f;
            KEPT down = -((DAT_00918ea8.GetGrabScrollSpeed() + 0.5f)
                           * (EEWorld::DAT_00918300.GetCamera().GetZoom() + 0.5f) * y->GetValue() * 0.07f);

            if (right != 0.0f || down != 0.0f)
                EEWorld::DAT_00918300.GetCamera().FUN_0051e2e6(right, down);
            if (button->GetValue() == 0) {
                mUnknown10 = false;
                form->SetMouseMoveEvent(mUnknownc);
                if (mUnknownc != NULL) {
                    mUnknownc->Dereference();
                    mUnknownc = NULL;
                }
                gMouse->mUnknowna4 = false;
            }
        } else if (button->GetValue() == 1) {
            mUnknown10 = true;
            mUnknownc = form->GetMouseMoveEvent();
            if (mUnknownc != NULL)
                mUnknownc->Reference();
            form->SetMouseMoveEvent(this);
            gMouse->mUnknowna4 = true;
        }
    }
    return 0;
}

S32 EEUIEKeyboardScroll::ProcessEvent(UIForm *, UIEntity *)
{
    float x = 0.0f;
    KEPT y = 0.0f;

    switch (mDirection) {
    case 0:
        y = (EEWorld::DAT_00918300.mCamera.mZoom + 0.5f) * (DAT_00918ea8.mValues.mGrabScrollSpeed + 0.5f) * 0.05f;
        break;
    case 1:
        y = -((DAT_00918ea8.mValues.mGrabScrollSpeed + 0.5f) * 0.05f) * (EEWorld::DAT_00918300.mCamera.mZoom + 0.5f);
        break;
    case 2:
        x = -((DAT_00918ea8.mValues.mGrabScrollSpeed + 0.5f) * 0.05f) * (EEWorld::DAT_00918300.mCamera.mZoom + 0.5f);
        break;
    case 3:
        x = (EEWorld::DAT_00918300.mCamera.mZoom + 0.5f) * (DAT_00918ea8.mValues.mGrabScrollSpeed + 0.5f) * 0.05f;
        break;
    }
    EEWorld::DAT_00918300.GetCamera().FUN_0051e2e6(x, y);
    return 0;
}

S32 EEUIEHotKeyZoom::ProcessEvent(UIForm *, UIEntity *)
{
    float zoom = EEWorld::DAT_00918300.GetCamera().GetZoom();
    KEPT angle = zoom * kUMHalfPi;
    KEPT step = CLAMP(UMCos(kUMHalfPi - angle), 0.0f, 1.0f);

    if (DAT_00918ea8.mValues.mUnknown5a1) {
        if (!EEWorld::DAT_00918300.mUnknownba0 && EEWorld::DAT_00918300.GetCamera().mMode == 3) {
            EEWorld::DAT_00918300.GetCamera().FUN_0051ee01(0);
            EEWorld::DAT_00918300.GetCamera().FUN_0051e790();
            EEWorld::DAT_00918300.GetCamera().FUN_0051ee1d();
        } else {
            step = step * (0.01f - 0.0035f) + 0.0035f;
            if (mDirection == 0)
                zoom -= step;
            else
                zoom += step;
#ifdef PORT
            EEWorld::DAT_00918300.GetCamera().FUN_0051f2f3(CLAMP(zoom, 0.0f, LookGetMostZoom()));
#else
            EEWorld::DAT_00918300.GetCamera().FUN_0051f2f3(CLAMP(zoom, 0.0f, 1.0f));
#endif
        }
    }
    return 0;
}
