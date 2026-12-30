#pragma once
#include <map>
#include <mutex>
#include <string>

#include "bloomcore/export.h"
#include "bloomcore/result.h"

namespace bloom {

// Adds named fields to any object without touching its memory layout.
// The caller must call release() when the object is destroyed, otherwise a new
// object at the same address would inherit the old fields.
class BLOOM_API ExtensionStore {
public:
    Status set(const void* object, const std::string& key, double value);
    Result<double> get(const void* object, const std::string& key) const;
    void release(const void* object);

private:
    mutable std::mutex mutex_;
    std::map<const void*, std::map<std::string, double>> data_;
};

}  // namespace bloom
