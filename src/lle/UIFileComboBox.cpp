#include "UIFileComboBox.h"

#include "ErrorSystem.h"
#include "FSPath.h"

#include <string.h>

enum {
    kExtensionLength = 4,               // with its dot
    kHeight = 20
};

UIFileComboBox::UIFileComboBox(U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font,
                               const GE2DPoint &location, float width, U32 maxListHeight, UIForm *form, U32 index,
                               U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, std::vector<UWideString>(), font,
                 GERectangle(location, GE2DPoint(location.GetX() + width, location.GetY() + kHeight)),
                 maxListHeight, form, index, maxCharacters, borderThickness)
{
    mFilePath = 0;
}

UIFileComboBox::~UIFileComboBox()
{
    if (mFilePath != 0)
        mFilePath->Dereference();
}

void UIFileComboBox::CreateEntries(U32 order)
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
                    name = file.GetFile();
                    line = name;
                    switch (order) {
                    case kFilesUnsorted:
                        AppendLine(line);
                        break;
                    case kFilesSorted:
                        mListBox->InsertLine(line, 0, UWSNoCaseAlphaSort());
                        break;
                    default:
                        mListBox->InsertLine(line, 0, UWSNoCaseAlphaSort());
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

S32 UIFileComboBox::DeleteSelectedFile()
{
    UString name;
    U32 index;
    S32 result = GetCurrentSelection(index);

    if (result == keseOK) {
        name = mListBox->GetData(index);
        for (U32 i = 0; i < mValidExtensions.size(); i++) {
            FSFileSpec *file;

#ifdef PORT
            name = mListBox->GetData(index) + mValidExtensions[i];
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

void UIFileComboBox::SetSearchPaths(FSPath *path)
{
    if (mFilePath != 0)
        mFilePath->Dereference();
    mFilePath = path;
    if (mFilePath != 0)
        mFilePath->Reference();
}
