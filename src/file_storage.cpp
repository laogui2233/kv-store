#include "kv/file_storage.h"

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <utility>

namespace kv {

    FileStorage::FileStorage(std::string path) : path_(std::move(path)) {}

    FileStorage::~FileStorage() { Close(); }

    Status FileStorage::Open() {
        fd_ = ::open(path_.c_str(), O_RDWR | O_CREAT | O_APPEND, 0644);
        if (fd_ < 0) return Status::IOError;
        return Status::Ok;
    }

    Status FileStorage::Close() {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
        return Status::Ok;
    }

    Status FileStorage::Append(std::string_view bytes) {
        const char* p = bytes.data();
        std::size_t left = bytes.size();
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
        return Status::Ok;
    }

    Status FileStorage::ReadAll(std::string* out) {
        out->clear();
        char chunk[4096];
        for (;;) {
            const ssize_t n = ::read(fd_, chunk, sizeof(chunk));
            if (n < 0) {
                if (errno == EINTR) continue;
                return Status::IOError;
            }
            if (n == 0) break;
            out->append(chunk, static_cast<std::size_t>(n));
        }
        return Status::Ok;
    }

    Status FileStorage::Truncate(std::size_t size) {
        if (::ftruncate(fd_, static_cast<off_t>(size)) != 0) return Status::IOError;
        return Status::Ok;
    }

}  // namespace kv