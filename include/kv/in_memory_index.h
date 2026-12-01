#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

#include "kv/index.h"

namespace kv {

    class InMemoryIndex final : public Index {
    public:
        void Put(std::string_view key, std::string_view value) override;
        bool Get(std::string_view key, std::string* out) const override;
        bool Erase(std::string_view key) override;

    private:
        std::unordered_map<std::string, std::string> map_;
    };

}  // namespace kv