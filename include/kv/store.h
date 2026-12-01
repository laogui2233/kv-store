#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <memory>
#include "kv/status.h"
#include "kv/storage.h"
namespace kv {

    class KVStore {
    public:
        explicit KVStore(std::string path);
        ~KVStore();

        KVStore(const KVStore&) = delete;
        KVStore& operator=(const KVStore&) = delete;

        Status Open();
        Status Close();

        Status Put(std::string_view key, std::string_view value);
        Status Get(std::string_view key, std::string* out) const;
        Status Delete(std::string_view key);

    private:
        Status Replay();

        std::string path_;
        std::unique_ptr<Storage> storage_;
        std::unordered_map<std::string, std::string> map_;
    };

}  // namespace kv