#pragma once

#include <string>

#include "kv/config.h"
#include "kv/storage.h"

namespace kv {

class FileStorage final : public Storage {
public:
    explicit FileStorage(std::string path, Config config = {});
    ~FileStorage() override;

    Status Open() override;
    Status Close() override;
    Status Append(std::string_view bytes) override;
    Status ReadAll(std::string* out) override;
    Status Truncate(std::size_t size) override;

private:
    std::string path_;
    Config config_;
    int fd_ = -1;
};

}  // namespace kv
