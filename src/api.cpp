#include "bloomcore/api.h"

#include "bloomcore/log.h"
#include "bloomcore/module.h"

extern "C" const char* bloom_version() { return "0.1.0"; }

extern "C" int bloom_probe(const char* libraryName) {
    if (!libraryName) return -1;
    const auto m = bloom::findModule(libraryName);
    if (!m.ok()) {
        BLOOM_LOGW("probe: %s is not loaded", libraryName);
        return -1;
    }
    BLOOM_LOGI("probe: %s base=%p buildId=%s segments=%zu", m.value.path.c_str(),
               reinterpret_cast<void*>(m.value.base),
               m.value.buildId.empty() ? "(none)" : m.value.buildId.c_str(),
               m.value.segments.size());
    return 0;
}

// Runs when the library is loaded. Kept to one log line: no game code is touched.
__attribute__((constructor)) static void onLoad() {
    BLOOM_LOGI("BloomCore %s loaded", bloom_version());
}
