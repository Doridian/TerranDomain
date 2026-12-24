// EETerrainTable: a kind of ground, db\dbterrain.dat. Its textures, one for
// each tile of a pattern, are loaded while something references it.
#ifndef EE_EETERRAINTABLE_H
#define EE_EETERRAINTABLE_H

#include "../common/StaticAssert.h"
#include "../lle/GEColor.h"
#include "../lle/UString.h"
#include "EEDatabase.h"

#include <vector>

class FSFileSpec;
class GETexture;

class EETerrainTable {
public:
    EETerrainTable();
    virtual ~EETerrainTable() {}

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static void FUN_004d5723(FSFileSpec &file);     // writes which are loaded
    static void FUN_004d59af();                     // loads a texture of each for the editor's lists
    static void FUN_004d5b81();                     // and lets go of them
    static EETerrainTable *FUN_004d5d21(U32 index)  // NULL for a deleted one
    {
        if (index < DAT_008d1fd8.size() && DAT_008d1fd8[index]->mIndex >= 0)
            return DAT_008d1fd8[index];
        return NULL;
    }

private:
    GETexture *FUN_004d586f(UString &name);         // finds or loads a texture
    void FUN_004d5934();                            // loads the textures

    UString mName;
    UString mTextureName;                           // without the number of the tile
    GEColor mColor;
    GETexture *mListTexture;
    GETexture **mTextures;                          // mTextureCount of them, NULL while not loaded
    U32 mFirstTexture;                              // the textures of the rows before it
    U32 mTextureCount;
    S32 mUnknown40;                                 // the texture set of the map's mesh; not set here
    S32 mField_a8;
    U32 mReferenceCount;
    S32 mField_6c;
    S32 mIndex;
    S32 mNameString;                                // a string of Language.dll
    S32 mField_74;
    S32 mField_78;
    S32 mTexturesWide;
    S32 mTexturesHigh;
    S32 mField_88;
    std::vector<U32> mObjects;                      // dbobjects.index, of up to three ranges
    S32 mField_a4;
    S32 mField_ac;
    bool mField_84;
    bool mField_86;
    bool mField_85;
    bool mField_cb;
    volatile bool mIsLoading;                       // another thread is at it

    static std::vector<EETerrainTable *> DAT_008d1fd8;
    static Class_004cfb95 DAT_008d1fb8;
    static S32 DAT_008d1fd0;                        // the index of the first with a name; -1 without
};

ASSERT_SIZE(EETerrainTable, 0x8c);

#endif
