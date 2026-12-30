#include "bloomcore/module.h"

#include <dlfcn.h>
#include <elf.h>
#include <link.h>

#include <cstring>

namespace bloom {
namespace {

struct Search {
    const std::string* name;
    ModuleInfo info;
    bool found = false;
};

std::string readBuildId(const unsigned char* p, std::size_t size) {
    std::size_t at = 0;
    while (at + 12 <= size) {
        std::uint32_t header[3];  // namesz, descsz, type
        std::memcpy(header, p + at, sizeof(header));
        const std::size_t nameLen = (header[0] + 3u) & ~3u;
        const std::size_t descLen = (header[1] + 3u) & ~3u;
        if (nameLen > size || descLen > size || at + 12 + nameLen + descLen > size) break;
        const unsigned char* name = p + at + 12;
        if (header[2] == NT_GNU_BUILD_ID && header[0] == 4 && std::memcmp(name, "GNU", 4) == 0) {
            static const char* hex = "0123456789abcdef";
            std::string out;
            for (std::uint32_t i = 0; i < header[1]; ++i) {
                const unsigned char byte = name[nameLen + i];
                out += hex[byte >> 4];
                out += hex[byte & 15];
            }
            return out;
        }
        at += 12 + nameLen + descLen;
    }
    return {};
}

int visit(dl_phdr_info* dl, std::size_t, void* data) {
    auto* search = static_cast<Search*>(data);
    if (!dl->dlpi_name) return 0;
    const std::string path = dl->dlpi_name;
    const std::string file = path.substr(path.find_last_of('/') + 1);
    if (file != *search->name) return 0;

    ModuleInfo& m = search->info;
    m.path = path;
    m.base = static_cast<std::uintptr_t>(dl->dlpi_addr);
    for (int i = 0; i < dl->dlpi_phnum; ++i) {
        const auto& ph = dl->dlpi_phdr[i];
        const std::uintptr_t start = m.base + ph.p_vaddr;
        if (ph.p_type == PT_LOAD) {
            m.segments.push_back({start, static_cast<std::size_t>(ph.p_memsz),
                                  (ph.p_flags & PF_X) != 0});
        } else if (ph.p_type == PT_NOTE && m.buildId.empty()) {
            m.buildId = readBuildId(reinterpret_cast<const unsigned char*>(start), ph.p_memsz);
        }
    }
    search->found = true;
    return 1;
}

}  // namespace

Result<ModuleInfo> findModule(const std::string& fileName) {
    if (fileName.empty()) return {Status::InvalidArgument, {}};
    Search search{&fileName, {}, false};
    dl_iterate_phdr(visit, &search);
    if (!search.found) return {Status::NotFound, {}};
    return {Status::Ok, search.info};
}

Result<std::uintptr_t> codeAddress(const ModuleInfo& m, std::uintptr_t offset) {
    const std::uintptr_t address = m.base + offset;
    for (const auto& s : m.segments) {
        if (s.executable && address >= s.start && address - s.start < s.size) {
            return {Status::Ok, address};
        }
    }
    return {Status::OutOfRange, 0};
}

Result<void*> findSymbol(const ModuleInfo& m, const char* symbol) {
    if (!symbol || !*symbol) return {Status::InvalidArgument, nullptr};
    void* handle = dlopen(m.path.c_str(), RTLD_NOLOAD | RTLD_NOW);
    if (!handle) return {Status::NotFound, nullptr};
    void* address = dlsym(handle, symbol);
    dlclose(handle);  // drops only the reference taken above
    return {address ? Status::Ok : Status::NotFound, address};
}

}  // namespace bloom
