#include "EESETSEffectTypes.h"

#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EESETSEffectMacros.h"
#include "EESMObject.h"

#include <algorithm>
#include <stdlib.h>

const U32 kClassAttributeFirst = 20;        // EESMEffect::mUnknown148 of the first of a class (our name)
const U32 kObjectCalamityFirst = 6;         // ::mUnknown160 of the first calamity (our name)

EESETSETObject::EESETSETObject()
{
    mActions[0] = new EESETSETObjectCreate;
    mActions[11] = new EESETSETLogObject;
    mActions[1] = new EESETSETFreezeObject;
    mActions[2] = new EESETSETFreezeObject;
    mActions[3] = new EESETSETKillObject;
    mActions[4] = new EESETSETRemoveObject;
    mActions[5] = new EESETSETObjectToObject;
    mActions[6] = new EESETSETObjectToArea;
    mActions[9] = new EESETSETSetObjectOwner;
    mActions[8] = new EESETSETSetObjectAttribute;
    mActions[7] = new EESETSETSetObjectStance;
    mActions[10] = new EESETSETSetObjectName;
    mActions[12] = new EESETSETSetObjectClassAttribute;
    mAction = 0;
    mEvent = new EESEEChangeEffectAction;
}

EESETSETObject::~EESETSETObject()
{
    delete mActions[0];
    delete mActions[11];
    delete mActions[1];
    delete mActions[2];
    delete mActions[3];
    delete mActions[4];
    delete mActions[5];
    delete mActions[6];
    delete mActions[9];
    delete mActions[7];
    delete mActions[10];
    delete mActions[8];
    delete mActions[12];
    mEvent->Dereference();
}

EFFECT_ACTION_CHOSEN(EESETSETObject)

void EESETSETObject::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_ACTION(mObjectAction);
    if (controls->mReferences[1]->GetSelection() != -1)
        effect->mObject = controls->mReferences[1]->GetSelection();
    WRITE_REST;
}

void EESETSETObject::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[0]);
    HIDE(controls->mLabels[1]);
    HIDE(controls->mActions[0]);
    HIDE(controls->mLabels[2]);
    HIDE(controls->mReferences[1]);
    mActions[mAction]->FUN_0057e86d(controls);
}

void EESETSETObject::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_ACTION(mObjectAction);
    mActions[mAction]->FUN_0057e942(controls);
    controls->mReferences[1]->SetCurrentSelection(effect->mObject);
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, mEvent);
    mActions[mAction]->FUN_0057e8a6(effect, controls);
}

void EESETSETObject::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x7691, text);
    location.SetXY(4.0f, 448.0f);
    PUT_LABEL(controls->mLabels[0], 300.0f);

    gResource->GetString(0x7692, text);
    location.SetXY(10.0f, 473.0f);
    PUT_LABEL(controls->mLabels[1], 200.0f);

    location.SetXY(10.0f, 498.0f);
    PUT_LIST(controls->mActions[0], 200);
    FILL_LIST(controls->mActions[0], 0x72a6, 0x72b2);
    SHOW(controls->mActions[0]);

    gResource->GetString(0x765e, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 200.0f);

    location.SetXY(220.0f, 498.0f);
    controls->mReferences[1]->SetLocation(location);
    controls->mReferences[1]->ChangeWidth(200);
    PUT_REFERENCES(controls->mReferences[1], kReferenceObjects, FUN_005a371b);
}

void EESETSETObject::FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString name;
    UWideString unused;
    UWideString word;
    UWideString value;
    UWideString unusedToo;
    UWideString objectName;
    UWideString &effectName = effect->mName;

    name = effectName;
    if (name.GetLength() > 0 && name[0] == '<') {
        U32 place;
        EESMObject *object;

        gResource->GetString(0x72a6 + mAction, name);
        place = name.Find(" ", 0);
        if (place > 0)
            word.CopyString(name, place);
        else
            word = name;
        {
            UWideString open("<");

            word = open + word;
        }
        object = SCENARIO->FUN_00579460(controls->mReferences[1]->GetSelection());
        if (object != NULL)
            objectName = object->mName;
        else
            gResource->GetString(0x32c9, objectName);
        switch (mAction) {
        case 12:
            gResource->GetString(0x71c0 + controls->mLists[0]->GetSelection(), value);
            {
                UWideString space(" ");

                word += space + objectName + " " + value + ">";
            }
            break;
        case 8:
            gResource->GetString(0x71ac + controls->mLists[0]->GetSelection(), value);
            {
                UWideString space(" ");

                word += space + objectName + " " + value + ">";
            }
            break;
        case 7:
            gResource->GetString(0x7323 + controls->mLists[1]->GetSelection(), value);
            {
                UWideString space(" ");

                word += space + objectName + " " + value + ">";
            }
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
        case 10:
        case 11:
            word += " ";
            word += objectName;
            word += ">";
            break;
        }
        effectName = word;
        SCREEN->mName->SetText(word);
    }
}

void EESETSETLogObject::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown14c = atoi(controls->mNumbers[0]->GetLine(0));
    effect->mUnknown190 = controls->mChecks[0]->GetIsChecked();
}

void EESETSETLogObject::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mChecks[0]);
    HIDE(controls->mNumbers[0]);
}

void EESETSETLogObject::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    controls->mNumbers[0]->SetText(effect->mUnknown14c);
    if (controls->mChecks[0]->GetIsChecked() != effect->mUnknown190)
        controls->mChecks[0]->SetChecked(effect->mUnknown190);
}

void EESETSETLogObject::FUN_0057e942(Class_00571b93 *controls)
{
    UWideString text;
    GE2DPoint location;
    GERectangle rectangle;

    gResource->GetString(0x32d0, text);
    location.SetX(controls->mReferences[1]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    PUT_LABEL(controls->mLabels[3], 100.0f);
    location.SetX(controls->mReferences[1]->GetRectangle().GetRight() + 5.0f);
    location.SetY(controls->mReferences[1]->GetRectangle().GetTop());
    controls->mNumbers[0]->SetText(0);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);

    gResource->GetString(0x505d, text);
    location.SetX(controls->mNumbers[0]->GetRectangle().GetRight() + 50.0f);
    location.SetY(473.0f);
    PUT_LABEL(controls->mLabels[4], 100.0f);
    location.SetX(controls->mNumbers[0]->GetRectangle().GetRight() + 50.0f);
    location.SetY(controls->mReferences[1]->GetRectangle().GetTop());
    controls->mChecks[0]->SetLocation(location);
    controls->mChecks[0]->ChangeWidth(20);
    SHOW(controls->mChecks[0]);
}

#define PUT_FOR                                                                                                       \
    gResource->GetString(0x7693, text);                                                                               \
    location.SetXY(425.0f, 473.0f);                                                                                   \
    rectangle = PLACE(location, 25.0f)
#define HIDE_TARGET(reference, list)                                                                                  \
    HIDE(controls->mLabels[5]);                                                                                       \
    controls->mLabels[5]->SetAlignment(0);                                                                            \
    HIDE(controls->mLabels[3]);                                                                                       \
    HIDE(controls->mLabels[4]);                                                                                       \
    HIDE(reference);                                                                                                  \
    HIDE(list)
#define PUT_TARGET(string, reference, kind, getNames, list)                                                           \
    PUT_FOR;                                                                                                          \
    controls->mLabels[5]->SetRectangle(rectangle);                                                                    \
    controls->mLabels[5]->SetText(text);                                                                              \
    controls->mLabels[5]->SetAlignment(1);                                                                            \
    SHOW(controls->mLabels[5]);                                                                                       \
                                                                                                                      \
    gResource->GetString(string, text);                                                                               \
    location.SetX(controls->mLabels[5]->GetRectangle().GetRight() + 5.0f);                                            \
    location.SetY(448.0f);                                                                                            \
    PUT_LABEL(controls->mLabels[3], 200.0f);                                                                          \
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 5.0f);                                           \
    reference->SetLocation(location);                                                                                 \
    reference->ChangeWidth(200);                                                                                      \
    PUT_REFERENCES(reference, kind, getNames);                                                                        \
                                                                                                                      \
    gResource->GetString(0x7692, text);                                                                               \
    location.SetY(reference->GetRectangle().GetBottom() + 10.0f);                                                     \
    PUT_LABEL(controls->mLabels[4], 200.0f);                                                                          \
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 5.0f);                                           \
    PUT_LIST(list, 200);                                                                                              \
    mActions.clear();                                                                                                 \
    list->DeleteAllEntries();                                                                                         \
    for (i = 0x72bf; i <= 0x72c4; i++) {                                                                              \
        gResource->GetString(i, text);                                                                                \
        list->AppendLine(text);                                                                                       \
        mActions.push_back(i - 0x72bf);                                                                               \
    }                                                                                                                 \
    for (i = 0; i <= EECalamityManager::Instance()->FUN_00575324(); i++) {                                            \
        EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a900e(i);                                   \
                                                                                                                      \
        if (calamity != NULL) {                                                                                       \
            mActions.push_back(calamity->GetIndex() + kObjectCalamityFirst);                                          \
            gResource->GetString(calamity->GetNameString(), text);                                                    \
            list->AppendLine(text);                                                                                   \
        }                                                                                                             \
    }                                                                                                                 \
    SHOW(list)

void EESETSETObjectToArea::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    if (controls->mReferences[3]->GetSelection() != -1)
        effect->mArea164 = controls->mReferences[3]->GetSelection();
    effect->mUnknown160 = mActions[controls->mLists[0]->GetSelection()];
}

void EESETSETObjectToArea::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_TARGET(controls->mReferences[3], controls->mLists[0]);
}

void EESETSETObjectToArea::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    U32 action = 0;

    controls->mReferences[3]->SetCurrentSelection(effect->mArea164);
    action = effect->mUnknown160;
    CHOOSE_VALUE(controls->mLists[0], mActions, action);
}

void EESETSETObjectToArea::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location;
    U32 i;

    PUT_TARGET(0x765f, controls->mReferences[3], kReferenceAreas, FUN_005a3187, controls->mLists[0]);
}

void EESETSETObjectToObject::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    if (controls->mReferences[2]->GetSelection() != -1)
        effect->mObject168 = controls->mReferences[2]->GetSelection();
    effect->mUnknown160 = mActions[controls->mLists[1]->GetSelection()];
}

void EESETSETObjectToObject::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_TARGET(controls->mReferences[2], controls->mLists[1]);
}

void EESETSETObjectToObject::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    U32 action = effect->mUnknown160;

    controls->mReferences[2]->SetCurrentSelection(effect->mObject168);
    CHOOSE_VALUE(controls->mLists[1], mActions, action);
}

void EESETSETObjectToObject::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location;
    U32 i;

    PUT_TARGET(0x765e, controls->mReferences[2], kReferenceObjects, FUN_005a371b, controls->mLists[1]);
}

void EESETSETSetObjectAttribute::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown190 = controls->mChecks[0]->GetIsChecked();
    effect->mUnknown108 = controls->mLists[1]->GetSelection();
    effect->mUnknown148 = controls->mLists[0]->GetSelection();
    effect->mUnknown14c = atoi(controls->mNumbers[0]->GetLine(0));
}

#define HIDE_ATTRIBUTE                                                                                                \
    HIDE(controls->mLists[1]);                                                                                        \
    HIDE(controls->mLists[0]);                                                                                        \
    HIDE(controls->mLabels[3]);                                                                                       \
    HIDE(controls->mChecks[0]);                                                                                       \
    HIDE(controls->mNumbers[0])
#define PUT_ATTRIBUTE(first, isOne, lastWay)                                                                          \
    gResource->GetString(0x7695, text);                                                                               \
    location.SetXY(430.0f, 448.0f);                                                                                   \
    PUT_LABEL(controls->mLabels[3], 200.0f);                                                                          \
    location.SetXY(430.0f, 473.0f);                                                                                   \
    PUT_LIST(controls->mLists[0], 200);                                                                               \
    for (i = first; isOne; i++) {                                                                                     \
        gResource->GetString(i, text);                                                                                \
        controls->mLists[0]->AppendLine(text);                                                                        \
    }                                                                                                                 \
    SHOW(controls->mLists[0]);                                                                                        \
    location.SetY(controls->mLists[0]->GetRectangle().GetBottom() + 10.0f);                                           \
    PUT_LIST(controls->mLists[1], 100);                                                                               \
    FILL_LIST(controls->mLists[1], 0x7396, lastWay);                                                                  \
    SHOW(controls->mLists[1]);                                                                                        \
                                                                                                                      \
    location.SetX(430.0f);                                                                                            \
    location.SetY(controls->mLists[1]->GetRectangle().GetBottom() + 5.0f);                                            \
    gResource->GetString(0x7699, text);                                                                               \
    controls->mChecks[0]->SetText(text, gFontArial12);                                                                \
    COLOR_BUTTON(controls->mChecks[0]);                                                                               \
    controls->mChecks[0]->SetLocation(location);                                                                      \
    controls->mChecks[0]->ChangeWidth(100);                                                                           \
    SHOW(controls->mChecks[0]);                                                                                       \
    location.SetX(controls->mLists[1]->GetRectangle().GetRight() + 5.0f);                                             \
    location.SetY(controls->mLists[1]->GetRectangle().GetTop());                                                      \
    controls->mNumbers[0]->SetText(0);                                                                                \
    controls->mNumbers[0]->SetLocation(location);                                                                     \
    SHOW(controls->mNumbers[0])

void EESETSETSetObjectAttribute::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_ATTRIBUTE;
}

void EESETSETSetObjectAttribute::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_ITS_EVENT(controls->mLists[0], controls->mLists[0]->SetCurrentSelection(effect->mUnknown148));
    WITHOUT_ITS_EVENT(controls->mLists[1], controls->mLists[1]->SetCurrentSelection(effect->mUnknown108));
    controls->mNumbers[0]->SetText(effect->mUnknown14c);
    if (controls->mChecks[0]->GetIsChecked() != effect->mUnknown190)
        controls->mChecks[0]->SetChecked(effect->mUnknown190);
}

void EESETSETSetObjectAttribute::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    PUT_ATTRIBUTE(0x71ac, i < 0x71c0, 0x7398);
}

void EESETSETSetObjectClassAttribute::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown190 = controls->mChecks[0]->GetIsChecked();
    effect->mUnknown108 = controls->mLists[1]->GetSelection();
    effect->mUnknown148 = controls->mLists[0]->GetSelection() + kClassAttributeFirst;
    effect->mUnknown14c = atoi(controls->mNumbers[0]->GetLine(0));
}

void EESETSETSetObjectClassAttribute::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_ATTRIBUTE;
}

void EESETSETSetObjectClassAttribute::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    event = controls->mLists[0]->GetTriggerEvent(kTriggerSelectionChanged);
    if (event != NULL) {
        event->Reference();
        controls->mLists[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    controls->mLists[0]->SetCurrentSelection(effect->mUnknown148 - kClassAttributeFirst);
    if (controls->mLists[0]->GetSelection() == -1)
        controls->mLists[0]->SetCurrentSelection(0);
    if (event != NULL) {
        controls->mLists[0]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
    if (effect->mUnknown108 < 2)
        controls->mLists[1]->SetCurrentSelection(effect->mUnknown108);
    else
        controls->mLists[1]->SetCurrentSelection(0);
    controls->mNumbers[0]->SetText(effect->mUnknown14c);
    controls->mChecks[0]->SetChecked(effect->mUnknown190);
}

void EESETSETSetObjectClassAttribute::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    PUT_ATTRIBUTE(0x71c0, i <= 0x71d5, 0x7397);
}

void EESETSETSetObjectName::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString name(controls->mLine->GetLine(0));

    effect->mUnknown8c = name;
}

void EESETSETSetObjectName::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLine);
    HIDE(controls->mLabels[3]);
}

void EESETSETSetObjectName::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    controls->mLine->SetText(effect->mUnknown8c);
}

void EESETSETSetObjectName::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;

    gResource->GetString(0x7663, text);
    location.SetXY(430.0f, 473.0f);
    PUT_LABEL(controls->mLabels[3], 150.0f);
    location.SetXY(430.0f, 498.0f);
    {
        UWideString empty("");

        controls->mLine->SetText(empty);
    }
    controls->mLine->SetLocation(location);
    controls->mLine->GetGEText()->SetFont(gFontArial10);
    controls->mLine->ChangeWidth(150);
    SHOW(controls->mLine);
}

void EESETSETSetObjectOwner::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknownd8 = controls->mPlayers[0]->FUN_00586d28();
}

void EESETSETSetObjectOwner::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    controls->mLabels[3]->SetAlignment(0);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mPlayers[0]);
}

void EESETSETSetObjectOwner::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mUnknownd8));
}

void EESETSETSetObjectOwner::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;

    PUT_FOR;
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    controls->mLabels[3]->SetAlignment(1);
    SHOW(controls->mLabels[3]);

    gResource->GetString(0x7666, text);
    location.SetX(controls->mLabels[3]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    PUT_LABEL(controls->mLabels[4], 175.0f);
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 5.0f);
    PUT_PLAYERS(controls->mPlayers[0], 0xe7);
    SHOW(controls->mPlayers[0]);
}

EESETSETSetObjectStance::EESETSETSetObjectStance()
{
    mEvent = new EESEEChangeEffectAction;
}

EESETSETSetObjectStance::~EESETSETSetObjectStance()
{
    mEvent->Dereference();
}

void EESETSETSetObjectStance::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown15c = controls->mLists[1]->GetSelection();
}

void EESETSETSetObjectStance::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mLists[1]);
}

void EESETSETSetObjectStance::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_ITS_EVENT(controls->mLists[1], controls->mLists[1]->SetCurrentSelection(effect->mUnknown15c));
}

void EESETSETSetObjectStance::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    PUT_FOR;
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    controls->mLabels[3]->SetAlignment(1);
    SHOW(controls->mLabels[3]);

    gResource->GetString(0x7694, text);
    location.SetX(controls->mLabels[3]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    PUT_LABEL(controls->mLabels[4], 200.0f);
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 5.0f);
    PUT_LIST(controls->mLists[1], 200);
    FILL_LIST(controls->mLists[1], 0x7323, 0x732d);
    SHOW(controls->mLists[1]);
}
