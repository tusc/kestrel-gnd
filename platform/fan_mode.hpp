#pragma once
// SYSTEM > Fan (VRX Pro): the stock fixed speed, or one that follows the
// temperature. fpvOS's fpvos-fan sets the fan and reads the mode from kMode
// every couple of seconds; with no mode there it keeps the stock speed.
#include <cstdio>
#include <filesystem>
#include <fstream>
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

// The speed the fan is set to now, percent: what the kernel says of its PWM
// (fpvos-fan's, by its device's name as there). -1: not known, or off.
inline int percent(const std::string& sysfs = "/sys") {
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(sysfs + "/class/pwm", ec)) {
        const auto device = std::filesystem::canonical(entry.path() / "device", ec);
        if (ec || device.filename() != "fe6e0000.pwm") continue;
        auto read = [&](const char* name) {
            long long v = -1;
            std::ifstream f(entry.path() / "pwm0" / name);
            return f >> v ? v : -1;
        };
        const long long period = read("period"), duty = read("duty_cycle");
        if (read("enable") != 1 || period <= 0 || duty < 0 || duty > period) return -1;
        return (int)((duty * 100 + period / 2) / period);
    }
    return -1;
}

}  // namespace platform::fan
