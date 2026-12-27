// UIFileListBox: a list of the files in the directories of a path that have one of its extensions, by their
// names without it (lle's exports). It isn't decompiled yet: this is only what ee needs of it.
#ifndef LLE_UIFILELISTBOX_H
#define LLE_UIFILELISTBOX_H

#include "FSPath.h"
#include "UILBString.h"
#include "UString.h"

#include <vector>

class LLE_API UIFileListBox : public UILBString {
public:
    virtual ~UIFileListBox();

    void AddValidExtension(const UString &extension) { mValidExtensions.push_back(extension); }
    void CreateEntries(U32);
    S32 DeleteSelectedFile();
    FSPath *GetFilePath() const { return mFilePath; }
    void SetSearchPaths(FSPath *path);

private:
    std::vector<UString> mValidExtensions;      // 13c
    FSPath *mFilePath;                          // 14c with a reference
};

ASSERT_SIZE(UIFileListBox, 0x150);

#endif
