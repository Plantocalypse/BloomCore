#pragma once
#include <cstdint>
#include <map>
#include <string>

#include "bloomcore/module.h"

namespace bloom {

// Offsets for ONE exact binary, keyed by build ID and filled in from your own
// reverse engineering. BloomCore ships with no PvZ2 offsets.
//
// File format:   # comment
//                build <buildid-hex>
//                <name> <offset>        (decimal or 0x hex)
class BLOOM_API CompatDatabase {
public:
    Status loadText(const std::string& text);  // all or nothing
    Status loadFile(const std::string& path);
    Result<std::uintptr_t> offset(const std::string& buildId, const std::string& name) const;
    // Offset lookup plus executable-segment check. Unknown builds fail closed.
    Result<std::uintptr_t> resolve(const ModuleInfo& m, const std::string& name) const;

private:
    std::map<std::string, std::map<std::string, std::uintptr_t>> builds_;
};

}  // namespace bloom
