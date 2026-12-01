#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "kv/status.h"

namespace kv {

    class Storage {
    public:
        virtual ~Storage() = default;

        virtual Status Open() = 0;
        virtual Status Close() = 0;
        virtual Status Append(std::string_view bytes) = 0;
        virtual Status ReadAll(std::string* out) = 0;
        virtual Status Truncate(std::size_t size) = 0;
    };

}  // namespace kv