// UIFileComboBox: UIComboBox with a list of the files in some directories, those with certain extensions,
// which stay (lle's exports).
#ifndef LLE_UIFILECOMBOBOX_H
#define LLE_UIFILECOMBOBOX_H

#include "UIComboBox.h"
#include "UIFileListBox.h"
#include "UString.h"

#include <vector>

class FSPath;

class LLE_API UIFileComboBox : public UIComboBox {
public:
    // 20 pixels high
    UIFileComboBox(U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font, const GE2DPoint &location,
                   float width, U32 maxListHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);
    virtual ~UIFileComboBox();

    // as UIFileListBox's
    void AddValidExtension(const UString &extension) { mValidExtensions.push_back(extension); }
    void CreateEntries(U32 order);
    S32 DeleteSelectedFile();           // docs/BUGS.md: adds the extension to the name again
    FSPath *GetFilePath() const { return mFilePath; }
    void SetSearchPaths(FSPath *path);  // takes a reference

private:
    std::vector<UString> mValidExtensions;
    FSPath *mFilePath;                  // or 0
};

ASSERT_SIZE(UIFileComboBox, 0xf4);

#endif
