#include "bloomcore/factory.h"

namespace bloom {

Object::~Object() = default;

Status Factory::add(const std::string& type, Creator creator) {
    if (type.empty() || !creator) return Status::InvalidArgument;
    std::lock_guard<std::mutex> lock(mutex_);
    return creators_.emplace(type, std::move(creator)).second ? Status::Ok
                                                              : Status::AlreadyExists;
}

Result<std::unique_ptr<Object>> Factory::create(const std::string& type) const {
    Creator creator;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = creators_.find(type);
        if (it == creators_.end()) return {Status::NotFound, nullptr};
        creator = it->second;
    }
    auto object = creator();  // outside the lock: creators may use the factory
    const Status status = object ? Status::Ok : Status::InvalidArgument;
    return {status, std::move(object)};
}

}  // namespace bloom
