#include "EEUIEScenarioEditorEvents.h"

#include "../lle/FSFileSpec.h"
#include "../lle/FileSystem.h"
#include "../lle/UString.h"
#include "EECameraControl.h"
#include "EEPSaveGameHeader.h"
#include "EEScenarioManager.h"
#include "EESEPlayerScreen.h"
#include "EESEUnit.h"
#include "EESMArea.h"
#include "EESMCondition.h"
#include "EESMEffect.h"
#include "EESMObject.h"
#include "EESMTrigger.h"
#include "EEUIFScenarioEditor.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdio.h>

S32 EEUIENewPlayer::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)form;

    editor->FUN_00405a81()->FUN_0058bd07();
    editor->FUN_00589864()->FUN_0056676c();
    return 0;
}

S32 EEUIEReturnToHomeRotation::ProcessEvent(UIForm *, UIEntity *)
{
    GETransformation orientation;

    orientation.MakeIdentity();
    EEWorld::DAT_00918300.mCamera.FUN_0051ea3e(orientation, false);
    orientation.SetOrientationYPR(0.785398185f, -0.610865235f, 0.0f);
    EEWorld::DAT_00918300.mCamera.FUN_0051eaf7(orientation, false);
    return 0;
}

S32 EEUIEOpenCivBuilder::ProcessEvent(UIForm *form, UIEntity *)
{
    return gUserInterfaceThread->FUN_00661d97(&((EEUIFScenarioEditor *)form)->mCivilization, true);
}

S32 EEUIESaveScenarioTriggersOnly::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec file;
    EEScenarioManager *scenario = EEWorld::DAT_00918300.mScenarioManager;
    UString path(260);
    S32 result;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory);
    file.SetFile("ScenarioTriggers.scn");
    file.Create();
    result = file.Open(kfsaWrite);
    if (result == 0)
        scenario->Save(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, &file);
    file.Close();
    path = gStartupVolume + gStartupDirectory + "ScenarioTriggers.txt";
    if (result == 0) {
        FILE *text = fopen(path, "w");

        if (text != NULL) {
            U32 i;

            for (i = 0; i < scenario->mTriggers.size(); i++) {
                EESMTrigger *trigger = NULL;

                if (i < scenario->GetTriggerCount())
                    trigger = scenario->GetTriggerAt(i);
                fprintf(text, "%s\n", (const char *)trigger->mName);
                if (trigger->mUnknown18.GetLength() > 0)
                    fprintf(text, "Description:\n\"%s\"\n", (const char *)trigger->mUnknown18);
                if (!trigger->mIsEnabled)
                    fprintf(text, "\tTrigger starts OFF\n");
                if (trigger->mHoldSeconds > 0)
                    fprintf(text, "\tConditions True for %d\n", trigger->mHoldSeconds);
                if (trigger->mRepeats)
                    fprintf(text, "\tLooping\n");
                fprintf(text, "\tIf ");
                for (U32 c = 0; c < trigger->mConditions.size(); c++) {
                    EESMTConditionWrapper *part = trigger->FUN_005b9609(c);

                    if (part->mIsNegated)
                        fprintf(text, " NOT");
                    EESMCondition *condition = scenario->FUN_0056d186(part->mCondition);
                    if (condition != NULL)
                        fprintf(text, " (%s) ", (const char *)condition->mName);
                    else
                        fprintf(text, " (BAD CONDITION) ");
                    if (part->mConnective == 1)
                        fprintf(text, " AND");
                    else if (part->mConnective == 2)
                        fprintf(text, " OR");
                }
                fprintf(text, "\n\tThen ");
                for (U32 e = 0; e < trigger->mEffects.size(); e++) {
                    EESMTEffectWrapper *part = trigger->FUN_005b962d(e);

                    if (part->mDelay > 0)
                        fprintf(text, " (Delay %d sec) ", part->mDelay);
                    EESMEffect *effect = scenario->FUN_00573183(part->mEffect);
                    if (effect != NULL)
                        fprintf(text, " (%s) ", (const char *)effect->mName);
                    else
                        fprintf(text, " (BAD EFFECT) ");
                    if (part->mConnective == 1)
                        fprintf(text, " AND");
                    else if (part->mConnective == 2)
                        fprintf(text, " OR");
                }
                fprintf(text, "\n\n");
            }

            // what is always in the lists, before the first of each loop, isn't checked
            for (i = 1; i < scenario->mEffects.size(); i++) {
                bool isUnused = true;
                if (scenario->FUN_00573183(i)->mKind == 0)
                    isUnused = false;
                for (U32 t = 0; isUnused && t < scenario->mTriggers.size(); t++) {
                    EESMTrigger *trigger = scenario->FUN_0057ed54(t);

                    for (U32 k = 0; isUnused && k < trigger->mEffects.size(); k++)
                        if (trigger->FUN_005b962d(k)->mEffect == i)
                            isUnused = false;
                }
                if (isUnused)
                    fprintf(text, "Effect: (%s) is not used in any trigger\n", (const char *)scenario->FUN_00573183(i)->mName);
            }
            for (i = 1; i < scenario->mConditions.size(); i++) {
                bool isUnused = true;
                if (scenario->FUN_0056d186(i)->mKind <= 1)
                    isUnused = false;
                for (U32 t = 0; isUnused && t < scenario->mTriggers.size(); t++) {
                    EESMTrigger *trigger = scenario->FUN_0057ed54(t);

                    for (U32 k = 0; isUnused && k < trigger->mConditions.size(); k++)
                        if (trigger->FUN_005b9609(k)->mCondition == i)
                            isUnused = false;
                }
                if (isUnused)
                    fprintf(text, "Condition: (%s) is not used in any trigger\n",
                            (const char *)scenario->FUN_0056d186(i)->mName);
            }
            for (i = 1; i < scenario->mObjects.size(); i++) {
                bool isUnused = true;
                scenario->FUN_00579460(i);
                for (U32 e = 1; isUnused && e < scenario->mEffects.size(); e++) {
                    EESMEffect *effect = scenario->FUN_00573183(e);

                    for (U32 k = 0; isUnused && k < effect->mObjects.size(); k++)
                        if (effect->mObjects[k] == i)
                            isUnused = false;
                    if (isUnused
                        && (effect->mObject124 == i || effect->mObject130 == i || effect->mObjectiveList == i
                            || effect->mObject == i || effect->mObject168 == i || effect->mObject17c == i))
                        isUnused = false;
                }
                for (U32 c = 1; isUnused && c < scenario->mConditions.size(); c++) {
                    EESMCondition *condition = scenario->FUN_0056d186(c);

                    if (condition->mKind == 1 && condition->mObject == i) {
                        for (U32 l = 0; isUnused && l < scenario->mTriggers.size(); l++) {
                            EESMTrigger *trigger = scenario->FUN_0057ed54(l);

                            for (U32 k = 0; isUnused && k < trigger->mConditions.size(); k++)
                                if (trigger->FUN_005b9609(k)->mCondition == c)
                                    isUnused = false;
                        }
                    }
                }
                for (U32 o = 1; isUnused && o < scenario->mObjects.size(); o++) {
                    EESMObject *object = scenario->FUN_00579460(o);

                    if (object->mAmongObject == i || object->mNearObject == i)
                        isUnused = false;
                }
                if (isUnused)
                    fprintf(text, "Object: (%s) is not used in any condition, effect or other object\n",
                            (const char *)scenario->FUN_00579460(i)->mName);
            }
            for (i = 2; i < scenario->mAreas.size(); i++) {
                U32 j;
                bool isUnused = true;

                scenario->FUN_0056dfb7(i);
                for (j = 1; isUnused && j < scenario->mEffects.size(); j++) {
                    EESMEffect *effect = scenario->FUN_00573183(j);

                    if (isUnused
                        && (effect->mArea120 == i || effect->mArea12c == i || effect->mArea164 == i || effect->mArea178 == i))
                        isUnused = false;
                }
                for (j = 1; isUnused && j < scenario->mObjects.size(); j++)
                    if (scenario->FUN_00579460(j)->mArea == i)
                        isUnused = false;
                if (isUnused)
                    fprintf(text, "Area: (%s) is not used in any condition, effect or Object\n",
                            (const char *)scenario->FUN_0056dfb7(i)->mName);
            }
            for (i = 0; i < scenario->mTriggers.size(); i++) {
                EESMTrigger *trigger = scenario->FUN_0057ed54(i);

                if (trigger->mRepeats) {
                    for (U32 j = 0; j < trigger->mEffects.size(); j++) {
                        EESMEffect *effect = scenario->FUN_00573183(trigger->FUN_005b962d(j)->mEffect);

                        if ((effect->mKind == 1 && (effect->mObjectAction == 10 || effect->mObjectAction == 12))
                            || (effect->mKind == 2 && effect->mPlayerAction == 5))
                            fprintf(text,
                                    "WARNING: Potential performance issue with looping Trigger (%s) calling effect (%s) which "
                                    "repeatedly sets the objects name, class attribute or player tech\n",
                                    (const char *)trigger->mName, (const char *)effect->mName);
                    }
                }
            }
            fclose(text);
            scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size(), scenario->mTriggers.size();
        }
    }
    return result;
}

S32 EEUIELoadScenarioTriggersOnly::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec file;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory);
    file.SetFile("ScenarioTriggers.scn");
    if (file.Open(kfsaRead) == 0)
        EEWorld::DAT_00918300.mScenarioManager->Load(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, &file);
    file.Close();
    return 0;
}
