#include "kv/in_memory_index.h"

namespace kv {

    void InMemoryIndex::Put(std::string_view key, std::string_view value) {
        map_[std::string(key)] = std::string(value);
    }

    bool InMemoryIndex::Get(std::string_view key, std::string* out) const {
        const auto it = map_.find(std::string(key));
        if (it == map_.end()) return false;
        *out = it->second;
        return true;
    }

    bool InMemoryIndex::Erase(std::string_view key) {
        return map_.erase(std::string(key)) != 0;
    }

}  // namespace kv