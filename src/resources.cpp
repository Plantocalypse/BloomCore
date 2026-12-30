#include "bloomcore/resources.h"

#include <cstdlib>
#include <fstream>

namespace bloom {

Status ResourceRegistry::add(const std::string& id, const std::string& path) {
    if (id.empty() || path.empty()) return Status::InvalidArgument;
    if (entries_.count(id)) return Status::AlreadyExists;
    if (!std::ifstream(path)) return Status::IoError;
    entries_[id] = path;
    return Status::Ok;
}

Result<std::string> ResourceRegistry::find(const std::string& id) const {
    const auto it = entries_.find(id);
    if (it == entries_.end()) return {Status::NotFound, {}};
    return {Status::Ok, it->second};
}

Result<ObbName> parseObbName(const std::string& fileName) {
    const Result<ObbName> bad{Status::InvalidArgument, {}};
    const auto first = fileName.find('.');
    if (first == std::string::npos) return bad;
    const auto second = fileName.find('.', first + 1);
    if (second == std::string::npos || fileName.size() < second + 6) return bad;
    const std::string kind = fileName.substr(0, first);
    const std::string code = fileName.substr(first + 1, second - first - 1);
    if ((kind != "main" && kind != "patch") || code.empty() || code.size() > 9 ||
        code.find_first_not_of("0123456789") != std::string::npos ||
        fileName.compare(fileName.size() - 4, 4, ".obb") != 0) {
        return bad;
    }
    return {Status::Ok,
            {kind == "patch", std::strtol(code.c_str(), nullptr, 10),
             fileName.substr(second + 1, fileName.size() - second - 5)}};
}

}  // namespace bloom
