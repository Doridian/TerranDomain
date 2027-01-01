// UIFontTable: the database's fonts, and those made from them in other sizes
// (lle's exports).
#ifndef LLE_UIFONTTABLE_H
#define LLE_UIFONTTABLE_H

#include "GEFont.h"
#include "UString.h"

#include <vector>

class FSFileSpec;
class UIManager;

class LLE_API UIFontTable {
public:
    UIFontTable();
    virtual ~UIFontTable() {}

    // the table's font in another size, which is given in pixels
    static GEFont *CreateClosestFont(U32 index, U32 height);
    static S32 Create(FSFileSpec &file, UIManager *manager);    // all of the database's
    static void DeleteAll();
    static GEFont *FindOrCreateFont(const UString &name, U32 style, U32 quality, U32 size);
    static GEFont *GetFont(U32 index);
#ifdef PORT
    static GEFont *GetScaledFont(U32 index);                    // as large as the picture wants it (LookGetTextSize)
#endif

private:
    UString mName;                              // the names of the fields are ours
    U32 mStyle;                                 // GEFont's
    U32 mQuality;
    U32 mSize;                                  // in points

    static std::vector<GEFont *> sFont;
    static std::vector<UIFontTable *> sFontTable;
};

ASSERT_SIZE(UIFontTable, 0x20);

#endif
