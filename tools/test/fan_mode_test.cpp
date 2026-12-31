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
    unlink(mode.c_str());
    rmdir(dir);
    if (!failed) puts("PASS: the fan's mode");
    return failed != 0;
}
