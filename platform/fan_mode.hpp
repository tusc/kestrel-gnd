#pragma once
// SYSTEM > Fan (VRX Pro): the stock fixed speed, or one that follows the
// temperature. fpvOS's fpvos-fan sets the fan and reads the mode from kMode
// every couple of seconds; with no mode there it keeps the stock speed.
#include <cstdio>
#include <string>
#include <unistd.h>

namespace platform::fan {

inline constexpr const char* kHelper = "/usr/sbin/fpvos-fan";
inline constexpr const char* kMode = "/run/fpvos-fan.mode";

// This firmware has it.
inline bool available(const char* helper = kHelper) { return access(helper, X_OK) == 0; }

// Written whole (a rename), so that it is never read half done.
inline bool apply(bool smart, const std::string& path = kMode) {
    const std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "we");
    if (!f) return false;
    const bool wrote = fputs(smart ? "smart\n" : "fixed\n", f) >= 0;
    if (fclose(f) != 0 || !wrote || rename(tmp.c_str(), path.c_str()) != 0) {
        unlink(tmp.c_str());
        return false;
    }
    return true;
}

}  // namespace platform::fan
