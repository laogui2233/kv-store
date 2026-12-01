#include "kv/store.h"

#include <unordered_map>
#include <utility>

namespace kv {

    KVStore::KVStore(std::string path) : path_(std::move(path)) {}

    KVStore::~KVStore() = default;

    Status KVStore::Open() { return Status::Ok; }

    Status KVStore::Close() { return Status::Ok; }

    Status KVStore::Put(std::string_view key, std::string_view value) {
        map_[std::string(key)] = std::string(value);
        return Status::Ok;
    }

    Status KVStore::Get(std::string_view key, std::string* out) const {
        auto it = map_.find(std::string(key));
        if (it == map_.end()) return Status::NotFound;
        *out = it->second;
        return Status::Ok;
    }

    Status KVStore::Delete(std::string_view key) {
        map_.erase(std::string(key));
        return Status::Ok;
    }

}  // namespace kv