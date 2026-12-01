#pragma once

#include <string>

#include "kv/storage.h"

namespace kv {

    class FileStorage final : public Storage {
    public:
        explicit FileStorage(std::string path);
        ~FileStorage() override;

        Status Open() override;
        Status Close() override;
        Status Append(std::string_view bytes) override;
        Status ReadAll(std::string* out) override;
        Status Truncate(std::size_t size) override;

    private:
        std::string path_;
        int fd_ = -1;
    };

}  // namespace kv