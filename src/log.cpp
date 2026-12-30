#include "bloomcore/log.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>

#ifdef __ANDROID__
#include <android/log.h>
#endif

namespace bloom {
namespace {
std::mutex gMutex;
LogLevel gMinimum = LogLevel::Debug;
std::FILE* gFile = nullptr;
}  // namespace

void setLogLevel(LogLevel minimum) {
    std::lock_guard<std::mutex> lock(gMutex);
    gMinimum = minimum;
}

bool setLogFile(const char* path) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gFile) std::fclose(gFile);
    gFile = path ? std::fopen(path, "a") : nullptr;
    return !path || gFile;
}

void logf(LogLevel level, const char* fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);

    std::lock_guard<std::mutex> lock(gMutex);
    if (level < gMinimum) return;
    const int i = static_cast<int>(level);
#ifdef __ANDROID__
    const int priority[] = {ANDROID_LOG_DEBUG, ANDROID_LOG_INFO,
                            ANDROID_LOG_WARN, ANDROID_LOG_ERROR};
    __android_log_write(priority[i], "BloomCore", text);
#else
    std::fprintf(stderr, "[%c] %s\n", "DIWE"[i], text);
#endif
    if (gFile) {
        std::fprintf(gFile, "[%c] %s\n", "DIWE"[i], text);
        std::fflush(gFile);  // keep the last lines if the game crashes
    }
}

}  // namespace bloom
