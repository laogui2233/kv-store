#pragma once

namespace kv {

    enum class Status {
        Ok = 0,
        NotFound,
        InvalidArgument,
        IOError,
        Corruption,
    };

}  // namespace kv