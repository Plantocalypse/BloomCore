#pragma once
#include "bloomcore/export.h"

// Stable C entry points, usable through dlsym().
extern "C" {
BLOOM_API const char* bloom_version();
// Logs what it finds about a loaded library. 0 = found, -1 = not found.
BLOOM_API int bloom_probe(const char* libraryName);
}
