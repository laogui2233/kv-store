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

        std::uint32_t ReadU32(const std::string& buf, std::size_t pos) {
            return static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos]))
                | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 1])) << 8)
                | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 2])) << 16)
                | (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[pos + 3])) << 24);
        }

        std::uint32_t Crc32(std::string_view data) {
            std::uint32_t crc = 0xFFFFFFFFu;
            for (unsigned char c : data) {
                crc ^= c;
                for (int i = 0; i < 8; ++i) {
                    crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                }
            }
            return ~crc;
        }

    }  // namespace

    KVStore::KVStore(std::string path) : path_(std::move(path)) {}

    KVStore::~KVStore() { Close(); }

    Status KVStore::Open() {
        fd_ = ::open(path_.c_str(), O_RDWR | O_CREAT | O_APPEND, 0644);
        if (fd_ < 0) return Status::IOError;
        return Replay();
    }

    Status KVStore::Close() {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
        return Status::Ok;
    }

    bool KVStore::WriteAll(std::string_view bytes) {
        const char* p = bytes.data();
        std::size_t left = bytes.size();
        while (left > 0) {
            const ssize_t n = ::write(fd_, p, left);
            if (n < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            p += n;
            left -= static_cast<std::size_t>(n);
        }
        return true;
    }

    Status KVStore::Replay() {
        std::string buf;
        char chunk[4096];
        for (;;) {
            const ssize_t n = ::read(fd_, chunk, sizeof(chunk));
            if (n < 0) {
                if (errno == EINTR) continue;
                return Status::IOError;
            }
            if (n == 0) break;
            buf.append(chunk, static_cast<std::size_t>(n));
        }

        map_.clear();
        std::size_t pos = 0;
        std::size_t last_good = 0;
        while (pos < buf.size()) {
            if (buf.size() - pos < 5) break;
            const char type = buf[pos];
            const std::uint32_t klen = ReadU32(buf, pos + 1);
            const std::size_t key_pos = pos + 5;
            if (buf.size() - key_pos < klen) break;
            std::size_t body_end = key_pos + klen;

            std::string value;
            if (type == 'P') {
                if (buf.size() - body_end < 4) break;
                const std::uint32_t vlen = ReadU32(buf, body_end);
                const std::size_t val_pos = body_end + 4;
                if (buf.size() - val_pos < vlen) break;
                value = buf.substr(val_pos, vlen);
                body_end = val_pos + vlen;
            }
            else if (type != 'D') {
                break;
            }

            if (buf.size() - body_end < 4) break;
            const std::uint32_t stored_crc = ReadU32(buf, body_end);
            const std::string_view body(buf.data() + pos, body_end - pos);
            if (Crc32(body) != stored_crc) {
                return Status::Corruption;
            }

            const std::string key = buf.substr(key_pos, klen);
            if (type == 'D') {
                map_.erase(key);
            }
            else {
                map_[key] = value;
            }
            pos = last_good = body_end + 4;
        }

        if (last_good < buf.size()) {
            if (::ftruncate(fd_, static_cast<off_t>(last_good)) != 0) {
                return Status::IOError;
            }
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
        AppendU32(record, Crc32(record));

        if (!WriteAll(record)) return Status::IOError;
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

        std::string record;
        record.push_back('D');
        AppendU32(record, static_cast<std::uint32_t>(key.size()));
        record.append(key);
        AppendU32(record, Crc32(record));
        if (!WriteAll(record)) return Status::IOError;
        if (::fsync(fd_) != 0) return Status::IOError;

        map_.erase(it);
        return Status::Ok;
    }

}  // namespace kv