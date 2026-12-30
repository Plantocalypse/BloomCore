#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

struct Segment {
    std::uintptr_t start = 0;
    std::size_t size = 0;
    bool executable = false;
};

struct ModuleInfo {
    std::string path;
    std::uintptr_t base = 0;  // load bias: address = base + ELF virtual address
    std::string buildId;      // lowercase hex, empty if the ELF has none
    std::vector<Segment> segments;
};

// Finds an already loaded library by file name, e.g. "libPVZ2.so".
// Name matching is case sensitive. Nothing is loaded or modified.
BLOOM_API Result<ModuleInfo> findModule(const std::string& fileName);

// base + offset, only if the result lies inside an executable segment.
BLOOM_API Result<std::uintptr_t> codeAddress(const ModuleInfo& m, std::uintptr_t offset);

// Exported (dynamic) symbol of an already loaded library.
BLOOM_API Result<void*> findSymbol(const ModuleInfo& m, const char* symbol);

}  // namespace bloom
