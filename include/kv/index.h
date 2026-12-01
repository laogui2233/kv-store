#pragma once

#include <string>
#include <string_view>

namespace kv {

    class Index {
    public:
        virtual ~Index() = default;

        virtual void Put(std::string_view key, std::string_view value) = 0;
        virtual bool Get(std::string_view key, std::string* out) const = 0;
        virtual bool Erase(std::string_view key) = 0;
    };

}  // namespace kv