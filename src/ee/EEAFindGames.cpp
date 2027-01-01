#include "EEAFindGames.h"

#include <algorithm>

#include "../lle/UIForm.h"
#include "../lle/UString.h"
#include "EEClient.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../../port/network/Network.h"
#endif

const U32 kFormFindGames = 30;

struct EENameLess {
    bool operator()(UWideString *const &left, UWideString *const &right) const { return *left < *right; }
};

EEAFindGames::EEAFindGames(UIListBox<UWideString> *list)
{
    mList = list;
}

EEAFindGames::~EEAFindGames() {}

// Deletes the strings and empties the queue; returns how many there were
static U32 FUN_004023d5(std::deque<UWideString *> &names)
{
    U32 count = 0;

    for (std::deque<UWideString *>::iterator name = names.begin(); name != names.end(); ++name) {
        delete *name;
        count++;
    }
    names.clear();
    return count;
}

void EEAFindGames::FUN_0040164c()
{
    UString address;
    UString service;
    UWideString selected;
    U32 selection = (U32)-1;
    U32 line = (U32)-1;
    UIForm *form = gUIManager->GetFormByID(kFormFindGames);

    if (gUIManager->GetCurrentForm() == form) {
        U32 count;
        UWideString *name;

        if (DAT_0091984c == NULL || DAT_0091984c->IsServer() == true) {
            delete DAT_0091984c;
            DAT_0091984c = new EEClient;
            dynamic_cast<EEClient *>(DAT_0091984c)->StartThreads();
        }
        FUN_004023d5(mNames);
        count = ((EEClient *)DAT_0091984c)->GetDetectedGameCount();
        if (count > 0) {
            for (U32 i = 0; i < count; i++) {
                name = new UWideString;
                if (((EEClient *)DAT_0091984c)->GetDetectedGame(i, address, service, *name) == 0)
                    mNames.push_back(name);
                else
                    delete name;
            }
            std::sort(mNames.begin(), mNames.end(), EENameLess());
        }
        if (mList->GetLineCount() > 0) {
            line = mList->GetDisplayLine();
            mList->GetCurrentSelection(selection);
            selected = mList->GetData(selection);
            selection = (U32)-1;
            mList->DeleteAllEntries();
        }
#ifdef PORT
        if (NetworkIsInternet()) {                  // the first line hosts one (EEUIEMSStartGame)
            mNames.push_front(new UWideString("< Host a game >"));
            count++;
        }
#endif
        for (U32 j = 0; j < count; j++) {
            if (!mNames.empty()) {
                if (**mNames.begin() == selected)
                    selection = j;
                name = mNames.front();
                mList->AppendLine(*name);
                mNames.pop_front();
                delete name;
                name = NULL;
            }
        }
        FUN_004023d5(mNames);
        if (mList->GetLineCount() > 0 && selection != (U32)-1 && line != (U32)-1) {
            mList->ChangeSelectionIndex(selection, true, false);
            mList->SetStartingDisplayLine(line);
        }
    }
}
