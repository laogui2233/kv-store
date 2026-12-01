#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "kv/index.h"

namespace kv {

struct StringHash {
    using is_transparent = void;

    std::size_t operator()(std::string_view sv) const {
        return std::hash<std::string_view>{}(sv);
    }
};

class InMemoryIndex final : public Index {
public:
    void Put(std::string_view key, std::string_view value) override;
    bool Get(std::string_view key, std::string* out) const override;
    bool Erase(std::string_view key) override;

private:
    std::unordered_map<std::string, std::string, StringHash, std::equal_to<>> map_;
};

}  // namespace kv
