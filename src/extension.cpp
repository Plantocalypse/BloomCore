#include "bloomcore/extension.h"

namespace bloom {

Status ExtensionStore::set(const void* object, const std::string& key, double value) {
    if (!object || key.empty()) return Status::InvalidArgument;
    std::lock_guard<std::mutex> lock(mutex_);
    data_[object][key] = value;
    return Status::Ok;
}

Result<double> ExtensionStore::get(const void* object, const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto fields = data_.find(object);
    if (fields == data_.end()) return {Status::NotFound, 0};
    const auto it = fields->second.find(key);
    if (it == fields->second.end()) return {Status::NotFound, 0};
    return {Status::Ok, it->second};
}

void ExtensionStore::release(const void* object) {
    std::lock_guard<std::mutex> lock(mutex_);
    data_.erase(object);
}

}  // namespace bloom
