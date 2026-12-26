// EEAFindGames: shows the games that the network plug-in has found (from RTTI).
#ifndef EE_EEAFINDGAMES_H
#define EE_EEAFINDGAMES_H

#include "../common/StaticAssert.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"
#include "EEAction.h"

#include <deque>

class EEAFindGames : public EEAction {
public:
    EEAFindGames(UIListBox<UWideString> *list);
    virtual ~EEAFindGames();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    UIListBox<UWideString> *mList;          // c
    std::deque<UWideString *> mNames;       // 10  its own, empty before and after
};

ASSERT_SIZE(EEAFindGames, 0x24);

#endif
