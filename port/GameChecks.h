// What the checks played through in a game have in common (PowerChecks.cpp, CalamityChecks.cpp): units by a name of their own, for
// the first player and one other, and a line of the log for each check, which tools/conquesttest.py reads.
#ifndef PORT_GAMECHECKS_H
#define PORT_GAMECHECKS_H

#include "../src/common/Types.h"
#include "../src/ee/EEPlayer.h"

#include <map>
#include <string>

class EEComplexUnit;
class EEUnit;

class GameChecks {
protected:
    GameChecks(const char *word) : mWord(word), mOwn(NULL), mOther(NULL), mX(0), mY(0) {}

    void Say(const char *what, bool isSo);
    void FindPlayers();
    void FindMade();                            // before each tick's checks: new units have their ids now
    EEComplexUnit *At(const char *name);        // NULL if it's dead
    void Make(const char *name, S32 unitClass, EEPlayer *player, S32 x, S32 y, bool isBuilt = false);
    void Select(const char *name);
    template <class Message>
    void Order(Message message)
    {
        message.SetOriginatingSlot(mOwn->mUnknown464);
        message.Execute();
    }
    void Attack(const char *who, const char *whom, bool isConversion);
    bool FindPlace(S32 radius);                 // free land for all of it, next to the player's capitol: mX, mY
    void Give(EEPlayer *player, U32 power);
    EEUnit *Find(EEPlayer *player, S32 unitClass);

    const char *mWord;
    std::map<std::string, EEUnit *> mNew;       // their ids come with the next tick
    std::map<std::string, U32> mMade;
    EEPlayer *mOwn;
    EEPlayer *mOther;
    S32 mX;
    S32 mY;
};

#endif
