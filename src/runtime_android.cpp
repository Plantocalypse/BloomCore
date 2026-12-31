// Android start-up: log file, game build ID, offset file and hooks.
#include <sys/stat.h>

#include <cstdio>
#include <string>

#include "bloomcore/compat.h"
#include "bloomcore/crash.h"
#include "bloomcore/log.h"
#include "bloomcore/module.h"
#ifdef BLOOM_WITH_HOOK
#include "game_log.h"
#endif

#ifdef BLOOM_WITH_HOOK
#include "And64InlineHook.hpp"
#endif

namespace {

std::string packageName() {
    char name[256] = {};
    if (FILE* f = std::fopen("/proc/self/cmdline", "r")) {
        const size_t n = std::fread(name, 1, sizeof(name) - 1, f);
        name[n] = 0;
        std::fclose(f);
    }
    return std::string(name).substr(0, std::string(name).find(':'));
}

#ifdef BLOOM_WITH_HOOK
// ===== ASSET HOOK ==========================================================
// ASSUMED signature: void* load(void* self, const char* name)
// This is NOT verified against PvZ2. Only add "AssetLoad_ptr_cstr" to the
// offset file after you confirmed in Ghidra/IDA that the function matches.
// A different signature (for example std::string&) needs a new hook here.
using AssetLoad = void* (*)(void*, const char*);
AssetLoad gAssetOriginal = nullptr;
char gFallback[128] = {};  // optional: an asset of the SAME kind that exists

void* assetHook(void* self, const char* name) {
    bloom::noteAsset(name);
    void* result = gAssetOriginal(self, name);
    if (!result && name) {
        char line[384];
        std::snprintf(line, sizeof(line), "MISSING ASSET: %s", name);
        bloom::modLog(line);
        if (gFallback[0]) result = gAssetOriginal(self, gFallback);
    }
    return result;  // still null without a fallback
}

void installAssetHook(const bloom::ModuleInfo& game, const std::string& dir) {
    bloom::CompatDatabase db;
    if (db.loadFile(dir + "bloom_offsets.txt") != bloom::Status::Ok) {
        BLOOM_LOGW("no valid bloom_offsets.txt: asset hook disabled");
        return;
    }
    const auto address = db.resolve(game, "AssetLoad_ptr_cstr");
    if (!address.ok()) {
        BLOOM_LOGW("asset hook disabled: %s", bloom::toString(address.status));
        return;
    }
    if (FILE* f = std::fopen((dir + "bloom_fallback.txt").c_str(), "r")) {
        if (std::fscanf(f, "%127s", gFallback) != 1) gFallback[0] = 0;
        std::fclose(f);
    }
    A64HookFunction(reinterpret_cast<void*>(address.value), reinterpret_cast<void*>(assetHook),
                    reinterpret_cast<void**>(&gAssetOriginal));
    BLOOM_LOGI("asset hook: %s", gAssetOriginal ? "installed" : "FAILED");
}
#endif

__attribute__((constructor)) void startRuntime() {
    const std::string root = "/sdcard/Android/data/" + packageName();
    mkdir(root.c_str(), 0770);
    mkdir((root + "/files").c_str(), 0770);
    const std::string dir = root + "/files/";

    const auto crash = bloom::installCrashLogger((dir + "pvz2_mod_log.txt").c_str());
    BLOOM_LOGI("crash logger: %s (%s)", bloom::toString(crash), dir.c_str());

    const auto game = bloom::findModule("libPVZ2.so");
    if (!game.ok()) {
        bloom::modLog("libPVZ2.so not loaded yet: load BloomCore after PVZ2");
        return;
    }
    for (const auto& s : game.value.segments) {
        if (s.executable) bloom::setCrashModule(game.value.base, s.start + s.size);
    }
    const std::string line = "START libPVZ2 buildId=" + game.value.buildId;
    bloom::modLog(line.c_str());
#ifdef BLOOM_WITH_HOOK
    installGameErrorLog(game.value);
    installAssetHook(game.value, dir);
#endif
}

}  // namespace
