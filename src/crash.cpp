#include "bloomcore/crash.h"

#include <fcntl.h>
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>

#include <cstring>

#include "bloomcore/log.h"

namespace bloom {
namespace {

const int kSignals[] = {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE};
struct sigaction gPrevious[5];
int gFd = -1;
std::uintptr_t gBase = 0, gEnd = 0;
char gAsset[256];

// Only write() is used below: it is safe inside a signal handler.
void put(const char* s) {
    if (gFd >= 0 && write(gFd, s, strlen(s)) < 0) return;
}

void putHex(std::uintptr_t v) {
    char out[2 + sizeof(v) * 2 + 1];
    char* p = out + sizeof(out) - 1;
    *p = 0;
    do {
        *--p = "0123456789abcdef"[v & 15];
        v >>= 4;
    } while (v);
    *--p = 'x';
    *--p = '0';
    put(p);
}

std::uintptr_t programCounter(void* context) {
    auto* u = static_cast<ucontext_t*>(context);
#if defined(__aarch64__)
    return u->uc_mcontext.pc;
#elif defined(__arm__)
    return u->uc_mcontext.arm_pc;
#elif defined(__x86_64__)
    return u->uc_mcontext.gregs[REG_RIP];
#else
    (void)u;
    return 0;
#endif
}

void handler(int signal, siginfo_t* info, void* context) {
    const std::uintptr_t pc = programCounter(context);
    put("CRASH signal=");
    putHex(static_cast<std::uintptr_t>(signal));
    put(" fault=");
    putHex(reinterpret_cast<std::uintptr_t>(info->si_addr));
    put(" pc=");
    putHex(pc);
    if (pc >= gBase && pc < gEnd) {
        put(" libPVZ2+");
        putHex(pc - gBase);
    }
    put(" lastAsset=");
    put(gAsset[0] ? gAsset : "(none)");
    put("\n");

    // Restore the old handler. A hardware fault happens again on return;
    // signals sent by software (abort) have to be raised again.
    for (int i = 0; i < 5; ++i) {
        if (kSignals[i] == signal) sigaction(signal, &gPrevious[i], nullptr);
    }
    if (info->si_code <= 0) raise(signal);
}

}  // namespace

Status installCrashLogger(const char* logPath) {
    if (!logPath) return Status::InvalidArgument;
    if (gFd >= 0) return Status::AlreadyExists;
    gFd = open(logPath, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (gFd < 0) return Status::IoError;
    struct sigaction action = {};
    action.sa_sigaction = handler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    for (int i = 0; i < 5; ++i) sigaction(kSignals[i], &action, &gPrevious[i]);
    return Status::Ok;
}

void setCrashModule(std::uintptr_t base, std::uintptr_t end) {
    gBase = base;
    gEnd = end;
}

void noteAsset(const char* name) {
    if (!name) return;
    strncpy(gAsset, name, sizeof(gAsset) - 1);  // best effort across threads
}

void modLog(const char* text) {
    BLOOM_LOGW("%s", text);
    put(text);
    put("\n");
}

}  // namespace bloom
