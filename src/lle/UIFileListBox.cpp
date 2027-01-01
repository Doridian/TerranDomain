#include "UIFileListBox.h"

#include "ErrorSystem.h"
#include "FSPath.h"

#include <string.h>

enum {
    kExtensionLength = 4                // with its dot
};

UIFileListBox::UIFileListBox(U32 id, GEFont *font, bool autoSelect, const GERectangle &rectangle, UIForm *form,
                             U32 index, U32 borderThickness)
    : UILBString(id, std::vector<UWideString>(), font, autoSelect, rectangle, form, index, borderThickness)
{
    mFilePath = 0;
}

UIFileListBox::~UIFileListBox()
{
    if (mFilePath != 0)
        mFilePath->Dereference();
}

void UIFileListBox::CreateEntries(U32 order)
{
    UString name;
    UWideString line;
    FSFileSpec file;
    FSFileSpec directory;

    DeleteAllEntries();
    for (U32 i = 0; i < mFilePath->GetDirectoryCount(); i++) {
        S32 error;

        mFilePath->GetDirectory(i, directory);
        error = directory.GetFirstFile(file);
        while (error == keseOK) {
            U32 length = strlen(file.GetFile()) - kExtensionLength;
            const char *extension = (const char *)file.GetFile() + length;

            for (U32 j = 0; j < mValidExtensions.size(); j++) {
                if (strcmp(extension, mValidExtensions[j]) == 0) {
                    name = file.GetFile().GetSubstring(0, length);
                    line = name;
                    switch (order) {
                    case kFilesUnsorted:
                        AppendLine(line);
                        break;
                    case kFilesSorted:
                        InsertLine(line, 0, UWSNoCaseAlphaSort());
                        break;
                    default:
                        InsertLine(line, 0, UWSNoCaseAlphaSort());
                        break;
                    }
                    break;
                }
            }
            error = directory.GetNextFile(file);
        }
        directory.GetFirstFile(file);
    }
}

S32 UIFileListBox::DeleteSelectedFile()
{
    UString name;
    U32 index;
    S32 result = GetCurrentSelection(index);

    if (result == keseOK) {
        name = GetData(index);
        for (U32 i = 0; i < mValidExtensions.size(); i++) {
            FSFileSpec *file;

#ifdef PORT
            name = GetData(index) + mValidExtensions[i];
#else
            name += mValidExtensions[i];
#endif
            file = 0;
            result = mFilePath->FindFile(name, file);
            if (result == keseOK) {
                result = file->Delete();
                if (result == keseOK) {
                    DeleteLine(index);
                    delete file;
                    break;
                }
                delete file;
            }
        }
    }
    return result;
}

void UIFileListBox::SetSearchPaths(FSPath *path)
{
    if (mFilePath != 0)
        mFilePath->Dereference();
    mFilePath = path;
    if (mFilePath != 0)
        mFilePath->Reference();
}
