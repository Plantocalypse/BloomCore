#pragma once
#include <map>
#include <string>

#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

// BloomCore's own id -> file table. It does not register anything inside PvZ2.
class BLOOM_API ResourceRegistry {
public:
    Status add(const std::string& id, const std::string& path);  // file must be readable
    Result<std::string> find(const std::string& id) const;

private:
    std::map<std::string, std::string> entries_;
};

struct ObbName {
    bool isPatch = false;
    long versionCode = 0;
    std::string package;
};

// Parses Android's "(main|patch).<versionCode>.<package>.obb" naming.
BLOOM_API Result<ObbName> parseObbName(const std::string& fileName);

}  // namespace bloom
