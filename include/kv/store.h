#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "kv/codec.h"
#include "kv/config.h"
#include "kv/index.h"
#include "kv/status.h"
#include "kv/storage.h"

namespace kv {

    class KVStore {
    public:
        explicit KVStore(std::string path, Config config = {});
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
        Config config_;
        std::unique_ptr<Storage> storage_;
        std::unique_ptr<Index> index_;
        std::unique_ptr<Codec> codec_;
    };

}  // namespace kv
