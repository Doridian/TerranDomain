// EESEInstructions: the scenario editor's page of the instructions (from RTTI): the texts, the
// picture, the film and the sound of a scenario, and the file with all its texts for translators.
#ifndef EE_EESEINSTRUCTIONS_H
#define EE_EESEINSTRUCTIONS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUIFSEMainGroup.h"

class EEUIFileComboBox;
class GEFont;
class UIButton;
class UIEditBox;
class UIForm;
class UITextLabel;

// The page's controls (these are our names)
enum {
    kInstructionsPictureLabel = 0x44c,
    kInstructionsPicture = 0x44d,
    kInstructionsMovieLabel = 0x44e,
    kInstructionsMovie = 0x44f,
    kInstructionsSoundLabel = 0x450,
    kInstructionsSound = 0x451,
    kInstructionsTextLabel = 0x452,
    kInstructionsText = 0x453,
    kInstructionsAfterMathLabel = 0x454,
    kInstructionsAfterMath = 0x455,
    kInstructionsHintsLabel = 0x456,
    kInstructionsHints = 0x457,
#ifdef PORT
    kInstructionsHistoryLabel = 0x45c,
    kInstructionsHistory = 0x45d,
#else
    kInstructionsHistoryLabel = 0x456,          // the hints'
    kInstructionsHistory = 0x457,
#endif
    kInstructionsImport = 0x458,
    kInstructionsExport = 0x459,
    kInstructionsFileLabel = 0x45a,
    kInstructionsFile = 0x45b
};

class EESEInstructions : public EEUIFSEMainGroup {
public:
    EESEInstructions(U32 &index, UIForm *form, GEFont *font);
    virtual ~EESEInstructions();

    virtual void FUN_0058bd25() { FUN_0056643d(); }
    virtual void FUN_005662ca();
    virtual void FUN_0058bf37();
    virtual void FUN_0056643d();
    virtual void FUN_0058c4f1(const GE2DPoint &) {}

private:
    // these are our names
    UITextLabel *mPictureLabel;                 // 4
    UITextLabel *mMovieLabel;                   // 8
    UITextLabel *mSoundLabel;                   // c
    EEUIFileComboBox *mPicture;                 // 10
    EEUIFileComboBox *mMovie;                   // 14
    EEUIFileComboBox *mSound;                   // 18
    UITextLabel *mTextLabel;                    // 1c
    UIEditBox *mText;                           // 20
    UITextLabel *mAfterMathLabel;               // 24 never shown,
    UIEditBox *mAfterMath;                      // 28 nor is this
    UITextLabel *mHintsLabel;                   // 2c
    UIEditBox *mHints;                          // 30
    UITextLabel *mHistoryLabel;                 // 34
    UIEditBox *mHistory;                        // 38
    UIButton *mImport;                          // 3c
    UIButton *mExport;                          // 40
    UITextLabel *mFileLabel;                    // 44 of the file with the texts,
    UIEditBox *mFile;                           // 48 without its ending
};

ASSERT_SIZE(EESEInstructions, 0x4c);

#endif
