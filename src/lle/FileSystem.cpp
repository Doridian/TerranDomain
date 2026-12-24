#include "FileSystem.h"

UString gStartupVolume((U32)256);
UString gStartupDirectory((U32)256);

void FSGetVolumeAndDirectory(const UString &path, FSFileSpec &directory)
{
    UString volume((U32)256);
    UString name((U32)256);
    volume = path.GetSubstring(0, 2);
    if (volume != "\\\\") {
        name = path.GetSubstring(2, path.GetLength() - 2);
    } else {
        U32 end = path.Find("\\", 2);
        volume = path.GetSubstring(0, end);
        name = path.GetSubstring(end, path.GetLength() - end);
    }
    name += "\\";
    directory.SetVolume(volume);
    directory.SetDirectory(name);
}

void FSInitialize(const UString &directory)
{
    char current[MAX_PATH] = { 0 };
    FSFileSpec start;
    UString path((U32)MAX_PATH);
    if (directory.GetLength() <= 0
        || (FSGetVolumeAndDirectory(directory, start), !start.IsDirectory())) {
        GetCurrentDirectory(MAX_PATH, current);
        path = current;
        FSGetVolumeAndDirectory(path, start);
    }
    gStartupVolume = start.GetVolume();
    gStartupDirectory = start.GetDirectory();
    gStartupVolume.ToUpper();
    gStartupDirectory.ToUpper();
}
