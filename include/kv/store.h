#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

#include "kv/status.h"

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
        bool WriteAll(std::string_view bytes);


        std::string path_;
        std::unordered_map<std::string, std::string> map_;
        int fd_ = -1;   
    };


}  // namespace kv