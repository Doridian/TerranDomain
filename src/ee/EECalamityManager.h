// EECalamityManager: the kinds of calamities (db\dbcalamity.dat), and those
// that are going on.
#ifndef EE_EECALAMITYMANAGER_H
#define EE_EECALAMITYMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EECalamityClass.h"

#include <stdio.h>

#include <vector>

class EECalamity;
class EEPlayer;
class FSFile;

// (from RTTI: the original has it for many classes, one of its own each)
template <class T>
class USingleton {
public:
    virtual ~USingleton() { sInstance = NULL; }

    static void Destroy()                                       // (our name)
    {
        delete sInstance;
        sInstance = NULL;
    }

    static T *sInstance;                                        // (our name)
};

class EECalamityManager : public USingleton<EECalamityManager> {
public:
    EECalamityManager() {}
    virtual void FUN_004a8f79(FILE *file);                      // all of them, for the out of sync dump
    virtual U32 FUN_004a9085();                                 // their part of the checksum

    static EECalamityManager *Instance();                       // the only one, made when it's first needed

    S32 FUN_004a8b09(FSFile &file);                             // loads the table
    void FUN_004a9195(bool isNormal);                           // deletes the table
    void FUN_004a8aa4();                                        // ends them all
    void FUN_004a90dd(U32 major, U32 minor, std::vector<EECalamity *> *calamities);   // those of a loaded game
    void FUN_004a920d(float milliseconds);                      // a tick

    void FUN_004a90a8(EEPlayer *player, const U32 &calamity);   // loads what one needs
    void FUN_004a91da(EEPlayer *player, const U32 &calamity);   // and lets go of it
    bool FUN_004a8df4(S32 calamity, U32 sourceID, U32 player);  // starts one where the source is
    bool FUN_004a8e46(S32 calamity, U32 sourceID, S32 x, S32 y, U32 player);    // on a tile
    bool FUN_004a8f05(S32 calamity, U32 sourceID, U32 targetID, U32 player);    // on a unit
    void FUN_004a9130(EECalamity *calamity);                    // begins one that has been made
    std::vector<EECalamity *>::iterator FUN_004a9155(std::vector<EECalamity *>::iterator calamity);     // ends one

    void FUN_004a8fab(std::vector<EECalamity *> *&calamities);         // those that are going on
    EECalamityClass *FUN_004a8fb7(const U32 &calamity);         // NULL without
    bool FUN_004a905f(U32 calamity, S32 &target);               // what one is cast on (EECalamityClass::Slot14); false without
    U32 FUN_00575324() const { return mClasses.size(); }
    EECalamityClass *FUN_004a900e(U32 index);                   // the same
    bool FUN_004a8fe3(EECalamity *calamity, U32 &index);        // which one it is; false without
    bool GetCalamityClassOffsetToSave(EECalamityClass *calamityClass, U32 &index);

    // a kind of calamity as the class that it is, or one between; false if it's another
    template <class T>
    bool FindCalamityClass(U32 calamity, T *&calamityClass)
    {
        bool result = false;
        std::vector<EECalamityClass *> unused;

        if (calamity < mClasses.size()) {
            EECalamityClass *found = mClasses[calamity];
            calamityClass = dynamic_cast<T *>(found);
            if (calamityClass != NULL)
                result = true;
        }
        return result;
    }

    std::vector<EECalamity *> mCalamities;                      // 4
    std::vector<EECalamityClass *> mClasses;                    // 14
};

ASSERT_SIZE(EECalamityManager, 0x24);

#endif
