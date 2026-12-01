#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace kv {

enum class RecordType : char {
    Put = 'P',
    Delete = 'D',
};

struct Record {
    RecordType type = RecordType::Put;
    std::string key;
    std::string value;
};

enum class DecodeResult {
    Ok,
    Incomplete,
    Corrupted,
};

class Codec {
public:
    virtual ~Codec() = default;

    virtual std::string Encode(const Record& record) const = 0;
    virtual DecodeResult Decode(std::string_view buf, std::size_t pos,
                                Record* record, std::size_t* next) const = 0;
};

}  // namespace kv
