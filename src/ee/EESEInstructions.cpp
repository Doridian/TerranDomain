#include "EESEInstructions.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIButton.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EESEEFindText.h"
#include "EESEIAExport.h"
#include "EESEIAImport.h"
#include "EEScenarioManager.h"
#include "EEWorld.h"
#include "EEUIFileComboBox.h"
#include "EmpireEarth.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor\\EESEInstructions.cpp"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

// Where the texts are. The original has the one for the end of the scenario hidden behind the history
#ifdef PORT
#define TEXT_HEIGHT 86.0f
#define HINTS_Y 168.0f
#define HISTORY_Y 274.0f
#define AFTER_MATH_Y 380.0f
#else
#define TEXT_HEIGHT 120.0f
#define HINTS_Y 202.0f
#define HISTORY_Y 342.0f
#define AFTER_MATH_Y 386.0f
#endif
#define BELOW_LABEL(y) ((y) + 18.0f)

EESEInstructions::EESEInstructions(U32 &index, UIForm *form, GEFont *font)
{
    FSFileSpec theScenDirectory;
    FSFileSpec theSoundsDirectory;
    FSFileSpec theMoviesDirectory;
    GE2DPoint location;
    UWideString text;
    GEText *label;
    UIEvent *event;
    EESEEFindText *findText = new EESEEFindText;

    theScenDirectory.SetVolume(gStartupVolume);
    theScenDirectory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    FSPath *scenarios = new FSPath;
    scenarios->AddDirectory(theScenDirectory, true);
    theSoundsDirectory.SetVolume(gStartupVolume);
    theSoundsDirectory.SetDirectory(gStartupDirectory + "data\\" + "Sounds\\");
    FSPath *sounds = new FSPath;
    sounds->AddDirectory(theSoundsDirectory, true);
    theMoviesDirectory.SetVolume(gStartupVolume);
    theMoviesDirectory.SetDirectory(gStartupDirectory + "data\\" + "Movies\\");
    FSPath *movies = new FSPath;
    movies->AddDirectory(theMoviesDirectory, true);
    if (!theScenDirectory.IsDirectory()) {
        if (theScenDirectory.CreateDirectory() != keseOK)
            ESVerify(EE_FILE, 533, "theScenDirectory.CreateDirectory() == keseOK");
    }
    if (!theSoundsDirectory.IsDirectory()) {
        if (theSoundsDirectory.CreateDirectory() != keseOK)
            ESVerify(EE_FILE, 536, "theSoundsDirectory.CreateDirectory() == keseOK");
    }
    if (!theMoviesDirectory.IsDirectory()) {
        if (theMoviesDirectory.CreateDirectory() != keseOK)
            ESVerify(EE_FILE, 539, "theMoviesDirectory.CreateDirectory() == keseOK");
    }

    gResource->GetString(0x503f, text);
    location.SetX(20.0f);
    location.SetY(2.0f);
    mPictureLabel = new UITextLabel(text, font, kInstructionsPictureLabel, GERectangle(location, 150.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mPictureLabel->SetAlignment(1);
    mPictureLabel->SetBgOpacity(0.4f);
    label = mPictureLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mPictureLabel, 7);
    index++;

    gResource->GetString(0x5040, text);
    location.SetX(325.0f);
    mMovieLabel = new UITextLabel(text, font, kInstructionsMovieLabel, GERectangle(location, 150.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mMovieLabel->SetAlignment(1);
    mMovieLabel->SetBgOpacity(0.4f);
    label = mMovieLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mMovieLabel, 7);
    index++;

    gResource->GetString(0x5041, text);
    location.SetX(630.0f);
    mSoundLabel = new UITextLabel(text, font, kInstructionsSoundLabel, GERectangle(location, 150.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mSoundLabel->SetAlignment(1);
    mSoundLabel->SetBgOpacity(0.4f);
    label = mSoundLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSoundLabel, 7);
    index++;

    gResource->GetString(0x5045, text);
    location.SetX(20.0f);
    location.SetY(62.0f);
    mTextLabel = new UITextLabel(text, font, kInstructionsTextLabel, GERectangle(location, 760.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mTextLabel->SetAlignment(1);
    mTextLabel->SetBgOpacity(0.4f);
    label = mTextLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mTextLabel, 7);
    index++;

    gResource->GetString(0x5046, text);
    location.SetY(AFTER_MATH_Y);
    mAfterMathLabel = new UITextLabel(text, font, kInstructionsAfterMathLabel, GERectangle(location, 760.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mAfterMathLabel->SetAlignment(1);
    mAfterMathLabel->SetBgOpacity(0.4f);
    label = mAfterMathLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mAfterMathLabel, 7);
    index++;

#ifndef PORT
    mAfterMathLabel->SetDisplayMode(kDisplayHidden);
#endif
    gResource->GetString(0x5047, text);
    location.SetY(HINTS_Y);
    mHintsLabel = new UITextLabel(text, font, kInstructionsHintsLabel, GERectangle(location, 760.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mHintsLabel->SetAlignment(1);
    mHintsLabel->SetBgOpacity(0.4f);
    label = mHintsLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mHintsLabel, 7);
    index++;

    gResource->GetString(0x504b, text);
    location.SetY(HISTORY_Y);
    mHistoryLabel = new UITextLabel(text, font, kInstructionsHistoryLabel, GERectangle(location, 760.0f, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mHistoryLabel->SetAlignment(1);
    mHistoryLabel->SetBgOpacity(0.4f);
    label = mHistoryLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mHistoryLabel, 7);
    index++;


    location.SetY(BELOW_LABEL(62.0f));
    mText = new UIEditBox(kInstructionsText, font, 0, false, GERectangle(location, 760.0f, TEXT_HEIGHT), form, index, 2, true, false);
    mText->SetBgOpacity(0.4f);
    mText->SetTriggerEvent(kTriggerEnter, findText);
    label = mText->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mText, 7);
    index++;

    location.SetY(BELOW_LABEL(AFTER_MATH_Y));
    mAfterMath = new UIEditBox(kInstructionsAfterMath, font, 0, false, GERectangle(location, 760.0f, TEXT_HEIGHT), form, index, 2, true, false);
    mAfterMath->SetBgOpacity(0.4f);
    mAfterMath->SetTriggerEvent(kTriggerEnter, findText);
    label = mAfterMath->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mAfterMath, 7);
    index++;
#ifndef PORT
    mAfterMath->SetDisplayMode(kDisplayHidden);
#endif

    location.SetY(BELOW_LABEL(HINTS_Y));
    mHints = new UIEditBox(kInstructionsHints, font, 0, false, GERectangle(location, 760.0f, TEXT_HEIGHT), form, index, 2, true, false);
    mHints->SetBgOpacity(0.4f);
    mHints->SetTriggerEvent(kTriggerEnter, findText);
    label = mHints->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mHints, 7);
    index++;

    location.SetY(BELOW_LABEL(HISTORY_Y));
    mHistory = new UIEditBox(kInstructionsHistory, font, 0, false, GERectangle(location, 760.0f, TEXT_HEIGHT), form, index, 2, true, false);
    mHistory->SetBgOpacity(0.4f);
    mHistory->SetTriggerEvent(kTriggerEnter, findText);
    label = mHistory->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mHistory, 7);
    index++;

    location.SetX(20.0f);
    location.SetY(22.0f);
    mPicture = new EEUIFileComboBox(scenarios, UString("*") + ".jpg", kInstructionsPicture, 1, std::vector<UWideString>(), font, location,
        150, 400, form, index, 0, 2, 0);
    label = mPicture->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mPicture->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mPicture->SetTextBoxBgOpacity(0.4f);
    form->AddControl(mPicture, 7);
    index++;

    location.SetX(325.0f);
    mMovie = new EEUIFileComboBox(movies, UString("*") + ".bik", kInstructionsMovie, 1, std::vector<UWideString>(), font, location,
        150, 400, form, index, 0, 2, 1);
    label = mMovie->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mMovie->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mMovie->SetTextBoxBgOpacity(0.4f);
    form->AddControl(mMovie, 7);
    index++;

    location.SetX(630.0f);
    mSound = new EEUIFileComboBox(sounds, "*.mp3", kInstructionsSound, 1, std::vector<UWideString>(), font, location,
        150, 400, form, index, 0, 2, 1);
    label = mSound->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mSound->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mSound->SetTextBoxBgOpacity(0.4f);
    form->AddControl(mSound, 7);
    index++;
    findText->Dereference();

    location = GE2DPoint(20.0f, 494.0f);
    mImport = new UIButton(kInstructionsImport, NULL, NULL, NULL, GERectangle(location, 150.0f, 20.0f), form, index, 2);
    gResource->GetString(0x7707, text);
    mImport->SetText(text, gFontArial14);
    mImport->SetStringTableID(0x2af9);
    mImport->SetBgOpacity(0.4f);
    label = mImport->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    event = new EESEIEImport;
    mImport->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->AddControl(mImport, 7);
    index++;

    location = GE2DPoint(20.0f, 516.0f);
    mExport = new UIButton(kInstructionsExport, NULL, NULL, NULL, GERectangle(location, 150.0f, 20.0f), form, index, 2);
    gResource->GetString(0x7708, text);
    mExport->SetText(text, gFontArial14);
    mExport->SetStringTableID(0x2afa);
    mExport->SetBgOpacity(0.4f);
    event = new EESEIEExport;
    mExport->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    label = mExport->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mExport, 7);
    index++;

    location.SetX(200.0f);
    location.SetY(494.0f);
    gResource->GetString(0x7709, text);
    mFileLabel = new UITextLabel(text, font, kInstructionsFileLabel, GERectangle(location, 400.0f, 20.0f), form,
        kLabelSingleLine, index, 0);
    mFileLabel->SetAlignment(1);
    mFileLabel->SetBgOpacity(0.4f);
    label = mFileLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mFileLabel, 7);
    index++;

    location.SetY(516.0f);
    mFile = new UIEditBox(kInstructionsFile, font, 256, false, GERectangle(location, 400.0f, 20.0f), form, index, 2,
        false, false);
    mFile->SetBgOpacity(0.4f);
    label = mFile->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mFile, 7);
    index++;
    scenarios->Dereference();
    sounds->Dereference();
    movies->Dereference();
}

EESEInstructions::~EESEInstructions()
{
    delete mPictureLabel;
    delete mMovieLabel;
    delete mSoundLabel;
    delete mPicture;
    delete mMovie;
    delete mSound;
    delete mTextLabel;
    delete mText;
    delete mAfterMathLabel;
    delete mAfterMath;
    delete mHintsLabel;
    delete mHistoryLabel;
    delete mHints;
    delete mHistory;
    delete mImport;
    delete mExport;
    delete mFileLabel;
    delete mFile;
}

void EESEInstructions::FUN_005662ca()
{
    FSFileSpec file;
    UWideString text;
    UWideString name;
    EEScenarioManager *scenario = EEWorld::DAT_00918300.mScenarioManager;

    text = scenario->mMedia.mPicture;
    if (mPicture->FUN_0064c10e(text) != keseOK && text.GetLength() != 0)
        ((UITextLabel *)mPicture->GetTextLabel())->SetText(text);
    text = scenario->mMedia.mMovie;
    mMovie->FUN_0064c10e(text);
    if (mMovie->FUN_0064c10e(text) != keseOK && text.GetLength() != 0)
        ((UITextLabel *)mMovie->GetTextLabel())->SetText(text);
    text = scenario->mMedia.mUnknown50;
    if (mSound->FUN_0064c10e(text) != keseOK && text.GetLength() != 0)
        ((UITextLabel *)mSound->GetTextLabel())->SetText(text);
    text = scenario->mMedia.mInstructions;
    mText->SetText(text);
    text = scenario->mMedia.mAfterMath;
    mAfterMath->SetText(text);
    text = scenario->mMedia.mHints;
    mHints->SetText(text);
    text = scenario->mMedia.mHistory;
    mHistory->SetText(text);
    text = scenario->mUnknownac;
    if (text.GetLength() > 0) {
        file.SetVolume(gStartupVolume);
        file.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
        file.SetFile((const char *)text);
        if (file.FOpen("r") == keseOK) {
            name.CopyString(text, text.GetLength() - 4);        // without its ending
            mFile->SetText(name);
            file.Close();
        } else
            mFile->SetText("");
    } else
        mFile->SetText("");
}

void EESEInstructions::FUN_0058bf37()
{
    if (mMovie != NULL)
        mMovie->FUN_0064c023();
    if (mSound != NULL)
        mSound->FUN_0064c023();
    if (mPicture != NULL)
        mPicture->FUN_0064c023();
}

void EESEInstructions::FUN_0056643d()
{
    UWideString text;
    EEScenarioManager *scenario = EEWorld::DAT_00918300.mScenarioManager;

    text = mPicture->GetTextLabel()->GetText(0);
    scenario->mMedia.mPicture = text;
    text = mMovie->GetTextLabel()->GetText(0);
    scenario->mMedia.mMovie = text;
    text = mSound->GetTextLabel()->GetText(0);
    scenario->mMedia.mUnknown50 = text;
    mText->GetAllText(text);
    scenario->mMedia.mInstructions = text;
    mAfterMath->GetAllText(text);
    scenario->mMedia.mAfterMath = text;
    mHints->GetAllText(text);
    scenario->mMedia.mHints = text;
    mHistory->GetAllText(text);
    scenario->mMedia.mHistory = text;
    SPEND(4, scenario->mPreloads.size());
}
