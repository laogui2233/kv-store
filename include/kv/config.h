#pragma once

namespace kv {

enum class SyncMode {
    EveryWrite,
    NoSync,
};

struct Config {
    SyncMode sync = SyncMode::EveryWrite;
};

}  // namespace kv
