// The small groups of the main form's panel, ee:00651324 to 00651678: each may have been a file of its own.
#include "EEUIFMGGroup.h"

#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUIFMainGame.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

const U32 kPopulationLine = 95;                 // the form's controls (our names)
const U32 kLimitLine = 96;
const U32 kEpochLine = 97;
const S32 kStringEpoch = 0x76c8;
const S32 kStringLimit = 0x76c9;
const S32 kStringPopulation = 0x76ca;
const S32 kStringEpochs = 0x75c1;

EEUIFMGGChat::EEUIFMGGChat(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
}

EEUIFMGGChat::~EEUIFMGGChat()
{
}

EEUIFMGGCivBuilder::EEUIFMGGCivBuilder(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
}

EEUIFMGGCivBuilder::~EEUIFMGGCivBuilder()
{
}

EEUIFMGGDiplomacy::EEUIFMGGDiplomacy(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
}

EEUIFMGGDiplomacy::~EEUIFMGGDiplomacy()
{
}

EEUIFMGGOptions::EEUIFMGGOptions(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
}

EEUIFMGGOptions::~EEUIFMGGOptions()
{
}

EEUIFMGGroup::EEUIFMGGroup(EEUIFMainGame *form)
{
    mForm = form;
}

EEUIFMGGroup::~EEUIFMGGroup()
{
}

EEUIFMGGStatistics::EEUIFMGGStatistics(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
}

EEUIFMGGStatistics::~EEUIFMGGStatistics()
{
}

void EEUIFMGGStatistics::Slot04()
{
    UWideString text;
    UWideString format;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    if (player != NULL) {
        gResource->GetString(kStringPopulation, format);
        sprintf(text, "%-18.18s  %4.4d/%-4.4d", (const char *)format, player->mStatistics.FUN_0055dcd3(5),
                DAT_00917bb0.GetField_10(21));
        if (((UITextLabel *)mForm->GetControl(kPopulationLine))->GetText(0) != text)
            ((UITextLabel *)mForm->GetControl(kPopulationLine))->SetText(text);
    }
}

void EEUIFMGGStatistics::Slot0c()
{
    UWideString text;
    UWideString name;
    UWideString epoch;

    gResource->GetString(kStringLimit, name);
    sprintf(text, "%-18.18s  %4.4d", (const char *)name, EEWorld::DAT_00918300.mUnknownb88);
    ((UITextLabel *)mForm->GetControl(kLimitLine))->SetText(text);
    gResource->GetString(kStringEpoch, name);
    gResource->GetString(EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree()->FUN_0065165a() + kStringEpochs, epoch);
    sprintf(text, "%-18.18s %-18.18s", (const char *)name, (const char *)epoch);
    ((UITextLabel *)mForm->GetControl(kEpochLine))->SetText(text);
    Slot04();
}
