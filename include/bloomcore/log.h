#pragma once
#include "bloomcore/export.h"

namespace bloom {

enum class LogLevel { Debug, Info, Warn, Error };

BLOOM_API void setLogLevel(LogLevel minimum);
// Optional extra copy of every message. Pass nullptr to close.
BLOOM_API bool setLogFile(const char* path);
BLOOM_API void logf(LogLevel level, const char* fmt, ...)
    __attribute__((format(printf, 2, 3)));

}  // namespace bloom

#define BLOOM_LOGD(...) ::bloom::logf(::bloom::LogLevel::Debug, __VA_ARGS__)
#define BLOOM_LOGI(...) ::bloom::logf(::bloom::LogLevel::Info, __VA_ARGS__)
#define BLOOM_LOGW(...) ::bloom::logf(::bloom::LogLevel::Warn, __VA_ARGS__)
#define BLOOM_LOGE(...) ::bloom::logf(::bloom::LogLevel::Error, __VA_ARGS__)
