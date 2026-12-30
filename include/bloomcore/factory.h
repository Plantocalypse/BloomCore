#pragma once
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

// BloomCore's own objects. These are NOT PvZ2 game objects.
class BLOOM_API Object {
public:
    virtual ~Object();
    virtual const char* typeName() const = 0;
};

class BLOOM_API Factory {
public:
    using Creator = std::function<std::unique_ptr<Object>()>;
    Status add(const std::string& type, Creator creator);
    Result<std::unique_ptr<Object>> create(const std::string& type) const;

private:
    mutable std::mutex mutex_;
    std::map<std::string, Creator> creators_;
};

}  // namespace bloom
