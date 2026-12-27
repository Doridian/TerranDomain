// EEUIFileComboBox: a list of a path's files to choose one from, without their endings (from RTTI).
#ifndef EE_EEUIFILECOMBOBOX_H
#define EE_EEUIFILECOMBOBOX_H

#include "../common/StaticAssert.h"
#include "../lle/UIComboBox.h"
#include "../lle/UString.h"

class FSPath;
class GE2DPoint;
class GEFont;

class EEUIFileComboBox : public UIComboBox {
public:
    // the path's files that fit the pattern, below the lines; the last parameter does nothing
    EEUIFileComboBox(FSPath *path, const UString &pattern, U32 id, U32 textBoxType, std::vector<UWideString> lines,
                     GEFont *font, const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                     U32 maxCharacters, U32 borderThickness, U32 unused);
    virtual ~EEUIFileComboBox();

    void FUN_0064c023();                        // reads the files' names again
    S32 FUN_0064c10e(const UWideString &name);  // chooses the line, the first if there's none with that name

private:
    FSPath *mPath;                              // e0 with a reference (these are our names)
    UString mPattern;                           // e4
};

ASSERT_SIZE(EEUIFileComboBox, 0xf4);

#endif
