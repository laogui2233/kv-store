#include "kv/store.h"

#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <unordered_map>
#include <utility>

namespace kv {

    namespace {

        void AppendU32(std::string& out, std::uint32_t v) {
            out.push_back(static_cast<char>(v & 0xFF));
            out.push_back(static_cast<char>((v >> 8) & 0xFF));
            out.push_back(static_cast<char>((v >> 16) & 0xFF));
            out.push_back(static_cast<char>((v >> 24) & 0xFF));
        }

    }  // namespace

    KVStore::KVStore(std::string path) : path_(std::move(path)) {}

    KVStore::~KVStore() { Close(); }

    Status KVStore::Open() {
        fd_ = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd_ < 0) return Status::IOError;
        return Status::Ok;
    }

    Status KVStore::Close() {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
        return Status::Ok;
    }

    Status KVStore::Put(std::string_view key, std::string_view value) {
        if (key.empty()) return Status::InvalidArgument;

        std::string record;
        record.push_back('P');
        AppendU32(record, static_cast<std::uint32_t>(key.size()));
        record.append(key);
        AppendU32(record, static_cast<std::uint32_t>(value.size()));
        record.append(value);

        const char* p = record.data();
        std::size_t left = record.size();
        while (left > 0) {
            const ssize_t n = ::write(fd_, p, left);
            if (n < 0) {
                if (errno == EINTR) continue;
                return Status::IOError;
            }
            p += n;
            left -= static_cast<std::size_t>(n);
        }
        if (::fsync(fd_) != 0) return Status::IOError;

        map_[std::string(key)] = std::string(value);
        return Status::Ok;
    }

    Status KVStore::Get(std::string_view key, std::string* out) const {
        if (key.empty()) return Status::InvalidArgument;
        auto it = map_.find(std::string(key));
        if (it == map_.end()) return Status::NotFound;
        *out = it->second;
        return Status::Ok;
    }

    Status KVStore::Delete(std::string_view key) {
        if (key.empty()) return Status::InvalidArgument;
        auto it = map_.find(std::string(key));
        if (it == map_.end()) return Status::NotFound;
        map_.erase(it);
        return Status::Ok;
    }

}  // namespace kv