#include "game_log.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "And64InlineHook.hpp"
#include "bloomcore/crash.h"
#include "bloomcore/log.h"

namespace {

// Found by static analysis of ONE binary (arm64). Not yet confirmed on a device.
const char* const kBuildId = "e90f9fb3dc4d00f52cbf1e4d7cc9225c115983f2";
const std::uintptr_t kFormatV = 0x14d5544;  // string formatV(const char*, va_list*)
const unsigned char kPrologue[] = {0xff, 0xc3, 0x05, 0xd1, 0xfc, 0x5f, 0x13, 0xa9};

// libc++ std::string (24 bytes), returned through x8 like the original.
struct GameString {
    std::uintptr_t word[3];
};
using FormatV = GameString (*)(const char*, void*);
FormatV gOriginal = nullptr;
std::atomic<int> gLines{0};

bool looksLikeError(const char* fmt) {
    for (const char* key : {"not found", "Failed", "[ERROR]", "Could not", "Unable", "Missing"}) {
        if (std::strstr(fmt, key)) return true;
    }
    return false;
}

GameString hook(const char* fmt, void* args) {
    GameString out = gOriginal(fmt, args);
    if (fmt && looksLikeError(fmt) && gLines.fetch_add(1) < 2000) {
        const auto* raw = reinterpret_cast<const unsigned char*>(&out);
        const char* text = (raw[0] & 1) ? reinterpret_cast<const char*>(out.word[2])
                                        : reinterpret_cast<const char*>(raw + 1);
        char line[512];
        std::snprintf(line, sizeof(line), "GAME: %s", text);
        bloom::noteAsset(text);
        bloom::modLog(line);
    }
    return out;
}

}  // namespace

void installGameErrorLog(const bloom::ModuleInfo& game) {
    if (game.buildId != kBuildId) {
        BLOOM_LOGW("game error log: unknown build %s, disabled", game.buildId.c_str());
        return;
    }
    const auto address = bloom::codeAddress(game, kFormatV);
    if (!address.ok() || std::memcmp(reinterpret_cast<const void*>(address.value), kPrologue,
                                     sizeof(kPrologue)) != 0) {
        bloom::modLog("game error log: function changed or already hooked, disabled");
        return;
    }
    A64HookFunction(reinterpret_cast<void*>(address.value), reinterpret_cast<void*>(hook),
                    reinterpret_cast<void**>(&gOriginal));
    bloom::modLog(gOriginal ? "game error log: installed" : "game error log: FAILED");
}
