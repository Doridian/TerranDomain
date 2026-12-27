// UIFileListBox: a list of the files in some directories, those with certain extensions, without them
// (lle's exports).
#ifndef LLE_UIFILELISTBOX_H
#define LLE_UIFILELISTBOX_H

#include "FSPath.h"
#include "UILBString.h"
#include "UString.h"

#include <vector>

// what CreateEntries takes, the names are ours: any other number is kFilesSorted, too
enum {
    kFilesUnsorted = 0,
    kFilesSorted = 1                    // whatever the case
};

class LLE_API UIFileListBox : public UILBString {
public:
    UIFileListBox(U32 id, GEFont *font, bool autoSelect, const GERectangle &rectangle, UIForm *form, U32 index,
                  U32 borderThickness);
    virtual ~UIFileListBox();

    // with the dot, and three characters: CreateEntries looks at a name's last four
    void AddValidExtension(const UString &extension) { mValidExtensions.push_back(extension); }
    void CreateEntries(U32 order);
    S32 DeleteSelectedFile();
    FSPath *GetFilePath() const { return mFilePath; }
    void SetSearchPaths(FSPath *path);  // takes a reference

private:
    std::vector<UString> mValidExtensions;
    FSPath *mFilePath;                  // or 0
};

ASSERT_SIZE(UIFileListBox, 0x150);

#endif
