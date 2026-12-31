#pragma once
#include <cstdint>
#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

// Writes signal, address and last asset name to logPath when the process
// crashes, then hands the signal back to the previous handler. It only records:
// it does NOT keep the game alive.
BLOOM_API Status installCrashLogger(const char* logPath);
// Code range of the game library, so the report can show "libPVZ2 +0x1234".
BLOOM_API void setCrashModule(std::uintptr_t base, std::uintptr_t end);
BLOOM_API void noteAsset(const char* name);
// Appends one line to the log file. Not for use inside signal handlers.
BLOOM_API void modLog(const char* text);

}  // namespace bloom
