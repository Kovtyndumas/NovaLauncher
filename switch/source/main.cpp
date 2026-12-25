#include <switch.h>
#include "metadata.hpp"
#include <algorithm>
#include <cstdio>

namespace fs = std::filesystem;
struct Entry {
    std::string name;
    int java;
    bool legacy;
};

// Scan only the expected versions/<id>/<id>.json layout.
static std::vector<Entry> versions(const fs::path& root) {
    std::vector<Entry> out;
    std::error_code ec;
    fs::directory_iterator it(root, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        auto dir = it->path();
        std::error_code type_ec;
        if (!it->is_directory(type_ec) || type_ec) continue;
        auto id = dir.filename().string();
        try {
            auto v = nova::version_from(nova::read_json(dir / (id + ".json")));
            if (v.id == id) out.push_back({v.id, v.java_major, v.legacy_default});
        } catch (const std::exception&) {}
    }
    std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) { return a.name < b.name; });
    return out;
}

static std::vector<nova::Runtime> runtimes(const fs::path& root) {
    std::vector<nova::Runtime> out;
    std::error_code ec;
    fs::directory_iterator it(root, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        try { out.push_back(nova::runtime_from(nova::read_json(it->path() / "runtime.json"))); }
        catch (const std::exception&) {}
    }
    return out;
}

int main() {
    consoleInit(nullptr);
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    const fs::path root = "sdmc:/switch/Nova";
    auto entries = versions(root / "versions");
    auto registered = runtimes(root / "runtimes");
    size_t selected = 0;
    bool details = false;
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down = padGetButtonsDown(&pad);
        if (down & HidNpadButton_Plus) break;
        if (down & HidNpadButton_B) details = false;
        if (!entries.empty() && !details) {
            if (down & HidNpadButton_Down) selected = (selected + 1) % entries.size();
            if (down & HidNpadButton_Up) selected = (selected + entries.size() - 1) % entries.size();
            if (down & HidNpadButton_A) details = true;
        }
        consoleClear();
        std::printf("Nova Switch - development preview\n\n");
        if (entries.empty()) {
            std::printf("No local version metadata found.\n");
            std::printf("Expected versions/<id>/<id>.json under\n/switch/Nova/ on the SD card.\n");
        } else if (details) {
            const auto& v = entries[selected];
            std::printf("Version: %s\nJava: %d%s\n", v.name.c_str(), v.java, v.legacy ? " (legacy default)" : "");
            auto r = nova::select_runtime(registered, v.java);
            std::printf("Switch runtime descriptor: %s\n", r ? r->id.c_str() : "missing");
            std::printf("\nGame launch is not implemented yet.\nB: back\n");
        } else {
            size_t first = selected >= 8 ? selected - 7 : 0;
            for (size_t i = first; i < entries.size() && i < first + 8; ++i)
                std::printf("%s %s (Java %d)\n", i == selected ? ">" : " ", entries[i].name.c_str(), entries[i].java);
            std::printf("\nUp/Down: select   A: details\n");
        }
        std::printf("+ : exit\n");
        consoleUpdate(nullptr);
    }
    consoleExit(nullptr);
    return 0;
}
