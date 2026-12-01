#include "lisp.hpp"
#include <mutex>

namespace lisp {
Symbol::Symbol(std::string name) {
    static std::mutex mutex;
    static std::unordered_map<std::string, std::weak_ptr<const std::string>> names;
    static unsigned insertions = 0;
    std::lock_guard lock(mutex);
    if (auto it = names.find(name); it != names.end()) {
        if (auto existing = it->second.lock()) { storage = std::move(existing); return; }
    }
    storage = std::make_shared<const std::string>(std::move(name));
    names.insert_or_assign(*storage, storage);
    if (++insertions % 1024 == 0) std::erase_if(names, [](const auto& entry) { return entry.second.expired(); });
}
}
