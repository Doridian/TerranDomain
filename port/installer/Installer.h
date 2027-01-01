// GOG's installer of the game, unpacked without running it. Nothing here is of the engine or of port/include.
#ifndef TD_INSTALLER_H
#define TD_INSTALLER_H

#include <functional>
#include <stdint.h>
#include <string>

// Where the installer's bytes come from: a file, or what somebody has chosen on a page
class InstallerSource {
public:
    virtual ~InstallerSource() {}
    virtual uint64_t GetSize() = 0;
    virtual bool Read(uint64_t at, void *data, size_t size) = 0;        // all of it, or false
};

// NULL if there is no such file
InstallerSource *InstallerOpenFile(const std::string &path);

// The folders that the installer makes: for the game itself, and for its expansion
extern const char kInstallerGame[];
extern const char kInstallerConquest[];

// Puts the files of one of the installer's folders into `to`, each checked against the sum that the installer has for it.
// `progress` gets how much of how many bytes is done. What went wrong, or empty.
std::string InstallerUnpack(InstallerSource &source, const std::string &folder, const std::string &to,
                            const std::function<void(uint64_t, uint64_t)> &progress);

#endif
