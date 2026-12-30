#include "bloomcore/compat.h"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "bloomcore/log.h"

namespace bloom {

Status CompatDatabase::loadText(const std::string& text) {
    auto next = builds_;
    std::istringstream in(text);
    std::string line, build;
    for (int number = 1; std::getline(in, line); ++number) {
        std::istringstream words(line);
        std::string key, value, extra;
        if (!(words >> key) || key[0] == '#') continue;
        if (!(words >> value) || (words >> extra)) {
            BLOOM_LOGE("compat: line %d: expected two fields", number);
            return Status::InvalidArgument;
        }
        if (key == "build") {
            build = value;
            continue;
        }
        errno = 0;
        char* end = nullptr;
        const unsigned long long parsed = std::strtoull(value.c_str(), &end, 0);
        if (build.empty() || value[0] == '-' || *end || errno || parsed > UINTPTR_MAX) {
            BLOOM_LOGE("compat: line %d: bad offset or missing 'build'", number);
            return Status::InvalidArgument;
        }
        next[build][key] = static_cast<std::uintptr_t>(parsed);
    }
    builds_ = std::move(next);
    return Status::Ok;
}

Status CompatDatabase::loadFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) return Status::IoError;
    std::stringstream buffer;
    buffer << file.rdbuf();
    return loadText(buffer.str());
}

Result<std::uintptr_t> CompatDatabase::offset(const std::string& buildId,
                                              const std::string& name) const {
    const auto build = builds_.find(buildId);
    if (build == builds_.end()) return {Status::Unsupported, 0};
    const auto entry = build->second.find(name);
    if (entry == build->second.end()) return {Status::NotFound, 0};
    return {Status::Ok, entry->second};
}

Result<std::uintptr_t> CompatDatabase::resolve(const ModuleInfo& m, const std::string& name) const {
    const auto found = offset(m.buildId, name);
    if (!found.ok()) return found;
    return codeAddress(m, found.value);
}

}  // namespace bloom
