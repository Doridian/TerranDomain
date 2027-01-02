// EEButtonObject: a picture for a button, db\dbbuttons.dat. Its texture is
// there while something references it.
#ifndef EE_EEBUTTONOBJECT_H
#define EE_EEBUTTONOBJECT_H

#include "../common/StaticAssert.h"
#include "../lle/UIHotKey.h"
#include "../lle/UString.h"
#include "EEDatabase.h"

#include <vector>

class FSFileSpec;
class GEBitmap;
class GERectangle;
class GETexture;

class EEButtonObject {
public:
    EEButtonObject();
    virtual ~EEButtonObject();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static void FUN_004cfd6e(FSFileSpec &file);     // writes which are loaded
    static S32 FUN_004d036e();                      // loads the textures again

    static EEButtonObject *FUN_005bb037(U32 index)
    {
        return index < DAT_008cfa50.size() ? DAT_008cfa50[index] : NULL;
    }

    S32 FUN_004cfdcd();                             // references it: the first loads the texture
    void FUN_004cff8b(GEBitmap *bitmap, const GERectangle *rectangle, U32 screen);
    void FUN_004d016b(GEBitmap *bitmap, const GERectangle *rectangle, U32 screen);
    S32 FUN_004d031c();                             // drops a reference

    // the hot key that dbbuttons has for it, or NULL: that is what its ui_location is
    UIHotKey *FUN_00652643() const
    {
        return mUILocation > 0 && mUILocation < (S32)UIHotKey::GetHotKeyCount() ? UIHotKey::GetHotKey(mUILocation)
                                                                               : NULL;
    }
    S32 GetIndex() const { return mIndex; }         // (our name)
    S32 GetPlace() const { return mField_d8; }      // which button of the panel it's for (our name)
    GETexture *GetTexture() const { return mTexture; }      // while something references it (our name)
    KEPT GetLeft() const { return mLeft; }         // (our names)
    KEPT GetTop() const { return mTop; }

private:
    S32 FUN_004cfe6b();                             // loads the texture

    UString mFile;
    GETexture *mTexture;
    float mLeft;                                    // where the picture is in the texture
    float mTop;
    S32 mField_d8;
    S32 mUILocation;
    S32 mField_d4;                                  // the picture's column and row there
    S32 mField_d0;
    S32 mIndex;
    S32 mReferenceCount;
    volatile bool mIsLoading;                       // another thread is at it

    static std::vector<EEButtonObject *> DAT_008cfa50;
};

ASSERT_SIZE(EEButtonObject, 0x3c);

#endif
