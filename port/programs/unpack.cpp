// unpack INSTALLER FOLDER TO: what of GOG's installer is in a folder, such as "Empire Earth", as terrandomain unpacks it
#include "../installer/Installer.h"

#include <memory>
#include <stdio.h>

int main(int count, char **arguments)
{
    if (count != 4) {
        fprintf(stderr, "unpack INSTALLER FOLDER TO\n");
        return 2;
    }
    std::unique_ptr<InstallerSource> source(InstallerOpenFile(arguments[1]));
    if (!source) {
        fprintf(stderr, "unpack: no file %s\n", arguments[1]);
        return 2;
    }
    std::string problem = InstallerUnpack(*source, arguments[2], arguments[3], [](uint64_t, uint64_t) {});
    if (!problem.empty())
        fprintf(stderr, "unpack: %s\n", problem.c_str());
    return problem.empty() ? 0 : 1;
}
