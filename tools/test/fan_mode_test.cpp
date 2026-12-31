// platform/fan_mode.hpp: what fpvos-fan is told, and that it is told whole.
#include "platform/fan_mode.hpp"
#include <cstdlib>
#include <fstream>
#include <iterator>

static int failed = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failed++; } } while (0)

static std::string text(const std::string& path) {
    std::ifstream f(path);
    return {std::istreambuf_iterator<char>(f), {}};
}

int main() {
    using namespace platform;
    char dir[] = "/tmp/fan_mode_XXXXXX";
    if (!mkdtemp(dir)) return 1;
    const std::string mode = std::string(dir) + "/mode";
    CHECK(fan::apply(true, mode) && text(mode) == "smart\n");
    CHECK(fan::apply(false, mode) && text(mode) == "fixed\n");
    CHECK(access((mode + ".tmp").c_str(), F_OK) != 0);
    CHECK(!fan::apply(true, std::string(dir) + "/none/mode"));
    CHECK(!fan::available((std::string(dir) + "/none").c_str()) && !fan::available(mode.c_str()));
    // The speed: the fan's PWM among the others, by its device.
    namespace fs = std::filesystem;
    const fs::path sys = fs::path(dir) / "sys", chips = sys / "class/pwm";
    auto put = [](const fs::path& p, const char* v) { std::ofstream(p) << v << "\n"; };
    CHECK(fan::percent(sys) == -1);
    for (const char* name : {"fdd70000.pwm", "fe6e0000.pwm"}) {
        const fs::path chip = chips / (name[1] == 'd' ? "pwmchip0" : "pwmchip1");
        fs::create_directories(sys / "devices" / name);
        fs::create_directories(chip / "pwm0");
        fs::create_directory_symlink(sys / "devices" / name, chip / "device");
        put(chip / "pwm0/enable", "1"); put(chip / "pwm0/period", "40000"); put(chip / "pwm0/duty_cycle", "4000");
    }
    const fs::path pwm = chips / "pwmchip1/pwm0";
    put(pwm / "duty_cycle", "16000"); CHECK(fan::percent(sys) == 40);
    put(pwm / "duty_cycle", "22932"); CHECK(fan::percent(sys) == 57);
    put(pwm / "duty_cycle", "40000"); CHECK(fan::percent(sys) == 100);
    put(pwm / "enable", "0");         CHECK(fan::percent(sys) == -1);
    fs::remove_all(pwm);              CHECK(fan::percent(sys) == -1);
    fs::remove_all(sys);
    unlink(mode.c_str());
    rmdir(dir);
    if (!failed) puts("PASS: the fan's mode");
    return failed != 0;
}
